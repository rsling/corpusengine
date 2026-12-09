// dumpstructrng: writes the ranges of a structure as a .rng file.
//
// Usage: dumpstructrng CORPUS STRUCT OUTFILE
//   CORPUS:  corpus name or configuration file; may be a virtual corpus
//   STRUCT:  structure name
//   OUTFILE: output file; a name starting with `-` means standard output
//
// Writes the begin and end position of every STRUCT structure, in order, as
// 64-bit integers if the structure's TYPE ends in "64", else as 32-bit
// integers. This lets the structure of a virtual corpus be compiled.

#include <corpus.hh>
#include "fromtof.hh"
#include <iostream>
#include <stdint.h>

// Writes the begin and end positions of all ranges in `rng` as SType
// integers to `outfile` (a name starting with `-` means standard output).
template<class SType>
void dump_struct (ranges *rng, const char *outfile) {
    ToFile<SType> *out;
    if (*outfile == '-')
        out = new ToFile<SType> (stdout);
    else
        out = new ToFile<SType> (outfile);
    for (NumOfPos num = 0; num < rng->size(); num++) {
        out->put (rng->beg_at (num));
        out->put (rng->end_at (num));
    }
    delete out;
}

int main (int argc, const char **argv) {
    if (argc < 4) {
        std::cerr << "Usage: dumpstructrng CORPUS STRUCT OUTFILE\n"
             << "Dumps begin-end ranges of (virtual) corpus structure\n"
             << "CORPUS    corpus configuration file\n"
             << "STRUCT    corpus structure\n"
             << "OUTFILE   output file, use '-' for stdout\n";
        return 1;
    }
    Corpus c (argv[1]);
    Structure *s = c.get_struct (argv[2]);
    string stype = s->get_conf ("TYPE");
    if (!stype.empty() && stype.substr(stype.length() - 2) == "64")
        dump_struct<int64_t> (s->rng, argv[3]);
    else
        dump_struct<int32_t> (s->rng, argv[3]);
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
