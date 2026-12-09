// Copyright (c) 1999-2026  Pavel Rychly, Milos Jakubicek

// PosAttr, the interface of positional attributes, and the iterators over
// attribute values that it returns.
//
// A positional attribute assigns a value to every token position of a
// corpus (word, lemma, tag, ...), or, as a structure attribute, to every
// structure number. Its values are kept in a lexicon that maps them to IDs
// 0..id_range()-1 (the WordList part, wordlist.hh); the attribute text maps
// positions to IDs and the reverse index maps IDs to the positions where
// they occur. Implementations: the indexed attributes on disk (posattr.cc),
// dynamic (dynattr.cc), normalized (normattr.cc) and unique (pauniq.cc)
// attributes, positional views of structure attributes (struct.cc),
// subcorpus wrappers (subcorp.cc), attributes of virtual corpora
// (virtcorp.cc) and EmptyCorpus::EmptyAttr (corpus.hh). Attributes are
// opened through Corpus::get_attr.

#ifndef POSATTR_HH
#define POSATTR_HH

#include "excep.hh"
#include "wordlist.hh"
#include "fsop.hh"
#include <exception>

class CorpInfo;

// Iterates over the value IDs of consecutive positions: each call of
// next() returns the ID at the current position and moves to the next one.
class IDIterator
{
public:
    virtual int next() =0;
    virtual ~IDIterator() {}
};

// Iterates over the values of consecutive positions, like IDIterator.
// The returned string belongs to the attribute.
class TextIterator
{
public:
    virtual const char *next() =0;
    virtual ~TextIterator() {}
};

// Iterates over pairs of position and value ID in position order, for
// compiling statistics. The base class reads the IDs from an IDIterator,
// counting positions from 0, so the IDIterator must start at position 0.
// Owns the IDIterator.
class IDPosIterator {
    IDIterator *ids;
    Position size;
    Position curr_pos = 0;
    int curr_id;
public:
    // Iterates over `s` positions with the IDs read from `it`.
    IDPosIterator (IDIterator *it, Position s):
        ids (it), size (s), curr_id (it->next()) {}
    // For subclasses that do not use an IDIterator.
    IDPosIterator(): ids (NULL) {}
    virtual ~IDPosIterator() {delete ids;}
    // Moves to the next pair.
    virtual void next() {curr_pos++; curr_id = ids->next();}
    // Returns the current position.
    virtual Position peek_pos() {return curr_pos;}
    // Returns the number of positions skipped before the current one by a
    // subcorpus filter (see Corpus::filter_idpos), 0 here.
    virtual NumOfPos get_delta() {return 0;}
    // Returns the ID at the current position.
    virtual int peek_id() {return curr_id;}
    // True after the last position.
    virtual bool end() {return curr_pos >= size;}
};

// An IDIterator that always returns ID 0.
class DummyIDIter: public IDIterator {
public:
    DummyIDIter () {}
    virtual int next() {return 0;}
};

// A TextIterator that always returns the value given to the constructor.
class DummyTextIter: public TextIterator {
const string s;
public:
    DummyTextIter (const string &s): s(s) {}
    virtual const char *next() {return s.c_str();}
};

// An IDPosIterator over the positions of stream `fs`, all with ID 0.
// Owns `fs`.
class DummyIDPosIter: public IDPosIterator {
    FastStream *poss;
public:
    DummyIDPosIter (FastStream *fs): poss(fs) {}
    virtual ~DummyIDPosIter() {delete poss;}
    virtual void next() {poss->next();}
    virtual Position peek_pos() {return poss->peek();}
    virtual NumOfPos get_delta() {return 0;}
    virtual int peek_id() {return 0;}
    virtual bool end() {return poss->peek() >= poss->final();}
};

// A positional attribute: the values of the token positions of a corpus
// (or of the structure numbers of a structure). The lexicon part (IDs and
// strings, regular expressions over values, statistics) comes from
// WordList. Streams, iterators and generators returned by its methods are
// owned by the caller.
class PosAttr : public WordList
{
    Frequency *frq = NULL;  // "frq" statistics, loaded by freq()
public:
    PosAttr () {}
    // `path`: data files without extension (PATH + name); `n`: name;
    // `loc`, `enc`: locale and encoding of the values; `fpath`: path of
    // the statistics files if not `path` (in a subcorpus).
    PosAttr (const string &path, const string &n,
             const string &loc="", const string &enc="", const string &fpath=""):
            WordList (path, fpath, n, loc, enc) {}
    virtual ~PosAttr () {delete frq;}
    // Returns the ID of the value at position `pos`, or -1 where an
    // implementation has no value (e.g. outside structures).
    virtual int pos2id (Position pos) =0;
    // Returns the value at position `pos`; the string belongs to the
    // attribute.
    virtual const char* pos2str (Position pos) =0;
    // Returns an iterator over the IDs from position `pos` on.
    virtual IDIterator *posat (Position pos) =0;
    // Returns an iterator over the values from position `pos` on.
    virtual TextIterator *textat (Position pos) =0;
    // Returns the positions whose value matches regular expression `pat`
    // (in the attribute's locale and encoding).
    virtual FastStream *regexp2poss (const char *pat, bool ignorecase) =0;
    // Returns the positions whose value is less than or equal to `pat`
    // (`cmp` < 0) or greater than or equal to it (`cmp` > 0) in version
    // order (strverscmp); used for the CQL operators <= and >=.
    virtual FastStream *compare2poss (const char *pat, int cmp, bool ignorecase) =0;
    // Returns the frequency of ID `id` from the "frq" statistics.
    virtual NumOfPos freq (int id) {
        if (frq)
            return frq->freq(id);
        frq = get_stat("frq");
        return frq->freq(id);
    };
    // Returns the number of positions.
    virtual NumOfPos size() =0;
    // A FreqIter whose next() returns freq() of the IDs 0, 1, ... in turn
    // and -1 after the last one.
    class GenFreqIter : public FreqIter {
        PosAttr *attr;
        int32_t id;
    public:
        GenFreqIter (PosAttr *attr) : attr (attr), id (0) {};
        virtual int64_t next() { if (id >= attr->id_range ()) return -1; return attr->freq (id++); };
    };

    // Returns an iterator over the frequencies of all IDs in ID order.
    virtual FreqIter* iter_freqs() { return new GenFreqIter (this); };
};

// Returns a permanent C string equal to `locale` (wordlist.cc).
const char *locale2c_str (const string &locale);


// Opens the indexed attribute stored under `path` (posattr.cc).
//   typecode: storage type, the TYPE option of the attribute: "default"
//             (= MD_MD), "UNIQUE" (every position has its own value), or a
//             code REV_TEXT naming the reverse index and text formats
//             (MD_MD, MD_MGD, FD_MD, FD_FD, FFD_FD, FD_FBD, FD_FGD, NoMem,
//             MD_MI, FD_MI)
//   path:     data files without extension (PATH + name)
//   n:        attribute name
//   locale, encoding: of the values
//   text_size: ignored; the text formats read the size from their files
// Throws AttrNotFound for an unknown type code and FileAccessError if a
// data file is missing.
PosAttr *createPosAttr (string &typecode, const string &path,
                        const string &n, const string &locale,
                        const string &encoding, NumOfPos text_size=0);
// Wraps attribute `pa` for a subcorpus (subcorp.cc): the result forwards
// everything to `pa` except the statistics (get_stat, freq), which come
// from the files `subpath` + name; for a `complement` subcorpus they are
// the whole-corpus statistics minus those. Takes ownership of `pa`.
PosAttr *createSubCorpPosAttr (PosAttr *pa, const string& subpath,
                               bool complement);

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:

