// Copyright (c) 1999-2008  Pavel Rychly

// Buffered sequential reading and writing of binary files of fixed-size
// items (in host byte order) through stdio: FromFile reads items like an
// input iterator, ToFile appends them. Both are used by the index
// building tools and for small auxiliary files (e.g. .rev.cnt64).

#ifndef FROMTOF_HH
#define FROMTOF_HH

#include <config.hh>
#include "excep.hh"
#include "seek.hh"
#include <iterator>

//-------------------- FromFile --------------------
// Input iterator over the Value items of a binary file, reading `buffsize`
// items per fread (4 KiB by default). Typical use:
//   for (FromFile<int> f (name); !f; ++f) use (*f);
// Note the finlib convention: `!f` is true while there is a current item.
// Read errors are not distinguished from the end of the file.
template <class Value, int buffsize=4096/sizeof(Value)>
class FromFile : public
#if defined __GNUC__ && __GNUC__ >= 3
    std::iterator<std::forward_iterator_tag,Value>
#else
    std::forward_iterator<Value, void>
#endif
{
    Value buff[buffsize];
    Value *curr;
    int rest;           // items from curr to the end of buff, curr included
    FILE *input;
    bool closeatend;
public:
    // Reads from the current position of the open file `in`. The caller
    // keeps ownership; on destruction the file is positioned back at the
    // current (not yet consumed) item.
    FromFile (FILE *in)
        : rest(0), input (in), closeatend(false) {++*this;}
    // Opens `filename` and reads its first items; the file is closed on
    // destruction. Throws FileAccessError if it cannot be opened.
    FromFile (const std::string & filename) 
        : rest(0), closeatend(true) {
        input = (fopen (filename.c_str(), "rb"));
        if (input == NULL)
            throw FileAccessError (filename, "FromFile: fopen");
        ++*this;
    }
    ~FromFile () {
        if (rest) 
            fseeko (input, -rest * (off_t) sizeof (Value), SEEK_CUR);
        if (closeatend) 
            fclose (input);
    }
    // Advances to the next item, reading the next block when the buffer is
    // used up.
    FromFile &operator++ ();
    // Returns the current item (valid only while `!f` is true).
    const Value& operator* () const {return *curr;}
    // Returns the current item and advances.
    Value get() {Value r = *curr; ++*this; return r;}
    // Returns true while there is a current item, false at the end.
    bool operator! () const {return  rest > 0;}
    // Moves to the item with index `pos` of the file.
    void seek (off_t pos) {
        fseeko (input, pos * sizeof(Value), SEEK_SET);
        rest = 0;
        ++*this;
    }
};

template <class Value, int buffsize>
FromFile<Value, buffsize> &FromFile<Value, buffsize>::operator++ ()
{
    if (rest <= 1) {
        rest = fread (&buff, sizeof (Value), buffsize, input);
        curr = buff;
    } else {
        curr++;
        rest--;
    }
    return *this;
}


//-------------------- ToFile --------------------
// Writer of Value items to a binary file, one fwrite per item (stdio
// buffers them). Usable as a function object: `out (x)` writes x. Write
// errors throw FileAccessError, also from the destructor when closing the
// file fails.
template <class Value>
class ToFile 
{
    FILE *output;
    bool closeatend;
    std::string filename;
public:
    // Writes to the open file `file`, which the caller closes.
    ToFile (FILE *file): output (file), closeatend (false) {}
    // Creates (truncates) `fname`, or appends to it if `append` is set; the
    // file is closed on destruction. Throws FileAccessError if it cannot
    // be opened.
    ToFile (const std::string &fname, bool append=false)
        : output (fopen (fname.c_str(), append ? "ab" : "wb")),
          closeatend(true), filename (fname)
    {
        if (output == NULL)
            throw FileAccessError (filename, "ToFile: fopen");
#if defined(__WIN32__) || defined(_WIN32)
        if (append)
            fseek (output, 0, SEEK_END);
#endif
    }
    ~ToFile () noexcept(false) {
        if (closeatend)
            if (fclose (output))
                throw FileAccessError (filename, "ToFile: fwrite");
    }
    // Writes one item.
    void put (Value x) {
        if (fwrite (&x, sizeof (Value), 1, output) != 1)
            throw FileAccessError (filename, "ToFile: fwrite");
    }
    void operator()(Value x) {put (x);}
    // Returns the current file offset in items.
    off_t tell() {return ftello (output) / sizeof (Value);}
    // Flushes the stdio buffer to the file.
    void flush() {
        if (fflush (output))
            throw FileAccessError (filename, "ToFile: fflush");
    }
    // Moves the write position back by `items` items, so that they are
    // overwritten by the next writes (the file is not truncated).
    void takeback (int items) {
        if (fseeko (output, -items * (off_t) sizeof (Value), SEEK_CUR))
            throw FileAccessError (filename, "ToFile: fseeko");
    }
};


#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
