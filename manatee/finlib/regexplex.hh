// Copyright (c) 1999-2026  Pavel Rychly, Milos Jakubicek

// Regular-expression and comparison lookups in a lexicon: find the IDs of
// the values matching a pattern (regexp2ids(), regexp2strids(), implemented
// in regexplex.cc) or the positions of these values in the corpus through
// the reverse index (regexp2poss(), compare2poss()). A pattern always has to
// match the whole value. The lookups use the analysis of regexp_pattern
// (regpref.hh) to avoid matching every value of the lexicon: an exact
// lookup for a literal pattern or a disjunction of literals, and a prefix
// search for a pattern with a literal prefix. Callers may pass a stream of
// candidate IDs (e.g. from optimize_regex(), regexopt.hh) instead.

#ifndef REGEXPLEX_HH
#define REGEXPLEX_HH

#include "fsop.hh"
#include "regpref.hh"
#include "generator.hh"
#include "lexicon.hh"
#include <config.hh>
#include <memory>

#if defined DARWIN
#include <libiberty.h>
#endif

// Returns a stream (owned by the caller) of the positions of all values of
// lexicon `lex` that match `pattern`, merged from the reverse index `rev`.
//   rev:        reverse index with id2poss() and maxpos(), e.g. delta_revidx
//   locale:     locale for the regular expression library, or NULL
//   encoding:   encoding of the values; "utf-8" enables UTF-8 matching
//   ignorecase: match case-insensitively; not applied to a pattern without
//               metacharacters (looked up exactly) or to the literal prefix
//               used to select candidates
//   filter_fs:  stream of candidate IDs in ascending order, or NULL to use
//               all values with the pattern's literal prefix; always deleted
// A pattern that matches anything (".*") yields all positions; an invalid
// pattern yields an empty stream.
template <class Revidx>
FastStream *regexp2poss (Revidx &rev, lexicon *lex, const char *pattern,
                         const char *locale = NULL, const char *encoding = NULL, 
                         bool ignorecase = false, FastStream* filter_fs = NULL)
{
    std::unique_ptr<FastStream> filter_fs_ptr(filter_fs);
    regexp_pattern pat (pattern, locale, encoding, ignorecase);

    if (pat.any())
        return new SequenceStream (0, rev.maxpos() - 1, rev.maxpos());

    if (pat.no_meta_chars()) {
        // pat.prefix has been de-escaped
        int id = lex->str2id (pat.prefix());
        if (id < 0)
            return new EmptyStream();
        else
            return rev.id2poss (id);
    }

    std::vector<std::string> *parts = pat.disjoint_parts();
    if (parts->size() && !ignorecase) {
        // pattern has form (word1|word2|word3|...)
        std::vector<FastStream*> *fsv = new std::vector<FastStream*>;
        for (size_t i = 0; i < parts->size(); i++) {
            int id = lex->str2id ((*parts)[i].c_str());
            if (id >= 0)
                fsv->push_back (rev.id2poss (id));
        }
        return QOrVNode::create (fsv);
    }

    if (pat.compile())
        return new EmptyStream();

    filter_fs_ptr.release();
    if (!filter_fs) {
        Generator<int> *ids = lex->pref2ids (pat.prefix());
        if (ids->end()) {
            delete ids;
            return new EmptyStream();
        }
        filter_fs = new Gen2Fast<int> (ids);
    }

    std::vector<FastStream*> *fsv = new std::vector<FastStream*>;
    fsv->reserve(32);
    Position id, finval = filter_fs->final();
    while ((id = filter_fs->next()) < finval) {
        if (pat.match (lex->id2str (id)))
            fsv->push_back(rev.id2poss (id));
    }
    delete filter_fs;
    return QOrVNode::create (fsv);
}

// Returns a stream (owned by the caller) of the positions of all values of
// `lex` that compare to `pattern` as requested, using strverscmp() (numbers
// within the strings are compared by value).
//   order:      < 0 for values <= `pattern`, > 0 for values >= `pattern`;
//               0 yields an empty stream
//   ignorecase: not used
template <class Revidx>
FastStream *compare2poss (Revidx &rev, lexicon *lex, const char *pattern,
                         int order, bool ignorecase = false)
{
    std::vector<FastStream*> *fsv = new std::vector<FastStream*>;
    fsv->reserve(32);
    for (int id = 0; id < lex->size(); id++) {
        const char *str = lex->id2str (id);
        int cmp = strverscmp(str, pattern);
        if ((order < 0 && cmp <= 0) || (order > 0 && cmp >= 0)) {
            FastStream *s = rev.id2poss (id);
            fsv->push_back(s);
        }
    }
    return QOrVNode::create (fsv);
}

// Returns a generator (owned by the caller) of the IDs of the values of
// `lex` that match `pattern`. The order of the IDs depends on the pattern:
// ascending, or in sorted order of the values for a prefix search.
//   locale, encoding: as in regexp2poss()
//   ignorecase:       match case-insensitively (all values are then tested,
//                     unless the pattern matches anything)
//   filter_pattern:   if not NULL or empty, exclude the values matching it
//   filter_fs:        stream of candidate IDs in ascending order, used
//                     instead of the prefix search if the pattern has a
//                     literal prefix; always deleted
// An invalid pattern or filter pattern yields an empty generator.
Generator<int> *regexp2ids (lexicon *lex, const char *pattern,
        const char *locale = NULL, const char *encoding = NULL,
        bool ignorecase = false, const char *filter_pattern = NULL,
        FastStream *filter_fs = NULL);

// Like regexp2ids(), but the generator also yields the values, mostly in
// sorted order of the values (in ascending ID order for a disjunction of
// literals or with `filter_fs`). Unlike regexp2ids(), an empty
// `filter_pattern` is compiled too (it excludes only the empty value).
IdStrGenerator *regexp2strids (lexicon *lex, const char *pattern,
        const char *locale = NULL, const char *encoding = NULL,
        bool ignorecase = false, const char *filter_pattern = NULL, FastStream *filter_fs = NULL);

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
