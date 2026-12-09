// Copyright (c) 1999-2015  Pavel Rychly, Milos Jakubicek

// regexp_pattern: a regular expression matched against whole strings, with
// an analysis of the pattern that lets lexicon lookups avoid testing every
// value (see regexplex.hh). The regular expression library is chosen at
// configure time: POSIX regex (USE_REGEX, the default), PCRE (USE_PCRE),
// PCRE2 (USE_PCRE2) or ICU (USE_ICU). Implemented in regpref.cc.

#ifndef REGPREF_HH
#define REGPREF_HH

#include <config.hh>
#include <vector>
#include <string>

#if defined USE_REGEX
#include <cstdlib>
#include <regex.h>
#elif defined USE_PCRE
#include <pcre.h>
#include <pcreposix.h>
#elif defined USE_PCRE2
#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>
#include <pcre2posix.h>
#elif defined USE_ICU
#include <unicode/ucnv.h>
#include <unicode/regex.h>
using namespace icu;
#endif

// A compiled regular expression with its analysis. The constructor analyses
// the pattern; compile() must succeed before match() can return true. The
// analysis ignores one pair of parentheses around the whole pattern; with
// PCRE, PCRE2 and ICU, backslash-escaped metacharacters count as literals.
// Not copyable.
class regexp_pattern
{
protected:
#if defined USE_REGEX
    regex_t *comp;
#elif defined USE_PCRE
    pcre *comp;
#elif defined USE_PCRE2
    pcre2_code *comp;
    pcre2_match_data *md;
#elif defined USE_ICU
    UConverter *conv;
    RegexPattern *comp;
#endif
    const char *locale;         // not owned
    const char *encoding;       // not owned
    char *pat;                  // the pattern as given to the library
    char *pref;                 // literal prefix, unescaped
    int options;                // compile flags of the library
    bool no_meta, anything, disjunct;
    std::vector<std::string> disparts;
    regexp_pattern () {}
    regexp_pattern (regexp_pattern &rp) {}
    // Returns a pointer to the first character of `p` that is in `meta` and
    // not escaped by a backslash (escapes are not recognized with POSIX
    // regex), or NULL.
    const char *find_meta (const char *p, const char *meta);
    // Removes backslash escapes from `str` in place (not with POSIX regex).
    void unescape (char *str);
public:
    // Analyses `pattern`; does not compile it.
    //   loc:        locale name; with PCRE, selects the character tables
    //   enc:        encoding of the strings; "utf-8" (any case) enables
    //               UTF-8 matching; with ICU, the converter to use
    //   ignorecase: match case-insensitively
    //   addopt:     additional compile flags of the library
    // `loc` and `enc` are not copied. Throws std::bad_alloc if memory runs
    // out.
    regexp_pattern (const char *pattern, const char *loc = 0,
                    const char *enc = 0, bool ignorecase = false,
                    int addopt = 0);
    ~regexp_pattern();
    // Returns the literal prefix found by the analysis, unescaped: the part
    // before the first metacharacter, without a last character made
    // optional by a following ?, * or {; the whole pattern if
    // no_meta_chars(); "" if the pattern contains an unescaped |.
    const char *prefix() {return pref;};
    // Compiles the pattern. Returns true on error.
    bool compile();
    // Returns true if the whole of `str` matches; false if the pattern is
    // not compiled.
    bool match (const char *str);
    // Returns true if the pattern contains no metacharacters, so that
    // (matched case-sensitively) it matches only prefix().
    bool no_meta_chars() {return no_meta;}
    // Returns true if the pattern consists of ".*" only (one or more times)
    // and so matches any string.
    bool any() {return anything;}
    // Returns the alternatives of a pattern of the form "word1|word2|..."
    // without other metacharacters, unescaped; empty for other patterns.
    // The vector belongs to the object.
    std::vector<std::string>* disjoint_parts() {return &disparts;}
};

#ifdef USE_PCRE
// Returns the PCRE character tables for `locale` (made with
// pcre_maketables() under that LC_CTYPE on first use and cached), or NULL
// for NULL, "", "C" and "POSIX". The tables start with the lower-case
// mapping of the 256 byte values.
const unsigned char *get_pcre_lower_table (const char *locale);
// Returns the collation table stored after the standard PCRE tables of
// `locale`, or NULL like get_pcre_lower_table(). Only the built-in tables
// (BUILDIN_PCRE_TABLES) have such a table; with tables made by
// pcre_maketables() the pointer is past their end.
const unsigned char *get_pcre_collate_table (const char *locale);
#endif

#endif //REGPREF_HH

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
