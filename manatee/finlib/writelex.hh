// Copyright (c) 2001-2018  Pavel Rychly, Milos Jakubicek

// Writers of lexicon files (the formats are described in lexicon.cc). Each
// writer assigns IDs to values in the order of their first str2id() call;
// the destructor completes the files.
//
// - write_lexicon writes .lex, .lex.idx, .lex.srt and .lex.ovf; it keeps
//   only part of the lexicon in memory.
// - write_unique_lexicon writes the same files for an attribute whose values
//   are all distinct, without any lookup.
// - write_fsalex keeps the whole lexicon in memory (a HAT-trie) and writes
//   the automaton .fsa with .lex.srt and .lex.isrt, and optionally .lex,
//   .lex.idx and .lex.ovf.

#ifndef WRITELEX_HH
#define WRITELEX_HH

#include "lexicon.hh"
#include "fromtof.hh"
#include <math.h>
#include <unordered_map>
#include <functional>

extern "C" {
#include <hat-trie/hat-trie.h>
}

// Lexicon writer with bounded memory. New values are appended to .lex,
// .lex.idx and .lex.srt at once and remembered in `added`; when `added`
// exceeds max_added_items, the files are closed, .lex.srt is sorted, and the
// lexicon written so far is reopened for lookups (`lex`). Results of
// str2id() are also kept in `cache`, which is cleared when it exceeds
// max_cache_items.
class write_lexicon
{
    // Cache value: an ID, -1 if not yet looked up.
    struct int_1 {
        int i;
        int_1(): i(-1) {}
    };

    const std::string filename;
    std::unordered_map<std::string,int_1> cache;
    std::unordered_map<std::string,int> added;  // values added since flush
    FILE *lexf;
    ToFile<lexpos> *lidxf;
    ToFile<lexpos> *lsrtf;
    ToFile<lexpos> *lovff;      // NULL until the first .lex.ovf entry
    off_t lexftell;             // size of .lex
    off_t last_lexf_ovf;        // .lex size above which the next value
                                // gets a .lex.ovf entry
    int nextid;
    lexicon *lex;               // values flushed so far, or NULL
    bool append, cache_was_cleared, added_was_cleared;
    int cache_miss, cache_queries;
    // Appends `str` as a new value and returns its ID; flushes `added` if it
    // has grown too large.
    int new_item (const char *str);
    // Closes the output files and `lex`, sorts .lex.srt if values were added
    // and clears `added`. Does not reopen the files.
    void flush_hash ();
public:
    // Size limits of `added` and `cache`; the caller may change them.
    unsigned int max_added_items, max_cache_items;
    // Opens the lexicon `filename`.lex*.
    //   maxitems: initial bucket count of the hash tables; both size limits
    //             are set to 80 % of it
    //   app:      keep existing files and continue numbering after their
    //             last ID (a .lex.srt of the wrong length is rebuilt);
    //             otherwise truncate them
    // Throws FileAccessError if an index file cannot be opened.
    write_lexicon (const std::string &filename, int maxitems, bool app = true);
    // Completes the files (sorts .lex.srt).
    ~write_lexicon ();
    // Returns the ID of `str`, adding it as a new value if necessary.
    int str2id(const char *str);
    // Returns the number of IDs.
    int size() {return nextid;}
    // Returns the average length of a value in .lex (with its NUL) plus
    // sizeof(std::string): an estimate of the memory per hash table entry.
    int avg_str_size ();
    // Returns the ratio of cache misses to str2id() calls since the last
    // call and resets the counters, or 0.5 without resetting if there were
    // no calls or the cache has not been cleared since.
    float pop_cache_miss_ratio();
    // Returns 1 if `added` was flushed since the last call (clearing that
    // flag) or holds more than 80 % of max_added_items, -1 if it holds less
    // than 20 %, otherwise 0. Used to tune max_added_items.
    int pop_added_load();
};

// Sorts `filename`.lex.srt, a file of IDs, in place by the values of the IDs
// in the lexicon `filename` (byte-wise, with strcmp()). Writes a message to
// the log. Returns the number of IDs; throws FileAccessError on I/O errors.
int make_lex_srt_file (const std::string &filename);

// Lexicon writer for an attribute whose values are all distinct: str2id()
// assigns a new ID to every call without looking the value up. Always
// appends to existing files. The destructor writes .lex.srt.
class write_unique_lexicon
{
    const std::string filename;
    FILE *lexf;
    ToFile<lexpos> *lidxf;
    ToFile<lexpos> *lovff;
    off_t lexftell;
    off_t last_lexf_ovf;
    int nextid;
public:
    // Opens `filename`.lex and .lex.idx for appending.
    write_unique_lexicon (const std::string &filename);
    // Closes the files, writes .lex.srt and sorts it.
    ~write_unique_lexicon ();
    // Appends `str` as a new value and returns its ID.
    int str2id(const char *str);
    // Returns the number of IDs.
    int size() {return nextid;}
};

// Lexicon writer that keeps all values in a HAT-trie. New values are written
// to .lex.tmp, .lex.idx.tmp and .lex.ovf.tmp at once (if `write_lexfiles`
// is set); the destructor writes .lex.srt, .lex.isrt and .fsa from the trie
// in sorted order (each first as a `.tmp` file), renames all files into
// place and removes a .lex.ovf that is no longer needed. Writes progress
// messages to the log.
// With `append`, an existing lexicon is opened (`oldlex`) and its IDs are
// returned; the first value not in it makes open_outfiles() load all old
// values into the trie, keeping their IDs. If no value is added, the files
// are left unchanged.
class write_fsalex
{
    const std::string filename;
    hattrie_t* hash;
    int nextid;                 // next ID + 1 (0 marks a missing trie key)
    bool write_lexfiles;
    FILE *lexf;
    ToFile<lexpos> *lsrtf, *lidxf;
    off_t lexftell;
    lexicon *oldlex;
    ToFile<lexpos> *lovff;
    off_t last_lexf_ovf;
    // Creates the trie and the temporary output files; if `oldlex` is open,
    // adds all its values in ID order and closes it.
    void open_outfiles (void);
public:
    // Starts writing the lexicon `filename`.
    //   write_lexfiles: also write .lex, .lex.idx and .lex.ovf
    //   append:         extend the existing lexicon, if there is one
    write_fsalex (const std::string &filename, bool write_lexfiles = true, bool append = true);
    // Writes the remaining files (see the class comment).
    ~write_fsalex ();
    // Returns the ID of `str`, adding it as a new value if necessary. Only
    // the first 32766 bytes of `str` are used (a HAT-trie limit).
    int str2id(const char *str);
    // Returns the number of IDs.
    int size() {return nextid - 1;}
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
