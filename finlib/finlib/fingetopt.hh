//  $Id: fingetopt.hh,v 2.0.1.1 2004-03-16 23:28:42 pary Exp $
// Copyright (c) 2003  Pavel Rychly

#ifndef FINLIB_FINGETOPT_HH
#define FINLIB_FINGETOPT_HH

#include <finlib/config.hh>

#if ! HAVE_GETOPT

extern const char *optarg;
extern int optind;

int getopt (int argc, char * const argv[], const char *optstring);

#endif


#endif
