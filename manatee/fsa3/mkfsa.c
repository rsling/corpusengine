/* mkfsa: builds an fsa3 automaton from a sorted word list.
 *
 * Usage: mkfsa < WORDS > FSA
 *
 * Reads one word per line from standard input. The lines must be sorted in
 * byte order (e.g. by LC_ALL=C sort); a line equal to the previous one is
 * ignored, an empty line adds the empty word. Writes the minimal automaton
 * of the words (format in fsa.h) to standard output. Exits with a non-zero
 * status if writing fails. */

#include "stdio.h"
#include "stdlib.h"
#include "writefsa.h"

int main() {
  fsm aut;
  int error;
  char *word = NULL;
  size_t buffer;
  ssize_t length;

  fsm_init(&aut);
  while ((length = getline(&word, &buffer, stdin)) >= 0) {
    if (length && word[length - 1] == '\n') word[--length] = '\0';
    add_word(&aut, (unsigned char *) word, (size_t) length);
  }
  free(word);

  if ((error = write_fsa(&aut, stdout))) fprintf(stderr, "Could not write the automaton\n");
  return error;
}
