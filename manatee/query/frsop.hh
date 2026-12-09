// Copyright (c) 1999-2019  Pavel Rychly, Milos Jakubicek

// Operations on range streams (RangeStream, finlib/frstream.hh), the
// building blocks into which the CQL evaluator (cqpeval.y) translates a
// query; subcorpora and concordances use some of them too:
// - conversion between position and range streams: Pos2Range,
//   BegsOfRStream, EndsOfRStream;
// - within and containing and their negations: RQinNode, RQnotInNode,
//   RQcontainNode, RQnotContainNode;
// - complement and union: RQoutsideNode, RQUnionNode;
// - repetition: RQRepeatFSNode, RQRepeatNode, RQOptionalNode;
// - concatenation: RQConcatLeftEndSorted, RQConcatNode(),
//   RQConcatNodeUnsort(), with the re-sorting streams RQSortBeg, RQSortEnd;
// - helpers: RSFindBack, AddRSLabel, NonEmptyRS, FlattenRS.
// The implementations are in frstream.cc and frconcat.cc; the global
// conditions of CQL are in parsop.hh.
//
// A range [beg, end) covers the token positions beg to end - 1. Unless a
// class says otherwise, the streams expect their sources sorted by
// beginning and yield their ranges in that order. Every stream owns the
// source streams passed to its constructor and deletes them with itself.

#ifndef FINLIB_FRSOP_HH
#define FINLIB_FRSOP_HH

#include <vector>
#include <queue>
#include <map>
#include <set>
#include "frstream.hh"
#include "fsop.hh"

// Distance limit used by several streams: unbounded repetitions (`*`, `+`)
// repeat at most this many times, RQRepeatNode joins only ranges beginning
// within this distance of a chain's first beginning, RSFindBack keeps the
// ranges of this many positions back, and RQSortBeg and RQSortEnd re-seek
// their source in find_end() only when it is further behind than this.
//XXX asi by to melo byt nejak jinak
#define MAX_RANGE_SIZE 100


// Declares the overrides of all pure virtual methods of RangeStream; used
// by the classes below, whose comments describe how they implement them.
#define REQUIRED_RangeStream_METHODS \
    virtual bool next ();                        \
    virtual Position peek_beg () const;          \
    virtual Position peek_end () const;          \
    virtual void add_labels (Labels &lab) const; \
    virtual Position find_beg (Position pos);    \
    virtual Position find_end (Position pos);    \
    virtual NumOfPos rest_min () const;          \
    virtual NumOfPos rest_max () const;          \
    virtual Position final () const;             \
    virtual int nesting() const;                 \
    virtual bool epsilon() const


// Turns a position stream into a range stream: each position p of the
// input yields the range [p + beg, p + end), with the labels of the input.
// The default (0, 1) gives one-token ranges, (0, n) the matches of n tokens
// starting at p, (0, 0) empty ranges at p (structure boundaries in CQL).
// final() is the input's final() + end (maxPosition if that is negative);
// nesting() is 0, epsilon() false.
class Pos2Range: public RangeStream {
    FastStream *in;
    const Position finin, finout;  // final() of the input and of this stream
    int delta_beg;
    int delta_end;
public:
    Pos2Range (FastStream *input, int beg=0, int end=1)
        : in (input), finin (in->final()), finout ((finin + end < 0) ? maxPosition : finin + end),
          delta_beg (beg), delta_end (end) {}
    virtual ~Pos2Range() {delete in;}
    REQUIRED_RangeStream_METHODS;
};

// `in within out`: yields the ranges of `in` that lie within a range of
// `out` (out.beg <= beg and end <= out.end), with the labels of both
// ranges. final() is that of `in`; rest_min() is 0.
class RQinNode: public RangeStream {
protected:
    RangeStream *inside, *outside;
    Position infin, outfin;  // final() of inside and outside
    bool finished;  // no further match; peek_beg() and peek_end() give infin
    // Advances the sources from their current ranges to the next match.
    // Returns its beginning, or infin (setting `finished`) if there is none.
    virtual Position locate ();
public:
    // Takes over both streams. With `do_locate` false the constructor does
    // not search for the first match, so that a subclass can call its own
    // locate() in its constructor.
    RQinNode (RangeStream *in, RangeStream *out, bool do_locate = true);
    virtual ~RQinNode () {delete inside; delete outside;}
    REQUIRED_RangeStream_METHODS;
};

// `in !within out`: yields the ranges of `in` that do not lie within a
// range of `out`. The other methods are those of RQinNode; add_labels()
// thus also reports the labels of the current range of `out`.
class RQnotInNode: public RQinNode {
    // Advances `inside` to its next range that is not within the first
    // range of `outside` ending at or after it. Returns its beginning or
    // infin.
    virtual Position locate ();
public:
    RQnotInNode (RangeStream *in, RangeStream *out);
    virtual ~RQnotInNode () {}
};


// Complement of a range stream (CQL `!`): yields the gaps between the
// ranges of the source within [0, maxend). Overlapping and adjacent source
// ranges are merged first; a gap runs from the end of a merged block to the
// beginning of the next one, the last gap to maxend (it is empty if the
// last block ends there). No labels; final() is maxend + 1, nesting() 1.
// find_beg() and find_end() step through the gaps one by one.
class RQoutsideNode: public RangeStream {
    RangeStream *src;
    Position finval;
    Position curr_beg, curr_end;  // the current gap
    // Merges the source ranges beginning at or before curr_end into the
    // current block and makes the gap after it current.
    void locate();
public:
    // Takes over `rs`; `maxend` is usually the corpus size.
    RQoutsideNode (RangeStream *rs, Position maxend);
    virtual ~RQoutsideNode () {delete src;}
    REQUIRED_RangeStream_METHODS;
    static RangeStream *create (RangeStream *src, Position maxpos);
};


// `out containing in`: yields the ranges of `out` that contain a range of
// `in`, with the labels of the outer range and of the first contained range
// found. final() is that of `out`; rest_min() is 0.
class RQcontainNode: public RangeStream {
protected:
    RangeStream *inside, *outside;
    Position infin, outfin;  // final() of inside and outside
    bool finished;  // no further match; peek_beg() and peek_end() give outfin
    // Advances the sources from their current ranges until the current
    // outside range contains the current inside range. Returns its
    // beginning, or outfin (setting `finished`) if there is none.
    virtual Position locate ();
public:
    // Takes over both streams; note the order of the arguments. For
    // `do_locate` see RQinNode.
    RQcontainNode (RangeStream *out, RangeStream *in, bool do_locate = true);
    virtual ~RQcontainNode () {delete inside; delete outside;}
    REQUIRED_RangeStream_METHODS;
};

// `out !containing in`: yields the ranges of `out` that contain no range of
// `in`. The other methods are those of RQcontainNode; add_labels() thus
// also reports the labels of the current range of `in`.
class RQnotContainNode: public RQcontainNode {
    // Advances `outside` to its next range that does not contain the first
    // range of `inside` beginning at or after its beginning. Returns its
    // beginning or outfin.
    virtual Position locate ();
public:
    RQnotContainNode (RangeStream *out, RangeStream *in);
    virtual ~RQnotContainNode () {}
    // Moves `outside` to its first range ending at or after `pos` and from
    // there to the next match; returns its beginning or outfin.
    virtual Position find_end (Position pos);
};


// Union `s1 | s2`: merges two streams sorted by beginning, then end. A
// range present in both is yielded once, with the labels of both.
// final() is the larger final() of the two; rest_min() and rest_max() are
// the maximum and the sum of those of the sources.
class RQUnionNode: public RangeStream {
    // Reads the current ranges of both sources into peek_s and sets `first`.
    void updatefirst();
protected:
    // A range, ordered by beginning, then end.
    class PosPair {
    public:
        Position beg,end;
        bool operator < (const PosPair &x) const 
        {return beg < x.beg || (beg == x.beg && end < x.end);}
        bool operator == (const PosPair &x) const 
        {return beg == x.beg && end == x.end;}
    };
    RangeStream *src[2];  // src[0] is the source with the larger final()
    PosPair peek_s[2];  // current range of each source
    Position finval[2];  // final() of each source
    int first;  // index of the source whose range is current (the smaller)
public:
    // Takes over both streams.
    RQUnionNode (RangeStream *s1, RangeStream *s2);
    virtual ~RQUnionNode () {delete src[0]; delete src[1];}
    REQUIRED_RangeStream_METHODS;
};

// Repetition `A{minrep,maxrep}` of a single-token query given as a position
// stream: yields every range of minrep to maxrep consecutive positions that
// all occur in `s`, ordered by beginning, then end. A minimum of 0 makes the
// stream epsilon (optional) and counts as 1; a maximum of -1 means
// MAX_RANGE_SIZE. No labels; nesting() is the difference of the two bounds.
// CQL also uses it with all corpus positions for `within N`.
class RQRepeatFSNode: public RangeStream {
    FastStream *src;
    Position finval;
    int minr, maxr;
    // [repbeg, repend) is the current run of adjacent positions of `src`,
    // and [repbeg, nextend) the current range.
    Position repbeg, repend, nextend;
    bool epsilonval;
    // Reads `src` up to the next run of at least minr adjacent positions
    // and makes its first range current.
    void locate ();
public:
    // Takes over `s`.
    RQRepeatFSNode (FastStream *s, int minrep, int maxrep);
    virtual ~RQRepeatFSNode () {delete src;}
    REQUIRED_RangeStream_METHODS;
};

// Repetition `A{minrep,maxrep}` of any range stream: yields the ranges
// formed by chaining minrep to maxrep ranges of `s`, each beginning where
// the previous one ends; ordered by beginning, then end, without
// duplicates. Only source ranges beginning at most MAX_RANGE_SIZE positions
// after a chain's first beginning are considered. A minimum of 0 or an
// epsilon source makes the stream epsilon and counts as 1; a maximum of -1
// means MAX_RANGE_SIZE. No labels (those of the source are lost).
class RQRepeatNode: public RangeStream {
    RangeStream *src;
    Position finval;
    int minr, maxr;
    bool epsilonval;
    typedef std::vector<Position> PosList;
    std::map<Position,PosList> pool;  // read source ranges: beginning -> ends
    std::queue<Position> begs;  // beginnings in the pool, ascending
    std::set<Position> output;  // ends of the results at begs.front()
    // Reads source ranges into the pool and computes the results for the
    // oldest beginning, dropping beginnings without results, until there are
    // results or the source is exhausted.
    void locate();
    // Adds to `output` the ends of the chains whose currrep-th range begins
    // at `start` and that consist of minr to maxr ranges. Empty ranges do
    // not continue a chain.
    void search_pool (Position start, int currrep);
public:
    // Takes over `s`.
    RQRepeatNode (RangeStream *s, int minrep, int maxrep);
    virtual ~RQRepeatNode () {delete src;}
    REQUIRED_RangeStream_METHODS;
};

// Optional query `A?`: yields the ranges of `s` unchanged, but epsilon() is
// true, so that a concatenation also matches without it.
class RQOptionalNode: public RangeStream {
    RangeStream *src;
public:
    RQOptionalNode (RangeStream *s) : src (s) {}
    virtual ~RQOptionalNode () {delete src;}
    REQUIRED_RangeStream_METHODS;
};

// Concatenation `s1 s2` of a stream `s1` sorted by end (see RQSortEnd) and
// a stream `s2` sorted by beginning: for every range [b1, e1) of s1 and
// [b2, e2) of s2 with e1 == b2 it yields [b1, e2), with the labels of both.
// If s1 is epsilon, the ranges of s2 are also yielded alone, and if s2 is
// epsilon, those of s1. The output is grouped by the connecting position
// e1 == b2 and is not sorted by beginning; RQConcatNode() sorts it.
// epsilon() is true if both sources are epsilon; final() is the larger
// final() of the two.
class RQConcatLeftEndSorted: public RangeStream {
    RangeStream *src1, *src2;
    bool opt1, opt2;  // whether src1, src2 are epsilon
    Position fin1, fin2, finval;
    // At the current connecting position: the beginnings and labels of the
    // src1 ranges ending there (begs, labs1) and the ends and labels of the
    // src2 ranges beginning there (ends, labs2). The stream yields all their
    // combinations, currbeg and currend indexing the current one.
    std::vector<Position> begs, ends;
    std::vector<Labels> labs1, labs2;
    unsigned int currbeg, currend;
    // Advances the sources to the next connecting position and fills begs,
    // ends, labs1 and labs2 for it, or with a single (finval, finval) entry
    // at the end. Returns the first beginning or finval.
    Position locate();
public:
    // Takes over both streams.
    RQConcatLeftEndSorted (RangeStream *s1, RangeStream *s2);
    virtual ~RQConcatLeftEndSorted () {delete src1; delete src2;}
    REQUIRED_RangeStream_METHODS;
};


// Re-sorts a stream by beginning, then end, and drops repeated ranges
// (keeping the labels of one of them). The source ranges are buffered in a
// priority queue; the stream reads ahead only while the next source range
// begins before the end of the smallest buffered range, so it sorts
// correctly only if no later source range begins before that point.
// find_beg() re-seeks the source and empties the queue if the current
// source range ends before `pos`, find_end() only if it ends more than
// MAX_RANGE_SIZE before `pos`; then both step through the queue.
class RQSortBeg: public RangeStream {
    // Reads source ranges into the queue as long as they begin before the
    // end of the smallest queued range; pushes a (finval, finval) entry if
    // the queue stays empty.
    void updatefirst();
protected:
    // A buffered range with its labels; operator< is reversed so that the
    // top of the priority queue is the smallest range.
    class PosPair {
    public:
        Position beg, end;
        Labels lab;
        PosPair (Position b, Position e) : beg (b), end (e) {}
        bool operator < (const PosPair &x) const 
        {return beg > x.beg || (beg == x.beg && end > x.end);}
    };
    RangeStream *src;
    Position finval;
    std::priority_queue<PosPair> que;
public:
    // Takes over `s`.
    RQSortBeg (RangeStream *s) : src (s), finval (s->final()) {updatefirst();}
    virtual ~RQSortBeg () {delete src;}
    REQUIRED_RangeStream_METHODS;
};

// Re-sorts a stream that is sorted by beginning so that it is sorted by
// end, then beginning, and drops repeated ranges, in the same way as
// RQSortBeg. For such a source the read-ahead always suffices.
class RQSortEnd: public RangeStream {
    // As RQSortBeg::updatefirst(), the smallest range being the one with
    // the smallest end.
    void updatefirst();
protected:
    // A buffered range with its labels, ordered so that the top of the
    // priority queue is the range with the smallest end.
    class PosPair {
    public:
        Position beg,end;
        Labels lab;
        PosPair (Position b, Position e) : beg (b), end (e) {}
        bool operator < (const PosPair &x) const 
        {return end > x.end || (end == x.end && beg > x.beg);}
    };
    RangeStream *src;
    Position finval;
    std::priority_queue<PosPair> que;
public:
    // Takes over `s`.
    RQSortEnd (RangeStream *s) : src (s), finval (s->final()) {updatefirst();}
    virtual ~RQSortEnd () {delete src;}
    REQUIRED_RangeStream_METHODS;
};


//  class RQSortStream: public RangeStream {
//      void updatefirst();
//  protected:
//      class PosPair {
//      public:
//      Position beg,end;
//      PosPair (Position b, Position e) : beg (b), end (e) {}
//      };
//      RangeStream *src;
//      Position finval;
//      priority_queue<PosPair> que;
//  public:
//      typedef binary_function<PosPair, PosPair, bool> comp_op;
//      RQSortStream (RangeStream *s, comp_op &c) 
//      : src (s), finval (s->final()), que (c) {updatefirst();}
//      virtual ~RQSortStream () {delete src;}
//      REQUIRED_RangeStream_METHODS;

//      // priority_queue tridi od nejvetsiho!
//      struct beg_first : public comp_op {
//      bool operator () (const PosPair &x, const PosPair &y) const 
//      {return x.beg > y.beg || (x.beg == y.beg && x.end > y.end);}
//      };
//      struct end_first : public comp_op {
//      bool operator () (const PosPair &x, const PosPair &y) const 
//      {return x.end > y.end || (x.end == y.end && x.beg > y.beg);}
//      };
//};


// Returns the concatenation `s1 s2` (see RQConcatLeftEndSorted), sorted by
// beginning. If one operand has no ranges but is epsilon, returns the other
// one; if one has no ranges otherwise, returns an empty stream. Takes over
// both streams and deletes those it does not use.
inline RangeStream *RQConcatNode (RangeStream *s1, RangeStream *s2)
{
    if (s1->end() && s1->epsilon()) {
        delete s1;
        return s2;
    }
    if (s2->end() && s2->epsilon()) {
        delete s2;
        return s1;
    }
    if (s1->end() || s2->end()) {
        delete s1;
        delete s2;
        return new Pos2Range(new EmptyStream());
    }
    return new RQSortBeg (new RQConcatLeftEndSorted (new RQSortEnd (s1), s2));
}

// Same as RQConcatNode() without the final sorting: the result is grouped
// by the connecting position. Both functions sort s1 by end themselves.
inline RangeStream *RQConcatNodeUnsort (RangeStream *s1, RangeStream *s2)
{
    if (s1->end() && s1->epsilon()) {
        delete s1;
        return s2;
    }
    if (s2->end() && s2->epsilon()) {
        delete s2;
        return s1;
    }
    if (s1->end() || s2->end()) {
        delete s1;
        delete s2;
        return new Pos2Range(new EmptyStream());
    }
    return new RQConcatLeftEndSorted (new RQSortEnd (s1), s2);
}


// Position stream of the beginnings of the ranges of `input`, with their
// labels; one position per range, so a position repeats if several ranges
// begin there. find() is the input's find_beg().
class BegsOfRStream: public FastStream {
    RangeStream *in;
public:
    // Takes over `input`.
    BegsOfRStream (RangeStream *input) : in (input) {}
    virtual ~BegsOfRStream() {delete in;}

    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
    virtual void add_labels (Labels &lab);
};

// Position stream of the ends of the ranges of `input` in ascending order
// (the input is wrapped in RQSortEnd); one position per range, so a
// position repeats if several ranges end there. No labels.
class EndsOfRStream: public FastStream {
    RangeStream *in;
public:
    // Takes over `input`.
    EndsOfRStream (RangeStream *input) : in (new RQSortEnd (input)) {}
    virtual ~EndsOfRStream() {delete in;}

    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
};


// Pass-through stream that keeps the recently read ranges in a buffer
// (those beginning at most about MAX_RANGE_SIZE positions before the last
// position sought), so that find_beg() and find_end() can also move back to
// them. For callers that seek to overlapping windows, such as the contexts
// of adjacent concordance lines. No labels.
class RSFindBack: public RangeStream {
protected:
    // A buffered range.
    struct rangeitem {
        Position beg;
        Position end;
        rangeitem () {}
        rangeitem (Position b, Position e): beg(b), end(e) {}
    };
    RangeStream *src;
    Position finval;
    std::vector<rangeitem> buff;  // buffered ranges, ascending
    unsigned curridx;  // index of the current range in buff
    // Drops the buffered ranges beginning more than MAX_RANGE_SIZE before
    // `pos` and makes the last buffered range current.
    void strip_buff (Position pos);
public:
    // Takes over `s`.
    RSFindBack (RangeStream *s);
    virtual ~RSFindBack () {delete src;}
    REQUIRED_RangeStream_METHODS;
};

// Pass-through stream that labels its ranges: add_labels() sets label `lab`
// to the beginning and label `-lab` to the end of the current range. It
// reports only these two labels, not those of the source, and none if `lab`
// is 0.
class AddRSLabel: public RangeStream {
    int label;
    RangeStream *src;
public:
    AddRSLabel (RangeStream *source, int lab = 0) : label (lab), src (source) {}
    virtual ~AddRSLabel () {delete src;}
    REQUIRED_RangeStream_METHODS;
};

// Pass-through stream that skips empty ranges (beg == end).
class NonEmptyRS: public RangeStream {
    RangeStream *src;
    // Advances the source past empty ranges.
    void skip_empty();
public:
    NonEmptyRS (RangeStream *source) : src (source) { skip_empty(); }
    virtual ~NonEmptyRS () {delete src;}
    REQUIRED_RangeStream_METHODS;
};

// Merges the overlapping and adjacent ranges of a stream sorted by
// beginning into maximal disjoint ranges. Only for reading in order:
// find_beg(), find_end() and add_labels() throw std::logic_error.
class FlattenRS: public RangeStream {
    RangeStream *src;
    Position curbeg, curend;  // the current merged range
public:
    FlattenRS (RangeStream *source) : src (source), curbeg(final()),
         curend(final()) {next();}
    virtual ~FlattenRS () {delete src;}
    REQUIRED_RangeStream_METHODS;
};

#endif
// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
