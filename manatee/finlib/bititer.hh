// Copyright (c) 1999-2007  Pavel Rychly

// Byte iterators over stdio files and memory for the bit coders in
// bitio.hh: OutFileBits / OutFileBits_tell let write_bits write a bit
// stream to a FILE byte by byte, InFileBits reads one, and SafeInBits
// iterates over atoms in memory through a copy of the current atom.

#ifndef BITITER_HH
#define BITITER_HH

#include "seek.hh"
#include <iterator>


// Output iterator writing bytes to a FILE: `*it` is the byte being
// assembled and `++it` writes it with putc. Write errors are not checked.
// Closes the file on destruction only if it opened it itself.
class OutFileBits
{
protected:
    FILE *file;
    unsigned char curr;
    bool end_close;
public:
    // Writes to the open file `infile`, which the caller closes.
    OutFileBits (FILE *infile) : file (infile), end_close (false) {}
    // Creates (truncates) the file `name`; the result of fopen is not
    // checked.
    OutFileBits (const char *name)
	:file (fopen (name, "wb")), end_close (true) {}
    ~OutFileBits () {if (end_close) fclose (file);}
    unsigned char& operator* () {return curr;}
    OutFileBits& operator++() {putc (curr, file); return *this;}
};

// OutFileBits that also counts the file offset, so that writers can record
// where in the file a code starts (e.g. the offset of a position list in a
// .rev file).
class OutFileBits_tell: public OutFileBits
{
protected:
    off_t filetell;
public:
    OutFileBits_tell (FILE *infile)
	: OutFileBits (infile), filetell (ftello (file)) {}
    OutFileBits_tell (const char *name)
	: OutFileBits (name), filetell (ftello (file)) {}
    OutFileBits_tell& operator++() {
	OutFileBits::operator++(); filetell++; return *this;
    }
    // Returns the file offset of the byte being assembled (`*it`): the
    // offset at construction plus the number of bytes written since.
    off_t tell() {return filetell;}
};


// Input iterator reading bytes from a FILE: `*it` is the current byte and
// `++it` reads the next one. Closes the file on destruction only if it
// opened it itself.
class InFileBits
{
protected:
    FILE *file;
    unsigned char curr;
    bool end_close;
public:
    // Reads from the open file `infile`; reads the first byte at once.
    InFileBits (FILE *infile)
	: file (infile), end_close (false)
	{curr = getc (file);}
    // Opens the file `name`; the result of fopen is not checked.
    InFileBits (const char *name)
	: file (fopen (name, "rb")), end_close (true)
	{curr = getc (file);}
    ~InFileBits () {if (end_close) fclose (file);}
    unsigned char operator* () {return curr;}
    InFileBits& operator++() {curr = getc (file); return *this;}
    // Tests whether a read has hit the end of the file.
    bool eof() {return feof(file);}
};


// Input iterator over AtomType items in memory that returns a reference to
// a copy of the current item, so writing through `*it` leaves the memory
// unchanged.
template <class AtomType>
class SafeInBits
{
protected:
    AtomType *mem;
    AtomType curr;
public:
    SafeInBits (AtomType *init)
	: mem (init), curr (*init) {}
    AtomType& operator* () {return curr;}
    SafeInBits& operator++() {curr = *(++mem); return *this;}
    int operator== (const SafeInBits<AtomType> &x) const 
	{return mem == x.mem;}
};

// SafeInBits over bytes.
typedef SafeInBits<unsigned char> SafeBytes;


#endif
