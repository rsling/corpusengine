// Copyright (c) 1999-2024  Pavel Rychly, Milos Jakubicek

/*
 * Built-in transformation functions for dynamic attributes, selected with
 * DYNLIB "internal" and DYNAMIC <function name> in the corpus configuration
 * (see doc/corpconf.txt). The file is not compiled on its own: dynfun.cc
 * includes it (inside extern "C", but compiled as C++) and lists the
 * functions in its internal_funs table.
 *
 * Every function takes the source value as first argument; the further
 * arguments are ARG1 and ARG2, and the FUNTYPE to use is given with each
 * function. Positions and lengths count bytes unless the name starts with
 * utf8. The result points to a static buffer (or into the input) and is
 * valid until the next call of the same function or of one sharing its
 * buffer; the functions are not thread-safe.
 */

/* Returns the n-th byte (1-based) of x as a one-character string, or ""
   if x is shorter than n. FUNTYPE i. */
const char * getnchar (const char* x, int n)
{
    static char ch[2] = " ";
    if ((int)strlen (x) < n)
        ch[0] = '\0';
    else
        ch[0] = x[n-1];
    return ch;
}

/* Finds the first occurrence of the byte attr in x and returns attr
   followed by the next byte; "" if attr does not occur. FUNTYPE c. */
const char * getnextchar (const char* x, const char attr)
{
    static char ch[3] = "  ";
    ch[0] = '\0';
    while (*x) {
        if (*x++ == attr) {
            ch[0] = attr;
            ch[1] = *x;
            break;
        }
    }
    return ch;
}

/* Returns up to len bytes (at most 10) following the first occurrence of
   the byte attr in x; "" if attr does not occur. FUNTYPE ci. */
const char * getnextchars (const char* x, const char attr, int len)
{
    static char ch[11] = " ";
    char *s;
    if (len > 10)
        len = 10;
    while (*x) {
        if (*x++ == attr) {
            ch[0] = *x;
            break;
        }
    }
    for (s=ch; *x && len; len--)
        *s++ = *x++;
    *s = 0;
    return ch;
}

/* Returns the first len bytes of x (all of x if it is shorter; "" for a
   negative len). FUNTYPE i. */
const char * getfirstn (const char* x, int len)
{
    static int ressize = 32;
    static char *result = (char *) malloc(ressize);
    if (len < 0)
        len = 0;
    if (ressize <= len) {
        ressize = len + 1;
        result = (char *) realloc (result, ressize);
    }
    strncpy (result, x, len);
    result[len] = '\0';
    return result;
}

/* Splits x at the byte sep and returns the n-th field (1-based); "" if
   there are fewer than n fields. FUNTYPE ci. The result may share the
   buffer of getfirstn. */
const char * getnbysep (const char* x, const char sep, int n)
{
    const char *p;
    while ((p = strchr (x, sep))) {
        if (--n)
            x = p + 1;
        else
            break;
    }
    if (!p) return (n == 1) ? x : "";
    return getfirstn (x, p - x);
}

/* Returns the part of x before the first occurrence of the byte sep, or
   all of x if sep does not occur. FUNTYPE c. */
const char * getfirstbysep (const char* x, const char sep)
{
    const char *p = strchr (x, sep);
    if (!p) return x;
    return getfirstn (x, p - x);
}

/* Returns the last len bytes of x (all of x if it is shorter). FUNTYPE i. */
const char * getlastn (const char* x, int len)
{
    int x_len = strlen(x);
    if (x_len <= len)
        return x;
    static int ressize = 32;
    static char *result = (char *) malloc(ressize);
    if (len < 0)
        len = 0;
    if (ressize <= len) {
        ressize = len + 1;
        result = (char *) realloc (result, ressize);
    }
    strcpy (result, x + x_len - len);
    result[len] = '\0';
    return result;
}

/* Returns the last len characters of the UTF-8 string x (all of x if it is
   shorter), or U+FFFD if x is not valid UTF-8. FUNTYPE i. */
const char * utf8getlastn (const char* x, int len)
{
    if (!utf8valid((const unsigned char*) x)) return "\xef\xbf\xbd";
    return utf8suffix (x, len);
}

/* Returns x without its last cnt bytes ("" if x is not longer than cnt).
   FUNTYPE i. */
const char * striplastn (const char* x, int cnt)
{
    return getfirstn (x, strlen (x) - cnt);
}

/* Lowercases x byte by byte with tolower() in the LC_CTYPE locale `locale`
   (suitable for single-byte encodings only). As a side effect, LC_CTYPE
   stays set to `locale`. FUNTYPE s, ARG1 the locale name. */
const char * lowercase (const char* x, const char *locale)
{
    static char *result = NULL;
    static size_t ressize = 0;
    size_t len = strlen (x);
    if (ressize <= len) {
        ressize = len + 1;
        result = (char *) realloc (result, ressize);
    }
    char *r;
    const char *prev_locale = setlocale (LC_CTYPE, locale);
    for (r = result; *x; x++, r++)
        *r = tolower (*x);
    setlocale (LC_CTYPE, prev_locale);
    *r = '\0';
    return result;
}

/* Public domain suffixes from tlds.h: top-level domains and second-level
   suffixes under which domains are registered, such as "co.uk". */
#define TLD(tld) tld,
static const std::unordered_set<std::string> tlds = {
    #include "tlds.h"
};
#undef TLD

/* Like url2domain, but if the last two labels of the host name form a
   public suffix listed in tlds.h (such as "co.uk"), returns one label
   more: url3domain("http://www.bbc.co.uk/news", 2) is "bbc.co.uk".
   FUNTYPE i. */
const char * url3domain (const char* url, int level)
{
    static char *result = NULL;
    static size_t ressize = 0;
    const char *firstslash = strchr (url, '/');
    if (firstslash && firstslash != url &&
        *(firstslash - 1) == ':' && *(firstslash + 1) == '/')
        url = firstslash + 2; // skip protocol name
    if (!strncmp(url, "www.", 4))
        url += 4;
    const char *end = url;
    while (*end && *end != '/')
        end++;
    while (end != url && (isdigit (*(end - 1)) || *(end - 1) == ':'))
        end--; // skip port number
    const char *beg = (level ? end : url);
    if(level) {
        level++;
        const char* parts[level];
        while (level--) {
            if (beg != url)
                beg--;
            while (beg != url && *beg != '.')
                beg--;
            parts[(sizeof parts / sizeof *parts) - level - 1] = beg == url ? beg : beg + 1;
        }

        if((sizeof parts / sizeof *parts) >= 2) {
            std::string s(parts[1], end - parts[1]);
            if (tlds.count(s)) {
                beg = parts[(sizeof parts / sizeof *parts) - 1];
            } else {
                beg = parts[(sizeof parts / sizeof *parts) - 2];
            }
        }
    }

    size_t len = end - beg;
    if (ressize <= len) {
        ressize = len + 1;
        result = (char *) realloc (result, ressize);
    }
    strncpy (result, beg, len);
    result[len] = '\0';
    return result;
}

/* Extracts the host name from the URL `url`: drops a leading "proto://"
   and "www.", everything from the first "/" on, and any trailing digits
   and colons (to remove a port number). Returns the last `level` labels
   of the host name, or the whole host name if level is 0 or the name has
   fewer labels: url2domain("http://www.bbc.co.uk/news", 2) is "co.uk".
   FUNTYPE i. */
const char * url2domain (const char* url, int level)
{
    static char *result = NULL;
    static size_t ressize = 0;
    const char *firstslash = strchr (url, '/');
    if (firstslash && firstslash != url &&
        *(firstslash - 1) == ':' && *(firstslash + 1) == '/')
        url = firstslash + 2; // skip protocol name
    if (!strncmp(url, "www.", 4))
        url += 4;
    const char *end = url;
    while (*end && *end != '/')
        end++;
    while (end != url && (isdigit (*(end - 1)) || *(end - 1) == ':'))
        end--; // skip port number
    const char *beg = (level ? end : url);
    while (level--) {
        if (beg != url)
            beg--;
        while (beg != url && *beg != '.')
            beg--;
    }
    if (beg != url)
        beg++;
    size_t len = end - beg;
    if (ressize <= len) {
        ressize = len + 1;
        result = (char *) realloc (result, ressize);
    }
    strncpy (result, beg, len);
    result[len] = '\0';
    return result;
}


/* Transliterates x from `encoding` to ASCII with iconv ("ASCII//TRANSLIT")
   in the LC_CTYPE locale `locale`, which stays set after the call. The
   iconv handle is kept open for the next call with the same encoding; if
   it cannot be opened, an error is printed to stderr. FUNTYPE ss, ARG1
   the encoding, ARG2 the locale. */
const char * ascii (const char *x, const char *encoding, const char *locale)
{
    const char *prev_locale = setlocale (LC_CTYPE, locale);
    static iconv_t iconv_h = (iconv_t) -1;
    static char enc[32] = "";
    if (iconv_h == (iconv_t) -1 || strcmp (enc, encoding)) {
        if (iconv_h != (iconv_t) -1)
            iconv_close (iconv_h);
        iconv_h = iconv_open ("ASCII//TRANSLIT", encoding);
        if (iconv_h == (iconv_t) -1) {
            const char err[] = "error opening iconv: ";
            char *err_msg = (char*) malloc(sizeof(err) + strlen(encoding));
            strcpy(err_msg, err);
            strcat(err_msg, encoding);
            perror(err_msg);
            errno = 0;
            free(err_msg);
        }
        strncpy (enc, encoding, sizeof(enc)-1);
    }
    static size_t ressize = 32;
    static char *result = (char *) malloc(ressize);
    size_t len = strlen (x);
    if (ressize <= len) {
        ressize = len + 1;
        result = (char *) realloc (result, ressize);
    }
    char *in = (char*) x, *out = result;
    size_t in_len = len, out_len = ressize;
    iconv (iconv_h, &in, &in_len, &out, &out_len);
    result [ressize - out_len] = '\0';
    setlocale (LC_CTYPE, prev_locale);
    return result;
}

/* The next three functions change the case of a UTF-8 string with the
   built-in Unicode tables of utf8.cc, independently of the locale. They
   return U+FFFD if src is not valid UTF-8. FUNTYPE 0. */

/* Returns src in lower case. */
const char * utf8lowercase (const char *src)
{
    if (!utf8valid((const unsigned char*) src)) return "\xef\xbf\xbd";
    return (const char*) utf8_tolower ((const unsigned char*) src);
}

/* Returns src in upper case. */
const char * utf8uppercase (const char *src)
{
    if (!utf8valid((const unsigned char*) src)) return "\xef\xbf\xbd";
    return (const char*) utf8_toupper ((const unsigned char*) src);
}

/* Returns src with its first character in upper case. */
const char * utf8capital (const char *src)
{
    if (!utf8valid((const unsigned char*) src)) return "\xef\xbf\xbd";
    return (const char*) utf8_capital ((const unsigned char*) src);
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
