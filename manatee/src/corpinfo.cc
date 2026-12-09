//  Copyright (c) 2001-2016  Pavel Rychly

// corpinfo: prints information about a corpus, mostly from its
// configuration.
//
// Usage: corpinfo [OPTIONS] CORPNAME
//   -d         print the whole configuration (CorpInfo::dump())
//   -p         print the corpus data directory (PATH)
//   -s         print the corpus size in tokens
//   -w         print token counts of word forms, numbers, alphanumeric
//              strings, punctuation and other values of the default
//              attribute
//   -c         print the path of the corpus configuration file
//   -g OPT     print the value of option OPT; a dotted OPT addresses an
//              attribute, structure or processing section, e.g. word.TYPE
//   -t STRUCT  print the number of STRUCT structures
//   -v         print the Manatee version
//
// Only the first of -d, -p, -s, -w, -c, -g, -t (in this order) is used.
// Without these options, opens the corpus and prints "Corpus CORPNAME
// exists.". Exits with 0 on success, 1 on an error (message on stderr) and 2
// on a usage error.

#include "corpus.hh"
#include "fingetopt.hh"
#include <unistd.h>
#include <iostream>
#include <iomanip>
#include <cstdlib>

using namespace std;

// Prints the usage message to stderr.
void usage (const char *progname) {
    cerr << "Usage: " << progname 
         << " [OPTIONS] CORPNAME\n"
        "Prints basic information of a given corpus.\n"
        "     -d         dump whole configuration\n"
        "     -p         print corpus directory path\n"
        "     -s         print corpus size\n"
        "     -w         print corpus wordform counts\n"
        "     -c         print path to corpus configuration file\n"
        "     -g OPT     print configuration value of option OPT\n"
        "     -t STRUCT  print structure size\n";
}

// Returns the summed corpus frequency of all values of `attr` that match
// the regular expression `pat` (case-sensitive).
unsigned long count_regexp (PosAttr *attr, const char *pat)
{
    unsigned long freq = 0;
    Generator<int> *it = attr->regexp2ids (pat, false);
    while (!it->end()) {
        freq += attr->freq (it->next());
    }
    delete it;
    return freq;
}

// Prints the -w table for corpus `corpname`: the token counts of the values
// of its default attribute that are alphabetic ("wordforms"), numeric,
// alphanumeric (including the former two) and punctuation, the rest
// ("others", if non-zero) and the total.
void print_wordforms_counts (const char *corpname)
{
    Corpus c(corpname);
    PosAttr *attr = c.get_attr ("-", true);
    unsigned long total = attr->size();
    unsigned long freq;

    cout << "wordforms    " << setw(9)
         << count_regexp (attr, "[[:alpha:]]+") << '\n';
    cout << "numbers      " << setw(9) 
         << count_regexp (attr, "[[:digit:]]+") << '\n';
    freq = count_regexp (attr, "[[:alpha:][:digit:]]+");
    total -= freq;
    cout << "alphanumeric " << setw(9) << freq << '\n';
    freq = count_regexp (attr, "[[:punct:]]+");
    total -= freq;
    cout << "punctuation  " << setw(9)  << freq << '\n';
    if (total) 
        cout << "others       " << setw(9) << total << '\n';
    cout << "total        " << setw(9) << attr->size() << '\n';
}

int main (int argc, char **argv)
{
    const char *progname = argv[0];
    const char *corpname;
    bool opt_d = false;
    bool opt_p = false;
    bool opt_s = false; 
    bool opt_w = false;
    bool opt_c = false;
    const char *opt_g = NULL;
    const char *opt_t = NULL;
    {
        // process options
        int c;
        while ((c = getopt (argc, argv, "dpswcg:t:vh?")) != -1)
            switch (c) {
            case 'd':
                opt_d = true;
                break;
            case 'p':
                opt_p = true;
                break;
            case 's':
                opt_s = true;
                break;
            case 'w':
                opt_w = true;
                break;
            case 'c':
                opt_c = true;
                break;
            case 'g':
                opt_g = optarg;
                break;
            case 't':
                opt_t = optarg;
                break;
            case 'v':
                cout << VERSION_STR << endl;
                return 0;
            case '?':
            case 'h':
                usage (progname);
                return 2;
            default:
              abort ();
            }
        if (optind < argc) {
            corpname = argv [optind++];
            if (optind < argc) {
                usage (progname);
                return 2;
            }
        } else {
            usage (progname);
            return 2;
        }
    }
    
    CorpInfo *ci;
    try {
        ci = loadCorpInfo(corpname);
        if (opt_d)
            cout << ci->dump();
        else if (opt_p)
            cout << ci->opts["PATH"] << '\n';
        else if (opt_s)
            cout << Corpus(corpname).size() << '\n';
        else if (opt_w)
            print_wordforms_counts (corpname);
        else if (opt_c)
            cout << ci->conffile << '\n';
        else if (opt_g)
            cout << ci->find_opt (opt_g) << '\n';
        else if (opt_t)
            cout << Corpus(corpname).get_struct(opt_t)->size() << '\n';
        else {
            Corpus c(corpname);
            cout << "Corpus " << corpname << " exists.\n";
        }
        return 0;
    } catch (exception &e) {
        cerr << progname << ": " << e.what() << '\n';
    }
    return 1;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
