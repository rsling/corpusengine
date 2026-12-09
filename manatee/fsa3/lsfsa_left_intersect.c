/* lsfsa_left_intersect: left join of two fsa3 automata.
 *
 * Usage: lsfsa_left_intersect [-b] FSA1 FSA2
 *   -b  binary output (must be the first argument)
 *
 * Lists every non-empty word of FSA1 in byte order with its number in FSA1
 * and its number in FSA2 (-1 if FSA2 lacks it), as tab-separated lines on
 * standard output. With -b, writes only the FSA2 numbers, as 32-bit
 * integers in host byte order. If both automata contain the empty word, a
 * text line for it (numbers 0 and 0) comes first, with -b too. Exits with 1
 * on wrong arguments or if an automaton cannot be opened or memory
 * allocation fails, else with 0. */

#include <stdio.h>
#include "fsa_op.h"

/* Prints the usage message for `progname` to stderr. */
void usage(const char *progname) {
    fprintf(stderr, "Usage: %s [-b] FSA1 FSA2\n", progname);
    fprintf(stderr, "Performs left intersect (left join) between FSA1 and FSA2\n");
    fprintf(stderr, "Without -b, prints all strings of FSA1 together with their IDs in FSA1 and FSA2 (or -1 if not present in FSA2)\n");
    fprintf(stderr, "(one such triple per line with TAB-separated values)\n");
    fprintf(stderr, "With -b, prints only FSA2 IDs for all FSA1 strings as signed binary 32bit integers\n");
}

int main(const int argc, const char *argv[]) {
    fsa fsa1, fsa2;
    int error;
    search_data data;

    if (argc < 2) {
        usage(argv[0]);
        return 1;
    }
    char binary = 0;
    if (argv[1][0] == '-' && argv[1][1] == 'b')
        binary = 1;
    if ((!binary && argc != 3) || (binary && argc != 4)) {
        usage(argv[0]);
        return 1;
    }
    if ((error = fsa_init(&fsa1, argv[binary+1]) || fsa_init(&fsa2, argv[binary+2]))) return error;

    if (fsa1.epsilon && fsa2.epsilon) printf("\t0\t0\n");
    if (fsa1.start && fsa2.start) {
        if ((error = fsa_li_search_init(&fsa1, &fsa2, &data))) return error;
        while (fsa_li_get_word(&fsa1, &fsa2, &data)) {
            if (binary)
                fwrite ((int32_t*)&data.word_no2, sizeof(int32_t), 1, stdout);
            else
                printf("%s\t%ld\t%ld\n", data.candidate, data.word_no1, (ssize_t) data.word_no2);
        }
        fsa_li_search_close(&data);
    }

    fsa_destroy(&fsa1);
    fsa_destroy(&fsa2);
    return 0;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
