// Copyright (c) 2013  Milos Jakubicek

// Logging helpers of finlib: a timestamp prefix for progress and error
// messages on standard error (currtime, the CERR macro) and the finlib
// version string. Implemented in log.cc. A file using CERR must include
// <iostream> itself.

#ifndef LOG_HH
#define LOG_HH

// Returns the current local time formatted as "[YYYYMMDD-HH:MM:SS] " (with a
// trailing space). The string lives in a static buffer that the next call
// overwrites; not thread-safe.
const char *currtime();
// Returns the version string of finlib, e.g. "2.36.7".
// extern "C" so that it can be checked by autoconf
extern "C" const char *finlib_version();
// Starts a message on std::cerr with the current timestamp, as in
// `CERR << "done\n";`.
#define CERR std::cerr << currtime()

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
