#ifndef UTF8_HH
#define UTF8_HH

unsigned int utf8len (const char *bytes);
const char * utf8char (const char *bytes, int n);
const unsigned char * utf8_tolower (const unsigned char *src);

#endif
