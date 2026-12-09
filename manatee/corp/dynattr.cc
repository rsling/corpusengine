//  Copyright (c) 2000-2021  Pavel Rychly, Milos Jakubicek

// Dynamic positional attributes: attributes whose value at a position is
// computed by a transformation function (DynFun) from the value of a
// source attribute. Three implementations, selected by DYNTYPE in
// createDynAttr (declared in dynattr.hh):
//   DynAttr<>          "plain": values are computed on the fly; no lexicon,
//                      no IDs, no searching
//   DynAttr_withLex    "lexicon": adds the attribute's own lexicon and the
//                      optional .lex.ridx map from source IDs to own IDs
//   DynAttr_withIndex  "index"/"freq": adds the reverse index from own IDs
//                      to source IDs, which makes searching possible
// The lexicon, .lex.ridx and reverse index are built by mkdynattr.

#include "fsop.hh"
#include "lexicon.hh"
#include "revidx.hh"
#include "regexplex.hh"
#include "dynattr.hh"
#include "regexopt.hh"
#include "posattr.hh"
#include <cstdlib>

using namespace std;

// Plain dynamic attribute: pos2str and textat apply the transformation
// function to the source attribute's values; everything based on IDs
// (lexicon, positions of a value, searching) returns dummy values or empty
// results. Base class of the other two implementations. The template
// parameters are not used.
// Owns `fun`; owns the source attribute `rattr` only if ownedByCorpus is
// false.
template <class FreqClass=MapBinFile<uint32_t>,
          class FloatFreqClass=MapBinFile<float> >
class DynAttr: public PosAttr {
public:
    // Iterates over the transformed values of a source text iterator,
    // which it owns. The transformation function is not owned.
    class TextIter: public TextIterator {
        TextIterator *it;
        DynFun *fun;
    public:
        TextIter (TextIterator *i, DynFun *f): it(i), fun(f) {}
        virtual const char *next() {return (*fun)(it->next());}
        virtual ~TextIter() {delete it;}
    };
    PosAttr *rattr;      // source attribute (FROMATTR)
    DynFun *fun;         // transformation function, owned
    bool ownedByCorpus;  // false: rattr is deleted with this attribute
    // Creates the attribute. `loc` defaults to the source's locale; `enc`
    // is ignored, the source's encoding is used.
    DynAttr (DynFun *fn, PosAttr *attr, const string &attrpath = "", 
             const string &n = "", const string &loc="", const string &enc="",
             bool ownedByCorpus = true)
        : PosAttr (attrpath, n, loc == "" ? attr->locale : loc, 
                   attr->encoding), 
          rattr (attr), fun(fn), ownedByCorpus(ownedByCorpus) {}
    virtual ~DynAttr () {
        delete fun;
        if (!ownedByCorpus) {
            delete rattr;
        }
    }
    // Without a lexicon, the ID-based methods below return 0, "", dummy
    // iterators or empty streams.
    virtual int id_range () {return 0;}
    virtual const char* id2str (int id) {return "";}
    virtual int str2id(const char *str) {return 0;}
    virtual int pos2id (Position pos) {return 0;}
    // Returns the transformed source value at `pos`.
    virtual const char* pos2str (Position pos) 
        {return (*fun) (rattr->pos2str (pos));}
    virtual IDIterator * posat(Position pos) 
        {return new DummyIDIter ();}
    virtual IDPosIterator * idposat(Position pos)
        {return new IDPosIterator (new DummyIDIter (), 0);}
    // Iterates over the transformed source values from `pos` on.
    virtual TextIterator * textat(Position pos) 
        {return new TextIter (rattr->textat (pos), fun);}
    virtual FastStream *id2poss (int id)
        {return new EmptyStream();}
    virtual FastStream *regexp2poss (const char *pat, bool)
        {return new EmptyStream();}
    virtual FastStream *compare2poss (const char *pat, int, bool)
        {return new EmptyStream();}
    virtual Generator<int> *regexp2ids (const char *pat, bool ignorecase, const char *filter_pat)
        {return new EmptyGenerator<int>();}
    virtual IdStrGenerator *regexp2strids (const char *pat, bool ignorecase, const char *filter_pat = NULL)
        {return new EmptyIdStrGenerator();}
    // Returns the size of the source attribute (number of positions).
    virtual NumOfPos size () {return rattr->size();}
    // Throws NotImplemented.
    virtual IdStrGenerator *dump_str() {NOTIMPLEMENTED}
};

// Dynamic attribute with its own lexicon of transformed values (DYNTYPE
// "lexicon"). If the file `apath`.lex.ridx (source ID to own ID) exists,
// IDs and values at positions are looked up through it; otherwise the
// source value is transformed and looked up in the lexicon. Positions of
// values are still not available: id2poss, regexp2poss and compare2poss
// return empty streams. Owns `lex` and `ridx`.
class DynAttr_withLex: public DynAttr<> {
protected:
    bool transquery;  // TRANSQUERY: transform query strings in str2id
public:
    // Iterates over the attribute's IDs from a position on, using either
    // the source IDs and .lex.ridx or the transformed source values.
    // Returns -1 after the last position. Owns the source iterator.
    class IDIter: public IDIterator {
        TextIterator *ti;
        IDIterator *ii;
        DynAttr_withLex &at;
        Position pos, final;
    public:
        IDIter (DynAttr_withLex &a, Position p):
            ti(NULL), ii(NULL), at(a), pos(p), final(a.rattr->size()) {
            if (a.ridx)
                ii = a.rattr->posat (p);
            else
                ti = a.rattr->textat (p);
        }
        virtual int next() {
            if (pos >= 0 && pos++ < final) {
                if (at.ridx)
                    return (*(at.ridx))[ii->next()];
                else
                    return at.lex->str2id ((*at.fun) (ti->next()));
            } else
               return -1;
        }
        virtual ~IDIter() {delete ti; delete ii;}
    };
    // Iterates over values by mapping source IDs through .lex.ridx; used
    // only when .lex.ridx exists. Owns the source ID iterator.
    class TextIter: public TextIterator {
        IDIterator *it;
        DynAttr_withLex &at;
    public:
        TextIter (IDIterator *i, DynAttr_withLex &a): it(i), at(a) {}
        virtual const char *next() {return at.lex->id2str((*(at.ridx))[it->next()]);}
        virtual ~TextIter() {delete it;}
    };
    lexicon *lex;               // lexicon of the transformed values
    MapBinFile<lexpos> *ridx;   // source ID -> own ID, NULL if missing

    // Opens the lexicon at `attrpath` (throws FileAccessError if missing)
    // and .lex.ridx if present. Other parameters as for createDynAttr.
    DynAttr_withLex (DynFun *fn, PosAttr *attr, const string &attrpath,
                     const string &n, const string &loc="", bool transq=false,
                     bool ownedByCorpus = true)
        : DynAttr<> (fn, attr, attrpath, n, loc, "", ownedByCorpus),
          transquery (transq), lex (new_lexicon(attrpath)), ridx (NULL)
    {
        try {
            ridx = new MapBinFile<lexpos> (attrpath + ".lex.ridx");
        } catch (FileAccessError&) {errno = 0;}
    }
    ~DynAttr_withLex() {delete lex; delete ridx;}
    virtual int id_range () {return lex->size();}
    virtual const char* id2str (int id) {return lex->id2str (id);}
    // Looks up `str` in the lexicon, transformed first if TRANSQUERY is on.
    virtual int str2id(const char *str) 
        {return lex->str2id (transquery ? (*fun)(str) : str);}
    virtual int pos2id (Position pos) 
        {return ridx ? (*ridx)[rattr->pos2id (pos)]
                     : lex->str2id ((*fun) (rattr->pos2str (pos)));}
    virtual const char* pos2str (Position pos) 
        {return ridx ? lex->id2str((*ridx)[rattr->pos2id (pos)])
                     : (*fun) (rattr->pos2str (pos));}
    virtual IDIterator * posat (Position pos) 
        {return new IDIter (*this, pos);}
    virtual IDPosIterator * idposat (Position pos)
        {return new IDPosIterator (new IDIter (*this, pos), size());}
    virtual TextIterator * textat(Position pos)
        {return ridx ? (TextIterator*) new TextIter (rattr->posat (pos), *this)
           : (TextIterator*) new DynAttr<>::TextIter (rattr->textat (pos), fun);}
    // The two regexp methods match `pat` against the attribute's own
    // lexicon, narrowed by the ".regex" n-gram attribute if there is one.
    virtual Generator<int> *regexp2ids (const char *pat, bool ignorecase, const char *filter_pat)
        {
            if (regex) {
                FastStream *fs = optimize_regex (regex, pat, encoding);
                return ::regexp2ids (lex, pat, locale, encoding, ignorecase,
                                     filter_pat, fs);
            }
            return ::regexp2ids (lex, pat, locale, encoding, ignorecase, filter_pat);
        }
    virtual IdStrGenerator *regexp2strids (const char *pat, bool ignorecase, const char *filter_pat)
        {
            if (regex) {
                FastStream *fs = optimize_regex (regex, pat, encoding);
                return ::regexp2strids (lex, pat, locale, encoding, ignorecase,
                                     filter_pat, fs);
            }
            return ::regexp2strids (lex, pat, locale, encoding, ignorecase, filter_pat);
        }
    virtual IdStrGenerator *dump_str() {return lex->pref2strids("");}
};

// Dynamic attribute with a lexicon and a reverse index (DYNTYPE "index" or
// "freq"). The reverse index at `apath` maps each own ID to all source IDs
// whose transformed value (or, for multivalues, a part of it) it is;
// positions are then found through the source attribute's reverse index.
// This makes searching, compare2poss and frequencies work.
class DynAttr_withIndex: public DynAttr_withLex {
    // Frequency statistic of a dynamic value computed as the sum of the
    // source attribute's statistic over all source IDs mapped to it.
    // Owns the source statistic; the reverse index is not owned.
    class DynFrequency: public Frequency {
        Frequency *rattr_freq = NULL;
        map_delta_revidx *rev = NULL;
    public:
        // `n` is the statistic type requested from the source attribute
        // `rattr`; `w` is not used.
        DynFrequency (WordList *w, const char *n, WordList *rattr, map_delta_revidx *r)
            : rattr_freq (rattr->get_stat(n)), rev (r) { }
        ~DynFrequency() {delete rattr_freq;}
        double freq(int id) {
            if (id < 0) return 0;
            NumOfPos count = 0;
            FastStream *fs = rev->id2poss (id);
            while (fs->peek() < fs->final())
                count += rattr_freq->freq (fs->next());
            delete fs;
            return count;
        }
    };
protected:
    // Converts a stream of source IDs into the union of their positions
    // in the source attribute. Takes ownership of `ids`.
    FastStream *ID_list2poss (FastStream *ids);
public:
    map_delta_revidx rev;  // own ID -> source IDs
    // Opens the lexicon, .lex.ridx and the reverse index at `attrpath`.
    // Parameters as for createDynAttr.
    DynAttr_withIndex (DynFun *fn, PosAttr *attr, const string &attrpath,
                       const string &n, const string &loc="", 
                       bool transq=false, bool ownedByCorpus = true)
        : DynAttr_withLex (fn, attr, attrpath, n, loc, transq, ownedByCorpus),
          rev (attrpath, rattr->id_range()) {}
    virtual ~DynAttr_withIndex() {}
    // Returns the positions of all source values mapped to `id`.
    virtual FastStream *id2poss (int id)
        {return ID_list2poss (rev.id2poss (id));}
    // Returns the source IDs mapped to `id`.
    virtual FastStream *dynid2srcids (int id) {return rev.id2poss (id);}
    // Returns the positions whose dynamic value matches `pat` (transformed
    // first if TRANSQUERY is on); all positions if `pat` matches anything.
    virtual FastStream *regexp2poss (const char *pat, bool ignorecase)
    {
        regexp_pattern regpat (pat, locale, encoding, ignorecase);
        if (regpat.any())
            return new SequenceStream (0, size() - 1, size());
        FastStream *fs = NULL;
        if (regex)
            fs = optimize_regex (regex, pat, encoding);
        return ID_list2poss (::regexp2poss (rev, lex,
                                            transquery ? (*fun)(pat) : pat,
                                            locale, encoding, ignorecase, fs));
    }
    // Returns the positions whose dynamic value sorts (strverscmp) at or
    // before `pat` if cmp < 0, at or after it if cmp > 0.
    virtual FastStream *compare2poss (const char *pat, int cmp, bool ignorecase)
    {
        return ID_list2poss (::compare2poss (rev, lex,
                                             transquery ? (*fun)(pat) : pat,
                                             cmp, ignorecase));
    }
    // Returns a new frequency statistic, owned by the caller. For "frq" it
    // uses the attribute's .frq/.frq64 file, else the .freq file written by
    // mkdynattr for DYNTYPE "freq", else sums the source frequencies on the
    // fly (DynFrequency); "norm:l" likewise falls back to summing. Other
    // types are read from files as in WordList::get_stat.
    virtual Frequency* get_stat(const char *frqtype) {
        if (!strcmp(frqtype, "frq")) {
            try {
                return WordList::get_stat("frq");
            } catch (FileAccessError&) {
                errno = 0;
            }
            try {
                return WordList::get_stat("freq:l");
            } catch (FileAccessError&) {
                errno = 0;
            }
            return new DynFrequency(this, frqtype, rattr, &rev);
        }
        if (!strcmp(frqtype, "norm:l")) {
            try {
                return WordList::get_stat("norm:l");
            } catch (FileAccessError&) {
                errno = 0;
            }
            return new DynFrequency(this, frqtype, rattr, &rev);
        } else
            return WordList::get_stat(frqtype);
    }
};

FastStream *DynAttr_withIndex::ID_list2poss (FastStream *ids)
{
    std::vector<FastStream*> *fsv = new std::vector<FastStream*>;
    fsv->reserve(10);
    while (ids->peek() < ids->final()) {
        int id = ids->next();
        FastStream *s = rattr->id2poss (id);
        fsv->push_back(s);
    }
    delete ids;
    return QOrVNode::create (fsv);
}

PosAttr *createDynAttr (const string &type, const string &apath, 
                        const string &n, DynFun *fun, PosAttr *from, 
                        const string &locale, bool trasquery,
                        bool ownedByCorpus)
{
    if (type == "default" || type == "plain")
        return new DynAttr<> (fun, from, apath, n, locale, "", ownedByCorpus);
    else if (type == "lexicon")
        return new DynAttr_withLex (fun, from, apath, n, locale, trasquery,
                                    ownedByCorpus);
    else if (type == "index" || type == "freq")
        return new DynAttr_withIndex (fun, from, apath, n, locale, trasquery,
                                      ownedByCorpus);
    else
        throw AttrNotFound ("Dynamic (" + type + "):" + apath);
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:

