// Copyright (c) 2014-2016  Milos Jakubicek

// mkregexattr: builds the regular expression optimization attribute of an
// attribute: for each character n-gram (1 to NGRLENGTH characters, UTF-8
// aware) of the lexicon values, with "^" and "$" marking the start and end
// of a value, the IDs of the values containing it. Manatee opens it as the
// dynamic attribute ATTR.regex and uses it to narrow down the lexicon
// entries a regular expression can match. encodevert runs it for
// attributes with more than 10000 lexicon items (unless NOREGEXOPT).
//
// Usage: mkregexattr CORPUS ATTR   (ATTR may be STRUCT.ATTR)
//        mkregexattr ATTRPATH     (path of the attribute files, no suffix)
// Output: ATTRPATH.regex.lex* and .fsa (the n-grams) and the reverse index
// ATTRPATH.regex.rev* (value IDs per n-gram).

#include "lexicon.hh"
#include "writelex.hh"
#include "consumer.hh"
#include "posattr.hh"
#include "corpus.hh"
#include "utf8.hh"
#include <iostream>

using namespace std;

#define NGRLENGTH 3

// Returns whether the byte `c` starts a UTF-8 character (is not a
// continuation byte).
inline bool is_utf8char_begin (const unsigned char c)
{
    return (c & 0xc0) != 0x80;
}

int main (int argc, char **argv)
{
    try {
        string attrpath = "";

        switch (argc) {
        default:
            fputs ("usage: mkregexattr corpus attr\n", stderr);
            fputs ("       mkregexattr attrpath\n", stderr);
            return 2;
        case 3:
            attrpath = Corpus(argv[1]).get_conf("PATH") + argv[2];
            break;
        case 2:
            attrpath = argv[1];
        }
        string path = attrpath + ".regex";
        lexicon *lex = new_lexicon (attrpath);

#ifdef LEXICON_USE_FSA3
        write_fsalex wl (path, true, false);
#else
        write_lexicon wl (path, 500000, false);
#endif
        RevFileConsumer *rev = RevFileConsumer::create (path);

        int did, id, id_range = lex->size();
        for (id = 0; id < id_range; id++) {
            string s = string("^").append(lex->id2str(id)).append("$");
            size_t bytes = s.size();
            size_t len = utf8len (s.c_str());
            const char *end = s.c_str() + bytes;
            for (size_t l = 1; l <= NGRLENGTH && l <= len; l++) {
                const char *str = s.c_str();
                for (size_t i = 0; i < len - l + 1; i++) {
                    const char *in = str;
                    const char *next = NULL;
                    size_t n = l + 1;
                    while (in != end && n) {
                        if (is_utf8char_begin(*in)) {
                            n--;
                            if (n == l - 1) // position after first character
                                next = in;
                        }
                        in++;
                    }
                    char *curr_end = (char*) in - (!n);
                    char tmp_end = *curr_end;
                    *curr_end = '\0';
                    did = wl.str2id (str);
                    rev->put (did, id);
                    *curr_end = tmp_end;
                    if (!next)
                        break;
                    else
                        str = next;
                }
            }
        }
        delete rev;
    } catch (exception &e) {
        cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:

