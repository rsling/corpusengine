// Copyright (c) 2003-2017  Pavel Rychly, Milos Jakubicek

// Consumers that write the data files of an attribute while a corpus is
// compiled:
//
// - TextConsumer writes the attribute text (`<attr>.text` and its segment
//   index files), the sequence of attribute value IDs of all corpus positions
//   (or, for a structure attribute, of all structures); implemented in
//   consumer.cc, which also describes the formats.
// - RevFileConsumer and CollRevFileConsumer write the reverse index
//   (`<attr>.rev` and its index files), which lists the positions of each
//   ID; implemented in revcons.cc, which also describes the formats.
//
// Consumers are created with the static create() functions and must be
// deleted by the caller; the destructors complete the files.

#ifndef CONSUMER_HH
#define CONSUMER_HH

#include "fstream.hh"
#include "revidx.hh"
#include <string>

// Abstract writer of an attribute text: put() appends the ID of the value at
// the next corpus position. Deleting the consumer writes the final header and
// segment entries and closes the files; the destructor may throw.
class TextConsumer {
protected:
    TextConsumer() {}
public:
    virtual ~TextConsumer() noexcept (false) {}
    // Same as put().
    void operator() (int id) {this->put (id);}
    // Appends attribute value ID `id` as the value of the next position.
    virtual void put (int id) =0;
    // Returns the number of positions in the text, including those already
    // stored when appending.
    virtual Position curr_size() =0;
    // Storage format of the text (in brackets: the attribute TYPE values in
    // the corpus configuration file that select it):
    //   tdelta:     delta-coded IDs, 32-bit bit offsets in .text.seg; the
    //               .text file is limited to 512 MB (FD_FD, MD_MD, ...)
    //   tdeltabig:  delta-coded IDs, 32-bit byte offsets in .text.seg and
    //               bit offsets in .text.seg2 (FD_FBD)
    //   tint:       plain array of 32-bit IDs (MD_MI)
    //   tdeltagiga: delta-coded IDs, two-level index .text.seg/.text.off for
    //               texts of any size (FD_FGD, MD_MGD, NoMem)
    typedef enum {tdelta, tdeltabig, tint, tdeltagiga} TextType;
    // Returns the storage format given to create().
    virtual TextType get_type() {return type;}
    // Creates a consumer writing `path`.text in format `tt`.
    //   append: open existing files and continue after their last position
    // Returns the new consumer (owned by the caller), or NULL for an unknown
    // format. Throws FileAccessError if the .text file cannot be opened.
    static TextConsumer* create (TextType tt, const std::string &path, 
                                 bool append=false);
private:
    TextType type;
};


// Abstract writer of a reverse index: put() records that attribute value ID
// `id` occurs at position `pos`. The pairs may come in any order (but see
// `part_sort` in create()); they are sorted in memory in runs of at least
// `buff_size` pairs (replacement selection, see SortedRuns) and written to
// temporary files `<path>#N.rev*`, which the destructor merges into the
// final `<path>.rev*` files (see finish_rev_files()). Duplicate pairs are
// stored once.
class RevFileConsumer {
protected:
    RevFileConsumer() {}
public:
    virtual ~RevFileConsumer() {}
    // Same as put().
    void operator() (int id, Position pos) {this->put (id, pos);}
    // Records an occurrence of ID `id` at position `pos`.
    virtual void put (int id, Position pos) =0;

    // Creates a reverse index consumer writing `path`.rev and its index
    // files.
    //   buff_size: number of (ID, position) pairs sorted in memory at once
    //   align:     the positions of each ID start at a multiple of `align`
    //              bytes in .rev; .rev.idx stores these offsets divided by
    //              `align` in 32 bits (the merge raises `align` if needed);
    //              -1 writes the two-level index .rev.idx0/.rev.idx1 instead
    //              of .rev.idx and .rev.cnt
    //   append:    add to an existing reverse index
    //   part_sort: the positions of an ID need not be ascending across
    //              sorted runs (input not in position order), so the runs
    //              have to be merged position by position
    // Returns the new consumer, owned by the caller.
    static RevFileConsumer* create (const std::string &path, 
                                    int buff_size=1048576, int align=1,
                                    bool append=false, bool part_sort=false);
};


// Like RevFileConsumer, but each occurrence also carries a collocation
// position, which is stored with it in the reverse index and read back as
// label 1 (see CollDeltaPosStream). Pairs with equal ID and position but
// different collocation positions are all kept.
class CollRevFileConsumer {
protected:
    CollRevFileConsumer() {}
public:
    virtual ~CollRevFileConsumer() {}
    // Same as put().
    void operator() (int id, Position pos, Position coll) {this->put (id, pos, coll);}
    // Records an occurrence of ID `id` at position `pos` with collocation
    // position `coll`.
    virtual void put (int id, Position pos, Position coll) =0;

    // Creates a collocation reverse index consumer; the parameters are those
    // of RevFileConsumer::create().
    static CollRevFileConsumer* create (const std::string &path,
                                        int buff_size=1048576, int align=1,
                                        bool append=false, bool part_sort=false);
};

// Merges the temporary reverse index files `outname#0` ... `outname#N-1`
// written by a (Coll)RevFileConsumer into the final `outname`.rev files and
// deletes the temporary files (unless the environment variable MANATEE_DEBUG
// is set). A single temporary file is just renamed, unless `align` is -1.
//   RevClass:     reader class of the temporary files, one of the typedefs
//                 below
//   num_of_files: number of temporary files
//   align, part_sort: as in RevFileConsumer::create()
// If the process runs out of file descriptors while opening the temporary
// files, they are merged in several passes. Throws FileAccessError or
// std::runtime_error on file errors.
template <class RevClass>
void finish_rev_files (const std::string &outname, int num_of_files, 
                       int align, bool part_sort=false);

// Readers of the temporary reverse index files, used when merging them.
typedef delta_revidx<MapBinFile<uint8_t>,
                     MapBinFile<uint32_t> > mfile_mfile_delta_revidx;
typedef delta_revidx<MapBinFile<uint64_t>, // MUST NOT USE BinCachedFile because of Fast2Mem without add_labels
                     MapBinFile<uint32_t>,
                     CollDeltaPosStream> mfile_mfile_delta_collrevidx;

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
