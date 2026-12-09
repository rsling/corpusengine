// Copyright (c) 2006-2026  Pavel Rychly

// dumpdtext: dumps the delta-compressed text of an attribute (.text file).
//
// Usage: dumpdtext [-r|-i|-s] PATH
//   PATH: attribute path without suffix, e.g. CORPPATH/word; PATH.text (in
//         any delta format, not the int format) is read, and without an
//         option the lexicon PATH.lex* or PATH.fsa as well
//   -r    write (ID, position) of every position as 64-bit integers, the
//         input format of mkdrev
//   -i    print the ID at each position, one per line
//   -s    print only the number of positions
//
// Without an option, prints the string at each position, one per line, to
// standard output. Exits with 1 on an error and 2 on a usage error.

#include <config.hh>
#include "lexicon.hh"
#include "binfile.hh"
#include "bitio.hh"
#include "fromtof.hh"
#include <iostream>
#include <cstdlib>

using namespace std;

// Prints the usage message to stderr.
void usage()
{
    cerr << "usage: dumpdtext [-r] DELTATEXT+LEX_PATH\n"
         << "         -r     revidx dump\n"
         << "         -i     id dump\n"
         << "         -s     only print size and exit\n"
        ;
}


int main (int argc, char **argv) 
{
    //const char *progname = argv[0];
    string path;
    bool revidxdump = false;
    bool iddump = false;
    bool onlysize = false;
    {
        // process options
        int c;
        while ((c = getopt (argc, argv, "?ris")) != -1)
            switch (c) {
            case '?':
                usage();
                return 2;
            case 'r':
                revidxdump = true;
                break;
            case 'i':
                iddump = true;
                break;
            case 's':
                onlysize = true;
                break;
            default:
                cerr << "unknown option (" << c << ")\n";
                usage();
                return 2;
            }
        
        if (optind +1 == argc) {
            path = argv [optind];
        } else {
            usage();
            return 2;
        }
    }

    try {
        BinCachedFile<unsigned char> text (path + ".text");
        typedef read_bits<BinCachedFile<unsigned char>::const_iterator,
            uint8_t, uint64_t> bits_t;
        int64_t text_size;
        {
            bits_t bits (text.at (16));
            bits.delta(); // skip seg_size
            text_size = bits.delta() -1;
        }
        if (onlysize) {
            cout << text_size << '\n';
            return 0;
        }
        bits_t bits (text.at (32));
        
        if (revidxdump) {
            ToFile<int64_t> out(stdout);
            int64_t curr = 0;
            while (text_size--) {
                out.put(bits.delta() -1);
                out.put(curr++);
            }
        } else if (iddump) {
            while (text_size--)
                cout << (bits.delta() -1) << '\n';
        } else {
            lexicon *lex = new_lexicon (path);
            while (text_size--)
                cout << lex->id2str (bits.delta() -1) << '\n';
            delete lex;
        }
    } catch (exception &e) {
        cerr << e.what() << endl;
        return 1;
    }
    return 0;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
