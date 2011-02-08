// 	$Id: message.hh,v 2.1 2004-03-29 14:02:55 pary Exp $
// Copyright (c) 2001-2003  Pavel Rychly

#ifndef MESSAGES_HH
#define MESSAGES_HH

#include <cstdio>
#include <finlib/fingetopt.hh>

class message
{
    FILE *outf;
    char *progname;
    int msg_num;
public:
    message (const char *prog, const char *id=NULL, FILE *out = stderr);
    message ();
    ~message ();
    void setup (const char *prog, const char *id=NULL, FILE *out = stderr);
    void operator() (const char *msg, ...);
};


#endif
