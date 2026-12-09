// Copyright (c) 2016-2020 Milos Jakubicek

// Regular-expression optimizer for lexicon searches. An attribute may have
// a ".regex" n-gram attribute (built by mkregexattr) whose values are all
// character n-grams of up to 3 characters of the attribute's values, with
// "^" and "$" marking the start and end of a value, and which maps each
// n-gram to the IDs of the values containing it. optimize_regex uses it to
// restrict the values that have to be matched against a pattern to those
// containing the n-grams the pattern requires. Implemented in the bison
// grammar regexopt.y and in regexoptwalker.cc.

#ifndef REGEXOPT_HH
#define REGEXOPT_HH

#include "frstream.hh"
class WordList;

// Computes candidate IDs for the regular expression `pat`.
//   a:        the ".regex" n-gram attribute of the attribute searched
//   pat:      the regular expression (matched against whole values)
//   encoding: not used
// Returns a new stream (owned by the caller) of IDs of the searched
// attribute that contain all character n-grams `pat` requires; an empty
// stream for an empty pattern; NULL if no restriction can be derived,
// either because the pattern has no literal parts or because it uses
// "(?", "\p", "\x" or characters outside the Basic Multilingual Plane, or
// if the environment variable MANATEE_NOREGEXOPT is set. Throws
// RegexOptException if the pattern cannot be parsed. Not reentrant: the
// parser uses global state.
FastStream * optimize_regex (WordList *a, const char *pat, const char *encoding);

// Error in optimize_regex; what() starts with "regexopt: ".
class RegexOptException: public std::exception {
    const std::string _what;
public:
    RegexOptException (const std::string &name)
	:_what ("regexopt: " + name) {}
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~RegexOptException() throw() {}
};

#endif
