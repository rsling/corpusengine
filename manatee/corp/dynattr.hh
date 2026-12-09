//  Copyright (c) 2000-2017  Pavel Rychly, Milos Jakubicek

// Factory for dynamic positional attributes: attributes whose values are
// computed from another (source) attribute by a transformation function
// (DYNAMIC, DYNLIB, FUNTYPE, FROMATTR, DYNTYPE and TRANSQUERY options of
// the corpus configuration, see doc/corpconf.txt). The implementation
// classes are in dynattr.cc. The same mechanism opens the ".regex" n-gram
// attributes used by the regular-expression optimizer (regexopt.hh).

#ifndef DYNATTR_HH
#define DYNATTR_HH

class PosAttr;
#include "dynfun.hh"
#include <string>

// Creates a dynamic attribute of the given kind.
//   type:      DYNTYPE: "plain" or "default" (display only: pos2str and
//              textat work, IDs and searching do not), "lexicon" (adds
//              the attribute's own lexicon, so IDs and frequency
//              distributions work) or "index"/"freq" (adds the reverse
//              index from the attribute's values to source IDs, so
//              searching works too)
//   apath:     path prefix of the attribute's own files (lexicon,
//              .lex.ridx, reverse index)
//   n:         attribute name
//   fun:       transformation function applied to source values; the new
//              attribute takes ownership and deletes it
//   from:      source attribute (FROMATTR)
//   locale:    locale of the attribute; empty means the source's locale
//   trasquery: TRANSQUERY: apply `fun` also to query strings before
//              looking them up
//   ownedByCorpus: if false, the dynamic attribute deletes `from` when
//              it is deleted itself
// Returns a new attribute owned by the caller. Throws AttrNotFound for an
// unknown type and FileAccessError if the attribute's files are missing.
PosAttr *createDynAttr (const std::string &type, const std::string &apath, 
            const std::string &n,
            DynFun *fun, PosAttr *from, const std::string &locale,
            bool trasquery=false, bool ownedByCorpus = true);

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
