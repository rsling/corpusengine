// Copyright (c) 2000-2004  Pavel Rychly

// Portability shim for large-file seeking: makes fseeko and ftello (64-bit
// off_t offsets) available everywhere by mapping them to fseek and ftell on
// platforms that lack them (HAVE_FSEEKO unset in config.hh).

#ifndef SEEK_HH
#define SEEK_HH

#include <config.hh>
#include <cstdio>

#ifndef HAVE_FSEEKO
#define fseeko fseek
#define ftello ftell
#endif


#endif
