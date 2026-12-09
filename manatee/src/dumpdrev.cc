// Copyright (c) 2013-2020  Pavel Rychly, Milos Jakubicek

// dumpdrev: dumps a delta-compressed reverse index (.rev files).
//
// Usage: dumpdrev [-c] [-s] REV_PATH [ID]
//   REV_PATH: path of the index without suffix, e.g. CORPPATH/word
//   ID:       dump only this ID; -1 or none dumps all IDs
//   -c        the index stores a collocation position with each occurrence
//             (as written by mkdrev -c)
//   -s        print only the number of occurrences of each ID, one per line
//
// Without ID or -s, writes for every occurrence of every ID, in ascending
// order of ID and position, the 64-bit integers ID, position and, with -c,
// collocation position to standard output; the input format of mkdrev.
// With an ID, prints its positions as text, one per line, with -c followed
// by a tab and the collocation position. Exits with 1 on an error and 2 on
// a usage error.

#include "revidx.hh"
#include <iostream>
#include <cstdlib>

using namespace std;
// Prints the usage message to stderr.
void usage()
{
    cerr << "usage: dumpdrev [-c] REV_PATH [ID]\n"
         << "       -c print collocation from CollDeltaRev\n"
         << "       -s only print number of items for each ID\n"
         << "       for ID -1 (same as not given) print rev for all IDs in binary, unless -s\n"
         << "       for ID != -1 output is always text\n";
}

int main (int argc, char **argv)
{
    bool coll = false;
    bool only_counts = false;
    int c;
    const char *revpath = NULL;
    int id = -1;
    while ((c = getopt (argc, argv, "?hsc")) != -1)
        switch (c) {
        case 'c':
            coll = true;
            break;
        case 's':
            only_counts = true;
            break;
        case 'h':
        case '?':
            usage();
            return 2;
        default:
            cerr << "dumpdrev: unknown option (" << c << ")" << endl;
            usage();
            return 2;
        }

    if (optind < argc) {
        revpath = argv [optind];
        if (optind + 1 < argc)
            id = atoi(argv[optind + 1]);
    } else {
        usage();
        return 2;
    }

    try {
        if (coll) {
            map_colldelta_revidx rev (revpath);
            if (id == -1) {
                ToFile<int64_t> out (stdout);
                for (int i = 0; i < rev.maxid(); i++) {
                    NumOfPos cnt = rev.count (i);
                    if (only_counts) {
                        cout << cnt << "\n";
                        continue;
                    }
                    FastStream *fs = rev.id2poss (i);
                    Labels lab;
                    while (cnt--) {
                        fs->add_labels (lab);
                        out.put (i);
                        out.put (fs->next());
                        out.put (lab[1]);
                    }
                    delete fs;
                }
            } else {
                NumOfPos cnt = rev.count (id);
                if (only_counts) {
                    cout << cnt << "\n";
                } else {
                    FastStream *fs = rev.id2poss (id);
                    Labels lab;
                    while (cnt--) {
                        fs->add_labels (lab);
                        cout << fs->next() << '\t' << lab[1] << '\n';
                    }
                    delete fs;
                }
            }
        } else {
            map_delta_revidx rev (revpath);
            if (id == -1) {
                ToFile<int64_t> out (stdout);
                for (int i = 0; i < rev.maxid(); i++) {
                    NumOfPos cnt = rev.count (i);
                    if (only_counts) {
                        cout << cnt << "\n";
                        continue;
                    }
                    FastStream *fs = rev.id2poss (i);
                    while (cnt--) {
                        out.put (i);
                        out.put (fs->next());
                    }
                    delete fs;
                }
            } else {
                NumOfPos cnt = rev.count (id);
                if (only_counts) {
                    cout << cnt << "\n";
                } else {
                    FastStream *fs = rev.id2poss (id);
                    while (cnt--)
                        cout << fs->next() << '\n';
                    delete fs;
                }
            }
        }
    } catch (exception &e) {
        cerr << e.what() << endl;
        return 1;
    }
    return 0;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
