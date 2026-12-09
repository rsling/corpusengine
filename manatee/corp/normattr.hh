//  Copyright (c) 2016  Milos Jakubicek

// Factory for normalized attributes, opened by attribute names of the form
// "src@norm" (e.g. "word@lemma"): they show the values of `src`, but
// searching for a value finds all positions whose `norm` value is one of
// those that co-occur with it. Implementation in normattr.cc.

#ifndef NORMATTR_HH
#define NORMATTR_HH

#include "posattr.hh"

// Creates the normalized attribute "src@norm". Needs the reverse index
// `src->attr_path`@`norm->name` built by mknormattr; throws
// FileAccessError if it is missing. The new attribute (owned by the
// caller) does not own `src` and `norm`.
PosAttr *createNormPosAttr (PosAttr *src, PosAttr *norm);
#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
