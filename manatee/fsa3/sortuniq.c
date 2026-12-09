/* sortuniq: prints the distinct lines of the input in byte order.
 *
 * Usage: sortuniq [x] < LINES
 *
 * Reads lines from standard input, skips empty ones, and prints each
 * distinct line once to standard output, sorted in byte order (like
 * LC_ALL=C sort -u), using a HAT-trie. With a first argument starting with
 * `x`, nothing is printed. */

#define _GNU_SOURCE
#include <hat-trie/hat-trie.h>
#include <stdio.h>


// skeindex(slovo) vrací buď existující, nebo nové číslo, čísluje se od jedničky (nula je tam, kde žádné slovo nekončí)

/* The distinct lines read, each with its number; `num` counts them. */
hattrie_t* ske;

unsigned int num = 0;
/* Returns the number of the `length` bytes at `word` in `ske`, adding the
 * line with the next number if it is new; numbers start at 1 (0 marks trie
 * entries where no line ends). */
static inline unsigned int skeindex(const char *word, size_t length) {
	value_t *tmp;
	tmp = hattrie_get(ske, word, length);
	if (! *tmp) *tmp = ++num;
	return *tmp;
}


int main(const int argc, const char *argv[]) {
	char *word = NULL;
	size_t buffer;
	ssize_t length;
	ske = hattrie_create();

	while ((length = getline(&word, &buffer, stdin)) != -1) {
		if (word[length - 1] == '\n') word[length - 1] = '\0';
		if (! *word) continue;
		skeindex(word, (size_t) length - 1);
	}
	free(word);

	if (argc > 1 && *argv[1] == 'x') return 0;

	hattrie_iter_t *ske_iter;
	ske_iter = hattrie_iter_begin(ske, true);
	const char * tmpword;
	size_t tmplen;
	while (! hattrie_iter_finished(ske_iter)) {
		tmpword = hattrie_iter_key(ske_iter, &tmplen);
		fprintf(stdout, "%s\n", tmpword);
		hattrie_iter_next(ske_iter);
	}
	hattrie_iter_free(ske_iter);

	hattrie_free(ske);
	return 0;
}
