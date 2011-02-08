//  $Id: seek.hh,v 2.0.1.1 2004-03-16 23:28:42 pary Exp $
// Copyright (c) 2000-2004  Pavel Rychly

#ifndef FINLIB_SEEK_HH
#define FINLIB_SEEK_HH

#include <finlib/config.hh>
#include <cstdio>

#ifndef HAVE_FSEEKO
#define fseeko fseek
#define ftello ftell
#endif


#endif
