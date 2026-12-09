//  Copyright (c) 1999-2021  Pavel Rychly, Milos Jakubicek

// UniqPosAttr, the positional attribute of TYPE "UNIQUE" (see pauniq.hh),
// and its factory createUniqPosAttr.

#include "posattr.hh"
#include "dynattr.hh"
#include "regexopt.hh"
#include "fsop.hh"
#include "lexicon.hh"
#include "regexplex.hh"

// Frequency of a UNIQUE attribute: every value occurs once.
class UniqFrequency: public Frequency {
public:
    UniqFrequency (WordList *w) {}
    double freq(int id) {return 1;}
};

// Positional attribute in which value ID and token position coincide: the
// lexicon holds the value of position i under ID i, and there is neither
// a text file nor a reverse index. Owns `lex` and `regex`.
class UniqPosAttr : public PosAttr
{
public:
    // Iterates over the IDs first, first+1, ..., last, then returns -1.
    class IDIter: public IDIterator {
        SequenceStream it;
    public:
        IDIter (Position first, Position last): it(first, last, -1) {}
        virtual int next() {return it.next();}
        virtual ~IDIter() {}
    };
    // Iterates over the values from position `first` to the end.
    class TextIter: public TextIterator {
        SequenceStream it;
        lexicon *lex;
    public:
        TextIter (Position first, lexicon *l):
            it(first, l->size() -1, -1), lex(l) {}
        virtual const char *next() {return lex->id2str (it.next());}
        virtual ~TextIter() {}
    };
    lexicon *lex;
    PosAttr *regex;  // ".regex" n-gram attribute for regexopt, or NULL
    
    // Opens the lexicon at `path` and, if present, the n-gram attribute
    // `path`.regex. `text_size` is not used.
    UniqPosAttr (const std::string &path, const std::string &n, const std::string &locale, 
                 const std::string &encoding, int text_size)
        :PosAttr (path, n, locale, encoding), lex (new_lexicon (path)), regex (NULL)
    {
        try {
            DynFun *fun = createDynFun ("", "internal", "lowercase"); // lowercase = dummy here
            regex = createDynAttr ("index", path + ".regex", n + ".regex", fun,
                                   this, locale, false);
        } catch (FileAccessError&) {errno = 0;}
    }
    virtual ~UniqPosAttr () {delete regex; delete lex;}

    // IDs are positions: pos2id is the identity and id2poss returns the
    // single position `id`.
    virtual int id_range () {return lex->size();}
    virtual const char* id2str (int id) {return lex->id2str (id);}
    virtual int str2id(const char *str) {return lex->str2id (str);}
    virtual int pos2id (Position pos) {return pos;}
    virtual const char* pos2str (Position pos) {return lex->id2str (pos);}
    virtual IDIterator *posat (Position pos)
        {return new IDIter (pos, lex->size());}
    virtual IDPosIterator *idposat (Position pos)
        {return new IDPosIterator (new IDIter (pos, lex->size()), size());}
    virtual TextIterator *textat (Position pos) {return new TextIter (pos, lex);}
    virtual FastStream *id2poss (int id) 
        {return new SequenceStream (id, id, lex->size());}
    virtual FastStream *compare2poss (const char *pat, int cmp, bool ignorecase) {
        return ::compare2poss<UniqPosAttr>
            (*this, lex, pat, cmp, ignorecase);
    }
    // The regexp methods match `pat` against the lexicon, narrowed by the
    // ".regex" n-gram attribute if there is one; the matching IDs are
    // also the matching positions.
    virtual FastStream *regexp2poss (const char *pat, bool ignorecase) {
        FastStream *fs = NULL;
        if (regex)
            fs = optimize_regex (regex, pat, encoding);
        return new Gen2Fast<int>(
            ::regexp2ids (lex, pat, locale, encoding, ignorecase, NULL, fs));
    }
    virtual Generator<int> *regexp2ids (const char *pat, bool ignorecase,
                                        const char *filter_pat) {
        FastStream *fs = NULL;
        if (regex)
            fs = optimize_regex (regex, pat, encoding);
        return ::regexp2ids (lex, pat, locale, encoding, ignorecase, filter_pat, fs);
    }
    virtual IdStrGenerator *regexp2strids (const char *pat, bool ignorecase, const char *filter_pat = NULL) {
        FastStream *fs = NULL;
        if (regex)
            fs = optimize_regex (regex, pat, encoding);
        return ::regexp2strids (lex, pat, locale, encoding, ignorecase, filter_pat, fs);
    }
    virtual NumOfPos size () {return lex->size();}
    virtual IdStrGenerator *dump_str() {return lex->pref2strids("");}
    // Returns a UniqFrequency (1 for every value) whatever `frqtype` is.
    virtual Frequency* get_stat (const char *frqtype) {return new UniqFrequency(this);}
};

PosAttr *createUniqPosAttr (const std::string &path, const std::string &n,
                            const std::string &locale, const std::string &enc,
                            int text_size = 0) {
    return new UniqPosAttr (path, n, locale, enc, text_size);
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
