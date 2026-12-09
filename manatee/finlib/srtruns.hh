// Copyright (c) 1999-2010 Pavel Rychly

// Heap-based helpers for external sorting and top-N selection:
//   add_to_heap       sift-down step of a binary min-heap in an array
//   make_sorted_runs  replacement selection: turns an input sequence into
//                     sorted runs of about twice the buffer size
//   SortedRuns        the same as a push-style consumer that signals the
//                     start of each new run to its output
//   StoreTopItems     keeps the N greatest items seen in a given array
//   TopItems          StoreTopItems that outputs them in descending order
// The index builders use sorted runs to sort more data than fits in
// memory: each run is written to a temporary file and the files are merged
// afterwards. Items need operator< and, for the run builders, operator==.

#ifndef SRTRUNS_HH
#define SRTRUNS_HH

#include "excep.hh"
#include <algorithm>


// -------------------- make_sorted_runs --------------------
// Stores `value` at index `holeIndex` of the min-heap in [first, first+len)
// and moves it down (children of i are 2i+1 and 2i+2) until no child is
// smaller. The subtrees below `holeIndex` must already be heaps; filling an
// array from its end with this function builds a heap bottom-up.
template <class RandomAccessIterator, class Distance, class T>
void add_to_heap (RandomAccessIterator first, Distance holeIndex,
                  Distance len, T value)
{
    Distance child = 2 * holeIndex + 2;
    while (child <= len) {
        if ((child == len) || (*(first + (child - 1)) < *(first + child)))
            child--;
        if (value < *(first + child)) 
            break;
        *(first + holeIndex) = *(first + child);
        holeIndex = child;
        child = 2 * child + 2;
    }
    *(first + holeIndex) = value;
};



// Implementation of make_sorted_runs; the unused last argument only
// carries the item type T.
template <class InputIterator, class F, class T>
void make_sorted_runs_aux (InputIterator in, F out, const int buf_size, T*) 
{
    T *buf = new T[buf_size];
    if (!buf)
        throw MemoryAllocationError ("make_sorted_runs");
    int insert, next = buf_size;

    for (insert = buf_size -1; !in && insert >= 0; ++in, --insert) {
        add_to_heap (buf, insert, buf_size, *in);
    }
    while (!in) {
        out (*buf);
        if (*buf == *in || *buf < *in)
            add_to_heap (buf, 0, next, *in);
        else {
            if (--next == 0) {
                // next run
                next = buf_size;
                add_to_heap (buf, 0, buf_size, *in);
            } else {
                add_to_heap (buf, 0, next, buf[next]);
                add_to_heap (buf, next, buf_size, *in);
            }
        }
        ++in;
    }
    std::sort (buf + insert +1, buf + buf_size);
    //for_each<T*, F&> (buf + insert +1, buf + buf_size, out);
    std::for_each (buf + insert +1, buf + buf_size, out);
    delete[] buf;
}

// Reads all items of `in` and passes them to `out` (called as out(item))
// as a sequence of ascending runs, using replacement selection with a heap
// of `buf_size` items. Runs are not marked: a new run starts where an item
// is smaller than its predecessor.
//   in:  input iterator following the finlib convention that `!in` is true
//        while there is a current item (e.g. FromFile)
//   out: function object receiving the items
template <class InputIterator, class F>
inline void make_sorted_runs (InputIterator in, F out, const int buf_size) 
{
    make_sorted_runs_aux<InputIterator, F, 
        typename std::iterator_traits<InputIterator>::value_type> 
        (in, out, buf_size, 0);
}

// Push-style replacement selection: items given to put() are passed to
// `out` in ascending runs of about 2 * `bs` items, and out->nextRun() is
// called before each run after the first.
//   TmpFile: output type with operator()(T) and nextRun()
//   T:       item type
// The buffer holds a min-heap of the current run in [0, next) and the
// items for the next run in [next, buf_size); while it is being filled,
// the items are in [insert+1, buf_size). Owns `out` and deletes it after
// the final flush in the destructor. Not copyable.
template <class TmpFile, class T>
class SortedRuns
{
    int buf_size;
    T *buf;
    int insert, next;
    TmpFile *out;
private:
    SortedRuns (SortedRuns &x) {}
public:
    // Takes ownership of `tf`; `bs` is the buffer size in items.
    SortedRuns (TmpFile *tf, int bs)
        : buf_size (bs), buf (new T [buf_size]), 
          insert (buf_size -1), next (buf_size), out (tf)
    {}
    ~SortedRuns() {
        flush();
        delete[] buf;
        delete out;
    }
    // Writes all buffered items to `out` in ascending order (as a new run
    // if items for the next run are waiting) and empties the buffer.
    void flush() {
        if (next != buf_size)
            out->nextRun();
        std::sort (buf + insert +1, buf + buf_size);
        for (T *i=buf + insert +1; i < buf + buf_size; i++)
            (*out)(*i);
        insert = buf_size -1;
        next = buf_size;
    }
    void operator() (T x) {this->put (x);}
    // Adds an item; once the buffer is full, each call outputs the
    // smallest item of the current run.
    void put (T x) {
        if (insert >= 0) {
            // filling phase
            add_to_heap (buf, insert--, buf_size, x);
        } else {
            // sorting phase
            (*out) (*buf);
            if (*buf == x || *buf < x)
                add_to_heap (buf, 0, next, x);
            else {
                if (--next == 0) {
                    out->nextRun();
                    next = buf_size;
                    add_to_heap (buf, 0, buf_size, x);
                } else {
                    add_to_heap (buf, 0, next, buf[next]);
                    add_to_heap (buf, next, buf_size, x);
                }
            }
        }
    }
};


// Keeps the `maxitems` greatest items passed to put() in a min-heap in the
// caller's array `storage` (not owned, at least `maxitems` items long).
// begin() and end() delimit the kept items, in heap order, not sorted.
// `maxitems` must be positive. Not copyable.
template <class T>
class StoreTopItems
{
    int buf_size;
    T *buf;
    int insert, next;
private:
    StoreTopItems (StoreTopItems &x) {}
public:
    StoreTopItems (int maxitems, T *storage)
        : buf_size (maxitems), buf (storage), 
          insert (buf_size -1), next (buf_size)
    {}
    void operator() (T x) {this->put (x);}
    // Offers an item: it is kept while the buffer is not full, later only
    // if it is greater than the smallest kept item, which it replaces.
    void put (T x) {
        if (insert >= 0) {
            // filling phase
            add_to_heap (buf, insert--, buf_size, x);
        } else {
            // sorting phase
            if (*buf < x)
                add_to_heap (buf, 0, next, x);
        }
    }
    // Forgets all kept items.
    void clear() {
        insert = buf_size -1;
        next = buf_size;
    }
    // Returns a pointer to the first kept item.
    T *begin() {
        return buf + insert +1;
    }
    // Returns a pointer past the last kept item.
    T *end() {
        return buf + buf_size;
    }
};


// Collects the `maxitems` greatest items passed to put() and, on flush()
// or destruction, passes them to `out` (called as out(item)) in descending
// order. Owns its buffer; `out` is a reference and must outlive the
// object. Not copyable.
template <class Output, class T>
class TopItems
{
    T *buf;
    StoreTopItems<T> storage;
    Output &out;
private:
    TopItems (TopItems &x) {}
public:
    TopItems (int maxitems, Output &o)
        : buf (new T [maxitems]), storage (maxitems, buf), out (o)
    {}
    ~TopItems() {
        flush();
        delete[] buf;
    }
    void operator() (T x) {storage.put(x);}
    // Offers an item (see StoreTopItems::put).
    void put (T x) {storage.put(x);}
    // Outputs the kept items in descending order and forgets them.
    void flush() {
        std::sort (storage.begin(), storage.end());
        for (T* i = storage.end(); i != storage.begin();)
            out (*--i);
        storage.clear();
    }
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
