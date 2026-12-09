//  Copyright (c) 2002-2017  Pavel Rychly, Milos Jakubicek

// Subcorpora: class SubCorpus and the functions that create, find and
// merge subcorpus files.
//
// A subcorpus is a set of ranges of a corpus, stored in a .subc file as
// pairs of 64-bit begin and end positions, sorted and not overlapping.
// Queries on a SubCorpus are restricted to these ranges (or, for a
// complement subcorpus, to the positions outside them). Statistics of a
// subcorpus (frequencies etc.) are kept in files next to the .subc file:
// for DIR/NAME.subc, the prefix DIR/NAME. is stored in the SUBCPATH
// option, and the statistics of attribute ATTR are DIR/NAME.ATTR.EXT,
// compiled with Corpus::compile_frq etc. on the SubCorpus. Predefined
// subcorpora are described by subcorpus definition files
// (manatee/doc/subcdef.txt) and made by the mksubc script.

#ifndef SUBCORP_HH
#define SUBCORP_HH

#include "corpus.hh"
#include <set>

// A corpus restricted to the ranges of a .subc file. It works on a copy of
// the configuration of the full corpus and opens its own attributes and
// structures: their data are those of the full corpus, their statistics
// those of the subcorpus (see createSubCorpPosAttr).
class SubCorpus : public Corpus {
    friend class SubcNums;
private:
    NumOfPos search_size_cached;  // 0 until computed
    const bool complement;
public:
    ranges *subcorp;              // the subcorpus ranges; owned
    // Opens the subcorpus of `corp` stored in .subc file `sub`; with
    // `complement`, the subcorpus consists of the positions outside its
    // ranges. Throws FileAccessError if `sub` cannot be opened.
    SubCorpus (const Corpus *corp, const std::string &sub,
               bool complement = false);
    virtual ~SubCorpus ();
    // Returns the ranges of `s` that lie inside the subcorpus ranges (or
    // inside the gaps between them for a complement subcorpus). Takes
    // ownership of `s`.
    virtual RangeStream *filter_query (RangeStream *s);
    // Restricts `it` to the positions inside the subcorpus ranges; its
    // get_delta() then gives the number of positions outside the ranges
    // before the current one. Takes ownership of `it`.
    virtual IDPosIterator *filter_idpos (IDPosIterator *it);
    // Returns the number of positions in the subcorpus (computed once).
    virtual NumOfPos search_size();
    // Returns "".
    virtual std::string get_info();
    virtual bool is_complement() { return complement; }
    // Opens the word list stored under `path` with the statistics of the
    // subcorpus, SUBCPATH + the file name of `path` (for a complement
    // subcorpus: those of the full corpus minus those). The caller owns
    // the result.
    virtual WordList* get_wordlist (const string &path);
};

// Writes the ranges of `r` to subcorpus file `subcpath`: with structure
// `s`, the structures that contain a range of `r` instead. Empty ranges are
// dropped and overlapping or adjacent ones merged. Takes ownership of `r`.
// Returns false, writing nothing, if there are no ranges.
bool create_subcorpus (const char *subcpath, RangeStream *r,
                       Structure *s = NULL);
// Writes the structures `structname` of `corp` selected by `query` to
// subcorpus file `subcpath`. `query` is a condition on structure
// attributes as in CQL "within <STRUCT QUERY/>", e.g. 'genre="fiction"'.
// If `corp` is a subcorpus, the result is restricted to it. Returns false,
// writing nothing, if no structure is selected. Throws AttrNotFound for an
// unknown structure and EvalQueryException for an invalid `query`.
bool create_subcorpus (const char *subcpath, Corpus *corp,
                       const char *structname, const char *query);
// Finds the subcorpus files SUBCDIR/CORPUS/NAME.subc and adds them to
// `scs`: key "CORPUS:NAME", value the pair of CORPUS and the file path.
// Prints a message to stderr if `subcdir` cannot be opened.
void find_subcorpora (const char *subcdir, std::map<std::string,
                      std::pair<std::string,std::string> > &scs);
// Writes the union of subcorpus files `subc1` and `subc2` to `subcout`;
// nothing is written if both are empty.
void merge_subcorpora(const char *subc1, const char *subc2, const char *subcout);

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
