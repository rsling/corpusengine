// Copyright (c) 1999-2016  Pavel Rychly, Milos Jakubicek

// Reader of the reverse index of a positional attribute: for each lexicon
// ID the ascending list of token positions where the value occurs. It
// yields the position streams from which CQL queries are evaluated
// (id2poss) and the frequencies of the values (count). Written by the
// RevFileConsumer of revcons.cc (mkdrev). The signature at the start of
// ATTR.rev ("finDR" after a version byte) tells one of two formats:
//   "\243finDR"  aligned index
//     .rev         signature, delta(alignmult+1), then the position list
//                  of each ID, starting at a multiple of alignmult bytes
//     .rev.idx     uint32 per ID: offset of its list in units of alignmult
//                  bytes
//     .rev.cnt     uint32 per ID: number of positions (0 if in .rev.cnt64)
//     .rev.cnt64   optional pairs of int64 (ID, count) for counts that do
//                  not fit into 32 bits
//   "\250finDR"  two-level index (mkdrev -l -1)
//     .rev         signature, then the position lists, each starting at a
//                  byte boundary
//     .rev.idx0    uint32 per block of 64 IDs: byte offset of the block in
//                  .rev.idx1; the last entry is the number of IDs
//     .rev.idx1    per block, starting at a byte boundary, for each ID the
//                  byte offset of its list in .rev in delta code (absolute
//                  for the first ID of the block, else the difference to
//                  the previous ID) and its count + 1 in gamma code
// A position list is delta(p+1) for the first position p and delta(d) for
// the difference d to each next one (DeltaPosStream in compstream.hh);
// indexes with collocations use CollDeltaPosStream instead. Codes are those
// of bitio.hh.

#ifndef REVIDX_HH
#define REVIDX_HH

#include <config.hh>
#include "compstream.hh"
#include "binfile.hh"
#include "bititer.hh"
#include "fsop.hh"
#include "fromtof.hh"
#include <string>
#include <vector>
#include <iterator>
#include <unordered_map>
#include <functional>

// Iterator over the frequencies of all IDs of an attribute in ID order.
struct FreqIter {
    // Returns the frequency of the next ID, or -1 after the last one.
    virtual int64_t next() = 0;
    virtual ~FreqIter() { };
};

// Reverse index of a positional attribute in either .rev format.
//   RevFileClass:   binary file class (binfile.hh) for .rev and .rev.idx1;
//                   its item type is the atom of the bit reader, e.g.
//                   uint64_t to decode in 64-bit words
//   IdxFileClass:   binary file class of uint32_t items for .rev.idx,
//                   .rev.cnt and .rev.idx0
//   RevStreamClass: stream template decoding one position list,
//                   DeltaPosStream or CollDeltaPosStream
// Of the index files, only those of the format found are opened; the
// others stay NULL.
template <class RevFileClass, class IdxFileClass=MapBinFile<uint32_t>,
          template <class X> class RevStreamClass=DeltaPosStream>
class delta_revidx
{
protected:
    RevFileClass crevf, *crdxf1;            // .rev, .rev.idx1
    IdxFileClass *crdxf, *crdxf0, *cntf;    // .rev.idx, .rev.idx0, .rev.cnt
    const Position maxpos_val;  // final() of the position streams
    int maxid_val;              // number of IDs
    int alignmult;
    std::unordered_map<int, NumOfPos> cnt_ovf;  // counts from .rev.cnt64
    // Size in bytes of one atom of RevFileClass.
    static const size_t isize = sizeof (typename std::iterator_traits
                         <typename RevFileClass::const_iterator>::value_type);
    // Bit reader for .rev.idx1.
    typedef read_bits<typename RevFileClass::const_iterator,
                      typename std::iterator_traits
                               <typename RevFileClass::const_iterator>::value_type,
                      uint64_t> idx1_bits;
    // Two-level format: looks up in .rev.idx0 and .rev.idx1 the byte offset
    // `seek` of the position list of `id` in .rev and its length `cnt`.
    inline void locate_seek_cnt (int id, NumOfPos &cnt, off_t &seek) {
        lldiv_t idx0_seg_off = lldiv (id, 64);
        off_t idx1_seek = (*crdxf0) [idx0_seg_off.quot];
        lldiv_t idx1_seg_off = lldiv (idx1_seek, isize);
        idx1_bits bits (crdxf1->at (idx1_seg_off.quot), idx1_seg_off.rem * 8);
        seek = 0;
        do {
            seek += bits.delta();
            cnt = bits.gamma() - 1;
        } while (idx0_seg_off.rem--);
    }
public:
    // Opens the reverse index FILENAME.rev* (FILENAME is the attribute path
    // without extension).
    //   mpos:  final() value of the position streams returned by id2poss,
    //          normally the corpus size
    //   align: alignment multiplier for an aligned index whose first
    //          .rev.idx entry is 0; otherwise it is read from .rev
    // Throws FileAccessError if an index file cannot be opened (a missing
    // .rev.cnt64 is fine) and std::runtime_error if the signature is
    // unknown.
    delta_revidx (const std::string &filename, Position mpos=maxPosition,
                  int align=1) 
        : crevf (filename + ".rev"), crdxf1 (NULL), crdxf (NULL), crdxf0 (NULL),
          cntf (NULL), maxpos_val (mpos), alignmult (align) {
        if (memcmp("\243finDR", (const char*) crevf.base, 6) == 0) {
            crdxf = new IdxFileClass (filename + ".rev.idx");
            try {
                cntf = new IdxFileClass (filename + ".rev.cnt");
            } catch (FileAccessError &e) {
                delete crdxf;
            }
            maxid_val = cntf->size();
            try {
                FromFile<int64_t> cnt64(filename + ".rev.cnt64");
                while (!cnt64) {
                    int64_t id = cnt64.get();
                    int64_t cnt = cnt64.get();
                    cnt_ovf[id] = cnt;
                }
            } catch (FileAccessError &e) {
                if (e.err != ENOENT) {
                    delete crdxf;
                    delete cntf;
                    throw;
                }
            }
            if ((*crdxf)[0] > 0) {
                // read alignmult
                 RevStreamClass<typename RevFileClass::const_iterator>
                     dps (crevf.at (6 / isize), 1, 1024, 6 % isize * 8);
                 alignmult = dps.next();
            }
        } else if (memcmp("\250finDR", (const char*) crevf.base, 6) == 0) {
            /* no alignmult, two-level indexing instead to find rev positions
             * for a particular ID:
             * idx0 -> fixed-length 32bit offset to a block of 64 ID-items in idx1
             * idx1 -> variable-length delta-gamma pairs
             *         delta:
             *              first ID-item in block is an absolute byte seek to .rev
             *              next 63 ID-items are differences to the previous item
             *         gamma:
             *              count of positions for this ID
             *
            */
            crdxf0 = new IdxFileClass (filename + ".rev.idx0");
            try {
                crdxf1 = new RevFileClass (filename + ".rev.idx1");
            } catch (FileAccessError &e) {
                delete crdxf0;
            }
            maxid_val = (*crdxf0)[crdxf0->size() - 1];
        } else {
            throw std::runtime_error(filename + ".rev: bad header");
        }
    }
    ~delta_revidx () {delete crdxf; delete crdxf0; delete crdxf1; delete cntf;}
    // Returns a new stream (owned by the caller) of the positions of `id`,
    // ending with maxpos(); an EmptyStream (whose final() is 0) if `id` is
    // out of range or does not occur. If RevFileClass buffers its reads,
    // lists shorter than its buffer are decoded into memory at once.
    FastStream *id2poss (int id) {
        if (id < 0 || id >= maxid_val)
            return new EmptyStream();
        NumOfPos c;
        off_t seek;
        if (crdxf) {
            if ((c = count(id)) <= 0)
                return new EmptyStream();
            seek = off_t((*crdxf) [id]) * off_t(alignmult);
        } else
            locate_seek_cnt (id, c, seek);
        FastStream *fs =
            new RevStreamClass<typename RevFileClass::const_iterator>
                (crevf.at (seek / isize), c, maxpos_val, seek % isize * 8);
        if (c < RevFileClass::buffsize)
            fs = new MemFastStream <Position> (fs, c);
        return fs;
    }
    // Returns the number of positions of `id` (its corpus frequency); 0 if
    // `id` is out of range.
    NumOfPos count (int id) {
        if (id < 0 || id >= maxid_val)
            return 0;
        if (crdxf) {
            std::unordered_map<int, NumOfPos>::const_iterator it = cnt_ovf.find(id);
            if (it != cnt_ovf.end())
                return it->second;
            return (*cntf)[id];
        } else {
            NumOfPos c;
            off_t seek;
            locate_seek_cnt (id, c, seek);
            return c;
        }
    }
    // Return the number of IDs (one more than the greatest ID).
    int id_range() {return maxid();}
    int maxid () {return maxid_val;}
    // Returns the size of .rev in atoms of RevFileClass.
    off_t data_size () const {return crevf.size();}
    // Returns the final() value of the position streams.
    Position maxpos() const {return maxpos_val;}

    // FreqIter for the two-level format: decodes .rev.idx1 sequentially,
    // moving to each block of 64 IDs through .rev.idx0.
    class RevFreqIterNew : public FreqIter {
        delta_revidx *rev;
        int id;
        idx1_bits bits;
        int rem_items;  // IDs left in the current block
    public:
        RevFreqIterNew (delta_revidx *rev) : rev (rev), id (0), bits (rev->crdxf1->at(0), 0), rem_items (0) { };
        virtual int64_t next() {
            if (id >= rev->maxid ()) return -1;
            if (rem_items == 0) {
                lldiv_t idx0_seg_off = lldiv (id, 64);
                off_t idx1_seek = (*(rev->crdxf0)) [idx0_seg_off.quot];
                lldiv_t idx1_seg_off = lldiv (idx1_seek, isize);
                bits.~idx1_bits();
                new(&bits) idx1_bits (rev->crdxf1->at (idx1_seg_off.quot), idx1_seg_off.rem * 8);
                rem_items = 64;
            }
            rem_items -= 1;
            id += 1;
            bits.delta();
            return bits.gamma() - 1;
        };
    };

    // FreqIter for the aligned format, calling count() for each ID.
    class RevFreqIterOld : public FreqIter {
        delta_revidx *rev;
        int id;
    public:
        RevFreqIterOld (delta_revidx *rev) : rev (rev), id (0) { };
        virtual int64_t next() { if (id >= rev->maxid ()) return -1; return rev->count (id++); };
    };

    // Returns a new iterator (owned by the caller, valid while this index
    // lives) over the frequencies of all IDs in ID order.
    FreqIter* iter_freqs() {
        if (crdxf) return new RevFreqIterOld(this);
        else return new RevFreqIterNew(this);
    }
};

// Instantiations with all files mapped and .rev decoded in 64-bit atoms;
// map_delta_revidx and map_map_delta_revidx are the same type.
// map_colldelta_revidx reads indexes with collocations.
typedef delta_revidx<MapBinFile<uint64_t> > map_delta_revidx;
typedef delta_revidx<MapBinFile<uint64_t>,
                     MapBinFile<uint32_t> > map_map_delta_revidx;
typedef delta_revidx<MapBinFile<uint64_t>,MapBinFile<uint32_t>,
                     CollDeltaPosStream> map_colldelta_revidx;

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
