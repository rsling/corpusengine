/* Enumeration of the words of fsa3 automata by depth-first search, in byte
 * order: all words of an automaton or those below a node (fsa_dump_*), and
 * the left join of two automata, i.e. every word of the first with its
 * numbers in both (fsa_li_*). The empty word is never enumerated; callers
 * check fsa.epsilon themselves. Usage: ..._search_init(), then
 * ..._get_word() until it returns 0, then ..._search_close(). */

#include <stdlib.h>
#include "fsa.h"

/* A pending branch of the search: the next arc to follow in the first (and
 * second) automaton, the word numbers reached there, and `last`, the place
 * in the candidate buffer for the arc's label. The bottom entry has arc1
 * NULL. */
typedef struct {
  arc_pointer arc1, arc2;
  size_t word_no1, word_no2;
  unsigned char * last;
} stack_entry;

/* State of an enumeration; the init functions allocate `stack` and
 * `candidate`, the close functions free them.
 *   top:       current top of `stack`
 *   word_no1, word_no2: numbers of the last word returned (left join only)
 *   candidate: the last word returned, NUL-terminated */
typedef struct {
  stack_entry * stack, * top;
  size_t word_no1, word_no2;
  unsigned char * candidate;
} search_data;

/* Starts a left join of `fsa1` with `fsa2` in `data`.
 * Returns 0, or 1 if memory allocation fails. */
int fsa_li_search_init(const fsa * const fsa1, const fsa * const fsa2, search_data * const data);
/* Advances the left join to the next non-empty word of `fsa1`: stores it in
 * data->candidate, its number in fsa1 in data->word_no1 and its number in
 * fsa2 in data->word_no2, or (size_t) -1 if fsa2 lacks it.
 * Returns 1, or 0 when all words have been returned. */
int fsa_li_get_word(const fsa * const fsa1, const fsa * const fsa2, search_data * const data);
/* Frees the buffers of a left join. */
void fsa_li_search_close(search_data * const data);

/* Starts listing the words of `aut` in `data`: all of them if `prefix` is
 * NULL, else the suffixes below `prefix`, a node returned by find_number()
 * (fsa_res.node) for a string that has continuations.
 * Returns 0, or 1 if memory allocation fails. */
int fsa_dump_search_init(const fsa * const aut, search_data * const data, arc_pointer prefix);
/* Stores the next word (with `prefix`: the next non-empty suffix, without
 * the prefix itself) in data->candidate.
 * Returns 1, or 0 when all have been returned. */
int fsa_dump_get_word(const fsa * const aut, search_data * const data);
/* Frees the buffers of a word listing. */
void fsa_dump_search_close(search_data * const data);
