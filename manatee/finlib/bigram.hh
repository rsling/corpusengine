// Copyright (c) 1999-2003  Pavel Rychly

// Readers of bigram count files, as written by mkbgr. A bigram file pair
// FILENAME.idx / FILENAME.cnt stores counts of (first ID, second ID) pairs:
//   .cnt  pairs of int32 (second ID, count), grouped by first ID; within a
//         group sorted by second ID when produced by mkbgr
//   .idx  int32 per first ID: index (in pairs) of its group in .cnt; the
//         entry after the last group marks the end of the data
// map_int_bigrams and map_int_sort_bigrams map both files into memory for
// random access; BigramStream reads all bigrams sequentially.

#ifndef BIGRAM_HH
#define BIGRAM_HH

#include "binfile.hh"
#include "fromtof.hh"
#include <utility>   // class pair<T1,T2>

// One .cnt item: (second ID, count).
typedef std::pair<int,int> bgrpair;

// Memory-mapped bigram file with linear search for a second ID.
class map_int_bigrams
{
protected:
    MapBinFile<bgrpair> cntf;
    MapBinFile<int> idxf;
public:
    // Maps FILENAME.cnt and FILENAME.idx; throws FileAccessError on failure.
    map_int_bigrams (const std::string &filename)
	: cntf (filename + ".cnt"), idxf (filename + ".idx")
	{}
    // Returns the largest first ID covered by .idx (its entry count - 2).
    int maxid ()
	{return idxf.size() -2;}
    // Returns the number of distinct second IDs stored for first ID `id`.
    int count (int id) 
	{return idxf [id+1] - idxf [id];}
    // Returns a pointer to the first (second ID, count) item of `id`.
    bgrpair* ids_from (int id)
	{return cntf.at (idxf [id]);}
    // Returns a pointer past the last (second ID, count) item of `id`.
    bgrpair* ids_to (int id)
	{return cntf.at (idxf [id +1]);}
    // Returns the count of the bigram (id1, id2), or 0 if it is not stored
    // or `id1` is out of range.
    int value (int id1, int id2) {
	if (id1 < 0 || id1 >= idxf.size())
	    return 0;
	bgrpair* p;
	bgrpair* q;
	for (p = ids_from (id1),q = ids_to (id1); p < q; p++)
	    if (p->first == id2)
		return p->second;
	return 0;
    }
};
   

// Memory-mapped bigram file whose groups are sorted by second ID; value()
// uses binary search. Exposed in the Python API.
class map_int_sort_bigrams: public map_int_bigrams
{
public:
    map_int_sort_bigrams (const std::string &filename):
	map_int_bigrams (filename) {}
    // Returns the count of the bigram (id1, id2), or 0 if it is not stored
    // or `id1` is out of range. Hides (does not override) the base version.
    int value (int id1, int id2) {
	if (id1 < 0 || id1 >= idxf.size())
	    return 0;
	bgrpair* p = ids_from (id1);
	bgrpair* q = ids_to (id1);
	while (p < q) {
	    bgrpair* m = p + (q-p)/2;
	    if (m->first == id2)
		return m->second;
	    if (m->first < id2)
		p = m +1;
	    else
		q = m;
	}
	return 0;
    }
};


// -------------------- BigramStream --------------------

// One bigram: first ID, second ID and count.
struct BigramItem {
    int first, second, value;
};

// Sequential reader of all bigrams of a bigram file pair in file order
// (by first ID, then as stored), reading through buffered FILE streams.
// Follows the finlib convention for input streams: `!s` is true while
// there is a current item.
class BigramStream {
    FromFile<bgrpair> cntf;
    FromFile<int> idxf;
    BigramItem curr;
    int cnt_position, next_id_start;  // index in .cnt of curr / of next ID
    bool have_data;
public:
    // Opens FILENAME.cnt and FILENAME.idx and positions the stream at the
    // first bigram whose first ID is `firstid` or greater. Throws
    // FileAccessError if a file cannot be opened.
    BigramStream (const std::string &filename, int firstid = 0)
	: cntf (filename + ".cnt"), 
	  idxf (filename + ".idx")
    {
	seek (firstid);
    }
    // Returns the current bigram.
    const BigramItem& operator* () const {return curr;}
    // Advances to the next bigram; afterwards `!s` is false at the end.
    BigramStream& operator++ () {
	if (!(have_data = !++cntf))
	    return *this;
	cnt_position++;
	while (cnt_position == next_id_start && !idxf) {
	    next_id_start = *(++idxf);
	    curr.first++;
	}
	curr.second = (*cntf).first;
	curr.value = (*cntf).second;
	return *this;
    }
    // Moves to the first bigram whose first ID is `id` or greater (first
    // IDs without bigrams are skipped).
    void seek (int id) {
	idxf.seek (id);
	if (!(have_data = !idxf))
	    return;
	cnt_position = *idxf;
	next_id_start = *(++idxf);
	while (cnt_position == next_id_start && !idxf) {
	    next_id_start = *(++idxf);
	    id++;
	}
	curr.first = id;
	cntf.seek (cnt_position);
	curr.second = (*cntf).first;
	curr.value = (*cntf).second;
	have_data = !cntf;
    }
    // Returns true while there is a current bigram (not at the end).
    bool operator !() {return have_data;}
};

#endif
