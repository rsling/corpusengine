// Copyright (c) 1999-2019  Pavel Rychly, Milos Jakubicek

// Writers of reverse indexes (RevFileConsumer, CollRevFileConsumer and
// finish_rev_files(), declared in consumer.hh), read by delta_revidx in
// revidx.hh.
//
// The (ID, position) pairs given to a consumer are sorted in runs by
// SortedRuns and written by tempdeltarev to temporary files `<path>#0`,
// `<path>#1`, ...; finish_rev_files() merges them ID by ID into `<path>`.
//
// `.rev` starts with a version byte and "finDR". Then follows a bit stream
// in which the positions of each ID form a block starting at a byte
// boundary: the Elias delta code of the first position + 1, then the delta
// codes of the differences to the previous position. In a collocation
// reverse index every entry is the delta code of the difference + 1 (the
// first: position + 1), followed by the Elias gamma code of z + 1, where z
// encodes the offset d of the collocation position from the position as 2d
// (d >= 0) or 2|d| + 1 (d < 0).
//
// Version byte '\243' (temporary files; final files unless align is -1):
// the delta code of align + 1 follows the signature, and each block starts
// at a multiple of align bytes. `.rev.idx` holds a uint32 per ID, the
// block's offset divided by align; `.rev.cnt` a uint32 per ID, the number
// of positions, or 0 if the number does not fit, in which case `.rev.cnt64`
// holds an (int64 ID, int64 count) pair for it.
//
// Version byte '\250' (final files with align -1): `.rev.idx1` is a bit
// stream with one byte-aligned group per 64 IDs; per ID it holds the delta
// code of the block's byte offset in `.rev` (absolute for the first ID of a
// group, relative to the previous ID otherwise) and the gamma code of the
// number of positions + 1. `.rev.idx0` holds a uint32 per group, the byte
// offset of the group in `.rev.idx1`, and finally the number of IDs.
//
// All fixed-size integers are in host byte order.

#include <config.hh>
#include "consumer.hh"
#include "srtruns.hh"
#include "bitio.hh"
#include "bititer.hh"
#include "revidx.hh"
#include "fromtof.hh"
#include "util.hh"
#include <vector>
#include <limits>


using namespace std;

// Writes the signature of a .rev file: `version` and "finDR". Clears the
// next byte, where the bit stream starts, without advancing `ofb` past it.
static void write_signature (OutFileBits_tell &ofb, char version)
{
    static const char drevsignature[6] = "finDR";
    *ofb = version;
    ++ofb;
    for (const char *c=drevsignature; *c; c++, ++ofb)
        *ofb = *c;
    *ofb=0;
}


// An (ID, position) pair; the sort key of a reverse index.
typedef pair<int,Position> idpos;

// An (ID, position, collocation position) triple, ordered by ID, then
// position, then collocation position; the sort key of a collocation reverse
// index.
struct idposcoll {
    int first;
    Position second, coll;
    idposcoll ():
        first(0), second(0), coll(0) {}
    idposcoll (int f, Position s):
        first(f), second(s), coll(0) {}
    idposcoll (int f, Position s, Position c):
        first(f), second(s), coll(c) {}
    bool operator== (const idposcoll &x) const {
        return first == x.first && second == x.second && coll == x.coll;
    }
    bool operator< (const idposcoll &x) const {
        if (first < x.first)
            return true;
        else if (first > x.first)
            return false;
        else {
            if (second < x.second)
                return true;
            else if (second > x.second)
                return false;
            else
                return coll < x.coll;
        }
    }
};

// Returns the name of temporary file number `num`: "`base`#`num`".
static string numbered_name (const string &base, int num)
{
    char s[12];
    sprintf (s, "#%i", num);
    return base + s;
}

// Renames the reverse index files of the '\243' format (.rev, .rev.cnt,
// .rev.cnt64, .rev.idx) from base name `frombase` to `tobase`. Throws
// std::runtime_error if one of them cannot be renamed (e.g. is missing).
static void rename_rev_files (string frombase, string tobase)
{
    checked_rename((frombase + ".rev.cnt").c_str(), (tobase + ".rev.cnt").c_str());
    checked_rename((frombase + ".rev.cnt64").c_str(), (tobase + ".rev.cnt64").c_str());
    checked_rename((frombase + ".rev.idx").c_str(), (tobase + ".rev.idx").c_str());
    checked_rename((frombase + ".rev").c_str(),     (tobase + ".rev").c_str());
}

// Bit stream writer for the .rev and .rev.idx1 files.
typedef write_bits<OutFileBits_tell&,unsigned char, OutFileBits_tell&, 
                   Position> PosWriter;

// Output of SortedRuns: writes a sorted stream of idpos or idposcoll values
// to temporary reverse index files `<filebase>#N` in the '\243' format. A
// new file is started when the stream starts a new sorted run (the ID
// decreases, or the position decreases within an ID) and when a block offset
// would no longer fit in 32 bits. Consecutive duplicates are skipped in the
// idpos variant.
// Copies made with the copy constructor share the state of the original
// and do not own it; only the original (`origin`) finishes the last file and
// frees the state when destroyed.
template <typename Value>
class tempdeltarev {
    // State shared by an object and its copies.
    struct uniq_data {
        int filenum;            // number of files opened so far
        Value prev;             // last value written; ID -1 before the first
        ToFile<uint32_t> *cntf, *idxf;
        ToFile<int64_t> *cntf64;
        FILE *revf;
        OutFileBits_tell *fiter;
        PosWriter *crevs;
        int nextid;             // next ID without an index entry
        NumOfPos id_count;      // positions written for ID prev.first
        uniq_data () :filenum (0), prev (-1,0), cntf (NULL), idxf(NULL),
            cntf64(NULL), nextid (0), id_count (0) {}
    };
    uniq_data *data;
    const string filename;
    const int alignmult;
    bool origin;

    // Closes the current temporary file, if any, and opens the next one,
    // writing its header.
    void open_next ();
    // Finishes the block of the previous ID (stores its count), aligns the
    // bit stream and stores the offset as the start of the next block. With
    // `open_new`, then switches to a new temporary file if `newid` does not
    // exceed the previous ID or the offset does not fit in 32 bits. Finally
    // adds count 0 and the same offset for the IDs before `newid` that have
    // no positions.
    void write_id (int newid, bool open_new=true);

public:
    // Returns the number of temporary files written.
    int num_of_files() const {return data->filenum;}
    // Creates a non-owning copy sharing the state of `c`.
    tempdeltarev (tempdeltarev &c) 
        : data (c.data), filename (c.filename), alignmult (c.alignmult), 
          origin (false) {}
    // Opens the first temporary file `filebase`#0. With `append`, the
    // existing reverse index files `filebase`.rev* ('\243' format) are
    // first renamed to `filebase`#0, so that they are merged with the new
    // data, and writing starts with #1.
    //   align: block alignment in bytes (values < 1 mean 1)
    tempdeltarev (const char *filebase, int align, bool append=false)
        : data (new uniq_data), filename (filebase),
          alignmult (max(1, align)), origin (true)
    { 
        if (append) {
            rename_rev_files (filename, numbered_name (filename, 0));
            data->filenum++;
        }
        open_next(); 
    }
    ~tempdeltarev () {
        if (origin) {
            write_id (data->prev.first, false);
            delete data->crevs; delete data->fiter; delete data->cntf64;
            delete data->cntf; fclose (data->revf); delete data->idxf;
            delete data;
        }
    }
    // Writes the next value of the sorted stream.
    void operator() (Value x);
    // Called by SortedRuns at the start of a new run; does nothing, as runs
    // are detected from the values.
    void nextRun() {}
    // Pads the bit stream with zero bytes to the next multiple of the
    // alignment and returns the offset in units of the alignment.
    off_t get_curr_seek();
};

template <typename Value>
void tempdeltarev<Value>::open_next ()
{
    if (data->cntf) {
        delete data->crevs; delete data->fiter; delete data->cntf64;
        delete data->cntf; fclose (data->revf); delete data->idxf;
    }
    string s = numbered_name (filename, data->filenum);
    data->cntf = new ToFile<uint32_t>(s + ".rev.cnt");
    data->cntf64 = new ToFile<int64_t>(s + ".rev.cnt64");
    data->idxf = new ToFile<uint32_t>(s + ".rev.idx");
    data->revf = fopen ((s + ".rev").c_str(), "wb");
    data->filenum ++;
    data->fiter = new OutFileBits_tell (data->revf);
    data->crevs = new PosWriter (*data->fiter);
    write_signature (*data->fiter, '\243');
    data->crevs->delta (alignmult +1);
}

template <>
void tempdeltarev<idpos>::operator() (idpos x)
{
    if (data->prev.first != x.first || x.second < data->prev.second) {
        write_id (x.first);
        data->id_count = 1;
        data->crevs->delta (x.second +1);
    } else if (x.second != data->prev.second) {
        data->id_count++;
        data->crevs->delta (x.second - data->prev.second);
    }
    data->prev = x;
}

template <>
void tempdeltarev<idposcoll>::operator() (idposcoll x)
{
    if (data->prev.first != x.first || x.second < data->prev.second) {
        write_id (x.first);
        data->id_count = 1;
        data->crevs->delta (x.second +1);
    } else {
        data->id_count++;
        data->crevs->delta (x.second - data->prev.second +1);
    }
    int c = x.coll - x.second;
    c *= 2;
    if (c < 0)
        c = -c +1;
    data->crevs->gamma(c + 1);
    data->prev = x;
}

template<typename Value>
void tempdeltarev<Value>::write_id (int newid, bool open_new)
{
    if (data->prev.first != -1) {
        if (data->id_count > numeric_limits<uint32_t>::max()) {
            data->cntf64->put (data->prev.first);
            data->cntf64->put (data->id_count);
            data->cntf->put (0);
        } else {
            data->cntf->put (data->id_count);
        }
    }

    data->crevs->new_block();
    off_t seek = get_curr_seek();

    data->idxf->put (seek);
    if (open_new && (data->prev.first >= newid || seek > numeric_limits<uint32_t>::max())) {
        open_next();
        data->nextid = 0;
        data->crevs->new_block();
        seek = get_curr_seek();
        data->idxf->put (seek);
    }
    while (data->nextid++ < newid) {
        data->cntf->put (0);
        data->idxf->put (seek);
    }
}

template<typename Value>
off_t tempdeltarev<Value>::get_curr_seek()
{
    off_t seeko = data->fiter->tell();
    while (seeko % alignmult) {
        *++(*data->fiter) = 0;
        ++seeko;
    }
    return seeko / alignmult;
}

// Open temporary files being merged.
typedef vector<mfile_mfile_delta_revidx*> Revs;
typedef vector<mfile_mfile_delta_collrevidx*> CollRevs;

// With `open`, creates (truncates) the final files `outfilename`.rev,
// .rev.cnt, .rev.cnt64 and .rev.idx and keeps them open, so that the file
// descriptors they take remain available for writing the merged files while
// as many temporary files as possible are opened; otherwise closes them.
void revs_reservation (const string &outfilename, bool open) {
    static FILE *revf = NULL, *cntf = NULL, *cntf64 = NULL, *idxf = NULL;
    if (open) {
        revf = fopen ((outfilename + ".rev").c_str(), "wb");
        cntf = fopen ((outfilename + ".rev.cnt").c_str(), "wb");
        cntf64 = fopen ((outfilename + ".rev.cnt64").c_str(), "wb");
        idxf = fopen ((outfilename + ".rev.idx").c_str(), "wb");
    } else {
        fclose (revf);
        fclose (cntf);
        fclose (cntf64);
        fclose (idxf);
    }
}
// Reserve and release the file descriptors for the output files.
#define RESERVE_REVS(x) revs_reservation(x, true)
#define UNRESERVE_REVS(x) revs_reservation(x, false)

// Reads the next position from `s` and writes its difference to `lastpos`
// to `crevs`. A position not greater than `lastpos` (a duplicate) is skipped
// and `total` decremented. Updates `lastpos`.
inline void write_pos (FastStream *s, Position &lastpos, NumOfPos &total,
                       PosWriter &crevs)
{
    Position d = s->next();
    if (d > lastpos)
        crevs.delta (d - lastpos);
    else
        total--;
    lastpos = d;
}

// Like write_pos(), for a collocation reverse index: reads the next position
// and its collocation position (label 1) from `s` and writes both. Only an
// entry equal to the previous one in both positions is skipped. Updates
// `lastpos` and `lastcoll`.
inline void write_collpos (FastStream *s, Position &lastpos, Position &lastcoll,
                           NumOfPos &total, PosWriter &crevs)
{
    Labels lab;
    s->add_labels (lab);
    Position d = s->next();
    if (d > lastpos || lab[1] != lastcoll) {
        crevs.delta (d - lastpos +1);
        int c = lab[1] - d;
        c *= 2;
        if (c < 0)
            c = -c +1;
        crevs.gamma(c + 1);
    } else
        total--;
    lastpos = d;
    lastcoll = lab[1];
}

/*
 * Assumes that positions are sorted only within a single run,
 * not across all runs
 */

// without collocation

// Writes the positions of ID `id` from all temporary files in `inrevs` to
// `crevs`, merging them in position order. Files whose IDs are all done
// (maxid() <= id) are deleted and removed from `inrevs`.
// Returns the number of positions written.
static NumOfPos join_id_part_sort (int id, Revs &inrevs, PosWriter &crevs)
{
    vector<FastStream*> *fsv = new vector<FastStream*>(inrevs.size());
    NumOfPos total = 0;
    Position lastpos = -1;
    Revs::iterator f = inrevs.begin();
    int i = 0;
    while (f != inrevs.end()) {
        if ((*f)->maxid() <= id) {
            delete *f;
            f = inrevs.erase (f);
            fsv->pop_back();
            continue;
        }
        NumOfPos count = (*f)->count (id);
        if (count) {
            total += count;
            (*fsv)[i++] = (*f)->id2poss (id);
        } else
            fsv->pop_back();
        f++;
    }
    if (!fsv->size()) {
        delete fsv;
        return 0;
    }
    FastStream *fss;
    if (fsv->size() == 1) {
        fss = (*fsv)[0];
        delete fsv;
    } else {
        fss = new QOrVNode (fsv);
    }
    while (fss->peek() < fss->final())
        write_pos (fss, lastpos, total, crevs);
    delete fss;
    return total;
}

// with collocation

// Same as above, for collocation reverse indexes.
static NumOfPos join_id_part_sort (int id, CollRevs &inrevs, PosWriter &crevs)
{
    vector<FastStream*> *fsv = new vector<FastStream*>(inrevs.size());
    NumOfPos total = 0;
    Position lastpos = 0, lastcoll = -1;
    CollRevs::iterator f = inrevs.begin();
    int i = 0;
    while (f != inrevs.end()) {
        if ((*f)->maxid() <= id) {
            delete *f;
            f = inrevs.erase (f);
            fsv->pop_back();
            continue;
        }
        NumOfPos count = (*f)->count (id);
        if (count) {
            total += count;
            (*fsv)[i++] = (*f)->id2poss (id);
        } else
            fsv->pop_back();
        f++;
    }
    if (!fsv->size()) {
        delete fsv;
        return 0;
    }
    FastStream *fss;
    if (fsv->size() == 1) {
        fss = (*fsv)[0];
        delete fsv;
    } else {
        fss = new QOrVNode (fsv);
    }
    while (fss->peek() < fss->final())
        write_collpos (fss, lastpos, lastcoll, total, crevs);
    delete fss;
    return total;
}

/*
 * Assumes that positions are sorted within each run and across all runs, i.e.
 * all positions in run #i are smaller than all positions in runs #i+1,...,#n
 */

// without collocation

// Writes the positions of ID `id` from all temporary files in `inrevs` to
// `crevs`, file after file. Files whose IDs are all done (maxid() <= id) are
// deleted and removed from `inrevs`.
// Returns the number of positions written.
static NumOfPos join_id_total_sort (int id, Revs &inrevs, PosWriter &crevs)
{
    NumOfPos total = 0;
    Position lastpos = -1;
    Revs::iterator f=inrevs.begin();
    while (f != inrevs.end()) {
        if ((*f)->maxid() <= id) {
            delete *f;
            f = inrevs.erase (f);
            continue;
        }
        NumOfPos count = (*f)->count (id);
        total += count;

        FastStream *s = (*f)->id2poss (id);
        while (count--)
            write_pos (s, lastpos, total, crevs);
        delete s;
        f++;
    }
    return total;
}

// with collocation

// Same as above, for collocation reverse indexes.
static NumOfPos join_id_total_sort (int id, CollRevs &inrevs, PosWriter &crevs)
{
    NumOfPos total = 0;
    Position lastpos = 0, lastcoll = -1;
    CollRevs::iterator f=inrevs.begin();
    while (f != inrevs.end()) {
        if ((*f)->maxid() <= id) {
            delete *f;
            f = inrevs.erase (f);
            continue;
        }
        NumOfPos count = (*f)->count (id);
        total += count;

        FastStream *s = (*f)->id2poss (id);
        while (count--)
            write_collpos (s, lastpos, lastcoll, total, crevs);
        delete s;
        f++;
    }
    return total;
}

// Merges the temporary files `inrevs` into `outfilename`.rev, .rev.idx,
// .rev.cnt and .rev.cnt64 in the '\243' format and deletes the readers.
//   alignmult:        block alignment; raised so that all offsets divided by
//                     it fit in 31 bits (also when -1 is given)
//   partially_sorted: merge the positions of each ID across files
//                     (join_id_part_sort) instead of concatenating them
// The output has an entry with count 0 for one ID past the last one.
template <class RevClass>
static void joinrevfiles (vector<RevClass*> &inrevs, const string &outfilename,
                          int alignmult, bool partially_sorted)
{
    {
        // test file size of the result 
        long long totaldatasize = 0;
        for (typename vector<RevClass*>::iterator f=inrevs.begin();
             f != inrevs.end(); f++)
            totaldatasize += (*f)->data_size();
        if (totaldatasize > ((long long) alignmult) * 2147483647) {
            alignmult = totaldatasize / 2147483647 +1;
        }
    }
    FILE *revf = fopen ((outfilename + ".rev").c_str(), "wb");
    ToFile<uint32_t> cntf (outfilename + ".rev.cnt");
    ToFile<int64_t> cntf64 (outfilename + ".rev.cnt64");
    ToFile<uint32_t> idxf (outfilename + ".rev.idx");
    {
        //XXX musi tady byt vlozeny blok, aby se volal destruktor pred fclose
        OutFileBits_tell _xxx (revf);
        write_signature (_xxx, '\243');
        PosWriter crevs (_xxx);
        crevs.delta (alignmult +1);
        int id = 0;
        while (inrevs.size()) {
            crevs.new_block();
            off_t seeko = _xxx.tell();
            while (seeko % alignmult) {
                *++_xxx = 0;
                ++seeko;
            }
            idxf (seeko / alignmult);
            NumOfPos cnt;
            if (partially_sorted)
                cnt = join_id_part_sort (id, inrevs, crevs);
            else
                cnt = join_id_total_sort (id, inrevs, crevs);
            if (cnt > numeric_limits<uint32_t>::max()) {
                cntf64 (id);
                cntf64 (cnt);
                cntf (0);
            } else {
                cntf (cnt);
            }
            id++;
        }
        //XXX tady se vola destruktor _xxx
    }
    fclose (revf);
}

// Like joinrevfiles(), but writes `outfilename`.rev, .rev.idx0 and
// .rev.idx1 in the '\250' format and removes .rev.idx, .rev.cnt and
// .rev.cnt64.
template <class RevClass>
static void joinrevfiles_idx1 (vector<RevClass*> &inrevs,
                               const string &outfilename, bool partially_sorted)
{
    unlink ((outfilename + ".rev.idx").c_str()); // may have been reserved
    unlink ((outfilename + ".rev.cnt").c_str()); // may have been reserved
    unlink ((outfilename + ".rev.cnt64").c_str()); // may have been reserved
    FILE *revf = fopen ((outfilename + ".rev").c_str(), "wb");
    ToFile<uint32_t> idxf0 (outfilename + ".rev.idx0");
    FILE *idxf1 = fopen ((outfilename + ".rev.idx1").c_str(), "wb");
    int id = 0;
    {
        //XXX musi tady byt vlozeny blok, aby se volal destruktor pred fclose
        OutFileBits_tell rev_bits (revf);
        OutFileBits_tell idxf1_bits (idxf1);
        write_signature (rev_bits, '\250');
        PosWriter crevs (rev_bits);
        PosWriter cidxf1 (idxf1_bits);
        off_t curr_seek = 0;
        while (inrevs.size()) {
            crevs.new_block();
            off_t seeko = rev_bits.tell();
            if (id % 64 == 0) {
                cidxf1.new_block();
                idxf0.put (idxf1_bits.tell());
                cidxf1.delta (seeko);
            } else
                cidxf1.delta (seeko - curr_seek);
            curr_seek = seeko;
            NumOfPos cnt;
            if (partially_sorted)
                cnt = join_id_part_sort (id, inrevs, crevs);
            else
                cnt = join_id_total_sort (id, inrevs, crevs);
            cidxf1.gamma (cnt + 1);
            id++;
        }
        //XXX tady se vola destruktor rev_bits, idxf1_bits
    }
    idxf0.put (id - 1);
    fclose (revf);
    fclose (idxf1);
}


template <class RevClass>
void finish_rev_files (const string &outname, int num_of_files, int align,
                       bool part_sorted)
{
    if (num_of_files > 1 || align == -1) {
        // join parts
        vector<RevClass*> r;
        int from_num = 0;
        while (from_num < num_of_files) {
            RESERVE_REVS (outname);
            r.clear();
            if (from_num > 0) {
                r.push_back (new RevClass (numbered_name (outname, 0)));
            }
            bool finished = true;
            for (int i = from_num; i < num_of_files; i++) {
                try {
                    r.push_back (new RevClass (numbered_name (outname, i)));
                } catch (FileAccessError &e) {
                    if ((e.err == EMFILE || e.err == ENFILE)
                        && i > from_num + 1) {
                        errno = 0;
                        delete r.back();
                        r.erase (r.end() -1);
                        delete r.back();
                        r.erase (r.end() -1);
                        //cerr << "partial join " << from_num << '-' << i-2 << endl;
                        UNRESERVE_REVS (outname);
                        joinrevfiles<RevClass> (r, outname, align, part_sorted);
                        rename_rev_files (outname, numbered_name (outname, 0));
                        from_num = i -2;
                        finished = false;
                        break;
                    } else {
                        throw e;
                    }
                }
            }
            if (finished) break;
        }
        UNRESERVE_REVS (outname);
        if (align != -1)
            joinrevfiles<RevClass> (r, outname, align, part_sorted);
        else
            joinrevfiles_idx1<RevClass> (r, outname, part_sorted);
        if (getenv ("MANATEE_DEBUG") == NULL) {
            for (int i = 0; i < num_of_files; i++) {
                string s = numbered_name (outname, i);
                unlink ((s + ".rev").c_str());
                unlink ((s + ".rev.cnt").c_str());
                unlink ((s + ".rev.cnt64").c_str());
                unlink ((s + ".rev.idx").c_str());
            }
        }
    } else {
        // rename the only part
        rename_rev_files (numbered_name (outname, 0), outname);
    }
}

// CollRevFileConsumer implementation: sorts the triples with SortedRuns into
// temporary files written by tempdeltarev; the destructor merges them with
// finish_rev_files(). Owns the SortedRuns object, which owns the
// tempdeltarev.
class DeltaCollRevFileConsumer : public CollRevFileConsumer
{
    tempdeltarev<idposcoll> *oi;
    SortedRuns<tempdeltarev<idposcoll>, idposcoll> *drevcons;
    const string outname;
    const int alignmult;
    bool part_sorted;
public:
    // The parameters are those of RevFileConsumer::create().
    DeltaCollRevFileConsumer (const char *filename, int buff_size, int align,
                          bool append=false, bool part_sort=false)
        : oi (new tempdeltarev<idposcoll> (filename, align, append)),
          drevcons (new SortedRuns<tempdeltarev<idposcoll>, idposcoll> (oi, buff_size)),
          outname (filename), alignmult (align), part_sorted (part_sort)
    {}
    virtual ~DeltaCollRevFileConsumer() {
        drevcons->flush();
        int num_of_files = oi->num_of_files();
        delete drevcons;
        finish_rev_files<mfile_mfile_delta_collrevidx>
            (outname, num_of_files, alignmult, part_sorted);
    }
    virtual void put (int id, Position pos, Position coll) {
        (*drevcons) (idposcoll(id, pos, coll));
    }
};

CollRevFileConsumer*
CollRevFileConsumer::create (const string &path, int buff_size, int align,
                             bool append, bool part_sort)
{
    return new DeltaCollRevFileConsumer
           (path.c_str(), buff_size, align, append, part_sort);
}

// RevFileConsumer implementation; see DeltaCollRevFileConsumer.
class DeltaRevFileConsumer : public RevFileConsumer
{
    tempdeltarev<idpos> *oi;
    SortedRuns<tempdeltarev<idpos>, idpos> *drevcons;
    const string outname;
    const int alignmult;
    bool part_sorted;
public:
    // The parameters are those of RevFileConsumer::create().
    DeltaRevFileConsumer (const char *filename, int buff_size, int align,
                          bool append=false, bool part_sort=false)
        : oi (new tempdeltarev<idpos> (filename, align, append)),
          drevcons (new SortedRuns<tempdeltarev<idpos>, idpos> (oi, buff_size)),
          outname (filename), alignmult (align), part_sorted (part_sort)
    {}
    virtual ~DeltaRevFileConsumer() {
        drevcons->flush();
        int num_of_files = oi->num_of_files();
        delete drevcons;
        finish_rev_files<mfile_mfile_delta_revidx>
            (outname, num_of_files, alignmult, part_sorted);
    }
    virtual void put (int id, Position pos) {
        (*drevcons) (idpos(id, pos));
    }
};

RevFileConsumer* 
RevFileConsumer::create (const string &path, int buff_size, int align,
                         bool append, bool part_sort)
{
    return new DeltaRevFileConsumer
           (path.c_str(), buff_size, align, append, part_sort);
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
