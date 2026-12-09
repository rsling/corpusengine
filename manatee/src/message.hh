// Copyright (c) 2001-2003  Pavel Rychly

// message: numbered progress and error messages of command-line tools,
// printed as "PROG ID[N]: text".

#ifndef MESSAGES_HH
#define MESSAGES_HH

#include <cstdio>
#include "fingetopt.hh"

// Prints the numbered messages of a command-line tool, one per line, as
// "PROG ID[N]: text": PROG is the base name of the program, ID an optional
// label (such as the output file) and N the message number. Owns its copy
// of the program name.
class message
{
    FILE *outf;
    char *progname;             // "PROG ID"
    int msg_num;                // number of the last message
public:
    // Prints messages of program `prog` with label `id` to `out`; see
    // setup().
    message (const char *prog, const char *id=NULL, FILE *out = stderr);
    // Prints messages without program name to standard error.
    message ();
    ~message ();
    // Sets the program name (the base name of the path `prog`), the
    // optional label `id` and the output `out`, and restarts the numbering.
    // Name and label together are cut at 1023 bytes.
    void setup (const char *prog, const char *id=NULL, FILE *out = stderr);
    // Prints the next message: `msg` is a printf format, followed by its
    // arguments; a newline is added.
    void operator() (const char *msg, ...);
};


#endif
