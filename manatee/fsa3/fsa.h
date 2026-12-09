/* Reading of fsa3 automata: minimal acyclic finite-state automata that store
 * a set of byte strings ("words") and number them, the compact lexicon form
 * of Manatee (the .fsa file of an attribute). find_number() maps a word or
 * prefix to its number(s), find_word() a number to its word. Words are
 * numbered from 0 in byte order (unsigned bytes, a prefix before its
 * extensions); the empty word, if present, is number 0. fsa_op.h lists the
 * words of an automaton, writefsa.h builds automata.
 *
 * File format (integers little-endian):
 * - A 12-byte header: the magic "\fsa"; byte 4 holds entryl (bytes of a
 *   node's word count) in its high and gtl (bytes of an arc's goto field)
 *   in its low four bits; bytes 5-7 are zero; bytes 8-11 hold max_len, the
 *   length of the longest word plus one (0 if there is no word).
 * - The data, addressed by offsets from its start, is a sequence of nodes.
 *   A node is its word count (entryl bytes: the number of non-empty
 *   suffixes accepted from the node) followed by its arcs in ascending
 *   label order. An arc is a label byte and a goto field of gtl bytes (see
 *   common.h for the flags); a target offset of 0 means no target.
 * - The data starts with a sink node (all zero) at offset 0 and the start
 *   node: its count is the number of words, and it has one arc '^' with a
 *   one-byte goto field (FINALBIT if the empty word is present, NEXTBIT if
 *   there are other words), followed by the root node, if any.
 * The number of a word is the sum, along its path, of the word counts of the
 * targets of all arcs skipped, plus 1 for every final arc skipped or passed
 * (the '^' arc included). */

typedef const unsigned char *arc_pointer;

/* An automaton opened by fsa_init() and released by fsa_destroy().
 *   dict:       the data (after the header), memory-mapped, or read into a
 *               malloc'ed buffer when built with NO_MMAP
 *   start:      first arc of the root node; NULL if there is no non-empty
 *               word
 *   gtl:        bytes of an arc's goto field
 *   entryl:     bytes of a node's word count
 *   epsilon:    1 if the empty word is in the automaton
 *   candidate:  buffer of max_len bytes, the result of find_word()
 *   max_len:    length of the longest word plus one; 0 if there is no word
 *   mmap_size, mmap_start: the mapping of the whole file
 *   count:      number of words, including the empty word */
typedef struct {
  arc_pointer   dict, start;
  unsigned char gtl, entryl, epsilon, *candidate;
#ifdef NO_MMAP
  size_t        max_len;
#else
  size_t        max_len, mmap_size;
  void *        mmap_start;
#endif
  size_t        count;
  } fsa;

/* Result of find_number() for a string S.
 * - S is a word: pref_beg is its number, pref_end the number of the last
 *   word that starts with S (pref_end >= pref_beg).
 * - S is not a word but a prefix of words: pref_beg is the number of the
 *   first and -pref_end the number of the last word that starts with S.
 * - Otherwise both are -1 and node is NULL.
 * The two cases overlap where pref_end is 0 or -1, so test pref_beg < 0 for
 * "not found"; a prefix whose words end at number 0 looks like a word.
 * node is the first arc of the node reached after S, from which
 * fsa_dump_search_init() lists the continuations; for a word without
 * continuations it is the arc of the sink node, and for the empty word in an
 * automaton with the empty word it is NULL. */
typedef struct {
  ssize_t pref_beg, pref_end;
  arc_pointer node;
} fsa_res;

/* Opens the automaton file `dict_file_name` and fills `aut`. The file is
 * mapped read-only (or read into memory with NO_MMAP); if the environment
 * variable FSA3_MADVISE names an madvise() advice (MADV_NORMAL,
 * MADV_RANDOM, MADV_SEQUENTIAL, MADV_WILLNEED or MADV_DONTNEED), it is
 * applied to the mapping and the outcome reported on stderr.
 * Returns 0 on success, else an error code from 1 to 9 (see
 * fsa_strerror()). */
int fsa_init(fsa * const aut, const char * const dict_file_name);
/* Looks up the NUL-terminated string `word`; see fsa_res for the result. */
fsa_res find_number(const fsa * const aut, const unsigned char * word);
/* Returns the word with number `word_no`, NUL-terminated, or NULL if there
 * is none. The result is aut->candidate, overwritten by the next call. */
const unsigned char * find_word(const fsa * const aut, const size_t word_no);
/* Unmaps (or frees) the data of `aut` and frees its candidate buffer. */
void fsa_destroy(fsa * const aut);
/* Returns the message for an error code of fsa_init(); "" for others. */
const char *fsa_strerror (int errno);
