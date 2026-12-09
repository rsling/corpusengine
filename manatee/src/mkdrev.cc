// Copyright (c) 1999-2019  Pavel Rychly, Milos Jakubicek

// mkdrev: builds a delta-compressed reverse index (DELTAREV_PATH.rev,
// .rev.idx, .rev.cnt and, if needed, .rev.cnt64) from a binary stream of
// (ID, position) pairs, or (ID, position, collocation) triples with -c.
// devirt uses it to rebuild the reverse indexes of attributes from the
// output of dumpattrrev.
//
// Usage: mkdrev [OPTIONS] DELTAREV_PATH [FILENAME]
//   -b BUFF_SIZE  items in the sort buffer (default 1048576)
//   -l ALIGN      start the data of each ID in .rev at a multiple of ALIGN
//                 bytes, .rev.idx counting in ALIGN units; -1 writes a
//                 two-level index (.rev.idx0, .rev.idx1) instead of
//                 .rev.idx and .rev.cnt
//   -a            append to an existing reverse index
//   -c            the input holds triples (ID, position, collocation)
//   -s            the input may not be sorted across runs
//   -j NUM        join phase only: merge the existing parts
//                 DELTAREV_PATH#0 to #NUM-1
// Input: FILENAME or standard input, native 64-bit integers.

#include <config.hh>
#include "consumer.hh"
#include "fromtof.hh"
#include <iostream>
#include <unistd.h>
#include <cstdlib>

using namespace std;


// Prints the usage message to standard error.
static void usage (const char *progname) {
    cerr << "usage: " << progname << " [-j NUM_OF_FILES] [-b BUFF_SIZE] [-a]"
         << " [-l ALIGNMENT] DELTAREV_PATH [FILENAME]\n"
         << "    -j    join phase only\n"
         << "    -a    append to existing deltarev\n"
         << "    -c    input contains one collocation\n"
         << "    -s    input may not be sorted across runs\n";
}


int main (int argc, char **argv) 
{
    char *outname;
    int buff_size = 1048576;
    int alignmult = 1;
    FILE *input = stdin;

    bool sort_phase = true, append_to = false, colls = false, unsorted = false;
    int num_of_files = 0;
    const char *progname = argv[0];
    {
        // process options
        int c;
        while ((c = getopt (argc, argv, "h?j:b:asl:c")) != -1)
            switch (c) {
            case 'j':
                sort_phase = false; 
                num_of_files = atol (optarg);
                break;
            case 'b':
                buff_size = atol (optarg);
                break;
            case 'l':
                alignmult = atol (optarg);
                break;
            case 'h':
            case '?':
                usage (progname);
                return 2;
            case 'a':
                append_to = true;
                break;
            case 'c':
                colls = true;
                break;
            case 's':
                unsorted = true;
                break;
            default:
                cerr << "unknown option (" << c << ")\n";
                usage (progname);
                return 2;
            }
        
        if (optind < argc) {
            outname = argv [optind++];
            if (optind < argc)
                input = fopen (argv [optind], "r");
        } else {
            usage (progname);
            return 2;
        }
    }

    try {
        if (sort_phase) {
            FromFile<int64_t> ci (input);
            int64_t id, pos, coll;
            if (colls) {
                CollRevFileConsumer *drevcons =
                    CollRevFileConsumer::create (outname, buff_size, alignmult,
                                                 append_to, unsorted);
                while (!ci) {
                    id = *ci;
                    ++ci;
                    pos = *ci;
                    ++ci;
                    coll = *ci;
                    ++ci;
                    drevcons->put (id, pos, coll);
                }
                delete drevcons;
            } else {
                RevFileConsumer *drevcons =
                    RevFileConsumer::create (outname, buff_size, alignmult,
                                             append_to, unsorted);
                while (!ci) {
                    id = *ci;
                    ++ci;
                    pos = *ci;
                    ++ci;
                    drevcons->put (id, pos);
                }
                delete drevcons;
            }
        } else {
            if (colls)
                finish_rev_files <mfile_mfile_delta_revidx> (outname, num_of_files, alignmult, unsorted);
            else
                finish_rev_files <mfile_mfile_delta_collrevidx> (outname, num_of_files, alignmult, unsorted);
        }
    } catch (exception &e) {
        cerr << e.what() << endl;
        return 1;
    }
    return 0;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
