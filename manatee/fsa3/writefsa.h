/* Construction of fsa3 automata (format in fsa.h) from words given in
 * ascending byte order: fsm_init(), add_word() for every word, then
 * write_fsa(). The automaton is minimised while it is built: equal subtrees
 * are found through a hash register and stored once. The includer must
 * include <stdio.h> first. */

/* A node on the path of the last added word that may still get arcs (one
 * per position of that word). `arc` is a buffer for up to 255 arcs in the
 * build format (see writefsa.c); `arcs` is their number. */
typedef struct {
  unsigned char arcs;
  unsigned char * arc;
} active_node;
        
/* An automaton under construction. fsm_init() sets it up, write_fsa() frees
 * its memory; there is no other way to free it.
 *   max_len:     length of the longest word added (entries of `active`)
 *   last_len:    length of the last added word
 *   word_count:  number of non-empty words added (write_fsa() adds the
 *                empty word)
 *   node_count:  number of registered nodes plus 2 (sink and start node)
 *   index_count, index_size, index_mask, index_bytes: entries used, slots,
 *                slots - 1 and size in bytes of the hash register `index`
 *   allocated:   bytes allocated for `nodes`
 *   last_word:   the last added word
 *   nodes:       the registered nodes in build format
 *   fsa:         output buffer of write_fsa()
 *   used:        end of the used part of `nodes`, in write_fsa() of `fsa`
 *   index:       hash register of node addresses (5 bytes each, 0 = free)
 *   epsilon:     1 if the empty word was added
 *   active:      the active nodes */
typedef struct {
  size_t	max_len, last_len, word_count, node_count, index_count, index_size, index_mask, index_bytes, allocated;
  unsigned char	*last_word, *nodes, *fsa, *used, *index, epsilon;
  active_node 	*active;
} fsm;

/* Initialises the empty automaton `aut` and allocates its hash register.
 * Returns 0. */
int fsm_init(fsm * const aut);
/* Adds the word of `len` bytes at `word` (any bytes; no terminator needed;
 * `len` 0 adds the empty word). Words must come in ascending byte order
 * (unsigned bytes, a prefix before its extensions, as from LC_ALL=C sort);
 * a repetition of the previous word is ignored. The nodes of the previous
 * word behind the common prefix are finished and registered. */
void add_word(fsm * const aut, const unsigned char * const word, const size_t len);
/* Finishes `aut` and writes it to `outfile`, with the smallest entryl and
 * gtl that fit. Frees the build structures of `aut` and, on success, all
 * its other memory, so `aut` cannot be used afterwards.
 * Returns 0, or the ferror() value of `outfile` if writing fails. */
int write_fsa(fsm * const aut, FILE * outfile);
