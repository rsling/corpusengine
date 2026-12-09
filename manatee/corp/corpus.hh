//  Copyright (c) 1999-2026  Pavel Rychly, Milos Jakubicek

// The corpus object model of Manatee: classes Corpus, Structure and
// EmptyCorpus, plus word list and structure attribute helpers.
//
// A Corpus is opened by the name or path of its corpus configuration
// (registry) file, which is parsed into a CorpInfo tree (corpconf.hh,
// corpconf.y). A corpus is a sequence of token positions 0..size()-1. The
// Corpus object opens its parts on first use, caches them and owns them:
//
// - Positional attributes (PosAttr, posattr.hh): a value for every token
//   position (word, lemma, tag, ...), stored as lexicon, attribute text and
//   reverse index (posattr.cc). Dynamic attributes are computed from another
//   attribute by a function (dynattr.cc, dynfun.cc); normalized attributes
//   NAME@NORM are in normattr.cc.
// - Structures (class Structure, struct.cc): the ranges of positions marked
//   by one kind of tag in the vertical file (<doc>, <s>, ...). A Structure
//   is itself a Corpus whose positions are structure numbers, so its
//   positional attributes are the structure attributes (doc.id, ...).
//   Corpus::get_attr("doc.id") gives a positional view of a structure
//   attribute: the value of the structure containing a token.
// - Subcorpora (SubCorpus, subcorp.hh, subcorp.cc): a corpus restricted to
//   the ranges stored in a .subc file, with its own frequency files.
// - Virtual corpora (VIRTUAL option; virtcorp.hh, virtcorp.cc,
//   virtstruc.cc): a corpus assembled from intervals of other corpora.
// - Aligned corpora (ALIGNED option; calign.cc, levels.hh): parallel
//   corpora whose alignment structures (ALIGNSTRUCT) correspond one to one,
//   or through an alignment mapping file (ALIGNDEF).
//
// Corpus methods are implemented in corpus.cc (attributes, structures,
// word lists), struct.cc, calign.cc, corpstat.cc (the compile_* statistics)
// and concord/concfreq.cc (freq_dist*).

#ifndef CORPUS_HH
#define CORPUS_HH

#include "range.hh"
#include "posattr.hh"
#include "corpconf.hh"
#include "virtcorp.hh"
#include "excep.hh"
#include "levels.hh"
#include "wordlist.hh"
#include <vector>
#include <unordered_set>
#include <frsop.hh>

using std::vector;

class Structure;

// A corpus opened from its corpus configuration (registry) file. It gives
// access to the positional attributes, structures and aligned corpora,
// which it opens on first use, caches and owns: pointers returned by
// get_attr, get_struct, get_aligned and get_aligned_level stay valid until
// the Corpus is deleted and must not be freed by the caller.
// Subclasses: Structure, SubCorpus, EmptyCorpus.
class Corpus {
public:
    // Whether the object is a corpus or a Structure.
    typedef enum {Corpus_type, Struct_type} type_t;
    // Opened positional attributes and structures, by name.
    typedef vector<std::pair<string,PosAttr*> > VSA;
    typedef vector<std::pair<string,Structure*> > VSS;
protected:
    // A corpus listed in the ALIGNED option. The corpus and its alignment
    // mapping are opened by get_aligned and get_aligned_level and owned by
    // the Corpus.
    struct AlignedCorpus {
        string corp_name;
        TokenLevel *level;
        Corpus *corp;
        AlignedCorpus (const string &c):
            corp_name (c), level (NULL), corp (NULL) {}
    };
    // Reads HARDCUT, MAXCONTEXT and ALIGNED from `ci` and opens the virtual
    // corpus definition if VIRTUAL is set.
    void init (CorpInfo *ci);
    // Creates a corpus or structure from a copy of `ci` (for subclasses).
    Corpus (CorpInfo *ci, type_t t=Corpus_type);
    VSA attrs;                      // opened attributes; owned
    VSS structs;                    // opened structures; owned
    vector<AlignedCorpus> aligned;  // corpora listed in ALIGNED
    PosAttr *defaultattr;           // DEFAULTATTR attribute once opened
    int maxctx;                     // MAXCONTEXT
    int hardcut;                    // HARDCUT
    VirtualCorpus *virt;            // VIRTUAL definition or NULL; owned
    // Opens positional attribute `name`, adds it to the cache and returns
    // it. NAME@NORM gives a normalized attribute (normattr.cc), an
    // attribute with DYNAMIC a dynamic attribute computed from its FROMATTR
    // attribute; in a virtual corpus the attribute combines those of the
    // source corpora. In a subcorpus the attribute is wrapped so that its
    // statistics come from the subcorpus files, unless `skip_subcorp` is
    // set. Throws AttrNotFound if the configuration does not define it.
    virtual PosAttr *setup_attr (const string &name, bool skip_subcorp = false);
    // Opens structure `name`, adds it to the cache and returns it. Throws
    // AttrNotFound if the configuration does not define it.
    virtual Structure *setup_struct (const string &name);
    // Opens the positional view of structure attribute `strname`.`attname`
    // (struct.cc): its value at a token position is the value of the
    // structure containing that position. Adds it to the cache under
    // "STRNAME.ATTNAME". Throws AttrNotFound if either name is unknown.
    PosAttr *get_struct_pos_attr (const string &strname,
                                  const string &attname);
    friend void *eval_query_thread (void *conc);
    friend class Concordance;
public:
    type_t type;
    CorpInfo *conf;                 // the configuration; owned

    // Opens the corpus whose configuration file is `corp_name`: a name
    // looked up in the registry directories, or a path starting with '.'
    // or '/' (see loadCorpInfo). Throws CorpInfoNotFound if there is no
    // such file and std::runtime_error on a syntax error in it.
    Corpus (const string &corp_name);
    // Frees the opened attributes, structures and aligned corpora.
    virtual ~Corpus ();
    // Restricts range stream `s` to the ranges inside the corpus; only a
    // subcorpus changes it. Takes ownership of `s` and returns the stream
    // to use instead.
    virtual RangeStream *filter_query (RangeStream *s) {return s;}
    // Restricts `it` to the positions of the corpus, like filter_query.
    virtual IDPosIterator *filter_idpos (IDPosIterator *it) {return it;}
    // Returns positional attribute `name`, opening it on first use. "-"
    // stands for the default attribute. "STRUCT.ATTR" names a structure
    // attribute: with `struct_attr` the structure attribute itself (indexed
    // by structure number), otherwise its positional view (see
    // get_struct_pos_attr). Throws AttrNotFound for an unknown attribute.
    virtual PosAttr *get_attr (const string &name, bool struct_attr = false);
    // Returns the attribute named by DEFAULTATTR.
    PosAttr *get_default_attr();
    // Sets DEFAULTATTR to `attname` and opens it (AttrNotFound if unknown).
    void set_default_attr (const string &attname);
    // Sets the REFCORPUS option to `refcorp`.
    void set_reference_corpus (const string &refcorp);
    // Returns structure `name`, opening it on first use. Throws
    // AttrNotFound for an unknown structure.
    virtual Structure *get_struct (const string &name);
    // Returns the number of token positions (of structures for a
    // Structure).
    virtual Position size() {
        return get_default_attr()->size();
    }
    // Returns the number of positions that queries search: the size of
    // the subcorpus for a SubCorpus, else size().
    virtual Position search_size() {return size();}
    // Returns the INFO option; a value "@FILE" is replaced by the content
    // of FILE, relative to PATH.
    virtual string get_info();
    // Returns configuration option `item`, empty if unset; see
    // CorpInfo::find_opt for nested names and computed defaults.
    const string &get_conf (const string &item) {
        return conf->find_opt (item);
    }
    // Returns the path of the configuration file.
    const string &get_confpath () {
        return conf->conffile;
    }
    // Returns the file name of the configuration file without directory,
    // i.e. the corpus name.
    const char *get_conffile () {
        const char *path = conf->conffile.c_str();
        size_t slash = conf->conffile.rfind("/");
        if (slash != string::npos)
            path += slash + 1;
        return path;
    }
    // Returns the HARDCUT option (maximum number of query hits).
    int get_hardcut() {return hardcut;}
    // Returns the MAXCONTEXT option (maximum context size in positions).
    int get_maxctx() {return maxctx;}
    // Returns aligned corpus `corp_name` (calign.cc), opening it on first
    // use. Throws CorpInfoNotFound if ALIGNED does not list `corp_name`.
    Corpus *get_aligned (const string &corp_name);
    // Returns the alignment mapping to aligned corpus `corp_name`, read
    // from the files PATH/align.CORP_NAME* made by mkalign (used with
    // ALIGNDEF); opened on first use. Throws CorpInfoNotFound if ALIGNED
    // does not list `corp_name`.
    TokenLevel *get_aligned_level (const string &corp_name);
    // Maps hits in aligned corpus `al_corp` to this corpus (calign.cc):
    // returns the ALIGNSTRUCT structures of this corpus that are aligned
    // with the ALIGNSTRUCT structures of `al_corp` containing the ranges of
    // `src` (see Structure::part_nums). If `al_corp` has ALIGNDEF, the
    // structure numbers are translated through its alignment mapping for
    // this corpus.
    //   al_corp:    an aligned corpus returned by get_aligned
    //   src:        ranges in `al_corp`; ownership is taken
    //   add_labels: record the begin and end of each `src` hit under the
    //               labels (N+1)*100 and -(N+1)*100, N being the index of
    //               `al_corp` in ALIGNED
    // Throws CorpInfoNotFound if `al_corp` was not opened by get_aligned.
    virtual RangeStream *map_aligned (Corpus *al_corp, RangeStream *src,
                                      bool add_labels = true);
    // Returns the content of the file PATH/sizes (size statistics written
    // by mksizes), or "" if it does not exist.
    const string get_sizes();
    // Statistics compilation (corpstat.cc). Each method computes a value
    // for every ID of attribute `attr` over the corpus (over the subcorpus
    // for a SubCorpus; parts of multivalue values count separately) and
    // writes it to the file PATH + ATTR.EXT (SUBCPATH + ATTR.EXT for a
    // subcorpus), or to ATTR.EXT64 with 64-bit values if a value does not
    // fit the 32-bit format. Progress goes to stderr.
    //
    // Document frequency (.docf): the number of `docstruc` structures
    // containing the value.
    void compile_docf (const char *attr, const char *docstruc);
    // Average of the numeric structure attribute `docstruc`.`strucattr`
    // over the `docstruc` structures containing the value (.star);
    // non-numeric attribute values are skipped.
    void compile_star (const char *attr, const char *docstruc, const char *strucattr);
    // Frequency (.frq): the number of positions with the value.
    void compile_frq (const char *attr);
    // Average reduced frequency (.arf).
    void compile_arf (const char *attr);
    // Average logarithmic distance frequency (.aldf).
    void compile_aldf (const char *attr);
    // Computes the frequency distribution of the hits in `r` by criterion
    // `crit` (concord/concfreq.cc): pairs "ATTR POSITION", for example
    // "word/i 0~0>0 doc.id 0<0". Writes a line "FREQ<TAB>ITEM" for every
    // item that occurs at least `limit` times to `out`, unsorted; the
    // values of several criteria are separated by tabs. Takes ownership of
    // `r`.
    void freq_dist (RangeStream *r, std::ostream &out, const char *crit,
                    NumOfPos limit);
    // Like the variant above, but appends the items to `words` and their
    // frequencies to `freqs`; tokens of a multi-token criterion range are
    // separated by '\v'. If the first criterion is a structure attribute,
    // `norms` receives the number of tokens covered by each value (its
    // "token" statistics), otherwise 0.
    void freq_dist (RangeStream *r, const char *crit, NumOfPos limit,
                    vector<string> &words, vector<NumOfPos> &freqs,
                    vector<NumOfPos> &norms);
    // Like freq_dist, but `norms` receives the number of DOCSTRUCTURE
    // structures in which the item occurs.
    void freq_dist_docf (RangeStream *r, const char *crit, NumOfPos limit,
                         vector<string> &words, vector<NumOfPos> &freqs,
                         vector<NumOfPos> &norms);
    // True for a complement subcorpus and its structures.
    virtual bool is_complement() { return false; }
    // Opens the word list (lexicon, reverse index and frequency files)
    // stored under `path`, the file names without extension. The caller
    // owns the result.
    virtual WordList *get_wordlist (const string &path);
};


// A structure (<doc>, <s>, ...): the ranges of positions marked by one kind
// of tag. A Structure is a Corpus whose positions are structure numbers
// (the ranges in corpus order), so its positional attributes (get_attr) are
// the structure attributes, indexed by structure number. Its configuration
// is a copy of the STRUCTURE block with PATH set to the corpus PATH plus
// "NAME.", so its files are PATH/NAME.rng, PATH/NAME.ATTR.lex etc.
// Created and owned by Corpus::get_struct; constructors in struct.cc.
class Structure: public Corpus {
public:
    Corpus *corpus;             // the corpus; NULL in a virtual corpus
    ranges *rng;                // the ranges; owned
    const string name;
    string endtagstring;        // "</NAME>"
    bool complement;            // opened from a complement subcorpus
private:
    NumOfPos cached_size = -1;  // search_size(), -1 until computed
public:
    // Creates a structure without ranges; the subclass sets `rng`.
    Structure (CorpInfo *i) : Corpus (i, Struct_type) {}
    // Opens structure `n` of corpus `c` from the range file `path`.rng.
    Structure (CorpInfo *i, const string &path, const string &n, Corpus *c);
    // Opens structure `n` of virtual corpus `vc`; its ranges and
    // attributes combine those of the source corpora (virtstruc.cc).
    Structure (CorpInfo *i, const string &n, VirtualCorpus *vc);
    virtual ~Structure() {delete rng;}
    // Returns the number of structures.
    virtual Position size () {return rng->size();}
    // Returns the number of structures; in a subcorpus, the number of
    // structures inside the subcorpus.
    virtual Position search_size () {
        if (cached_size != -1)
            return cached_size;
        if (corpus && !conf->opts ["SUBCPATH"].empty()) {
            RangeStream *rs = corpus->filter_query(rng->whole());
            while (!rs->end()) {
                cached_size++;
                rs->next();
            }
            delete rs;
            cached_size++;
        } else
            cached_size = rng->size();
        return cached_size;
    }
    virtual bool is_complement() {return complement;}
    // Returns the numbers of the structures containing the ranges of `r`,
    // ascending and without repetition (struct.cc): for each range, from
    // the structure containing its first position to the one containing
    // its last position, where a position between structures counts as in
    // the next structure. Takes ownership of `r`.
    virtual FastStream *part_nums (RangeStream *r);
//      RangeStream *whole();
//      RangeStream *part (FastStream *filter);
};


// Returns the Manatee version string.
const char *manatee_version();
// Computes a word list: selects, sorts and formats the items of `wl`.
//   wlpat:      regular expression the items must match (unused if
//               `whitelist` is not empty)
//   addfreqs:   further frequencies to output for each item
//   sortfreq:   frequency used for the limits and for sorting
//   whitelist:  if not empty, the items to consider instead of `wlpat`;
//               items not in the lexicon have frequency 0
//   blacklist:  items to leave out
//   wlminfreq, wlmaxfreq: frequency limits (wlmaxfreq 0: no maximum)
//   wlmaxitems: maximum number of items
//   nonwordre:  regular expression of items to leave out (with `wlpat`)
// Appends the most frequent items by `sortfreq` to `out_list`, in
// descending order, as "ITEM\vFREQ\vADDFREQ1\v...". `out_count` receives
// the number of items within the frequency limits and `out_count_total`
// the sum of their frequencies, both reduced by the blacklisted items found
// among the most frequent ones.
void wordlist (WordList *wl, const char *wlpat, vector<Frequency*> &addfreqs, Frequency *sortfreq,
               vector<string> &whitelist, vector<string> &blacklist,
			   NumOfPos wlminfreq, NumOfPos wlmaxfreq, NumOfPos wlmaxitems, const char *nonwordre,
               vector<string> &out_list, NumOfPos &out_count, NumOfPos &out_count_total);
// Computes the average of the numeric values of structure attribute
// `structname`.`attrname` over the structures containing the hits in `q`
// (see Structure::part_nums); non-numeric values are skipped. Sets `avg`
// (0 if there is none) and `docf`, the number of values averaged. Takes
// ownership of `q` (corpstat.cc).
void calc_average_structattr (Corpus *c, const char *structname,
                              const char *attrname, RangeStream *q, double &avg,
                              NumOfPos &docf);

// A corpus without data: it reads the configuration file and offers the
// attributes, structures and structure attributes listed there (ATTRLIST,
// STRUCTLIST, STRUCTATTRLIST), all empty: no positions, no values, no
// hits. Positional attributes given as "STRUCT.ATTR" are not supported.
class EmptyCorpus : public Corpus {
public:
    // A positional attribute without positions or values. Every lookup
    // returns 0, "" or an empty stream, iterator or generator. A single
    // static instance (`ea`) serves all attributes.
    class EmptyAttr : public PosAttr
    {
    public:
        EmptyAttr () {}
        virtual ~EmptyAttr () {}
        virtual int pos2id (Position pos) {return 0;}
        virtual const char* pos2str (Position pos) {return "";}
        virtual IDIterator *posat (Position pos) {return new DummyIDIter();}
        virtual TextIterator *textat (Position pos) {return new DummyTextIter("");}
        virtual FastStream *regexp2poss (const char *pat, bool ignorecase) {
            return new EmptyStream();
        }
        virtual FastStream *compare2poss (const char *pat, int cmp, bool ignorecase) {
            return new EmptyStream();
        }
        virtual NumOfPos freq (int id) {return 0;}
        virtual NumOfPos size() {return 0;}
        virtual int id_range() {return 0;}
        virtual const char* id2str (int id) {return "";}
        virtual int str2id (const char *str) {return 0;}
        virtual Generator<int>* regexp2ids(const char*, bool, const char*) {
            return new EmptyGenerator<int>();
        }
        virtual IdStrGenerator *regexp2strids (const char *pat, bool ignorecase, const char *filter_pat = NULL) {
            return new EmptyIdStrGenerator();
        }
        virtual FastStream *id2poss (int id) {return new EmptyStream();}
        virtual IDPosIterator *idposat (Position pos) {return new DummyIDPosIter(new EmptyStream());}
        virtual IdStrGenerator* dump_str() {return new EmptyIdStrGenerator;}
    };
    // A structure without ranges; its structure attributes (those listed
    // in STRUCTATTRLIST) are the empty attribute.
    class EmptyStructure: public Structure {
        // Ranges with no items.
        class emptyranges : public ranges{
        public:
            emptyranges () {};
            virtual ~emptyranges() {};
            virtual NumOfPos size () {return 0;}
            virtual Position beg_at (NumOfPos idx) {return 0;}
            virtual Position end_at (NumOfPos idx) {return 0;}
            virtual NumOfPos num_at_pos (Position pos) {return 0;}
            virtual NumOfPos num_next_pos (Position pos) {return 0;}
            virtual RangeStream *whole() {return new Pos2Range(new EmptyStream());}
            virtual RangeStream *part(FastStream *p) {return new Pos2Range(new EmptyStream());}
            virtual int nesting_at (NumOfPos idx) {return 0;}
        };
        friend class EmptyCorpus;
        std::unordered_set<std::string> attrs;  // structure attribute names
    public:
        EmptyStructure (CorpInfo *ci) : Structure (ci) { rng = new emptyranges(); }
        virtual ~EmptyStructure() {}
        virtual Position size () {return 0;}
        virtual Position search_size () {return 0;}
        virtual bool is_complement() {return false;}
        // Returns an empty stream; does not free `r`.
        virtual FastStream *part_nums (RangeStream *r) {return new EmptyStream();}
        // Returns the empty attribute if `n` is one of the structure
        // attributes, otherwise throws AttrNotFound.
        virtual PosAttr *get_attr (const string &n, bool sa = false) {
            if (attrs.find(n) != attrs.end())
                return &EmptyCorpus::ea;
            throw AttrNotFound(n);
        }
    };
    // The empty attribute returned for every attribute.
    static EmptyAttr ea;
    // Reads configuration `corp_name` (see Corpus::Corpus) and records the
    // names listed in ATTRLIST, STRUCTLIST and STRUCTATTRLIST.
    EmptyCorpus (const string &corp_name) : Corpus (corp_name) {
        std::string token;
        std::stringstream ss(Corpus::get_conf("ATTRLIST"));
        while (std::getline(ss, token, ','))
            attrs.emplace(token);
        ss.clear();
        ss.str(Corpus::get_conf("STRUCTLIST"));
        while (std::getline(ss, token, ','))
            structs.emplace(token, conf->find_struct (token));
        ss.clear();
        ss.str(Corpus::get_conf("STRUCTATTRLIST"));
        while (std::getline(ss, token, ',')) {
            size_t dot = token.find('.');
            structs.at(token.substr(0, dot)).attrs.emplace(token.substr(dot + 1));
        }
    }
    virtual ~EmptyCorpus () {}
    // Returns the empty attribute if ATTRLIST lists `n`, otherwise throws
    // AttrNotFound.
    virtual PosAttr *get_attr (const string &n, bool sa = false) {
        if (attrs.find(n) != attrs.end())
            return &ea;
        throw AttrNotFound(n);
    }
    // Returns empty structure `name`; throws AttrNotFound if STRUCTLIST
    // does not list it.
    virtual Structure *get_struct (const string &name) {
        auto it = structs.find(name);
        if (it != structs.end())
            return &(it->second);
        throw AttrNotFound(name);
    }
    // Returns the empty attribute for a path ending in "/TERM" (unlike
    // Corpus::get_wordlist, the caller must not free it); throws
    // AttrNotFound for any other path.
    virtual WordList *get_wordlist (const string &path) {
        if (path.length() >= 5 && !path.compare(path.length() - 5, 5, "/TERM"))
            return &ea;
        throw AttrNotFound(path);
    }
private:
    std::unordered_set<std::string> attrs;                    // ATTRLIST
    std::unordered_map<std::string, EmptyStructure> structs;  // STRUCTLIST
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:

