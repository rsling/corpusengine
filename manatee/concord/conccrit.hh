//  Copyright (c) 1999-2013  Pavel Rychly, Milos Jakubicek

// Sort and frequency criteria and context specifications of concordances:
// Concordance::criteria, prepare_criteria(), which parses a criteria
// string (implemented in conccrit.cc), and prepare_context(), which parses
// a context specification (implemented in concctx.cc).

#ifndef CONCCRIT_HH
#define CONCCRIT_HH

#include "concord.hh"

/**
 * criteria for sorting concordance or freq. distribution of concordance
 */
class Concordance::criteria {
public:
    char separator; // between the values of the positions of a range
    const char *multisep; // MULTISEP of a multivalue attribute, else NULL
    criteria(): separator('\t'), multisep (NULL) {}
    virtual ~criteria();
    // Appends the sort key(s) of the current line of `r` to `v`.
    virtual void push (RangeStream *r, std::vector<std::string> &v) =0;
    // Returns the value for the current line of `r` with the options
    // applied and, unless `case_retro`, turned into a locale sort key. The
    // string may be a static buffer, valid until the next call.
    virtual const char *get (RangeStream *r, bool case_retro=false) =0;
    // Returns the attribute of the criterion, NULL if it has none.
    virtual PosAttr *get_attr();
};

// Parses criteria string `critstr` and appends one new criteria object per
// item to `vec`; the caller deletes them. `r` is the stream the criteria
// will read. Items are whitespace-separated pairs "ATTR CTX":
//   ATTR: a positional attribute or structure attribute (e.g. "doc.id"),
//         optionally followed by '/' and options: i = ignore case, r =
//         retrograde (reversed strings), e = empty value for a range that
//         ends before it begins, n = attribute IDs instead of strings,
//         L<locale> = collation locale (must come last); "^" = line group;
//         a structure name = number of the structure containing the KWIC
//         beginning, as "STRUCT#N"
//   CTX:  a context (see prepare_context()), e.g. "-1<0", or a range of
//         two contexts "FROM~TO", e.g. "0~0>0" for the whole KWIC
void 
prepare_criteria (Corpus *c, RangeStream *r, const char *critstr,
                  std::vector<Concordance::criteria*> &vec);

// Parses context specification `ctxstr` and returns a new context; the
// caller deletes it. A left context (`toleft`) yields the first position
// of the context, a right context the last one. Syntax:
//   N[<K|>K]  N tokens from the beginning ('<') or the last token ('>') of
//             the KWIC (K = 0) or of collocation K; without '<' or '>', a
//             left context counts from the KWIC beginning, a right one
//             from its last token. "-5<0": 5 tokens before the KWIC
//   N:STRUCT  beginning (left context) or end (right context) of the
//             structure STRUCT containing that base position; |N| > 1
//             moves |N|-1 structures backwards (N < 0) or forwards; at most
//             maxctx tokens away. 0:STRUCT is the base position itself;
//             for an unknown structure, 3 tokens are used
//   N#        about N characters: N/2+1 tokens, trimmed to N characters
//             when KWICLines formats the line
//   a,CORP    boundary of the alignment segment (ALIGNSTRUCT) at the KWIC;
//             for an aligned corpus CORP other than `c` itself, widened to
//             all segments mapped together by CORP's ALIGNDEF; the KWIC
//             boundary if `c` has no ALIGNSTRUCT
//   maxctx: maximum distance in tokens, 0 = MAXCONTEXT of the corpus
Concordance::context*
prepare_context (Corpus *c, const char *ctxstr, bool toleft, int maxctx=0);

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
