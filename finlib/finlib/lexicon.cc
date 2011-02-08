// 	$Id: lexicon.cc,v 2.0.1.1 2004-03-16 23:28:42 pary Exp $	
// Copyright (c) 1999-2002  Pavel Rychly

#include <finlib/lexicon.hh>


int plain_strcmp (const char *a, const char *b)
{
     while (*a && *a == *b) {
	  a++; b++;
     }
     return *a - *b;
}

int prefstrcmp (const char *pref, const char *str)
{
     while (*pref && *pref == *str) {
	  pref++; str++;
     }
     return *pref ? *pref - *str : 0;
}

