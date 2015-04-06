// Copyright (c) 2014  Milos Jakubicek

#include <finlib/writelex.hh>
#include <iostream>

using namespace std;

void usage (const char *progname)
{
    cerr << "usage: " << progname <<" LEX_FILE_PATH" << endl
         << "Adds items to lexicon, appends if lexicon exists" << endl
        ;
}

int main(int argc, char **argv)
{
    const char *progname = argv[0];
    string lexname;
    {
        // process options
        int c;
        while ((c = getopt (argc, argv, "?h")) != -1)
            switch (c) {
            case '?':
            case 'h':
                usage (progname);
                return 2;
            default:
                cerr << "unknown option (" << c << ")\n";
                usage (progname);
                return 2;
            }

        if (optind < argc) {
            lexname = argv [optind++];
        } else {
            usage (progname);
            return 2;
        }
    }

    try {
		write_lexicon lex (lexname, 50000);
        string str;
        while (getline (cin, str))
            lex.str2id (str.c_str());
    } catch (exception &e) {
        cerr << progname << '[' << lexname << "]:" << e.what() << endl;
        return 1;
    }
    return 0;
}
// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
