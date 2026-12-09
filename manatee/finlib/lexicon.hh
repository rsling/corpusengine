// Copyright (c) 1999-2026  Pavel Rychly, Milos Jakubicek

// Lexicons: the mapping between the values of an attribute and their IDs
// (0 ... size()-1). The abstract class lexicon is implemented in lexicon.cc,
// which also describes the files; new_lexicon() opens a lexicon. Ids2Str and
// AddStr add the strings to a generator of IDs. The lexicon files are written
// by the classes in writelex.hh.

#ifndef LEXICON_HH
#define LEXICON_HH

#include "generator.hh"
#include <limits>
#include <string>
#include <inttypes.h>

// Element type of the lexicon index files (.lex.idx, .lex.srt, ...).
typedef uint32_t lexpos;

// Abstract lexicon of an attribute: maps attribute values (strings) to IDs
// and back. "Sorted order" below is the byte-wise order of the strings.
class lexicon {
protected:
    lexicon () {}
public:
    virtual ~lexicon() {}
    // Returns the number of IDs.
    virtual const int size() const = 0;
    // Returns the value with ID `id`, or "" if `id` is negative. The string
    // belongs to the lexicon and may be overwritten by the next call (FSA
    // lexicons). `id` must be less than size().
    virtual const char* id2str (int id) = 0;
    // Returns the ID of value `str`, or -1 if it is not in the lexicon.
    virtual int str2id (const char *str) = 0;
    // Returns a generator (owned by the caller) of the IDs of all values
    // starting with `str`, in sorted order of the values.
    virtual Generator<int> *pref2ids (const char *str) = 0;
    // Like pref2ids(), but the generator also yields the values. An empty
    // `str` yields the whole lexicon.
    virtual IdStrGenerator *pref2strids (const char *str) = 0;
};

// Opens the lexicon with base name `path` (e.g. `<corpus dir>/word`): the
// .lex files if they exist, otherwise (in builds with LEXICON_USE_FSA3) the
// FSA lexicon `path`.fsa. Returns a new lexicon owned by the caller; throws
// FileAccessError if neither can be opened.
lexicon *new_lexicon (const std::string &path);

// Generator of the values of the IDs yielded by `g`. Owns `g`, not `l`.
class Ids2Str : public Generator<std::string> {
    Generator<int> *gen;
    lexicon *lex;
public:
    Ids2Str (Generator <int> *g, lexicon *l) : gen(g), lex(l) {}
    virtual ~Ids2Str() {delete gen;}
    virtual std::string next() {return lex->id2str(gen->next());}
    virtual bool end() {return gen->end();}
    virtual const int size() const {return gen->size();}
};

// IdStrGenerator over the IDs yielded by `g`, adding their strings from
// `l->id2str()`. HasId2Str is any class with an id2str(int) method (a
// lexicon or an attribute). Owns `g`, not `l`.
template <class HasId2Str>
class AddStr : public IdStrGenerator {
    Generator<int> *gen;
    HasId2Str *i2s;
    int currid;
    bool finished;
public:
    AddStr (Generator <int> *g, HasId2Str *l) : gen(g), i2s(l) {
        finished = false;
        if (gen->end())
            finished = true;
        else
            currid = gen->next();
    }
    virtual ~AddStr() {delete gen;}
    virtual void next() {
        if (gen->end())
            finished = true;
        else
            currid = gen->next();
    }
    virtual int getId() {return currid;}
    virtual std::string getStr() {return i2s->id2str(currid);}
    virtual bool end() {return finished;}
    virtual const int size() const {return gen->size();}
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
