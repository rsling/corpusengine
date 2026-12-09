// Copyright (c) 1999-2019  Pavel Rychly, Milos Jakubicek

// FastStreams that decode a compressed, ascending list of token positions
// from a bit stream (see bitio.hh), as stored per ID in the reverse index
// (.rev file, revidx.hh). The first position p is coded as p+1, each
// further one as the difference to its predecessor:
//   GolombPosStream     Golomb-coded differences
//   DeltaPosStream      Elias-delta-coded differences (the .rev format)
//   CollDeltaPosStream  delta-coded positions, each followed by the
//                       gamma-coded offset of a collocation, which is
//                       returned as label 1
// Each stream reads a given number of items and then returns `fin` (its
// final() value). The template parameter bitIterator is the iterator over
// the atoms of the bit stream, e.g. MapBinFile<uint64_t>::const_iterator.

#ifndef COMPSTREAM_HH
#define COMPSTREAM_HH

#include "fstream.hh"
#include "bitio.hh"

//-------------------- GolombPosStream<bitIterator> --------------------

// Stream of `count` positions coded as Golomb codes with parameter `b` of
// the position differences (the first position p as p+1).
template <class bitIterator>
class GolombPosStream: public FastStream {
protected:
    Position b_gol;
    bitIterator bits;
    read_bits <bitIterator&> rb;
    Position finval;
    NumOfPos rest;      // positions not yet decoded
    Position current;
    // Decodes the next position into `current`, or sets it to `finval`
    // when all positions have been read.
    void read_next () {
        if (rest > 0) {
            rest--;
            current += rb.golomb (b_gol);
        } else
            current = finval;
    }

public:
    // Reads `count` positions starting at the atom of `bi`; `fin` is the
    // final() value. Decodes the first position at once.
    GolombPosStream (bitIterator &bi, NumOfPos count, Position b, Position fin)
        : b_gol (b), rest (count), finval (fin), current (-1), 
          bits (bi), rb (bits) {read_next();}
    // FastStream interface; find() decodes sequentially.
    virtual Position peek () {return current;}
    virtual Position next () {
        Position ret = current;
        read_next();
        return ret;
    }
    virtual Position find (Position pos) {
        while (current < pos && current < finval)
            read_next();
        return current;
    }
    virtual NumOfPos rest_min () {return rest + (current!=finval);}
    virtual NumOfPos rest_max () {return rest + (current!=finval);}
    virtual Position final () {return finval;}
};


//-------------------- DeltaPosStream<bitIterator> --------------------

// Stream of `count` positions coded as Elias delta codes of the position
// differences (the first position p as p+1): the format of a position list
// in a .rev file. The bit reader works on the member copy `bits` of the
// iterator, so copies of the stream would share and break it.
template <class bitIterator>
class DeltaPosStream: public FastStream {
protected:
    bitIterator bits;
    read_bits <bitIterator&, typename std::iterator_traits
              <bitIterator>::value_type, Position> rb;
    Position finval;
    NumOfPos rest;      // positions not yet decoded
    Position current;
    // Decodes the next position into `current`, or sets it to `finval`
    // when all positions have been read.
    virtual void read_next () {
        if (rest > 0) {
            rest--;
            current += rb.delta();
        } else
            current = finval;
    }

public:
    // Reads `count` positions from the bit stream starting `skipbits` bits
    // into the atom of `bi`; `fin` is the final() value. Unless `dont_read`
    // is set (for subclasses that initialize more state first), decodes the
    // first position at once.
    DeltaPosStream (bitIterator bi, NumOfPos count, Position fin, int skipbits=0,
                    bool dont_read = false)
        : bits (bi), rb (bits, skipbits), finval (fin), rest (count), 
        current (-1)
        {if (!dont_read) read_next();}
    // FastStream interface; find() decodes sequentially.
    virtual Position peek () {return current;}
    virtual Position next () {
        Position ret = current;
        read_next();
        return ret;
    }
    virtual Position find (Position pos) {
        while (current < pos && current < finval)
            read_next();
        return current;
    }
    virtual NumOfPos rest_min () {return rest + (current!=finval);}
    virtual NumOfPos rest_max () {return rest + (current!=finval);}
    virtual Position final () {return finval;}
    // Tests whether both streams are at the same bit position.
    bool operator == (const DeltaPosStream &x) const {return rb == x.rb;}
};


//-------------------- CollDeltaPosStream<bitIterator> --------------------

// DeltaPosStream whose items carry a collocation position, as in .rev
// files built with collocations (mkdrev -c). Each item is delta(d+1), d
// being the difference to the previous position (d = p for the first
// position p), followed by gamma(z+1), where z codes the offset
// o = collocation position - position as 2o for o >= 0 and -2o+1 for
// o < 0. Positions may repeat with different collocations.
template <class bitIterator>
class CollDeltaPosStream: public DeltaPosStream<bitIterator> {
protected:
    Position current_coll;  // collocation position of the current item
    // Decodes the next position and its collocation, or sets the position
    // to `finval` at the end.
    virtual void read_next () {
        if (this->rest > 0) {
            this->rest--;
            this->current += this->rb.delta() -1;
            current_coll = this->rb.gamma() -1;
            if (current_coll % 2 == 1)
                current_coll = - current_coll;
            current_coll /= 2;
            current_coll += this->current;
        } else
            this->current = this->finval;
    }
public:
    // Parameters as for DeltaPosStream; decodes the first item at once.
    CollDeltaPosStream (bitIterator bi, NumOfPos count, Position fin, int skipbits=0)
        : DeltaPosStream<bitIterator>::DeltaPosStream (bi, count, fin, skipbits, true)
        {this->current=0; read_next();}
    // Sets label 1 to the collocation position of the current item.
    virtual void add_labels (Labels &lab) {lab[1] = current_coll;}
};


#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
