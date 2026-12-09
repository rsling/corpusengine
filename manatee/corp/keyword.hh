//  Copyright (c) 2016-2023  Milos Jakubicek

// Keyword extraction: compares the frequencies of the items of a word list
// (usually a positional attribute) in a focus corpus with those in a
// reference corpus and keeps the items with the highest "simple maths"
// score (fpm1 + N) / (fpm2 + N), where fpm are frequencies per million
// tokens.

#include <finlib/regpref.hh>
#include "subcorp.hh"
#include <unordered_set>
#include <fstream>
#include <iterator>

using std::unordered_set;

// One keyword candidate. Owns `freqs`.
struct kwitem {
    int id1, id2;    // ID in the focus and in the reference word list
                     // (id2 is -1 if the item is missing there)
    float score;     // keyness score
    string str;      // the item
    double *freqs;   // focus and reference frequency (of the scoring
                     // frequency type), the same per million tokens,
                     // then a focus and reference value per additional
                     // frequency type (-1 if its file is missing)
    kwitem (int id1, int id2, float score, string &s, double *f) :
            id1(id1), id2(id2), score(score), str(s), freqs(f) {}
    ~kwitem() {delete[] freqs;}
};

// Computes the keyword list in the constructor and then returns the items
// in order of descending score. Owns the items.
class Keyword {
    // Orders items by descending score; with the std heap functions this
    // keeps the item with the lowest score at the front of the heap.
    struct kwitem_cmp {
        bool operator()(const kwitem *a,const kwitem *b) const{
            return a->score > b->score;
        }
    };
    // Iterates over the items of the focus word list with their IDs in
    // both lists: either from a lexicon dump (same lexicon for both, so
    // id1 == id2) or from a WordListLeftJoin of two lexicons. Owns the
    // underlying iterator.
    class strid_gen {
        int id;
        IdStrGenerator *strid_it;
        WordListLeftJoin *wl_it;
    public:
        strid_gen (IdStrGenerator *it) : id(0), strid_it(it), wl_it (NULL) {}
        strid_gen (WordListLeftJoin *it) : strid_it (NULL), wl_it(it) {}
        ~strid_gen() {delete strid_it; delete wl_it;}
        // Stores the current item and its IDs and moves to the next one.
        void next (string &str, int &id1, int &id2)
        {
            if (strid_it) {
                str = strid_it->getStr();
                id1 = id2 = strid_it->getId();
                strid_it->next();
            } else
                wl_it->next (str, id1, id2);
        }
        bool end() {return (strid_it) ? strid_it->end() : wl_it->end();}
    };
    vector<kwitem*> heap;  // the best items; sorted after construction
    int curr;              // index of the next item returned by next()
public:
    // Number of items within the frequency limits and the sums of their
    // focus and reference frequencies. Items rejected by the string
    // filters are only subtracted if they score high enough to enter the
    // list.
    NumOfPos totalcount, totalfreq1, totalfreq2;
    // Computes the keywords.
    //   c1, c2:    focus and reference corpus; if both have the same
    //              configuration file (e.g. a subcorpus and its corpus),
    //              wl1 and wl2 are assumed to share one lexicon
    //   wl1, wl2:  word lists (attributes) of the focus and reference
    //              corpus
    //   N:         smoothing parameter of the score
    //   maxlen:    maximum number of items kept
    //   minfreq, maxfreq: limits for the focus frequency (0: no limit)
    //   blacklist: items to exclude (if not empty)
    //   whitelist: if not empty, the only items allowed
    //   frqtype:   frequency type used for the score (see
    //              WordList::get_stat), e.g. "frq", "arf", "docf"
    //   addfreqs:  additional frequency types reported in kwitem::freqs
    //   pos_filters, neg_filters: regular expressions an item must
    //              match / must not match; empty strings are ignored
    //   progress:  if not NULL, progress in percent is written there
    // Throws a pointer to CorpInfoNotFound for an invalid regular
    // expression.
    Keyword (Corpus *c1, Corpus *c2, WordList *wl1, WordList *wl2, float N,
             unsigned maxlen, int minfreq, int maxfreq, unordered_set<string> &blacklist,
             unordered_set<string> &whitelist, const char *frqtype, vector<string> &addfreqs,
             vector<string> pos_filters, vector<string> neg_filters,
             FILE* progress);
    ~Keyword() {for (auto &p: heap) delete p;}
    // Returns the number of keywords found.
    int size() {return heap.size();}
    // Returns the next keyword (still owned by this object), or NULL after
    // the last one.
    const kwitem* next() {return (curr < size()) ? heap[curr++] : NULL;}
};

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
