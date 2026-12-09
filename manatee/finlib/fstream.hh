// Copyright (c) 1999-2011  Pavel Rychly, Milos Jakubicek

// Basic types for token positions and the FastStream interface.
//
// Position is a token position in a corpus (signed 64 bit), NumOfPos a count
// of positions, Labels the label positions attached to a hit. FastStream is
// the abstract, lazily evaluated stream of ascending positions on which query
// evaluation is built: reverse index lookups return FastStreams, and the
// query operations in fsop.hh (implemented in fstream.cc) combine them.

#ifndef FSTREAM_HH
#define FSTREAM_HH

#include <config.hh>
#include <map>
#include <climits>

typedef long long int Position; // must be signed
typedef Position NumOfPos;
// Positions of labelled tokens of a hit, keyed by label number (e.g. the
// CQL label 1 in `1:[]`).
typedef std::map<int,Position> Labels;
// Parses a decimal string into a Position.
#define STR2NUMPOS(s) atoll(s)
// Position greater than any corpus position; the default end marker of
// streams that have no natural end.
const Position maxPosition = 1000000000000000ll;

// Abstract stream of token positions in ascending order. Each stream has an
// end marker, final(), which is greater than every position it yields; once
// the stream is exhausted, peek() returns a value >= final(). A stream only
// moves forward. Operation nodes that take other streams as sources own them
// and delete them in their destructors.
class FastStream {
protected:
    FastStream() {}
public:
    virtual ~FastStream() {}
    // Adds the labels of the current position (as returned by peek()) to
    // `lab`. The default implementation adds none.
    virtual void add_labels (Labels &lab) {};
    // Returns the current position without advancing.
    virtual Position peek() = 0;
    // Returns the current position and advances to the next one.
    virtual Position next() = 0;
    // Advances to the first position >= `pos` (never backwards) and returns
    // it, or a value >= final() if there is none.
    virtual Position find (Position pos) = 0;
    // Returns a lower bound of the number of remaining positions.
    virtual NumOfPos rest_min() = 0;
    // Returns an upper bound of the number of remaining positions.
    virtual NumOfPos rest_max() = 0;
    // Returns the end marker of the stream.
    virtual Position final() = 0;
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
