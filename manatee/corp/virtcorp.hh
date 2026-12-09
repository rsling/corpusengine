//  Copyright (c) 2004-2020  Pavel Rychly, Milos Jakubicek

// Virtual corpora: corpora assembled from intervals of other corpora.
//
// A corpus whose configuration has the option VIRTUAL is virtual. The
// option names a definition file (manatee/doc/virtdef.txt) that lists, for
// each source corpus in turn ("=CORPUS" lines), the intervals FROM,TO of
// token positions to include; the virtual corpus is the concatenation of
// these intervals. A virtual corpus has its own lexicons and frequency
// files, made by mkvirt, with files that map the IDs of each source
// corpus (segment N) to the virtual IDs (ATTR.segN.nid) and back
// (ATTR.segN.oid); positions, texts and reverse indexes are those of the
// source corpora, translated on the fly. Structures of a virtual corpus
// are handled the same way, with structure numbers as positions
// (virtstruc.cc). The classes are implemented in virtcorp.cc.

#ifndef VIRTCORP_HH
#define VIRTCORP_HH

#include "fstream.hh"
#include "range.hh"
#include "binfile.hh"

class Corpus;
class PosAttr;
template <class NormClass=MapBinFile<int64_t>,
          class FreqClass=MapBinFile<uint32_t>,
          class FloatFreqClass=MapBinFile<float> >
class VirtualPosAttr;

// The definition of a virtual corpus: one segment per source corpus, each
// with the transitions that map its intervals to virtual positions. Owns
// the source corpora if created with `oc` true (setup_virtcorp).
class VirtualCorpus {
    bool ownes_corpora;
public:
    struct PosTrans {
        // transition from original positions to new positions,
        // the size of the included region is computed as a difference of
        // next newpos and current newpos (in the postrans array)
        Position orgpos;
        Position newpos;
        PosTrans (Position o, Position n) : orgpos(o), newpos(n){}
    };
    struct Segment {
        Corpus *corp = NULL;
        // last item in postrans indicates the end of the last
        // transition region and the start position of the next segment
        std::vector<PosTrans> postrans;
    };
    std::vector<Segment> segs;

    // Returns the number of virtual positions: the end of the last
    // transition of the last segment.
    virtual Position size() {return segs.back().postrans.back().newpos;}
    virtual ~VirtualCorpus();
    VirtualCorpus(bool oc = true) : ownes_corpora (oc){}
    // Combines streams of source positions, one per segment in `fsv`
    // (ownership is taken), into one stream of virtual positions, leaving
    // out positions outside the included intervals. `pa` gives final().
    FastStream *combine_poss (PosAttr *pa, std::vector<FastStream*> &fsv);
};

// Reads virtual corpus definition file `filename` and opens its source
// corpora; a corpus path starting with '.' is relative to the directory
// of `filename`. An interval end "$" means the end of the corpus; empty
// intervals, intervals before the first corpus line and malformed lines
// are reported on stderr and skipped, intervals beyond the corpus end are
// cut. Throws FileAccessError if the file cannot be opened. The caller
// owns the result.
VirtualCorpus* setup_virtcorp (const std::string &filename);
// Opens positional attribute `name` of virtual corpus `vc`, whose lexicon
// and ID mappings are stored under `path`.
//   locale, enc: of the values
//   ownedByCorpus: the source attributes belong to the source corpora and
//          are not freed with the virtual attribute
//   def:   value of every position of a source corpus that lacks the
//          attribute (the DEFAULTVALUE option)
//   doc:   the document structure, for the "docf" statistics of such a
//          default value
// Throws FileAccessError if a file is missing.
PosAttr* setup_virtposattr (VirtualCorpus *vc, const std::string &path,
                            const std::string &name, const std::string &locale,
                            const std::string &enc, bool ownedByCorpus=true,
                            const std::string &def="", const std::string &doc="");
// Returns the ranges of structure `name` in virtual corpus `vc`, combined
// from the structures of the source corpora (virtstruc.cc). Throws
// AttrNotFound if a source corpus lacks the structure.
ranges* setup_virtstructrng (VirtualCorpus *vc, const std::string &name);
// Returns the virtual corpus of the numbers of structure `name` in `vc`:
// its segments are the structures of the source corpora (owned by them)
// and its transitions map their structure numbers to virtual structure
// numbers (virtstruc.cc). The Structure of a virtual corpus uses it for
// its structure attributes.
VirtualCorpus* virtcorp2virtstruc (VirtualCorpus *vc, const std::string &name);

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
