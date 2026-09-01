//  Copyright (c) 1999-2026  Pavel Rychly, Milos Jakubicek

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

class Corpus {
public:
    typedef enum {Corpus_type, Struct_type} type_t;
    typedef vector<std::pair<string,PosAttr*> > VSA;
    typedef vector<std::pair<string,Structure*> > VSS;
protected:
    struct AlignedCorpus {
        string corp_name;
        TokenLevel *level;
        Corpus *corp;
        AlignedCorpus (const string &c):
            corp_name (c), level (NULL), corp (NULL) {}
    };
    void init (CorpInfo *ci);
    Corpus (CorpInfo *ci, type_t t=Corpus_type);
    VSA attrs;
    VSS structs;
    vector<AlignedCorpus> aligned;
    PosAttr *defaultattr;
    int maxctx;
    int hardcut;
    VirtualCorpus *virt;
    virtual PosAttr *setup_attr (const string &name, bool skip_subcorp = false);
    virtual Structure *setup_struct (const string &name);
    PosAttr *get_struct_pos_attr (const string &strname,
                                  const string &attname);
    friend void *eval_query_thread (void *conc);
    friend class Concordance;
public:
    type_t type;
    CorpInfo *conf;

    Corpus (const string &corp_name);
    virtual ~Corpus ();
    virtual RangeStream *filter_query (RangeStream *s) {return s;}
    virtual IDPosIterator *filter_idpos (IDPosIterator *it) {return it;}
    virtual PosAttr *get_attr (const string &name, bool struct_attr = false);
    PosAttr *get_default_attr();
    void set_default_attr (const string &attname);
    void set_reference_corpus (const string &refcorp);
    virtual Structure *get_struct (const string &name);
    virtual Position size() {
        return get_default_attr()->size();
    }
    virtual Position search_size() {return size();}
    virtual string get_info();
    const string &get_conf (const string &item) {
        return conf->find_opt (item);
    }
    const string &get_confpath () {
        return conf->conffile;
    }
    const char *get_conffile () {
        const char *path = conf->conffile.c_str();
        size_t slash = conf->conffile.rfind("/");
        if (slash != string::npos)
            path += slash + 1;
        return path;
    }
    int get_hardcut() {return hardcut;}
    int get_maxctx() {return maxctx;}
    Corpus *get_aligned (const string &corp_name);
    TokenLevel *get_aligned_level (const string &corp_name);
    virtual RangeStream *map_aligned (Corpus *al_corp, RangeStream *src,
                                      bool add_labels = true);
    const string get_sizes();
    void compile_docf (const char *attr, const char *docstruc);
    void compile_star (const char *attr, const char *docstruc, const char *strucattr);
    void compile_frq (const char *attr);
    void compile_arf (const char *attr);
    void compile_aldf (const char *attr);
    void freq_dist (RangeStream *r, std::ostream &out, const char *crit,
                    NumOfPos limit);
    void freq_dist (RangeStream *r, const char *crit, NumOfPos limit,
                    vector<string> &words, vector<NumOfPos> &freqs,
                    vector<NumOfPos> &norms);
    void freq_dist_docf (RangeStream *r, const char *crit, NumOfPos limit,
                         vector<string> &words, vector<NumOfPos> &freqs,
                         vector<NumOfPos> &norms);
    virtual bool is_complement() { return false; }
    virtual WordList *get_wordlist (const string &path);
};


class Structure: public Corpus {
public:
    Corpus *corpus;
    ranges *rng;
    const string name;
    string endtagstring;
    bool complement;
private:
    NumOfPos cached_size = -1;
public:
    Structure (CorpInfo *i) : Corpus (i, Struct_type) {}
    Structure (CorpInfo *i, const string &path, const string &n, Corpus *c);
    Structure (CorpInfo *i, const string &n, VirtualCorpus *vc);
    virtual ~Structure() {delete rng;}
    virtual Position size () {return rng->size();}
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
    virtual FastStream *part_nums (RangeStream *r);
//      RangeStream *whole();
//      RangeStream *part (FastStream *filter);
};


const char *manatee_version();
void wordlist (WordList *wl, const char *wlpat, vector<Frequency*> &addfreqs, Frequency *sortfreq,
               vector<string> &whitelist, vector<string> &blacklist,
			   NumOfPos wlminfreq, NumOfPos wlmaxfreq, NumOfPos wlmaxitems, const char *nonwordre,
               vector<string> &out_list, NumOfPos &out_count, NumOfPos &out_count_total);
void calc_average_structattr (Corpus *c, const char *structname,
                              const char *attrname, RangeStream *q, double &avg,
                              NumOfPos &docf);

class EmptyCorpus : public Corpus {
public:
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
    class EmptyStructure: public Structure {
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
        std::unordered_set<std::string> attrs;
    public:
        EmptyStructure (CorpInfo *ci) : Structure (ci) { rng = new emptyranges(); }
        virtual ~EmptyStructure() {}
        virtual Position size () {return 0;}
        virtual Position search_size () {return 0;}
        virtual bool is_complement() {return false;}
        virtual FastStream *part_nums (RangeStream *r) {return new EmptyStream();}
        virtual PosAttr *get_attr (const string &n, bool sa = false) {
            if (attrs.find(n) != attrs.end())
                return &EmptyCorpus::ea;
            throw AttrNotFound(n);
        }
    };
    static EmptyAttr ea;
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
    virtual PosAttr *get_attr (const string &n, bool sa = false) {
        if (attrs.find(n) != attrs.end())
            return &ea;
        throw AttrNotFound(n);
    }
    virtual Structure *get_struct (const string &name) {
        auto it = structs.find(name);
        if (it != structs.end())
            return &(it->second);
        throw AttrNotFound(name);
    }
    virtual WordList *get_wordlist (const string &path) {
        if (path.length() >= 5 && !path.compare(path.length() - 5, 5, "/TERM"))
            return &ea;
        throw AttrNotFound(path);
    }
private:
    std::unordered_set<std::string> attrs;
    std::unordered_map<std::string, EmptyStructure> structs;
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:

