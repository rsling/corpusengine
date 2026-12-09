//  Copyright (c) 2004-2007  Pavel Rychly

// CollocItems: the collocation candidates of a concordance with their
// association scores (implemented in concstat.cc).

#ifndef CONCSTAT_HH
#define CONCSTAT_HH

#include "concord.hh"

struct CollItem;

// The best collocation candidates of a concordance for one positional
// attribute, computed in the constructor and read from the highest score
// downwards: get_*() describe the current candidate, next() moves on,
// eos() tells the end. A candidate counts at most once per line.
class CollocItems {
protected:
    PosAttr *attr;
    CollItem *results; // array of maxitems candidates
    CollItem *curr; // current candidate
    CollItem *last; // candidate with the lowest score
    double f_B; // number of lines (view size)
    double N; // corpus size
public:
    //   conc:          the concordance; all its lines are used
    //   attr_name:     positional attribute of the candidates
    //   sort_fun_code: association measure to rank by, see
    //                  code2bigram_fun()
    //   minfreq:       minimum corpus frequency of a candidate
    //   minbgr:        minimum number of lines with the candidate
    //   fromw, tow:    window in tokens; negative offsets count from the
    //                  KWIC beginning, positive ones from the KWIC end, the
    //                  KWIC itself is excluded
    //   maxitems:      number of candidates kept
    // Throws AttrNotFound for an unknown attribute.
    CollocItems (Concordance *conc, const std::string &attr_name, 
		 char sort_fun_code, NumOfPos minfreq, NumOfPos minbgr, 
		 int fromw, int tow, int maxitems);
    ~CollocItems();
    // Moves to the candidate with the next lower score.
    void next();
    // True when all candidates have been read.
    bool eos();
    // String of the current candidate.
    const char *get_item();
    // Corpus frequency of the current candidate.
    NumOfPos get_freq();
    // Number of lines with the current candidate in the window.
    NumOfPos get_cnt();
    // Association score `bgr_code` (see code2bigram_fun()) of the current
    // candidate.
    double get_bgr (char bgr_code);
};


#endif
