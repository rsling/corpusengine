// Copyright (c) 2013  Pavel Rychly

#ifndef FINLIB_FINGETOPT_HH
#define FINLIB_FINGETOPT_HH

#include <finlib/config.hh>

#if ! FINLIB_HAVE_GETOPT

extern const char *optarg;
extern int optind;

int getopt (int argc, char * const argv[], const char *optstring);

#endif


#endif
