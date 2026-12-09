//  Copyright (c) 2012  Pavel Rychly, Milos Jakubicek

// Factory for positional attributes of TYPE "UNIQUE": every position has
// its own value, so the value ID equals the token position and only the
// lexicon is stored. Implementation in pauniq.cc.

#ifndef PAUNIQATTR_HH
#define PAUNIQATTR_HH

#include "posattr.hh"

// Opens the UNIQUE attribute whose files have the path prefix `path`.
//   n:         attribute name
//   locale, enc: locale and encoding of the values
//   text_size: not used
// Returns a new attribute owned by the caller; throws FileAccessError if
// the lexicon is missing.
PosAttr *createUniqPosAttr (const std::string &path, const std::string &n,
                            const std::string &locale, const std::string &enc,
                            int text_size = 0);
#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
