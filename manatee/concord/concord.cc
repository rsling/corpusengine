//  Copyright (c) 1999-2015  Pavel Rychly, Milos Jakubicek

// Core of Concordance: constructors (except loading from files), copying,
// destruction and locking, the background thread that evaluates a query
// into concordance lines (with random sampling and counting of the whole
// result), and the evaluation of collocations for positive and negative
// filters (set_collocation()). The thread and mutex macros map to pthreads
// if HAVE_PTHREAD is defined; otherwise the query is evaluated
// synchronously in load_from_rs().

#include "config.hh"
#include "concord.hh"
#include "cqpeval.hh"
#include "conccrit.hh"
#include "frsop.hh"
#include <cstdlib>
#include <cstring>

#ifdef HAVE_PTHREAD
    #include <pthread.h>
    #define mutex_t pthread_mutex_t
    #define thread_t pthread_t
    #define mutex_init(...) pthread_mutex_init (__VA_ARGS__)
    #define mutex_destroy(...) pthread_mutex_destroy (__VA_ARGS__)
    #define mutex_lock(...) pthread_mutex_lock (__VA_ARGS__)
    #define mutex_trylock(...) pthread_mutex_trylock (__VA_ARGS__)
    #define mutex_unlock(...) pthread_mutex_unlock (__VA_ARGS__)
    #define thread_create(...) pthread_create (__VA_ARGS__)
    #define thread_join(...) pthread_join (__VA_ARGS__)
    #define thread_cleanup_push(...) pthread_cleanup_push (__VA_ARGS__)
    #define thread_cleanup_pop(...) pthread_cleanup_pop (__VA_ARGS__)
    #define thread_setcancelstate(...) pthread_setcancelstate (__VA_ARGS__)
    #define thread_testcancel(...) pthread_testcancel(__VA_ARGS__)
    #define thread_cancel(...) pthread_cancel(__VA_ARGS__)
#else
    #define mutex_t int
    #define thread_t int
    #define mutex_init(...)
    #define mutex_destroy(...)
    #define mutex_lock(...)
    #define mutex_trylock(...)
    #define mutex_unlock(...)
    #define thread_create(id, attr, func, arg) func(arg)
    #define thread_join(...)
    #define thread_cleanup_push(...)
    #define thread_cleanup_pop(...)
    #define thread_setcancelstate(...)
    #define thread_testcancel(...)
    #define thread_cancel(...)
#endif

#include <unordered_map>

using namespace std;

const int Concordance::lngroup_labidx = 1000000; // 1M;

// Used in eval_query_thread(): reallocates `pointer` to `size` elements of
// `type`; if that fails, ends the evaluation and returns NULL from the
// thread function.
#define REALLOC(type, pointer, size) \
type *p = (type *) realloc (pointer, size * sizeof (type)); \
if (p) \
    pointer = p; \
else { \
    /* out of memory */ \
    free_rngmutex(conc); \
    conc->is_finished = false; \
    return NULL; /* XXX pthread_setcancelstate */ \
}

// Ends the evaluation of `concordance` (a Concordance*): unlocks and frees
// the line mutex, deletes the query stream and marks the concordance
// finished. Called at the end of eval_query_thread() and as its
// cancellation cleanup handler.
void free_rngmutex(void *concordance)
{
    Concordance *conc = static_cast <Concordance*> (concordance);
    mutex_trylock((mutex_t *) conc->rng_mutex);
    conc->unlock();
    mutex_destroy((mutex_t *) conc->rng_mutex);
    delete (mutex_t*) conc->rng_mutex;
    conc->rng_mutex = NULL;
    delete conc->query;
    conc->query = NULL;
    conc->is_finished = true;
}

void *evaluate_colloc (Concordance::set_collocation_data *data);

/* Fills result with sample-random values from the interval <add, add + max)
 * and heapifies result */
void generate_random (vector <ConcIndex> &result, ConcIndex add,
                      ConcIndex sample, ConcIndex max)
{
    unordered_map <ConcIndex,int> rand_map;
    rand_map.reserve (sample);
    for (ConcIndex i = 0; i < sample; i++) {
        ConcIndex randci = max * (rand() / float(RAND_MAX));
        bool inserted = false;
        unsigned oldsize = rand_map.size();
        rand_map[randci] = 0;
        if (rand_map.size() > oldsize)
            inserted = true;
        int off = 1, flip = 1;
        bool do_flip = true;
        while (!inserted) {// already present
            ConcIndex near_randci = randci + off * flip;
            if (near_randci < 0 || near_randci >= max) {
                flip = -flip;
                do_flip = false;
                near_randci = randci + off * flip;
            }
            if (do_flip)
                flip = -flip;
            oldsize = rand_map.size();
            rand_map[near_randci] = 0;
            if (rand_map.size() > oldsize)
                inserted = true;
            off++;
        }
    }
    result.reserve (sample);
    for (unordered_map <ConcIndex,int>::const_iterator it = rand_map.begin();
         it != rand_map.end(); ++it)
        result.push_back (add + it->first);
    make_heap (result.begin(), result.end(), greater <ConcIndex>());
}

// Thread function that evaluates the query of `concordance` (a
// Concordance*) into its lines. For each range of the query it appends a
// line, turns labels 1-99 into collocations (single positions) and the
// labels 100*n+i / -(100*n+i) of aligned corpus n into its CorpData, and
// grows the arrays in steps of 512 lines under the mutex. It stops after
// sample_size lines; for an online sample (0 < sample_size < full_size) it
// takes random hits from successive segments of the result; if full_size
// is -1, it then counts the remaining hits into full_size. Cancellation is
// possible only between lines. Returns NULL.
void *eval_query_thread (void *concordance) {
    int oldstate;
    thread_setcancelstate(PTHREAD_CANCEL_DISABLE, &oldstate);
    Concordance *conc = static_cast <Concordance*> (concordance);
    RangeStream *src = conc->query;
    conc->nestval = src->nesting();
    Position last = src->final();
    Position p;
    int seg_num = 0;
    bool compute_full_size = false;
    if (conc->full_size == -1)
        compute_full_size = true;
    bool sample_online = false;
    ConcIndex curr_seek = 0, rand_seg = 100000;
    if (conc->sample_size && conc->sample_size < conc->full_size)
        sample_online = true;
    vector <ConcIndex> rands;
    NumOfPos full_seg = rand_seg / float(conc->sample_size) * conc->full_size;
    while ((p = src->peek_beg()) < last) {
        // MACRO BEGIN, see man pthread_cleanup_push, section NOTES
        thread_cleanup_push (free_rngmutex, conc);
        thread_setcancelstate(PTHREAD_CANCEL_ENABLE, &oldstate);
        thread_testcancel();
        thread_setcancelstate(PTHREAD_CANCEL_DISABLE, &oldstate);
        if (sample_online) {
            if (rands.empty())
                generate_random (rands, full_seg * seg_num++,
                                 min (rand_seg, conc->sample_size - conc->used),
                                 min (full_seg, conc->full_size - curr_seek));
            while ((p = src->peek_beg()) < last && curr_seek++ < rands.front())
                src->next();
            pop_heap (rands.begin(), rands.end(), greater <ConcIndex>());
            rands.pop_back();
        }
        Labels lab;
        src->add_labels(lab);
        for (Labels::iterator labi = lab.upper_bound(99); labi != lab.end();
             labi++) {
            int al_num = labi->first / 100;
            Concordance::CorpData *cdata = NULL;
            for (unsigned c = 0; c < conc->aligned.size(); c++) {
                if (conc->aligned [c]->label == al_num) {
                    cdata = conc->aligned [c];
                    break;
                }
            }
            if (!cdata) {
                cdata = new Concordance::CorpData();
                cdata->corp = conc->corp->aligned [al_num - 1].corp;
                cdata->label = al_num;
                cdata->added_align = false;
                conc->aligned.push_back (cdata);
                REALLOC (ConcItem, cdata->rng, conc->allocated);
                for(int i = 0; i < conc->allocated; i++)
                    cdata->rng[i].beg = cdata->rng[i].end = Concordance::kwicnotdef;
            }
            if (int(cdata->colls.size()) < labi->first % 100) {
                cdata->colls.push_back (NULL);
                cdata->coll_count.push_back (0);
            }
        }
        Labels::iterator labc = lab.upper_bound (99);
        if (labc != lab.begin()) {
            labc--;
            if (labc->first > int(conc->colls.size())) {
                conc->lock();
                for (int i = conc->colls.size(); i < labc->first; i++) {
                    conc->colls.push_back (NULL);
                    REALLOC (collocitem, conc->colls[i], conc->allocated);
                    conc->coll_count.push_back (0);
                }
                conc->unlock();
            }
        }
        if (conc->used == conc->allocated) {
            size_t newsize = conc->used + 512;
            conc->lock();
            REALLOC (ConcItem, conc->rng, newsize);
            conc->allocated = newsize;
            for (int i = 0; i < int(conc->colls.size()); i++) {
                REALLOC (collocitem, conc->colls[i], newsize);
            }
            for (unsigned c = 0; c < conc->aligned.size(); c++) {
                Concordance::CorpData *cdata = conc->aligned [c];
                REALLOC (ConcItem, cdata->rng, newsize);
                for (unsigned i = 0; i < cdata->colls.size(); i++) {
                    REALLOC (collocitem, cdata->colls[i], newsize);
                }
            }
            conc->unlock();
        }
        conc->rng[conc->used].beg = p;
        if (conc->maxkwic)
            conc->rng[conc->used].end = min (p + conc->maxkwic, src->peek_end());
        else
            conc->rng[conc->used].end = src->peek_end();
        for (int i = 0; i < int(conc->colls.size()); i++) {
            collocitem &ci = conc->colls[i][conc->used];
            Labels::iterator labi = lab.find(i+1);
            if (labi == lab.end())
                ci.beg = ci.end = Concordance::cnotdef;
            else {
                ci.beg = labi->second - p;
                ci.end = ci.beg + 1;
                conc->coll_count[i]++;
            }
        }
        for (unsigned c = 0; c < conc->aligned.size(); c++) {
            Concordance::CorpData *cdata = conc->aligned [c];
            int lab_num = 100 * cdata->label;
            ConcItem &ci = cdata->rng [conc->used];
            Labels::iterator lab_beg = lab.find(lab_num);
            Labels::iterator lab_end = lab.find(-lab_num);
            if (lab_beg == lab.end()) {
                ci.beg = ci.end = Concordance::kwicnotdef;
            } else {
                ci.beg = lab_beg->second;
                if (lab_end == lab.end())
                    ci.end = ci.beg + 1;
                else
                    ci.end = lab_end->second;
            }
            for (unsigned i = 0; i < cdata->colls.size(); i++) {
                collocitem &ci = cdata->colls[i][conc->used];
                int coll_lab_num = lab_num + i;
                Labels::iterator lab_beg = lab.find(coll_lab_num);
                Labels::iterator lab_end = lab.find(-coll_lab_num);
                if (lab_beg == lab.end())
                    ci.beg = ci.end = Concordance::cnotdef;
                else {
                    ci.beg = lab_beg->second - p;
                    if (lab_end == lab.end())
                        ci.end = ci.beg + 1;
                    else
                        ci.end = lab_end->second;
                    cdata->coll_count[i]++;
                }
            }
        }
        conc->used++;
        src->next();
        thread_cleanup_pop (0); // MACRO END
        if (numeric_limits<ConcIndex>::max() == conc->used) {
            conc->sample_size = conc->used;
            compute_full_size = true;
        }
        if (conc->sample_size == conc->used) {
            if (compute_full_size) {
                conc->full_size = conc->used;
                while ((p = src->peek_beg()) < last) {
                    conc->full_size++;
                    src->next();
                }
            }
            break;
        }
    }
    thread_setcancelstate(PTHREAD_CANCEL_ENABLE, &oldstate);
    free_rngmutex(conc);
    return NULL;
}

// create empty concordance that should be set up by `load_from_*` methods
Concordance::Concordance (): rng (NULL), allocated (0), used (0), view (NULL),
    linegroup (NULL), query (NULL), is_finished (false), sample_size (0),
    full_size (0), label (0), added_align (false), corp(NULL), corp_size(0) {
    ;
}

// inccolln is kept for backward compatibility and ignored
Concordance::Concordance (Corpus *corp, RangeStream *q, int inccolln,
                          ConcIndex sample_size, NumOfPos full_size)
    : Concordance()
{
    this->load_from_rs(corp, q, sample_size, full_size);
}

Concordance::Concordance (Concordance &x)
    : view (NULL), linegroup (NULL), rng_mutex (NULL), thread_id (NULL),
      query (NULL), is_finished (x.finished()), sample_size (x.sample_size),
      full_size (x.full_size), label (x.label), added_align (x.added_align),
      maxkwic (x.maxkwic), corp (x.corp), corp_size (x.corp_size)
{
    x.sync();
    nestval = x.nestval;
    allocated = x.allocated;
    used = x.used;

    rng = (ConcItem *) malloc (x.size() * sizeof (ConcItem));
    if (!rng)
        throw bad_alloc();
    memcpy (rng, x.rng, x.size() * sizeof (ConcItem));
    if (x.view)
        view = new vector<ConcIndex> (x.view->begin(), x.view->end());
    if (x.linegroup)
        linegroup = new linegroup_t (x.linegroup->begin(),
                                     x.linegroup->end());
    if (!x.colls.empty()) {
        for (unsigned int i=0; i < x.colls.size(); i++) {
            coll_count.push_back (x.coll_count[i]);
            colls.push_back ((collocitem *)
                             malloc (x.size() * sizeof (collocitem)));
            if (!colls[i])
                throw bad_alloc();
            memcpy (colls[i], x.colls[i], x.size() * sizeof (collocitem));
        }
    }
}

void Concordance::load_from_rs(Corpus *corp, RangeStream *rs,
                 ConcIndex sample_size, NumOfPos full_size) {
    this->sample_size = sample_size;
    this->full_size = full_size;
    this->corp = corp;
    corp_size = corp->size();
    query = rs;
    if (!query)
        return;
    this->maxkwic = atoll (corp->get_conf("MAXKWIC").c_str());
    if (!sample_size)
        this->sample_size = corp->get_hardcut();
    thread_id = new thread_t;
    rng_mutex = new mutex_t;
    mutex_init((mutex_t *) rng_mutex, NULL);
    thread_create((thread_t *) thread_id, NULL, eval_query_thread, this);
}

Concordance* Concordance::copy() {
    return new Concordance(*this);
}

void Concordance::lock() {
    if (rng_mutex)
        mutex_lock((mutex_t *) rng_mutex);
}

void Concordance::unlock() {
    if (rng_mutex)
        mutex_unlock((mutex_t *) rng_mutex);
}

Concordance::~Concordance ()
{
    if (thread_id) {
        thread_cancel (* (thread_t *) thread_id);
        thread_join (* (thread_t *) thread_id, NULL);
        delete (thread_t*) thread_id;
    }
    if (rng_mutex) {
        mutex_destroy ((mutex_t *) rng_mutex);
        delete (mutex_t *) rng_mutex;
    }
    if (view)
        delete view;
    if (linegroup)
        delete linegroup;
    for (unsigned int i=0; i < colls.size(); i++)
        free (colls[i]);
    free (rng);
}

void Concordance::sync()
{
    if (thread_id) {
        thread_join (* (thread_t *) thread_id, NULL);
        delete (thread_t *) thread_id;
        thread_id = NULL;
    }
}

void Concordance::ensure_view ()
{
    if (!view) {
        view = new vector<ConcIndex>(size());
        for (ConcIndex i=0; i < size(); i++)
            (*view)[i] = i;
    }
}


//XXX void Concordance::ensure_compact ()
//        vyhazet -1

// Arguments of evaluate_colloc(): the collocation query, the collocation
// index (0-based), the concordance, the rank and the context window, see
// Concordance::set_collocation(). Owns and deletes the two contexts.
struct Concordance::set_collocation_data {
    string query;
    int collnum;
    Concordance *conc;
    context *leftctx, *rightctx;
    int rank;
    bool exclude_kwic;
    set_collocation_data (const string &q, int n, Concordance *c, int rn,
                          context *l, context *r, bool ek)
        : query (q), collnum (n), conc(c), leftctx (l), rightctx (r),
          rank (rn), exclude_kwic (ek) {}
    ~set_collocation_data() {delete leftctx; delete rightctx;}
};

// End of the current match of `src`, limited to MAXKWIC tokens.
#define PEEK_END (conc->maxkwic ? (min(src->peek_beg() + conc->maxkwic, src->peek_end())) : (src->peek_end()))

// Stores match [b, e) in `ci` as offsets from the KWIC beginning `cbeg` and
// increments *coll_count; if an offset exceeds 127 in absolute value,
// stores `def` (not defined) instead.
inline void set_ci (Position b, Position e, Position cbeg, int *coll_count,
                    collocitem *ci, int def) {
    Position beg = b - cbeg, end = e - cbeg;
    if (abs(beg) <= 127 && abs(end) <= 127) {
        ci->beg = beg;
        ci->end = end;
        (*coll_count)++;
    } else
        ci->beg = ci->end = def;
}

// Evaluates the collocation query of `data` and stores, as collocation
// data->collnum of data->conc, the match selected by data->rank within the
// context window of each line (see Concordance::set_collocation()). Deletes
// `data`. Returns NULL.
void *evaluate_colloc (Concordance::set_collocation_data *data)
{
    Concordance *conc = data->conc;
    RangeStream *src = eval_cqpquery (data->query.c_str(), conc->corp);
    src = new RSFindBack (src);
    collocitem *cis = (collocitem*) malloc (sizeof (collocitem) * conc->size());
    //XXX conc->nestval = src->nesting();
    int coll_count = 0;
    int cnotdef = Concordance::cnotdef;
    RangeStream *concrs = conc->RS();
    ConcIndex idx;
    for (idx=0; idx < conc->size() && !src->end(); idx++) {
        if (conc->beg_at (idx) == -1) {
            cis[idx].beg = cis[idx].end = Concordance::cnotdef;
            concrs->next();
            continue;
        }
        Position ctxbeg = data->leftctx->get (concrs);
        Position ctxend = data->rightctx->get (concrs) +1;
        concrs->next();
        src->find_beg (ctxbeg);
        int r = data->rank;
        if (r == 0) { // exact match
            Position b,e;
            while (b = src->peek_beg(), e = PEEK_END, b == ctxbeg && e < ctxend && !src->end())
                src->next();
            if (b == ctxbeg && e == ctxend && !src->end())
                set_ci (b, e, conc->beg_at(idx), &coll_count, cis+idx, cnotdef);
            else
                cis[idx].beg = cis[idx].end = cnotdef;
        } else if (r > 0) {
            // r-ty
            Position b,e;
            while ((b = src->peek_beg()) >= ctxbeg && 
                   (e = PEEK_END) <= ctxend && r && !src->end()) {
                if (!data->exclude_kwic
                    || (e <= conc->beg_at (idx) || b >= conc->end_at (idx)))
                    r--;
                if (r)
                    src->next();
            }
            e = PEEK_END;
            if (b >= ctxbeg && e <= ctxend && !r && !src->end())
                set_ci (b, e, conc->beg_at (idx), &coll_count, cis+idx, cnotdef);
            else
                cis[idx].beg = cis[idx].end = cnotdef;
        } else {
            // posledni
            r = -r;
            vector <pair<Position, Position> > buff;
            buff.reserve (r);
            Position b,e;
            while ((b = src->peek_beg()) >= ctxbeg && 
                   (e = PEEK_END) <= ctxend && int (buff.size()) < r && !src->end()) {
                if (!data->exclude_kwic
                    || (e <= conc->beg_at (idx) || b >= conc->end_at (idx)))
                    buff.push_back (make_pair(b,e));
                src->next();
            }
            while ((b = src->peek_beg()) >= ctxbeg && 
                   (e = PEEK_END) <= ctxend && !src->end()) {
                if (!data->exclude_kwic
                    || (e <= conc->beg_at (idx) || b >= conc->end_at (idx))) {
                    buff.erase (buff.begin());
                    buff.push_back (make_pair(b,e));
                }
                src->next();
            }
            
            if (int (buff.size()) == r && !src->end()) {
                set_ci (buff[0].first, buff[0].second, conc->beg_at (idx),
                        &coll_count, cis+idx, cnotdef);
            } else {
                cis[idx].beg = cis[idx].end = cnotdef;
            }
        }
    }
    if (idx < conc->size())
        memset(&cis[idx], cnotdef, sizeof(collocitem)*(conc->size()-idx));

    conc->colls [data->collnum] = cis;
    conc->coll_count [data->collnum] = coll_count;
    delete src;
    delete concrs;
    delete data;
    return NULL;
}

void Concordance::set_collocation (int collnum, const string &cquery, 
                                   const char *lctx, const char *rctx, 
                                   int rank, bool exclude_kwic)
{
    sync();
    while (colls.size() < unsigned (collnum)) {
        colls.push_back (NULL);
        coll_count.push_back (0);
    }
    if (colls [--collnum]) {
        free (colls [collnum]);
        colls [collnum] = NULL;
        coll_count [collnum] = 0;
    }
    //qeval = new pthread_t;
    //int err = pthread_create (qeval, NULL, evaluate_colloc, 
    evaluate_colloc (
         new set_collocation_data (cquery, collnum, this, rank,
                                   prepare_context (this->corp, lctx, true),
                                   prepare_context (this->corp, rctx, false),
                                   exclude_kwic));
}

void Concordance::get_aligned (std::vector<std::string> &corpnames)
{
    for (unsigned i = 0; i < aligned.size(); i++)
        if (!aligned [i]->added_align)
            corpnames.push_back (aligned [i]->corp->get_conffile());
    if (!added_align)
        corpnames.push_back (corp->get_conffile());
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
