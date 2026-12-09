// Copyright (c) 2016-2026  Milos Jakubicek

// Word lists: the common base of everything that has a lexicon of values
// with IDs and per-value statistics, above all positional attributes
// (PosAttr derives from WordList).
//   WordList            abstract interface: lexicon access, regular
//                       expression search, positions of a value,
//                       frequency statistics, multivalue expansion
//   Frequency           per-ID statistic (frequency, ARF, docf, ...)
//   WordListWithLex     word list backed by a lexicon file
//   WordListLeftJoin    walks two FSA lexicons in parallel
//   get_wordlist        opens a stand-alone word list (lexicon and
//                       reverse index) such as a term or n-gram list

#ifndef WORDLIST_HH
#define WORDLIST_HH

class PosAttr;

#include "dynattr.hh"
#include "regexopt.hh"
#include <finlib/binfile.hh>
#include <finlib/generator.hh>
#include <finlib/fstream.hh>
#include <finlib/revidx.hh>
#include <finlib/regexplex.hh>
#include <finlib/lexicon.hh>
extern "C" {
#include <fsa3/fsa_op.h>
}
#include <unordered_map>
#include <unordered_set>

using std::string;

// Return a C string equal to `locale` / `encoding` that stays valid for
// the lifetime of the program; equal strings share one copy.
const char *locale2c_str (const string &locale);
const char *encoding2c_str (const string &encoding);

class IDPosIterator;
class Frequency;

// Opens a per-ID statistic stored next to a word list.
//   frqpath: path prefix of the statistic files
//   frqtype: "frq" (frqpath.frq64 as 64-bit integers if it exists, else
//            frqpath.frq as 32-bit integers), "arf" or "aldf" (floats),
//            "docf" (32-bit integers), or "NAME:F" for the file
//            frqpath.NAME with F = d (32-bit unsigned), l (64-bit) or
//            f (float)
// Returns a new object owned by the caller. Throws FileAccessError if the
// file does not exist and std::invalid_argument for a bad "NAME:F" type.
Frequency *get_stat (const char *frqpath, const char *frqtype);

// Abstract word list: a lexicon of string values with IDs 0 to
// id_range() - 1, the corpus positions of each value and statistics.
// Owns `regex` and the multivalue map.
class WordList
{
    // For multivalue attributes: value ID -> IDs of its parts
    std::unordered_map<int, std::unordered_set<int>> *multivalue_to_parts = NULL;  // maps
public:
    // attr_path: path prefix of the lexicon and index files;
    // freq_path: path prefix of the statistic files (attr_path unless
    // given, e.g. for subcorpora); name: attribute name
    const string attr_path, freq_path, name;
    const char *locale, *encoding;  // shared strings, see locale2c_str
    // ".regex" n-gram attribute used by optimize_regex, or NULL
    WordList *regex = NULL;
    WordList () {}
    WordList (const string &path, const string &freqpath, const string &name,
              const string &loc, const string &enc) :
              attr_path (path), freq_path (freqpath.size() ? freqpath : path), name (name),
              locale (locale2c_str(loc)), encoding (encoding2c_str(enc)) {}
    virtual ~WordList() {delete multivalue_to_parts; delete regex;}
    // Returns the number of IDs.
    virtual int id_range () =0;
    // Returns the value of `id`.
    virtual const char* id2str (int id) =0;
    // Returns the ID of the value `str`, -1 if it is not in the lexicon.
    virtual int str2id (const char *str) =0;
    // Return the IDs (regexp2ids) or IDs and values (regexp2strids) of
    // all values matching the regular expression `pat` as a whole. Values
    // that match `filter_pat`, if given, are left out. The generator is
    // owned by the caller.
    virtual Generator<int> *regexp2ids (const char *pat, bool ignorecase, const char *filter_pat = NULL) =0;
    virtual IdStrGenerator *regexp2strids (const char *pat, bool ignorecase, const char *filter_pat = NULL) =0;
    // For word lists derived from another one (dynamic, normalized and
    // n-gram attributes): returns the IDs of the other word list that
    // belong to `id`. Throws NotImplemented by default.
    virtual FastStream *dynid2srcids (int id) {NOTIMPLEMENTED}
    // Returns the stream of corpus positions of `id`, owned by the caller.
    virtual FastStream *id2poss (int id) =0;
    // Returns an iterator over the (position, ID) pairs from `pos` on,
    // owned by the caller.
    virtual IDPosIterator *idposat (Position pos) =0;
    // Returns a generator of all IDs and values, owned by the caller.
    virtual IdStrGenerator* dump_str() =0;
    // Returns the statistic `frqtype` (see ::get_stat) from the files at
    // freq_path; the object is owned by the caller.
    virtual Frequency *get_stat (const char *frqtype);
    const char *get_freqpath () {return freq_path.c_str();}
    // Builds the map from each value to its parts for a multivalue
    // attribute, splitting values at the byte `multisep`, or into single
    // bytes if `multisep` is empty. Does nothing if the map exists.
    void prepare_multivalue_map (const char *multisep);
    // Calls `cb` with `id` and then with the ID of each of its parts (if
    // the multivalue map has been prepared).
    void expand_multivalue_id(int id, std::function<void(int)> cb);
};

// Abstract per-ID statistic of a word list.
class Frequency {
public:
    virtual ~Frequency() {}
    // Returns the statistic of `id`.
    virtual double freq (int id) =0;
};

// Statistic of the complement of a subcorpus: the whole-corpus value minus
// the subcorpus value, at least 0. Owns both statistics.
class ComplementFrequency : public Frequency {
    Frequency *whole, *part;
public:
    ComplementFrequency (Frequency *whole, Frequency *part) : whole(whole), part(part) {}
    virtual ~ComplementFrequency () { delete whole; delete part; }
    virtual double freq (int id) {
        return std::max(0., whole->freq(id) - part->freq(id));
    }
};

// Frequency taken from a reverse index: the number of positions of an ID.
// Does not own the reverse index; `w` is not used.
template <class RevClass>
class RevCntFreq : public Frequency {
    RevClass *rev;
public:
    RevCntFreq (WordList *w, RevClass *r): rev(r) {}
    double freq (int id) {return (double) rev->count(id);}
};

// Word list whose values come from the lexicon at `path`; positions are
// left to subclasses. Also opens the ".regex" n-gram attribute at
// `path`.regex if it exists. Owns `lex`.
class WordListWithLex : public WordList
{
protected:
    lexicon *lex;
public:
    // Opens the lexicon (throws FileAccessError if it is missing).
    // Parameters as for get_wordlist.
    WordListWithLex (const string &path, const string &freqpath,
                     const string &name, const string &loc,
                     const string &enc);
    virtual ~WordListWithLex();
    virtual int id_range ();
    virtual const char* id2str (int id);
    virtual int str2id (const char *str);
    // The regexp methods use the ".regex" attribute, if any, to narrow
    // the values to match.
    virtual Generator<int> *regexp2ids (const char *pat, bool ignorecase,
                                        const char *filter_pat = NULL);
    virtual IdStrGenerator *regexp2strids (const char *pat, bool ignorecase, const char *filter_pat = NULL);
    virtual FastStream *id2poss (int id) =0;
    virtual IDPosIterator *idposat (Position pos) =0;
    virtual IdStrGenerator* dump_str();
};

// Left join of two FSA lexicons: iterates in sorted order over all values
// of the first lexicon, each with its ID in the first lexicon and its ID
// in the second one (-1 if it is not there).
class WordListLeftJoin
{
    search_data data;    // state of the parallel FSA walk
    fsa wl1, wl2;
    bool finished;
    // sort position -> ID maps (.lex.srt) of the two lexicons, and the
    // alternative value strings of the first lexicon (.tc.midx, .tc.lex);
    // NULL where the files do not exist
    MapBinFile <lexpos> *map1, *map2, *midx;
    MapBinFile <char> *tc;
public:
    // Opens the FSA lexicons `path1`.fsa and `path2`.fsa and the optional
    // files above. Throws FileAccessError if an FSA cannot be opened or the
    // walk cannot be started.
    WordListLeftJoin (const string& path1, const string& path2);
    ~WordListLeftJoin ();
    // Returns whether all values have been returned.
    bool end() {return finished;}
    // Stores the current value and its IDs in both lexicons (id2 is -1 if
    // the value is missing in the second one) and moves to the next value.
    void next (string &str, int &id1, int &id2);
};

// Opens a stand-alone word list: a lexicon and a reverse index at `path`.
//   freqpath: path prefix of the statistic files ("" means `path`)
//   name, loc, enc: name, locale and encoding
//   subcorp:  the word list belongs to a subcorpus, so "frq" is read from
//             the files at `freqpath` instead of being counted in the
//             reverse index
//   complement_wordlist: for the complement of a subcorpus, the word list
//             of the whole corpus; statistics are then the whole-corpus
//             values minus the subcorpus values. Owned by the result.
// Returns a new word list owned by the caller.
WordList *get_wordlist (const string &path, const string &freqpath,
                        const string &name, const string &loc,
                        const string &enc,
                        bool subcorp = false, WordList *complement_wordlist = 0);
#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
