// Copyright (c) 1999-2026  Pavel Rychly, Milos Jakubicek

// Implementations of FastStream (fstream.hh), the stream of ascending token
// positions on which CQL evaluation is built:
//   sources      EmptyStream, SequenceStream, MemFastStream (array),
//                FileFastStream (BinFile), FIFastStream (iterator), and the
//                adapters Gen2Fast / Fast2Gen between Generator and
//                FastStream
//   operations   QNotNode (complement), QAndNode (intersection), QOrNode
//                and QOrVNode (union), QMoveNode (shift), QFilterNode /
//                QFilterFnNode (filter)
//   labels       AddLabel, ChangeLabel and SwapKwicColl manipulate the
//                labels (numbered positions) attached to positions
// Unless noted otherwise, a stream built on other streams takes ownership
// of them and deletes them in its destructor. Most member functions are
// defined in fstream.cc. For the semantics of peek, next, find, rest_min,
// rest_max, final and add_labels see FastStream.

#ifndef FSOP_HH
#define FSOP_HH

#ifndef SWIG
#include "fstream.hh"
#include "binfile.hh"
#include "generator.hh"
#include <vector>
#include <queue>
#include <stdexcept>
#include <limits>

// Stream without positions: peek(), next(), find() and final() all return
// `finval`.
class EmptyStream: public FastStream {
protected:
    Position value;
public:
    EmptyStream (Position finval=0): value (finval) {}
    virtual ~EmptyStream() {}
    // FastStream interface.
    virtual Position peek () {return value;}
    virtual Position next () {return value;}
    virtual Position find (Position pos) {return value;}
    virtual NumOfPos rest_min () {return 0;}
    virtual NumOfPos rest_max () {return 0;}
    virtual Position final () {return value;}
};

#endif

// Stream of all positions first, first+1, ..., last (none if first >
// last), e.g. the positions matched by the CQL token `[]`; `finval` is the
// final() value.
class SequenceStream: public FastStream {
protected:
    Position curr;
    Position last;
    Position finval;
public:
    SequenceStream (Position first, Position last, Position finval)
        : curr (first), last (last), finval (finval) 
    {if (curr > last) curr = finval;}
    virtual ~SequenceStream() {}
    // FastStream interface.
    virtual Position peek () {return curr;}
    virtual Position next () {
        if (curr == finval) return finval;
        Position ret = curr++;
        if (curr > last) curr = finval;
        return ret;
    }
    virtual Position find (Position pos) {
        if (pos > curr) {
            if (pos > last) 
                curr = finval;
            else
                curr = pos;
        }
        return curr;
    }
    virtual NumOfPos rest_min () {return finval == curr ? 0 : last - curr +1;}
    virtual NumOfPos rest_max () {return finval == curr ? 0 : last - curr +1;}
    virtual Position final () {return finval;}
};

// Adapter presenting a Generator of ascending values (e.g. attribute value
// IDs) as a FastStream whose final() is maxPosition. Owns the generator.
// rest_min() is 0 and rest_max() the generator's size().
template <class Value>
class Gen2Fast: public FastStream {
private:
    Generator<Value> *gen;
    Position next_item;
public:
    Gen2Fast (Generator<Value> *generator):
        gen(generator) {
            next_item = gen->end() ? final() : gen->next();
        }
    virtual ~Gen2Fast() {delete gen;}
    // FastStream interface.
    virtual Position peek () {return next_item;}
    virtual Position next () {
        Position curr = next_item;
        if (!gen->end())
            next_item = gen->next();
        else
            next_item = final();
        return curr;
    }
    virtual Position find (Position pos) {
        while (next_item < pos && !gen->end())
            next();
        if (next_item < pos) // => gen->end()
            return next();
        return next_item;
    }
    virtual NumOfPos rest_min () {return 0;}
    virtual NumOfPos rest_max () {return gen->size();}
    virtual Position final () {return maxPosition;}
};

// Adapter presenting a FastStream as a Generator of its positions
// (converted to Value). Owns the stream. size() always returns INT_MAX.
template <class Value>
class Fast2Gen: public Generator<Value> {
protected:
    FastStream *f;
    const Value last;
public:
    Fast2Gen (FastStream *fs): f(fs), last(fs->final()) {}
    // Generator interface.
    virtual Value next() {return f->next();}
    virtual bool end() {return f->peek() >= last;}
    virtual const int size() const {
        return std::max(int(f->rest_max()), std::numeric_limits<int>::max());
    }
    virtual ~Fast2Gen() {delete f;}
};



#ifndef SWIG

// Stream that passes `source` on and remembers the last `size` positions
// returned, so that find() can also move back to one of them. Owns
// `source`.
class FastBuffStream: public FastStream {
protected:
    FastStream *src;
    Position *buff;     // remembered positions, oldest first
    Position *current;  // next position to return, within buff
    Position *last;     // end of the filled part of buff
    int size;
public:
    FastBuffStream (FastStream *source, int size);
    virtual ~FastBuffStream ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
};


// Stream over an ascending array of positions in memory; find() uses
// exponential and binary search. Owns the array and deletes it with
// delete[].
//   AtomType: element type of the array
template <class AtomType>
class MemFastStream: public FastStream {
private:
    AtomType *current;
    AtomType *last;     // last element (not past it)
    Position finval;
    AtomType *mem;
public:
    // Takes over the array `base` of `size` positions (allocated with
    // new[]); `finval` is the final() value.
    MemFastStream (AtomType *base, NumOfPos size, Position finval=maxPosition)
        :current (base), last (base + size -1), finval (finval), mem (base)
        {}
    // Reads the `size` positions of `src` into a new array and deletes
    // `src`; throws std::runtime_error if `src` does not hold exactly
    // `size` positions. The array is passed to a temporary MemFastStream,
    // not to this object, whose members stay uninitialized.
    MemFastStream (FastStream *src, NumOfPos size) {
        AtomType *mem = new AtomType[size];
        AtomType *it = mem;
        Position p, fin = src->final();
        while ((p = src->next()) < fin && it < mem + size)
            *it++ = p;
        if (it != mem + size || p < fin)
            throw std::runtime_error("FastStream size does not match expected size");
        delete src;
        MemFastStream<AtomType> (mem, size, fin);
    }
    virtual ~MemFastStream () { delete [] mem;}
    // FastStream interface.
    virtual Position peek ()
        {return (current <= last) ? *current : finval;}
    virtual Position next ()
        {return (current <= last) ? *(current++) : finval;}
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ()
        {return (last - current + 1);}
    virtual NumOfPos rest_max  ()
        {return (last - current + 1);}
    virtual Position final ()
        {return finval;}
};

template <class AtomType>
Position MemFastStream<AtomType>::find (Position pos)
{
    NumOfPos incr = 1;
    while ((current + incr) <= last && *(current + incr) <= pos) {
        current += incr;
        incr *= 2;
    }
    while (incr > 0) {
        if ((current + incr) <= last && *(current + incr) <= pos) {
            current += incr;
        }
        incr /= 2;
    }
    if (current > last)
        return finval;
    if (*current < pos)
        current ++;
    if (current > last)
        return finval;
    return *current;
}



// Stream over `size` ascending positions stored as Position items in
// `file` from item `offset` on; find() uses exponential and binary search.
// Does not own the file, which must outlive the stream.
class FileFastStream: public FastStream {
private:
    const BinFile<Position> &file;
    off_t current;      // item index of the current position
    NumOfPos rest;      // positions left, the current one included
    Position finval;
public:
    // `finval` is the final() value.
    FileFastStream (const BinFile<Position> &file, off_t offset, NumOfPos size,
                   Position finval = 0)
        :file (file), current (offset), rest (size), finval (finval)
        {if (finval == 0) finval = file.size();}
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
};

// Stream over `size` ascending positions read through an iterator; find()
// uses exponential and binary search and therefore needs `current + n`
// (a random-access iterator) despite the parameter name.
//   forward_iterator: iterator type whose items convert to Position
template <class forward_iterator>
class FIFastStream: public FastStream {
private:
    forward_iterator current;
    NumOfPos rest;      // positions left, the current one included
    Position finval;
public:
    // `finval` is the final() value.
    FIFastStream (forward_iterator base, NumOfPos size, 
                  Position finval=maxPosition)
        :current (base), rest (size), finval (finval)
        {}
    // FastStream interface.
    virtual Position peek () {return (rest > 0) ? *current : finval;}
    virtual Position next () {
        if (rest > 0) {
            Position ret = *current;
            rest--;
            ++current;
            return ret;
        } else {
            return finval;
        }
    }
    virtual Position find (Position pos);
    virtual NumOfPos rest_min () {return rest;}
    virtual NumOfPos rest_max () {return rest;}
    virtual Position final () {return finval;}
};


template <class forward_iterator>
Position FIFastStream<forward_iterator>::find (Position pos)
{
    NumOfPos incr = 1;
    while (incr < rest && *(current + incr) <= pos) {
        current += incr;
        rest -= incr;
        incr *= 2;
    }
    while (incr > 0) {
        if (incr < rest && *(current + incr) <= pos) {
            current += incr;
            rest -= incr;
        }
        incr /= 2;
    }
    if (rest <= 0)
        return finval;
    if (*current < pos) {
        ++current;
        rest--;
    }
    if (rest <= 0)
        return finval;
    return *current;
}


#endif

// -------------------- Query operations --------------------


// Complement: all positions in [0, final()) that `source` does not
// contain, e.g. for CQL `[word!="..."]`. Labels are not passed on.
class QNotNode: public FastStream {
    // Moves `current` forward past positions contained in the source.
    void updatecurrent();
protected:
    FastStream *src;
    Position current;
    Position srcnext;   // next source position not yet passed
    Position srcfin;    // final() of the source
    Position nodefin;   // final() of this stream
public:
    // `finval` is the final() value (normally the corpus size); 0 means
    // that of `source`.
    QNotNode (FastStream *source, Position finval=0);
    virtual ~QNotNode ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
};

// Intersection: the positions present in both sources, with the labels of
// both; it evaluates `&` within a CQL token and, combined with QMoveNode,
// token sequences. A position repeated in a source (with different
// labels) is returned repeatedly. final() is the smaller of the two
// final() values; src[0] is the source with that value.
class QAndNode: public FastStream {
protected:
    FastStream *src[2];
    Position finval, last_peek;
    Labels last_labels;
public:
    QAndNode (FastStream *source1, FastStream *source2);
    virtual ~QAndNode ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
    virtual void add_labels (Labels &lab);
};

// Union of two streams: a position present in both is returned once, with
// the labels of both. final() is the greater of the two final() values.
class QOrNode: public FastStream {
    // Sets `first` to the index of the source with the smaller position.
    inline void updatefirst();
protected:
    FastStream *src[2];
    Position peek_s[2];
    Position finval[2];
    int first;
public:
    QOrNode (FastStream *source1, FastStream *source2);
    virtual ~QOrNode ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
    virtual void add_labels (Labels &lab);
};

// A stream with its current position, as kept in the heap of QOrVNode.
typedef std::pair<Position,FastStream*> pos_stream_pair;
typedef std::vector<pos_stream_pair> pss_vector;
// Union of any number of streams, merged through a min-heap of their
// current positions (e.g. the position streams of all IDs matching a
// regular expression). final() is the greatest final() of the sources.
class QOrVNode: public FastStream {
    // Restores the heap after the stream at its top has moved.
    inline void updatefirst();
    bool skip;
protected:
    pss_vector src;     // heap of (current position, stream)
    Position finval;
public:
    // Takes ownership of the vector `source` (deleted at once) and of its
    // streams; streams that are already exhausted are deleted at once. If
    // `skip_duplicates` is set, a position present in several sources is
    // returned once, with the labels of all of them; otherwise once per
    // source.
    QOrVNode (std::vector<FastStream*> *source, bool skip_duplicates = true);
    virtual ~QOrVNode ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
    virtual void add_labels (Labels &lab);
    // Returns the union of the streams in `source`, taking ownership of
    // the vector and the streams: an EmptyStream for no stream, the stream
    // itself for one, a QOrVNode otherwise.
    static FastStream *create (std::vector<FastStream*> *source,
                               bool skip_duplicates = true);
};

// QOrVNode without duplicate skipping that also deletes `data` (an object
// the source streams depend on) when it is destroyed.
template<class Source>
class QOrVNode_clean: public QOrVNode
{
    Source *data_to_del;
public:
    QOrVNode_clean (std::vector<FastStream*> *source, Source *data)
        : QOrVNode (source, false), data_to_del (data) {}
    virtual ~QOrVNode_clean() {delete data_to_del;}
};
    
// The positions of `source` shifted by `delta`, with its labels unchanged.
// Shifted positions below 0 are skipped; the stream ends at the first one
// that reaches final(), which is that of the source. CQL sequences are
// evaluated as QAndNode (a, QMoveNode (b, -n)), n being the length of a.
class QMoveNode: public FastStream {
    // Sets `current` from the source position.
    inline void updatecurrent();
protected:
    FastStream *src;
    int delta;
    Position finval;
    Position current;
public:
    QMoveNode (FastStream *source, int delta);
    virtual ~QMoveNode ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
    virtual void add_labels (Labels &lab);
};
    
// Abstract filter: the positions of `source` for which correct_pos() is
// true. Labels are not passed on. A subclass constructor must call
// updatecurrent() to read the first position.
class QFilterNode: public FastStream {
protected:
    // Reads source positions into `current` until one passes the filter
    // or the source ends.
    void updatecurrent();
    FastStream *src;
    Position current;
    Position finval;
    // Tests whether `pos` passes the filter.
    virtual bool correct_pos (Position pos) = 0;
public:
    QFilterNode (FastStream *source);
    virtual ~QFilterNode ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
};
    


// QFilterNode with a plain function as the filter.
class QFilterFnNode: public QFilterNode {
public:
    typedef bool filterfn (Position);
protected:
    filterfn *corrfn;
    // Returns fn(pos).
    virtual bool correct_pos (Position pos);
public:
    QFilterFnNode (FastStream *source, filterfn *fn);
    virtual ~QFilterFnNode ();
};
    
// Passes the positions of `source` on and labels them: add_labels() sets
// label `lab` to the current position (CQL `1:[...]`), replacing the
// labels of the source; with `lab` 0 the source's labels are passed on.
class AddLabel : public FastStream {
    int label;
    FastStream *src;
public:
    AddLabel (FastStream *source, int lab = 0);
    virtual ~AddLabel ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
    virtual void add_labels (Labels &lab);
};

// Passes `source` on and renames its label `fromlab` to `tolab` (CQL
// `ccoll(from, to, ...)`); other labels are passed unchanged.
class ChangeLabel : public FastStream {
    int fromlabel, tolabel;
    FastStream *src;
public:
    ChangeLabel (FastStream *source, int fromlab = 0, int tolab = 0);
    virtual ~ChangeLabel ();
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
    virtual void add_labels (Labels &lab);
};

// Swaps hit and collocation (CQL `swap(c, ...)`): returns the positions
// held in label `c` of the source items, in ascending order, and sets
// label `c` to the original position. Items without label `c` are
// dropped, and of several items with the same label `c` position only one
// is returned. Items are reordered in a priority queue (see updatefirst).
class SwapKwicColl: public FastStream {
    // Reads source items into the queue while it is empty or its smallest
    // label `c` position is more than MAX_COLL_DISTANCE (fstream.cc)
    // before the next source position; queues an end marker (finval) if
    // the queue stays empty.
    void updatefirst();
protected:
    // A source item: position, labels and the position of label `c`; the
    // queue orders items by the latter, smallest first.
    class PosLabel {
    public:
        Position pos;
        Labels lab;
        Position coll;
        PosLabel (Position p) : pos (p), coll (p) {}
        bool operator < (const PosLabel &x) const {return coll > x.coll;}
    };
    FastStream *src;
    Position finval;
    int collnum;
    std::priority_queue<PosLabel> que;
public:
    SwapKwicColl (FastStream *s, int c) : src (s), finval (s->final()),
                                          collnum (c) {updatefirst();}
    virtual ~SwapKwicColl () {delete src;}
    // FastStream interface.
    virtual Position peek ();
    virtual Position next ();
    virtual Position find (Position pos);
    virtual NumOfPos rest_min ();
    virtual NumOfPos rest_max ();
    virtual Position final ();
    virtual void add_labels (Labels &lab);
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
