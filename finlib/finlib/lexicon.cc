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

