/* mkhatlex: builds plain lexicon files from a word list (test and example
 * code).
 *
 * Usage: mkhatlex [x] < WORDS
 *
 * Reads one word per line from standard input, skipping empty lines, and
 * numbers the distinct words from 0 in order of first occurrence. Writes to
 * the current directory hat.lex (the words, each NUL-terminated, in number
 * order), hat.lex.idx (the 32-bit offset of each word in hat.lex) and
 * hat.lex.srt (the word numbers in byte order of the words, as value_t,
 * i.e. pointer-sized, integers). With a first argument starting with `x`,
 * hat.lex.srt is left empty. */

#include <hat-trie/hat-trie.h>
#include "stdio.h"

/* skeindex(slovo) vrací buď existující, nebo nové číslo, čísluje se od jedničky (nula je tam, kde žádné slovo nekončí) */

/* The distinct words read, each with its number; `num` counts them. */
hattrie_t* ske;

unsigned int num = 0;
/* Returns the number of the `length` bytes at `word` in `ske`, adding the
 * word with the next number if it is new; numbers start at 1 (0 marks trie
 * entries where no word ends). */
static inline unsigned int skeindex(const char *word, size_t length) {
    value_t *tmp;
    tmp = hattrie_get(ske, word, length);
    if (! *tmp) *tmp = ++num;
    return *tmp;
}


/* testovací/ukázkový kód + kód pro tvorbu .lex, .lex.idx a .lex.srt */
int main(const int argc, const char *argv[]) {
    char *word = NULL;
    size_t buffer;
    ssize_t length;
    hattrie_iter_t *ske_iter;
    unsigned int old = 0, pos = 0;

    FILE *lex, *srt, *idx;
    lex = fopen("hat.lex", "wb");
    idx = fopen("hat.lex.idx", "wb");
    srt = fopen("hat.lex.srt", "wb");
    
    ske = hattrie_create();
    while ((length = getline(&word, &buffer, stdin)) != -1) {
        if (word[length - 1] == '\n') word[length - 1] = '\0';
        if (! *word) continue;
        /* fprintf(stdout, "%s\t%d\n", word, skeindex(word, (size_t) length - 1) - 1); // ladění */
        skeindex(word, (size_t) length - 1);
        if (old != num) {
            fwrite(word, (size_t) length, 1, lex);
            fwrite(&pos, sizeof(unsigned int), 1, idx);
            pos += length;
            old = num;
        }
    }
    free(word);
    fclose(lex);
    fclose(idx);

    if (argc > 1 && *argv[1] == 'x') return 0;

    /* nějaký setvbuf? Nebylo by nejlepší to narvat do paměti a pak vyplivnout zaráz? */
    ske_iter = hattrie_iter_begin(ske, true);
    while (! hattrie_iter_finished(ske_iter)) {
        value_t tmp = *hattrie_iter_val(ske_iter) - 1;
        /* fprintf(stdout, "%s\t%ld\n", hattrie_iter_key(ske_iter, &buffer), *hattrie_iter_val(ske_iter)); // ladění */
        fwrite(&tmp, sizeof(value_t), 1, srt);
        hattrie_iter_next(ske_iter);
    }
    hattrie_iter_free(ske_iter);
    fclose(srt);

    hattrie_free(ske);
    return 0;
}
