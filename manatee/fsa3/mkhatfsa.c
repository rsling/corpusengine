/* mkhatfsa: builds an fsa3 automaton from an unsorted word list.
 *
 * Usage: mkhatfsa < WORDS > FSA
 *
 * Reads one word per line from standard input and collects the distinct
 * non-empty lines in a HAT-trie. Then writes the minimal automaton of them
 * (as mkfsa does for sorted input) to standard output. Prints the start time
 * and the times before and after building the automaton to stderr. Exits
 * with a non-zero status if writing fails. */

#include "stdio.h"
#include "string.h"
#include "stdlib.h"
#include <hat-trie/hat-trie.h>
#include "writefsa.h"

#include "time.h"

/* The distinct words read, each with its number; `num` counts them. */
hattrie_t* ske;

unsigned int num = 0;
/* Returns the number of the `length` bytes at `word` in `ske`, adding the
 * word with the next number if it is new; numbers start at 1. */
static inline unsigned int skeindex(const char *word, size_t length) {
    value_t *tmp;
    tmp = hattrie_get(ske, word, length);
    if (! *tmp) *tmp = ++num;
    return *tmp;
}

int main() {
    char *word = NULL;
    size_t buffer;
    ssize_t length;
    hattrie_iter_t *ske_iter;
    size_t len;
    fsm autom;
    int error;
time_t rawtime;

    ske = hattrie_create();

time(&rawtime); fprintf(stderr, "Start time: %s", ctime(&rawtime));

    while ((length = getline(&word, &buffer, stdin)) != -1) {
        if (word[length - 1] == '\n') word[--length] = '\0';
        if (! *word) continue;
        skeindex(word, (size_t) length);
    }
    free(word);

    fsm_init(&autom);
    ske_iter = hattrie_iter_begin(ske, true);

time(&rawtime); fprintf(stderr, "Before fsa: %s", ctime(&rawtime));

    while (! hattrie_iter_finished(ske_iter)) {
        word = (char *) hattrie_iter_key(ske_iter, &len);
        add_word(&autom, (unsigned char *) word, len);
        hattrie_iter_next(ske_iter);
    }
    hattrie_iter_free(ske_iter);

    hattrie_free(ske);
    if ((error = write_fsa(&autom, stdout))) {
        fprintf(stderr, "Could not write the automaton\n");
        return error;
    }

time(&rawtime); fprintf(stderr, "After work: %s", ctime(&rawtime));

    return 0;
}
