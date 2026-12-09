// Copyright (c) 2016-2020 Pavel Rychly, Milos Jakubicek

// tstregexopt: test tool for the regular expression optimiser.
//
// Usage: tstregexopt [CORPUS [ATTR]] < REGEX
//   CORPUS defaults to "susanne", ATTR to "word"
//
// Reads a regular expression from the first line of standard input and
// passes it to optimize_regex() with the character n-gram index of ATTR
// (ATTR.regex, written by mkregexattr), opened as a dynamic attribute of
// type "index". Prints to standard output the stream's lower and upper
// bound of the number of IDs, the strings of up to 45 of the ATTR IDs it
// yields and their total number;
// "Stream is null" if the optimiser does not handle the expression,
// "Nothing found!" if the stream is empty. Errors are printed to standard
// output too; the exit status is always 0.

#include "seek.hh"
#include <cstdio>
#include "config.hh"
#include "corpus.hh"
#include "dynattr.hh"
#include "regexopt.hh"
#include <iostream>

using namespace std;

int main (int argc, const char **argv) {
	const char *corpname = "susanne";
    const char *attr = "word";
	if (argc > 1) {
		corpname = argv[1];
        if (argc > 2)
            attr = argv[2];
	}
	string inputQuery;
	try {
		getline(cin, inputQuery);
		Corpus *corp = new Corpus(corpname);
		PosAttr *src = corp->get_attr(attr);
		DynFun *fun = createDynFun ("", "internal", "lowercase"); // lowercase = dummy
        PosAttr *a = createDynAttr ("index", src->attr_path + ".regex",
                                    src->name + ".regex", fun, src, src->locale,
                                    false);
		printf ("Corpus %s found.\n", corpname);
		FastStream *f = optimize_regex (a, inputQuery.c_str(), NULL);
	    puts ("Stream gained.");
        if (f == NULL)
            puts ("Stream is null");
        else if (f->peek() >= f->final()) {
            puts ("Nothing found!");
        } else {
            printf("stream: min=%lli max=%lli\n",f->rest_min(),f->rest_max());
            int maxlines = 45;
            Labels lll;
            int rescount = 0;
            int id;
            while (maxlines-- && (id = f->next()) < f->final()) {
                rescount++;
                printf ("%s\n", src->id2str (id));
            }
            while (f->next() < f->final())
                rescount++;
            printf ("stream: finished %i\n", rescount);
        }
        delete f;
	} catch (exception &e) {
        printf ("exception: %s\n", e.what());
    } catch(RegexOptException *e) {
        printf ("exception: %s\n", e->what());
    }
	return 0;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
