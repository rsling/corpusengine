// Copyright (c) 1999-2019  Pavel Rychly, Milos Jakubicek

// Bit-level writing and reading of integer codes, the basis of the
// compressed .text (token stream) and .rev (reverse index) files of
// positional attributes. write_bits and read_bits are templates over an
// iterator of "atoms" (unsigned bytes or wider words): bits are filled into
// each atom from the least significant bit up, and atoms follow each other
// in iterator order. Byte streams written with unsigned char atoms can
// therefore be read with wider atoms (e.g. uint64_t) on little-endian
// hosts. Codes provided (all for positive integers x >= 1 unless noted):
//   unary(x)       x-1 zero bits followed by a one bit
//   binary_fix     a value 0 <= v < 2^len in exactly `len` bits
//   binary(x, b)   truncated binary code of x in 1..b
//   gamma(x)       Elias gamma: unary(n+1), then the n bits of x below its
//                  highest one bit, where n = floor(log2 x)
//   delta(x)       Elias delta: gamma(n+1), then the same n bits
//   golomb(x, b)   Golomb code: unary(quotient+1), then binary(rest+1, b)
// The coding functions do not check their preconditions; a value of 0 for
// gamma or delta produces garbage (asserted only with DEBUG).

#ifndef BITIO_HH
#define BITIO_HH

#include <config.hh>
#include <stdint.h>
#include <assert.h>

// Shift V left/right by N bits, giving 0 if N is not smaller than the bit
// width of V (a plain shift would be undefined then).
#define SHL(V,N) ((((long long) (sizeof(V) * 8)) <= (N)) ? (((void)(V)), 0) : ((V) << (N)))
#define SHR(V,N) ((((long long) (sizeof(V) * 8)) <= (N)) ? (((void)(V)), 0) : ((V) >> (N)))
// Number of bits in unsigned long long.
#define ULL_BITLENGTH (8 * sizeof (unsigned long long))

// Returns ceil(log2 x) for x >= 1, i.e. the number of bits needed for the
// values 0..x-1 (0 for x = 1).
template <class ValueType>
inline int_fast32_t ceilog_2 (ValueType x)
{
#ifdef DEBUG
    assert (x);
#endif
#ifdef HAVE___BUILTIN_CLZLL
    return (x > 1) ? (ULL_BITLENGTH - __builtin_clzll (x - 1)) : 0;
#else // assumes x > 0
    int_fast32_t v = 0;
    for (x--; x; v++)
        x >>= 1;
    return v;
#endif
}

// Returns floor(log2 x), the index of the highest one bit of x; -1 for
// x = 0.
template <class ValueType>
inline int_fast32_t floorlog_2 (ValueType x)
{
#ifdef DEBUG
    assert (x);
#endif
#ifdef HAVE___BUILTIN_CLZLL
    return x ? (ULL_BITLENGTH - 1 - __builtin_clzll (x)) : -1;
#else
    int_fast32_t v = -1;
    for (; x; v++)
        x >>= 1;
    return v;
#endif
}

/**
 * write_bits
 * AtomType and ValueType should be unsigned types
 */

// Bit writer: appends codes to a sequence of atoms.
//   Iterator:     output position of the current atom: a pointer, or an
//                 output iterator such as OutFileBits_tell& (a reference
//                 type makes the caller's iterator advance). `*mem` is the
//                 atom being filled and `++mem` moves to the next one, which
//                 for OutFileBits writes the finished byte to the file.
//   AtomType:     unsigned type of one atom
//   LoadIterator: source iterator type of load()
//   ValueType:    unsigned type of the encoded values
// The current atom is zeroed on construction and the next one whenever
// writing reaches it. The destructor advances past a partially filled
// atom, so a writer on a file must be destroyed before the file is closed.
template <class Iterator, class AtomType = unsigned char, 
          class LoadIterator = Iterator, class ValueType = unsigned int>
class write_bits
{
protected:
    Iterator mem;
    static const int_fast8_t atomsize = sizeof (AtomType) * 8;
    static const AtomType atommask = AtomType (~0ULL);
    
    int_fast8_t bits;        /* number of free bits in *mem */

    // Moves to a new zeroed atom if the current one is full.
    void next_atom ()
        {
            if (bits == 0) {
                *(++mem) = 0;
                bits = atomsize;
            }
        }
public:
    // Starts writing at the atom `memory` points to.
    write_bits (Iterator memory) : mem (memory), bits (atomsize) {*mem = 0;}
    ~write_bits () {if (bits < atomsize) ++mem;}

    /**
     * bitslen() returns number of bits occupied by data in the current
     * atom
     */
    int bitslen () const {return atomsize - bits;}

    // Appends `srcbits` bits taken from the atoms at `src` (low bits
    // first), e.g. to restore the partially written last atom of a file
    // that is being extended.
    void load (LoadIterator src, int_fast32_t srcbits)
        {
            if (bits == 0) {
                bits = srcbits % atomsize;
                for (; srcbits > 0; srcbits -= atomsize, ++mem, ++src)
                    *mem = *src;
            } else {
                while (srcbits > bits) {
                    *mem |= (((*src) << (atomsize - bits)) & atommask);
                    *(++mem) = SHR ((*src), bits);
                    srcbits -= atomsize;
                    ++src;
                }
                if (srcbits > 0) {
                    *mem |= (((*src) << (atomsize - bits)) & atommask);
                    bits -= srcbits;
                }
            }
        }
    // Writes one bit.
    void set_bit (bool x)
        {
            next_atom();
            bits--;
            if (x)
                *mem |= AtomType(1) << (atomsize - bits -1);
        }
    // Writes `val` >= 1 in unary code: val-1 zero bits and a one bit.
    void unary (ValueType val)
        {
            next_atom();
            if (val > (ValueType)bits) {
                val -= bits;
                *(++mem) = 0;
                while (val > (ValueType)atomsize) {
                    val -= atomsize;
                    *(++mem) = 0;
                }
                bits = atomsize;
            }
            bits -= val;
            *mem |= AtomType(1) << (atomsize - bits -1);
        }
    // Writes `x` in exactly `len` bits, low bits first; `x` must be smaller
    // than 2^len, otherwise its higher bits corrupt the following ones.
    void binary_fix (ValueType x, int_fast32_t len)
        {
            next_atom();
            *mem |= ((x << (atomsize - bits)) & atommask);
            len -= bits;
            x = SHR (x, bits);
            while (len > 0) {
                len -= atomsize;
                *(++mem) = x & atommask;
                x = SHR (x, atomsize);
            }
            bits = -len;
        }
    // Writes `x` in 1..b in truncated binary code: ceil(log2 b) - 1 bits
    // for the smallest values, ceil(log2 b) bits for the rest; nothing for
    // b = 1.
    void binary (ValueType x, ValueType b)
        {
            int_fast32_t len = ceilog_2 (b);
            ValueType thresh = (SHL(ValueType(1), len)) - b;
            len--;
            if (--x < thresh)
                binary_fix (x, len);
            else {
                x += thresh;
                binary_fix (x >> 1, len);
                set_bit (x & 1);
            }
        }
    // Writes `x` >= 1 in Elias gamma code (2 floor(log2 x) + 1 bits).
    void gamma (ValueType x)
        {
#ifdef DEBUG
    assert (x);
#endif
            int_fast32_t len = floorlog_2 (x);
            unary (len +1);
            binary_fix (x ^ (SHL(ValueType(1), len)), len);
        }
    // Writes `x` >= 1 in Elias delta code: the bit length of `x` in gamma
    // code, then the bits of `x` below its highest one bit.
    void delta (ValueType x)
        {
#ifdef DEBUG
    assert (x);
#endif
            int_fast32_t len = floorlog_2 (x);
            gamma (len +1);
            binary_fix (x ^ (SHL(ValueType(1), len)), len);
        }
    // Writes `x` >= 1 as x-1 with a minimum length of `minlen` bits: if
    // x-1 < 2^minlen, delta(1) followed by x-1 in `minlen` bits; otherwise
    // delta(n - minlen + 2) followed by the n bits of x-1 below its highest
    // one bit, where n = floor(log2(x-1)).
    void pdelta (ValueType x, int_fast32_t minlen)
        {
            int_fast32_t len = floorlog_2 (--x);
            if (len < minlen) {
                delta (1); // XXX here should probably be gamma?
                binary_fix (x, minlen);
            } else {
                delta (len - minlen +2); // XXX here should probably be gamma?
                binary_fix (x ^ (SHL(ValueType(1), len)), len);
            }
        }
    // Writes `x` >= 1 in Golomb code with parameter `b` >= 1: q = (x-1) / b
    // in unary as q+1, then (x-1) % b + 1 in truncated binary.
    void golomb (ValueType x, ValueType b)
        {
            x--;
            ValueType xdiv = x / b;
            x = x % b;
            unary (xdiv +1);
            binary (x +1, b);
        }
    // Like golomb(), but the quotient q+1 is written in gamma code instead
    // of unary.
    void golomb_log (ValueType x, ValueType b)
        {
            x--;
            ValueType xdiv = x / b;
            x = x % b;
            gamma (xdiv +1);
            binary (x +1, b);
        }
    // Pads the current atom with zero bits so that the next code starts at
    // an atom boundary; does nothing at a boundary.
    void new_block ()
        {
            if (bits < atomsize) {
                *(++mem) = 0;
                bits = atomsize;
            }
        }
            
};



// Bit reader: decodes the codes written by write_bits.
//   Iterator:  input position of the current atom: a pointer, an iterator
//              of a binary file class (binfile.hh) or a reference to one,
//              which then advances with the reader
//   AtomType:  unsigned type of one atom; must match the iterator's items
//   ValueType: unsigned type of the decoded values
// The reader keeps a copy of the current atom (`curr`, shifted so that the
// next unread bit is its lowest bit) and dereferences the iterator once
// per atom.
template <class Iterator, class AtomType = unsigned char,
          class ValueType = unsigned int>
class read_bits
{
protected:
    Iterator mem;
    int_fast32_t bits;  /* number of unread bits in curr */
    AtomType curr;

    static const int_fast32_t atomsize = sizeof (AtomType) * 8;
    static const AtomType atommask = AtomType (~0ULL);

    // Loads the next atom if the current one is used up.
    void next_atom ()
        {
            if (bits == 0) {
                curr = *(++mem);
                bits = atomsize;
            }
        }
public:
    // Starts reading `skipbits` bits after the beginning of the atom at
    // `memory` (whole atoms are skipped first); reads that atom at once.
    read_bits (Iterator memory, int_fast32_t skipbits=0)
        : mem (memory), bits (atomsize)
        {
            while (skipbits >= atomsize) {
                skipbits -= atomsize;
                ++mem;
            }
            curr = *mem;
            if (skipbits > 0) {
                bits -= skipbits;
                curr >>= skipbits;
            }
        }
    // Tests whether both readers are at the same bit position.
    bool operator== (const read_bits<Iterator,AtomType> &x) const
        {
            return mem == x.mem && bits == x.bits;
        }
    /**
     * bitslen() returns number of bits read so far from the current atom
     */
    int bitslen () const {return atomsize - bits;}
    // Reads one bit.
    bool get_bit ()
        {
            next_atom();
            bool x = curr & 1;
            curr >>= 1;
            bits--;
            return x;
        }
    // Reads a unary code (zero bits up to a one bit); returns the number of
    // bits read, i.e. a value >= 1.
    ValueType unary ()
        {
            ValueType x = 1;
            next_atom();
            if (! curr) {
                for (x += bits, ++mem; !(curr = *mem); ++mem)
                    x += atomsize;
                bits = atomsize;
            }
            // now assuming curr != 0
#ifdef HAVE___BUILTIN_CTZLL
            int_fast32_t trail_zeros = __builtin_ctzll (curr);
            bits -= trail_zeros + 1;
            curr >>= trail_zeros + 1;
            return x + trail_zeros;
#else
            while (! (curr & 1)) {
                bits--; x++;
                curr >>= 1;
            }
            bits--;
            curr >>= 1;
            return x;
#endif
        }
    // Reads a `len`-bit number, low bits first; 0 for len = 0.
    ValueType binary_fix (int_fast32_t len)
        {
            if (len == 0)
                return 0;
            ValueType x = 0;
            int_fast32_t shift = 0;
            next_atom();
            if (len > bits) {
                x = curr;
                ++mem;
                len -= bits;
                shift = bits;
                while (len > atomsize) {
                    len -= atomsize;
                    x |= SHL(ValueType(*mem), shift);
                    ++mem;
                    shift += atomsize;
                }
                bits = atomsize;
                curr = *mem;
            }
            x |= SHL(ValueType(curr & SHR(atommask,(atomsize - len))), shift);
            curr = SHR(curr, len);
            bits -= len;
            return x;
        }
    // Reads a truncated binary code for the range 1..b; returns 1 without
    // reading for b = 1.
    ValueType binary (ValueType b)
        {
            ValueType x = 0;
            if (b != 1) {
                int_fast32_t len = ceilog_2 (b);
                ValueType thresh = (SHL(ValueType(1), len)) - b;
                x = binary_fix (len -1);
                if (x >= thresh) {
                    x *= 2;
                    x += get_bit();
                    x -= thresh;
                }
                return x +1;
            } else
                return 1;
        }
    // Reads an Elias gamma code; returns a value >= 1.
    ValueType gamma ()
        {
            int_fast32_t len = unary() -1;
            return binary_fix (len) ^ (SHL(ValueType(1), len));
        }
    // Reads an Elias delta code; returns a value >= 1.
    ValueType delta ()
        {
            int_fast32_t len = gamma() -1;
            return binary_fix (len) ^ (SHL(ValueType(1), len));
        }
    // Reads a length g in gamma code, then returns a `minlen`-bit number if
    // g = 1, otherwise a (g + minlen - 2)-bit number XORed with 2^g.
    ValueType pdelta (int_fast32_t minlen)
        {
            int_fast32_t len = gamma();
            if (len == 1)
                return binary_fix (minlen);
            else
                return binary_fix (len + minlen -2) ^ (SHL(ValueType(1), len));
        }
    // Reads a Golomb code with parameter `b`; returns a value >= 1.
    ValueType golomb (ValueType b)
        {
            ValueType xdiv = unary() -1;
            return binary (b) + b * xdiv;
        }
    // Skips the unread bits of the current atom, so that reading continues
    // at the next atom boundary; does nothing if no bit of the current atom
    // has been read.
    void new_block ()
        {
            if (bits < atomsize) {
                curr = *(++mem);
                bits = atomsize;
            }
        }
};


#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
