// Copyright (c) 1999-2024  Pavel Rychly, Milos Jakubicek

// maplexrev: renumbers the IDs of binary reverse index records.
//
// Usage: maplexrev [-c] [-o OFFSET] LEX_ISRT < RECORDS > RECORDS
//   LEX_ISRT   a .lex.isrt file: for each ID, its rank in the sorted
//              lexicon
//   -c         the records have a third field, a collocation position
//   -o OFFSET  add OFFSET to every position and collocation position
//
// Reads records of 64-bit integers (ID, position[, collocation position])
// from standard input, as written by dumpdrev, and writes them to standard
// output with each ID replaced by its entry in LEX_ISRT; the input format
// of mkdrev. This turns a reverse index into one whose IDs follow the sort
// order of the strings. Exits with 1 on an error and 2 on a usage error.

#include "binfile.hh"
#include <finlib/fstream.hh>
#include <finlib/fromtof.hh>
#include <finlib/lexicon.hh>
#include <iostream>

using namespace std;


// Prints the usage message to stderr.
static void usage (const char *progname) {
    cerr << "usage: " << progname << " [-c] [-o OFFSET] PATH_TO_lex.isrt\n"
         << "    -c    input contains one collocation\n"
         << "    -o    shift all positions by OFFSET\n";
}


int main (int argc, char **argv)
{
    bool colls = false;
    NumOfPos offset = 0;
    const char *progname = argv[0];
    const char *lexpath = NULL;
    {
        // process options
        int c;
        while ((c = getopt (argc, argv, "h?co:")) != -1)
            switch (c) {
            case 'c':
                colls = true;
                break;
            case 'o':
                offset = atoll(optarg);
                break;
            default:
                cerr << "unknown option (" << c << ")\n";
                usage (progname);
                return 2;
            }

        if (optind < argc)
            lexpath = argv [optind++];
        else {
            usage (progname);
            return 2;
        }
    }

    try {
        FromFile<int64_t> ci (stdin);
        ToFile<int64_t> co (stdout);
        MapBinFile<lexpos> isrt (lexpath);
        int64_t id, pos, coll;
        if (colls) {
            while (!ci) {
                id = *ci;
                ++ci;
                pos = *ci;
                ++ci;
                coll = *ci;
                ++ci;
                co(isrt[id]);
                co(pos + offset);
                co(coll + offset);
            }
        } else {
            while (!ci) {
                id = *ci;
                ++ci;
                pos = *ci;
                ++ci;
                co(isrt[id]);
                co(pos + offset);
            }
        }
    } catch (exception &e) {
        cerr << e.what() << endl;
        return 1;
    }
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
