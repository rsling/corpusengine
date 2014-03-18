// Copyright (c) 1999-2010  Pavel Rychly, Milos Jakubicek

#ifndef FINLIB_REGPREF_HH
#define FINLIB_REGPREF_HH

#include <finlib/config.hh>

#if defined FINLIB_USE_REGEX
#include <cstdlib>
#include <regex.h>
#elif defined FINLIB_USE_PCRE
#include <pcre.h>
#include <pcreposix.h>
#elif defined FINLIB_USE_ICU
#include <unicode/ucnv.h>
#include <unicode/regex.h>
#endif

class regexp_pattern
{
protected:
#if defined FINLIB_USE_REGEX
    regex_t *comp;
#elif defined FINLIB_USE_PCRE
    pcre *comp;
#elif defined FINLIB_USE_ICU
    UConverter *conv;
    RegexPattern *comp;
#endif
    const char *locale;
    const char *encoding;
    char *pat;
    char *pref;
    int options;
    bool no_meta, anything;
    regexp_pattern () {}
    regexp_pattern (regexp_pattern &rp) {}
public:
    regexp_pattern (const char *pattern, const char *loc = 0,
                    const char *enc = 0, bool ignorecase = false,
                    int addopt = 0);
    ~regexp_pattern();
    const char *prefix() {return pref;};
    bool compile();
    bool match (const char *str);
    bool no_meta_chars() {return no_meta;}
    bool any() {return anything;}
};

#ifdef FINLIB_USE_PCRE
const unsigned char *get_pcre_lower_table (const char *locale);
const unsigned char *get_pcre_collate_table (const char *locale);
#endif

#endif //REGPREF_HH

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
