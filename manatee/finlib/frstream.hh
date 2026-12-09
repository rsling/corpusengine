// Copyright (c) 1999-2013  Pavel Rychly, Milos Jakubicek

// RangeStream, the abstract interface of streams of ranges of token
// positions: structure instances (e.g. all <s> or <doc> ranges), CQL query
// results and concordances. It is the range counterpart of FastStream
// (fstream.hh), which streams single positions.

#ifndef FRSTREAM_HH
#define FRSTREAM_HH

#include "fstream.hh"


// Stream of ranges [beg, end) of token positions (end exclusive), normally
// ordered by their beginnings, with optional labels (numbered positions,
// as set by CQL `1:[...]`) attached to each range. When the stream is
// exhausted, peek_beg(), peek_end() and the find functions return
// final(). Streams built on other streams normally own and delete them.
class RangeStream {
protected:
    RangeStream () {}
public:
    virtual ~RangeStream () {}
    // Tests whether the stream is exhausted.
    virtual bool end() const {return peek_beg() >= final();}
    // Advances to the next range; returns false if there is none.
    virtual bool next() =0;
    // Returns the beginning of the current range.
    virtual Position peek_beg() const =0;
    // Returns the end (exclusive) of the current range.
    virtual Position peek_end() const =0;
    // Adds the labels of the current range to `lab` (label number ->
    // position).
    virtual void add_labels (Labels &lab) const =0;
    // Skips to the first range that begins at `pos` or later; returns its
    // beginning.
    virtual Position find_beg (Position pos) =0;
    // Skips to the first range that ends at `pos` or later; returns its
    // beginning.
    virtual Position find_end (Position pos) =0;
    // Return a lower and an upper bound of the number of remaining ranges.
    virtual NumOfPos rest_min() const =0;
    virtual NumOfPos rest_max() const =0;
    // Returns the end-of-stream value, a position beyond all ranges.
    virtual Position final() const =0;
    // Returns 0 if the ranges do not nest, a positive value if they may
    // (e.g. a nested structure).
    virtual int nesting() const =0;
    // Tests whether the stream stands for a query part that can match an
    // empty sequence of tokens (e.g. `[]{0,2}`), which matters when it is
    // concatenated with other parts.
    virtual bool epsilon() const =0;
};


#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
