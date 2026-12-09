//  Copyright (c) 2012-2013  Pavel Rychly

// dumplevel: lists the changes stored in a token level file (multi-level
// tokenization, levels.hh), such as the alignment mapping
// CORPPATH/align.OTHERCORPUS of a corpus with ALIGNDEF.
//
// Usage: dumplevel FILE
//   FILE: the level file; its index FILE.idx is read as well
//
// Prints one line per change to standard output: its type (keep, concat,
// delete, insert or morph), the number of original and of new tokens as
// "N-M", and the original and new start positions as "<ORGPOS,NEWPOS>".
// Exits with 1 on an error.

#include "log.hh"
#include "config.hh"
#include "levels.hh"
#include <iostream>

using namespace std;

int main (int argc, const char **argv)
{
    if (argc != 2) {
         cerr << "usage: dumplevel INPUTFILE\n";
        return 1;
    }
    try {
        MLTStream *ls = full_level(new_TokenLevel(argv[1]));
        const char *chdesc [] = {"keep", "concat", "delete", "insert", "morph"};

        while (! ls->end()) {
            cout << chdesc[ls->change_type() -1] << ' ' 
                 << ls->change_size() << '-' << ls->change_newsize() << " <"
                 << ls->orgpos() << ',' << ls->newpos() << ">\n";
            ls->next();
        }
    } catch (exception &e) {
        cerr << "dumplevel error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
