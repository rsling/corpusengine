// Copyright (c) 2001-2016  Pavel Rychly

// Entry points of the CQL evaluator: parse a CQL query and turn it into a
// tree of stream operations over the corpus indexes. The parser and the
// evaluation live in the bison grammar cqpeval.y (generated cqpeval.cc). The
// evaluator keeps its state in global variables, so it is not reentrant.

#ifndef CQPEVAL_HH
#define CQPEVAL_HH

#include "frstream.hh"
#include "corpus.hh"

// Raised when a CQL query cannot be parsed or evaluated. what() holds the
// error message; errors found while parsing include the character position
// near which they occurred.
class EvalQueryException: public std::exception {
    const std::string _what;
public:
    EvalQueryException (const std::string &name)
     :_what (name) {}
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~EvalQueryException() throw() {}
};


// Evaluates a CQL query against a corpus.
//   query: the CQL query; it may end with a single `;`
//   corp:  the queried corpus; attributes, structures and aligned corpora
//          named in the query are resolved in it
// Returns a new range stream of the matches, owned by the caller; numeric
// labels of the query (`1:[...]`) are reported through add_labels().
// Throws EvalQueryException on a syntax error, an unknown attribute or
// structure, or an empty or NULL argument.
RangeStream *eval_cqpquery (const char *query, Corpus *corp);
// Evaluates a single-position attribute expression, that is the contents of
// a CQL `[...]` without the brackets (e.g. `word="a.*" & tag!="N.*"`).
// If `corp` is a Structure, the attributes are its structure attributes and
// the result yields structure numbers instead of token positions.
// Returns a new stream of the matching positions, owned by the caller.
// Throws EvalQueryException like eval_cqpquery().
FastStream *eval_cqponepos (const char *query, Corpus *corp);


#endif
