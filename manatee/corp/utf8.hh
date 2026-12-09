//  Copyright (c) 2011-2016  Pavel Rychly, Milos Jakubicek

// Helpers for NUL-terminated UTF-8 strings: counting and locating
// characters, validation, and locale-independent case conversion with
// built-in Unicode tables (implemented in utf8.cc).

#ifndef UTF8_HH
#define UTF8_HH

#include <stdint.h>

// Returns the number of characters in `bytes`.
unsigned int utf8len (const char *bytes);
// Returns the number of characters that start at or before byte offset
// `idx`, i.e. the 1-based character position of that byte.
uint64_t utf8pos (const char *bytes, uint64_t idx);
// Returns whether `bytes` contains a byte 0xF0 or above, i.e. the lead
// byte of a character outside the Basic Multilingual Plane.
bool utf8_with_supp_plane (const char *bytes);
// Returns the bytes of the n-th character (0-based) packed into an
// integer, for comparing characters; 0 if n is negative or too large.
int64_t utf8char (const char *bytes, int n);
// Return `src` in lower or upper case. Characters without a mapping in the
// built-in table stay unchanged (upper-casing misses some mappings, see
// uni_toupper in utf8.cc). The result is in a static buffer shared by
// both functions and overwritten by the next call; throws std::bad_alloc
// if it cannot be enlarged.
const unsigned char * utf8_tolower (const unsigned char *src);
const unsigned char * utf8_toupper (const unsigned char *src);
// Returns a pointer into `bytes` to its last `n` characters (all of
// `bytes` if it is shorter).
const char * utf8suffix (const char *bytes, int n);
// Returns `bytes` with its first character in upper case, in a static
// buffer overwritten by the next call.
const unsigned char * utf8_capital (const unsigned char *bytes);
// Checks `bytes` for valid UTF-8 (well-formed sequences, no overlong
// forms). Returns 0 if invalid, 1 if pure ASCII, 2 if valid and
// containing non-ASCII characters.
const int utf8valid(const unsigned char *bytes);

#endif
