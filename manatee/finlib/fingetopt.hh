// Copyright (c) 2013  Pavel Rychly

// Fallback command-line option parser for platforms without getopt(3)
// (HAVE_GETOPT unset in config.hh, e.g. Windows builds). It declares a
// minimal getopt with optarg and optind, implemented in replacement.cc; on
// other platforms this header declares nothing and the system getopt is
// used.

#ifndef FINGETOPT_HH
#define FINGETOPT_HH

#include <config.hh>

#if ! HAVE_GETOPT

// Argument of the last option that takes one ("" if missing).
extern const char *optarg;
// Index of the next element of argv to process; starts at 1.
extern int optind;

// Parses the next option in argv, like POSIX getopt: `optstring` lists the
// option characters, a character followed by ':' takes an argument.
// Returns the option character, or -1 when there are no more options or
// the option is unknown.
int getopt (int argc, char * const argv[], const char *optstring);

#endif


#endif
