//  Copyright (c) 1999-2024  Pavel Rychly, Milos Jakubicek

// Concordance: the result of a query as a list of concordance lines. A line
// is a hit, i.e. a KWIC range of token positions, together with collocations
// (further ranges, stored as small offsets from the KWIC beginning) and, for
// a parallel corpus, the corresponding ranges in the aligned corpora. The
// query is evaluated in a background thread, so a concordance can be read
// while it still grows. An optional view gives the display order of the
// lines (sorting, shuffling) and optional line groups annotate them.
//
// The class is implemented in several files: concord.cc (construction,
// query evaluation, collocations), concsave.cc (file format, loading and
// saving), concedit.cc (deleting and changing lines, aligned corpora),
// concsort.cc (sorting), concgrp.cc (line groups), concstat.cc
// (distribution, reduced frequencies, collocation candidates), concfreq.cc
// (sort index), concstrm.cc (RangeStream over the lines) and concget.cc
// (KWIC output). Contexts and sort criteria are declared in conccrit.hh.

#ifndef CONCORD_HH
#define CONCORD_HH

#include "corpus.hh"

#include <iostream>
#include <stdint.h>

// Exception for a concordance that cannot be found or is not a concordance:
// thrown e.g. when a file lacks the concordance file signature. `name` is
// the name of the concordance or file.
class ConcNotFound: public std::exception {
    const std::string _what;
public:
    const std::string name;
    ConcNotFound (const std::string &name)
        :_what ("Concordance `" + name + "' not defined"), name (name) {}
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~ConcNotFound() throw () {}
};

// Number of a concordance line or index into the view of a concordance.
typedef int32_t ConcIndex; // must be signed

// The KWIC range [beg, end) of one concordance line in token positions.
// beg == Concordance::kwicnotdef (-1) marks an undefined line: no hit in an
// aligned corpus, or a line dropped by a unique sort.
struct ConcItem {
    Position beg;
    Position end;
    ConcItem () {}
    ConcItem (Position b, Position e): beg(b), end(e) {}
};

// One collocation of a concordance line: the range [beg, end) as offsets
// from the beginning of the KWIC. Concordance::cnotdef (-128) means that
// the collocation is not defined on this line.
struct collocitem {
    int8_t beg, end;
};

class ConcStream; // forward declare

// A concordance: the lines (hits) of a query result in corpus `corp`.
//
// The lines are stored in `rng` in the order of the query result (corpus
// order); the line number (ConcIndex) indexes `rng`, every collocation
// array in `colls`, `linegroup` and the data of the aligned corpora. A
// concordance created from a RangeStream is filled by a background thread:
// methods that change lines call sync() first, beg_at() and end_at() lock
// the arrays while the thread runs. The view, if present, holds line numbers
// in display order (after sorting or shuffling) and may omit lines; methods
// that take a view index map it through the view.
//
// For a parallel corpus, `aligned` holds one CorpData per aligned corpus,
// parallel to `rng`; switch_aligned() exchanges them with the primary data.
// The arrays are malloc'ed and owned by the concordance; the corpora are
// not owned.
class Concordance {
    // Reads a concordance file from `f` into this concordance (only for an
    // empty one) and closes `f` on success. Aligned corpora named in the
    // file are opened if needed.
    //   fname: name of the file, used in error messages
    // Throws FileAccessError if `f` is NULL or the file is truncated or
    // corrupt, ConcNotFound if the signature does not match.
    void load_file (Corpus *corp, FILE *f, const string fname="");
    // Writes the concordance to `f` in the format described in concsave.cc
    // and closes `f`; `filename` is used in error messages only. The other
    // parameters are those of the public save().
    void save (FILE *f, const char *filename=NULL, bool save_linegroup=false,
               bool partial=false, bool append=false);
public:
    //-------------------- Context --------------------
    // Context specification: computes a token position relative to the
    // current line of a RangeStream, see prepare_context() for the syntax.
    // A left context yields the first, a right context the last position of
    // the context (inclusive).
    class context {
    public:
        int chars; // width in characters for "N#" contexts, else 0
        context (int ch=0): chars (ch) {}
        virtual ~context () {};
        // Returns the context position for the current line of `r`.
        virtual Position get (RangeStream *r) = 0;
    };
    class criteria;
protected:
    //-------------------- Collocations --------------------
    std::vector<collocitem*> colls; // per collocation: array or NULL
    std::vector<ConcIndex> coll_count; // lines with the collocation defined
    static const int cnotdef = -128;
    static const int kwicnotdef = -1;

    //-------------------- private members --------------------
    ConcItem *rng; // the lines
    int nestval; // nesting() of the query result
    ConcIndex allocated, used; // array sizes of rng and colls, lines used
    std::vector<ConcIndex> *view; // line numbers in display order, or NULL
    typedef std::vector<short int> linegroup_t;
    linegroup_t *linegroup; // group number per line, or NULL
    void *rng_mutex; // mutex of the arrays; NULL when not evaluating
    void *thread_id; // evaluation thread; NULL after sync()
    RangeStream *query; // query being evaluated (owned), or NULL
    bool is_finished;
    ConcIndex sample_size; // maximum number of lines, 0 = no limit
    NumOfPos full_size; // size of whole result; 0 unknown, -1 to count
    int label; // aligned corpus number of corp, 0 for the queried corpus
    bool added_align; // true for parallel corpus added by add_aligned()
    int maxkwic; // maximum KWIC length (MAXKWIC), 0 = no limit
    //------------------- CorpData ------------------------
    // Lines and collocations of one aligned corpus, parallel to the primary
    // ones (same line numbers). `label` is the aligned corpus number (index
    // into Corpus::aligned plus one) used in the query labels.
    struct CorpData {
        std::vector<collocitem*> colls;
        std::vector<ConcIndex> coll_count;
        ConcItem *rng;
        Corpus *corp;
        int label;
        bool added_align; // true for parallel corpus added by add_aligned()
    };
    std::vector<CorpData*> aligned; // one entry per aligned corpus
    
    struct set_collocation_data;
    // eval_query_thread(), free_rngmutex() and evaluate_colloc() in
    // concord.cc fill the line and collocation arrays.
    friend void *evaluate_query (Concordance *conc);
    friend void *evaluate_colloc (set_collocation_data *data);
    friend void *eval_query_thread (void *conc);
    friend void free_rngmutex (void *conc);
    friend class ConcStream;
    // Lock and unlock the line arrays while the evaluation thread runs;
    // no-ops otherwise.
    void lock();
    void unlock();
    // Creates an identity view (all lines in line order) if there is none.
    void ensure_view();
    // Helper of delete_pnfilter(): rebuilds the lines and collocations of
    // `data` (this concordance or a CorpData), keeping up to `newsize`
    // lines whose KWIC is defined and on which collocation `collnum` of
    // this concordance is defined (`positive`) or undefined (!`positive`).
    // If `revview` (line number -> old view index) is given, the entries of
    // `view` receive the new line numbers.
    template <class ConcData>
    void delete_lines (ConcData *data, ConcIndex newsize, int collnum,
                       bool positive, std::vector<ConcIndex> *view,
                       std::vector<ConcIndex> *revview);
    // Helper of delete_subparts(): rebuilds `data`, dropping each line whose
    // KWIC lies within the KWIC of the previous kept line; a line whose KWIC
    // contains that of the previous kept line replaces it. Sets `used` and
    // `allocated`; `view` and `revview` as in delete_lines().
    template <class ConcData>
    void delete_subpart_lines (ConcData *data, std::vector<ConcIndex> *view,
                               std::vector<ConcIndex> *revview);
    // Helper of filter_aligned(): rebuilds `data`, keeping the lines whose
    // KWIC is defined both in `data` and in `aligned`; `size` is the number
    // of lines before filtering. Sets `used` and `allocated`; `view` and
    // `revview` as in delete_lines().
    template <class ConcData1, class ConcData2>
    void filter_aligned_lines (ConcData1 *aligned, ConcData2 *data,
                               std::vector<ConcIndex> *view,
                               std::vector<ConcIndex> *revview, ConcIndex size);
    // Helper of delete_struct_repeats(): rebuilds `data`, keeping only the
    // first line (by KWIC beginning) in each structure `struc` of the corpus
    // of `data`. Sets `used` and `allocated`; `view` and `revview` as in
    // delete_lines().
    template <class ConcData>
    void delete_struct_repeats_lines (ConcData *data,
         std::vector<ConcIndex> *view, std::vector<ConcIndex> *revview,
         const char *struc);
    //-------------------- public members --------------------
public:
    // Label number under which RS() streams pass the line group of a line.
    static const int lngroup_labidx;
    // Corpus of the current lines (changed by switch_aligned()); not owned.
    Corpus * corp;
    NumOfPos corp_size; // size of corp

    // Creates an empty concordance to be filled by a load_from_*() method.
    Concordance ();
    // Creates a concordance from `query` and starts its evaluation, see
    // load_from_rs(). `inccolln` is ignored.
    Concordance (Corpus *corp, RangeStream *query, int inccolln=0,
                 ConcIndex sample_size=0, NumOfPos full_size=0);
    // Copies `x` after waiting for its evaluation: lines, view, line groups
    // and collocations. The data of aligned corpora are not copied.
    Concordance (Concordance &x);
    // Loads a concordance from file descriptor `fileno`, see
    // load_from_fileno().
    Concordance (Corpus *corp, int fileno);
    // Loads a concordance from file `filename`, see load_from_file().
    Concordance (Corpus *corp, const char *filename);
    // Cancels and joins a running evaluation thread and frees the lines,
    // view, line groups and collocations.
    ~Concordance ();
    // Loads concordance file `filename` of corpus `corp`, as written by
    // save(), into this empty concordance. Throws FileAccessError if the
    // file cannot be opened or is corrupt, ConcNotFound if it is not a
    // concordance file.
    void load_from_file(Corpus *corp, const char *filename);
    // Like load_from_file(), reading from file descriptor `fileno`, which
    // is closed after successful reading.
    void load_from_fileno(Corpus *corp, int fileno);
    // Starts evaluating `rs` over corpus `corp` in a background thread that
    // appends one line per range of `rs`, limits the KWIC to MAXKWIC tokens,
    // turns labels 1-99 into collocations and labels of aligned corpora
    // (100 * corpus number + i) into aligned data. Takes ownership of `rs`
    // (deleted when the evaluation ends; NULL starts nothing). Only for an
    // empty concordance.
    //   sample_size: maximum number of lines; 0 means the HARDCUT of the
    //                corpus (where 0 means no limit)
    //   full_size:   size of the whole result if known; if it exceeds
    //                sample_size, a random sample of sample_size hits is
    //                taken. -1: take the first sample_size hits and count
    //                the whole result. 0: take the first sample_size hits.
    void load_from_rs(Corpus *corp, RangeStream *rs,
                 ConcIndex sample_size, NumOfPos full_size);
    // Returns a new copy of the concordance (see the copy constructor).
    Concordance* copy();
    // Saves the concordance to file descriptor `fileno`, which is closed
    // afterwards, in the format described in concsave.cc.
    //   save_linegroup: also save the line groups
    //   partial: save the lines found so far instead of waiting for the
    //            evaluation to finish
    //   append: add the lines added since the last save as a new segment
    //           of an existing concordance file
    // Throws FileAccessError if the file cannot be opened.
    void save (int fileno, bool save_linegroup=false,
               bool partial=false, bool append=false);
    // Like save(int, ...), writing to file `filename` (opened with mode
    // "wb").
    void save (const char *filename, bool save_linegroup=false,
               bool partial=false, bool append=false);
    // Waits for the evaluation thread to finish.
    void sync ();
    // Number of lines (found so far).
    ConcIndex size() const {return used;}
    // Nesting of the query result (see RangeStream::nesting()).
    int nesting() const {return nestval;}
    // Number of collocation slots (some may be unset).
    int numofcolls() const {return colls.size();}
    // Number of lines in the view, size() without a view.
    ConcIndex viewsize() const {return view ? view->size() : size();}
    // Size of the whole result before sampling, size() if not known.
    NumOfPos fullsize() const {return full_size > 0 ? full_size : size();}
    // True when the evaluation has ended (for a loaded concordance: when it
    // was saved complete).
    bool finished() const {return is_finished;}

    // Sets collocation `collnum` (1-based, replacing an existing one): on
    // each line, a match of query `cquery` within the context window from
    // `lctx` to `rctx` of the line. Waits for the evaluation first. Used by
    // positive and negative filters (with delete_pnfilter()).
    //   cquery: CQL query including the final ';'
    //   lctx, rctx: context specifications, see prepare_context()
    //   rank: 0 = a match spanning exactly the whole window; n > 0 = the
    //         n-th match from the left; n < 0 = the |n|-th match from the
    //         right
    //   exclude_kwic: for rank != 0, skip matches overlapping the KWIC
    // A match more than 127 positions from the KWIC beginning leaves the
    // collocation undefined.
    void set_collocation (int collnum, const std::string &cquery, 
                          const char *lctx, const char *rctx, int rank,
                          bool exclude_kwic = false);

    // KWIC beginning of line `idx` (line number), -1 for an undefined line.
    Position beg_at (ConcIndex idx) {
        lock();
        Position ret = rng[idx].beg;
        unlock();
        return ret;
    }
    // KWIC end (exclusive) of line `idx` (line number).
    Position end_at (ConcIndex idx) {
        lock();
        Position ret = rng[idx].end;
        unlock();
        return ret;
    }
    // Beginning of collocation `coll` (1-based) on line `idx`, -1 if it is
    // not defined there; for `coll` outside 1..numofcolls() the KWIC
    // beginning.
    Position coll_beg_at (int coll, ConcIndex idx) {
        //XXX zamykani
        if (coll <= 0 || unsigned (coll) > colls.size())
            return beg_at (idx);
        if (! colls[coll-1] || beg_at (idx) == -1)
            return -1;
        int d = colls [coll-1][idx].beg;
        return d == cnotdef ? -1 : beg_at (idx) + d;
    }
    // End (exclusive) of collocation `coll` on line `idx`; like
    // coll_beg_at().
    Position coll_end_at (int coll, ConcIndex idx) {
        //XXX zamykani
        if (coll <= 0 || unsigned (coll) > colls.size())
            return end_at (idx);
        if (! colls[coll-1] || beg_at (idx) == -1)
            return -1;
        Position d = colls [coll-1][idx].end;
        return d == cnotdef ? -1 : beg_at (idx) + d;
    }
    // Returns a new FastStream of the KWIC beginnings in line order (the
    // view is ignored); its labels are the collocation beginnings. The
    // caller deletes it; it reads this concordance while in use.
    FastStream *begs_FS();
    // Returns a new RangeStream of the KWIC ranges of lines [beg, end) (end
    // 0: up to the last line), counted in the view if `useview` and there
    // is a view. Labels: i and -i are the beginning and end of collocation
    // i, lngroup_labidx the line group. The caller deletes it; it reads this
    // concordance while in use.
    RangeStream *RS (bool useview = false, ConcIndex beg = 0, ConcIndex end=0);
    // Appends to `corpnames` the registry names of the corpora whose lines
    // come from the query (not from add_aligned()): first the aligned
    // corpora, then `corp`.
    void get_aligned (std::vector<std::string> &corpnames);

    //-------------------- linegroups --------------------
    // Sets the group of the line at view index `linenum`.
    void set_linegroup (ConcIndex linenum, int group);
    // Sets the group of all lines.
    void set_linegroup_globally (int group);
    // Sets the group of the first line whose KWIC begins at corpus position
    // `pos`. Returns the previous group of that line, 0 if there is none.
    int set_linegroup_at_pos (Position pos, int group);
    // Copies the groups of `master` to the lines with the same KWIC
    // beginning, matching the lines of both concordances in corpus order.
    void set_linegroup_from_conc (Concordance *master);
    // Group of line `lineidx` (line number), 0 if none.
    int get_linegroup (ConcIndex lineidx) {
        return (linegroup && lineidx >= 0 && lineidx < size()) ? 
            (*linegroup)[lineidx] : 0;
    }
    // Fills `lgs` with the number of lines per group (empty if the
    // concordance has no line groups).
    void get_linegroup_stat (std::map<short int,ConcIndex> &lgs);
    // Returns the highest group number in use plus one.
    int get_new_linegroup_id();
    // Deletes the lines whose group is listed in `grps` (numbers separated
    // by whitespace) or, if `invert`, all other lines. Discards the view.
    void delete_linegroups (const char *grps, bool invert);


    //-------------------- KWICLines --------------------
    friend class KWICLines;
    // Writes the lines at view indices [beg, end) to `out` in the Tcl list
    // format of the server protocol (manatee/doc/protocol.txt), one per
    // line: optional references followed by " strc", then the left context,
    // the KWIC, " (N) grp" for a line in group N, and the right context,
    // each list preceded by a tab and given as Tcl-escaped text and class
    // tokens (see KWICLines). beg > end requests descending order. For a
    // single line, the context is limited by MAXDETAIL.
    //   left, right:  context specifications, see prepare_context()
    //   ctxa, kwica:  attributes shown in the context and in the KWIC
    //   struca, refa: structures and references, see KWICLines
    void tcl_get (std::ostream &out, ConcIndex beg, ConcIndex end, 
                  const char *left, const char *right,
                  const char *ctxa, const char *kwica,
                  const char *struca, const char *refa);
    // Writes the references `reflist` (see KWICLines) of the line at view
    // index `idx` to `out`, one per output line.
    void tcl_get_reflist (std::ostream &out, ConcIndex idx, const char *reflist);

    //-------------------- statistics --------------------
    // Computes the distribution of the KWIC beginnings over the corpus,
    // split into vals.size() bins of equal width: `vals` receives the
    // number of lines per bin, `beginnings` (of the same size) the line
    // number of the first line in each bin.
    //   normalize: scale `vals` to 0 .. yrange-1
    // Returns the largest unscaled bin count.
    int distribution (std::vector<int> &vals, std::vector<int> &beginnings,
                      int yrange, bool normalize=true);
    // Returns the reduced frequency of the hits: the number of segments,
    // out of size() equal segments of the corpus, that contain a KWIC
    // beginning.
    NumOfPos redfreq ();
    // Returns the average reduced frequency (ARF) of the KWIC beginnings.
    double compute_ARF();
    // Sorts the view (stable) by sort criteria `crit`, e.g. "word/i 1>0";
    // see prepare_criteria(). With `uniq`, only the first of the lines with
    // equal keys stays in the view; the others are marked undefined.
    void sort (const char *crit, bool uniq = 0);
    void reverse (); // reverse existing sort order
    // Sorts the view by the mean of log(frequency + 1) of the values of
    // attribute `attr` in the range from context `leftctx` to `rightctx`,
    // most frequent first.
    //   words_only: count only values matching [[:alpha:]]+
    void count_sort (const char *leftctx, const char *rightctx, 
                     const std::string &attr, bool words_only);
    // Sorts the view by a score of the values of attribute `attr` in the
    // range from context `leftctx` to `rightctx`, highest first: the mean,
    // over the positions of the range, of how often the value occurs in
    // the ranges of this line and of all lines processed before it.
    void relfreq_sort (const char *leftctx, const char *rightctx, 
                       const std::string &attr);
    // Sorts the view by line group, ordering the groups by their strings in
    // `ordertab` (group -> sort key). A group without an entry gets its
    // number ("?" for no group) as key, which is added to `ordertab`.
    void linegroup_sort (std::map<short int,std::string> &ordertab);
    /*
     * define view order for the (first part of) the concordance
     *     sorted is a list of line numbers
     */
    void set_sorted_view (const std::vector<ConcIndex> &sorted);
    // Writes collocation candidates to `out`, one per output line: the value
    // of attribute `attr`, then a tab-separated column per character of
    // `stats`: 'f' gives the co-occurrence count, any other character the
    // association measure of that code (see code2bigram_fun(), e.g. t =
    // T-score, m = MI, l = log-likelihood, d = logDice). Every occurrence in
    // the window of a line counts.
    //   cmpr:       its first character selects the measure to sort by
    //   minfreq:    minimum corpus frequency of a candidate
    //   minbgr:     minimum co-occurrence count
    //   fromw, tow: window in tokens; negative offsets count from the KWIC
    //               beginning, positive ones from the KWIC end, the KWIC
    //               itself is excluded
    //   maxlines:   maximum number of candidates written
    void find_coll (std::ostream &out, const std::string &attr, 
                    const std::string &cmpr, NumOfPos minfreq, NumOfPos minbgr,
                    int fromw, int tow, int maxlines, 
                    const char *stats="mtrf");
    // For a sorted concordance (one with a view), finds where the value of
    // the first criterion of `crit` changes: for each value (with
    // `firstCharOnly`: each change of its first character) not seen before,
    // appends the value to `chars` and the view index of its first line to
    // `idxs`, in view order. Does nothing without a view.
    void sort_idx (const char *crit, std::vector<std::string> &chars,
                   std::vector<int> &idxs, bool firstCharOnly = true);
    // Writes "position length" of the KWIC of each line in the view index
    // ranges `rngs` ("from to" pairs, `to` exclusive) to `out`, one per
    // output line.
    void poss_of_selected_lines (std::ostream &out, const char *rngs);
    void delete_lines (const char *rngs);
    // Reduces the concordance to a random sample of its lines, which keep
    // their order: `crit` is a number of lines or a percentage of
    // viewsize(), e.g. "250" or "10%". The aligned data are reduced alike.
    // Discards the view and line groups. The random generator is seeded
    // with the sample size, so equal sizes give equal samples.
    void reduce_lines (const char *crit);
    void delete_view_lines (const char *rngs);
    void reduce_view_lines (const char *crit);
    // Keeps only the lines on which collocation `collnum` is defined
    // (`positive`) or undefined (!`positive`), and whose KWIC is defined.
    // Keeps the order of the view, discards line groups.
    void delete_pnfilter (int collnum, bool positive);
    // Makes collocation `collnum` the KWIC of each line on which it is
    // defined; the old KWIC becomes collocation `collnum` and the offsets
    // of the other collocations are adjusted. Aligned data are unchanged.
    void swap_kwic_coll (int collnum);
    // Extends the KWIC of each line to cover collocation `collnum` and
    // removes the collocation.
    void extend_kwic_coll (int collnum);
    // Puts the view into random order (creating it if needed).
    void shuffle();
    // Meant to sort lines into line groups by clustering their collocates;
    // the implementation is disabled at compile time (CLUST in concgrp.cc),
    // so the method does nothing.
    void make_grouping();
    // Exchanges the primary data (lines, collocations, corpus) with those
    // of aligned corpus `corpname` (registry name), so that the lines show
    // the hits in that corpus. View and line groups stay. Does nothing for
    // an unknown name.
    void switch_aligned (const char *corpname);
    // Adds data for aligned corpus `corpname` that was not part of the
    // query: each line gets the range of the alignment segment(s) of that
    // corpus corresponding to the segment (ALIGNSTRUCT) containing the
    // KWIC beginning, mapped through ALIGNDEF if defined; lines outside a
    // segment get an undefined range. Does nothing if `corpname` is `corp`
    // or already present.
    void add_aligned (const char *corpname);
    // Keeps only the lines with a defined KWIC in aligned corpus
    // `corpname`, in all data. Keeps the order of the view, discards line
    // groups.
    void filter_aligned (const char *corpname);
    // Deletes nested hits: a line whose KWIC lies within the KWIC of the
    // preceding kept line is dropped; of two such lines, the one with the
    // longer KWIC stays. Keeps the order of the view, discards line groups.
    void delete_subparts ();
    // Keeps only the first line in each structure `struc` (e.g. one hit per
    // document), by KWIC beginning. Keeps the order of the view, discards
    // line groups.
    void delete_struct_repeats (const char *struc);
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
