// Copyright (c) 2021  Pavel Rychly, Milos Jakubicek

// cfreqs: frequency distribution of the hits of a CQL query (test tool).
//
// Usage: cfreqs CORPUS QUERY [CRITERION [LIMIT [SUBCORPUS]]]
//   CORPUS:    corpus name or configuration file path
//   QUERY:     CQL query (`;` is appended)
//   CRITERION: frequency criterion as for Corpus::freq_dist(); default
//              "word -1", the word before each hit
//   LIMIT:     minimum frequency of a listed item; default 0
//   SUBCORPUS: subcorpus file to restrict the hits to
//
// Prints one line per item, in no particular order: the value (values of
// several criteria separated by vertical tabs), its frequency and its norm
// (the token count of the text type if the first criterion is a structure
// attribute, else 0), separated by tabs. The arguments are not checked.

#include "cqpeval.hh"
#include "subcorp.hh"
#include <iostream>

using namespace std;

int main (int argc, char **argv) 
{
	Corpus *c = new Corpus(argv[1]);

	if (argc > 5)
		c = new SubCorpus (c, argv[5]);
	RangeStream *result = c->filter_query (eval_cqpquery((string(argv[2]) + ';').c_str(), c));

	string context = "word -1";
	if (argc > 3)
		context = argv[3];

	int limit = 0;
	if (argc > 4)
		limit = atoi (argv[4]);
    
	vector<string> words;
	vector<NumOfPos> freqs;
	vector<NumOfPos> norms;
	c->freq_dist (result, context.c_str(), limit, words, freqs, norms);

	for (size_t i = 0; i < words.size(); i++)
		cout << words[i] << '\t' << freqs[i] << '\t' << norms[i] << '\n';
}
