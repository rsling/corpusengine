// Copyright (c) 1999-2011  Pavel Rychly, Milos Jakubicek

// The ranges interface: the ranges (begin and end positions) of the
// instances of a structure, or of the parts of a subcorpus, numbered from 0
// in order of their begin positions. create_ranges() opens a range file;
// range.cc implements the interface and describes the file format.

#ifndef RANGE_HH
#define RANGE_HH

#include "frstream.hh"
#include "fstream.hh"
#include <string>


// Abstract list of ranges. A range [beg, end) covers the positions beg to
// end - 1; an empty range (beg == end) marks an empty structure. A range may
// be nested in a preceding one (a structure inside another instance of the
// same structure); nested ranges follow the range that contains them.
class ranges {
public:
    ranges () {};
    virtual ~ranges() {};
    // Returns the number of ranges.
    virtual NumOfPos size () = 0;
    // Returns the begin position of range `idx`.
    virtual Position beg_at (NumOfPos idx) = 0;
    // Returns the end position (exclusive) of range `idx`.
    virtual Position end_at (NumOfPos idx) = 0;
    // Returns the number of the range containing position `pos`, the
    // innermost one if ranges are nested. If no range contains `pos`, returns
    // an empty range at `pos` + 1 or at `pos`, if there is one, else -1.
    virtual NumOfPos num_at_pos (Position pos) = 0;
    // Returns the number of the first range that ends after `pos` (the
    // outermost range containing `pos`, or the next range after it), or
    // size() if there is none.
    virtual NumOfPos num_next_pos (Position pos) = 0;
    // Returns a stream of all ranges, owned by the caller.
    virtual RangeStream *whole() = 0;
    // Returns a stream of the ranges whose numbers `p` yields (in ascending
    // order), owned by the caller; the stream takes ownership of `p`.
    virtual RangeStream *part(FastStream *p) = 0;
    // Returns 1 if range `idx` is nested in a preceding range, otherwise 0.
    virtual int nesting_at (NumOfPos idx) = 0;
};

// Opens the range file `path` (e.g. `<corpus dir>/doc.rng` or a subcorpus
// file). `type` is the TYPE of the structure: "file64" and "map64" select
// 64-bit records, anything else 32-bit ones; the file is memory-mapped in
// all cases. Returns a new object owned by the caller; throws
// FileAccessError if the file cannot be opened.
ranges* create_ranges(const std::string &path, const std::string &type);


#endif
