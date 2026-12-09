%{
//  Copyright (c) 2016-2026 Radoslav Rabara, Ondrej Herman, Milos Jakubicek

// Bison grammar of the regular-expression optimizer (see regexopt.hh),
// compiled to regexopt.cc. It contains:
//   - a hand-written lexer (yylex) that splits a regular expression into
//     characters, bracket expressions, quantifiers and other tokens;
//   - a grammar that builds a syntax tree of Node objects
//     (regexoptwalker.cc, included below) for the parts of the pattern
//     that matter for the optimization: alternatives, concatenations,
//     repetitions and runs of known characters;
//   - optimize_regex, which parses a pattern and lets TreeWalker turn the
//     tree into a stream of candidate IDs.
// The parser keeps its state in global variables and is not reentrant.
%}

%define api.prefix {regexopt}
%define parse.error verbose
%define parse.trace

%{

#include "config.hh"
#include "corpus.hh"
#include <cstdio>
#include <cstring>
#include "dynattr.hh"
#include "corp/utf8.hh"
#include <finlib/fsop.hh>
#include <finlib/seek.hh>
#include <iostream>
#include "wordlist.hh"
#include "regexopt.hh"
using namespace std;
#include "regexoptwalker.cc"

string pattern;         // the pattern being parsed
size_t pos;             // byte offset of the lexer in `pattern`
string regexoptErrMsg;  // message of the last parse error

extern "C" {
     int yyparse(void);
     int yylex(void);
     // Stores `msg` with the current character position (1-based) in
     // regexoptErrMsg.
     void yyerror(const char *msg) {
        ostringstream oss;
        oss << "regex optimization parsing error at position " << utf8pos(pattern.c_str(), pos) << ": " << msg;
        regexoptErrMsg = oss.str();
     }
     // Tells the parser that there is no further input.
     int yywrap() {
        return 1;
     }

}

Node *root;  // syntax tree of the last parsed pattern

%}


/* Semantic values: strings of character tokens (allocated with new[]) and
   syntax tree nodes. */
%union {
    const char *str;
    Node *node;
}

/* Tokens produced by yylex:
     ENUM         bracket expression, e.g. "[a-z]"
     ESC          backslash and metacharacter, e.g. "\."
     NOMETA       any other single (UTF-8) character
     BACKREF      backslash and digit
     SPECIAL      backslash and another character, e.g. "\w"
     ZEROANDMORE  "{0}", "{0,}", "{0,n}" or "{,n}"
     ONEANDMORE   "{1}", "{1,}" or "{1,n}"
     MORETHANONE  "{m}", "{m,}" or "{m,n}" with m >= 2
   The rest are the single metacharacters. The grammar does not use
   LBRACE, RBRACE, LBRACKET and RBRACKET (a "{" or "[" that does not start
   a quantifier or bracket expression), so they make the parse fail.
   BISON_OLD_ERR replaces the error token with old bison versions. */
%token ENUM ESC NOMETA BACKREF SPECIAL
%token ONEANDMORE ZEROANDMORE MORETHANONE
%token QUEST STAR PLUS CARET DOLLAR
%token DOT OR LPAREN RPAREN LBRACE RBRACE LBRACKET RBRACKET
%token BISON_OLD_ERR

%type<node> regex nested regAlt regPart regTerm

%type<str> reStr ENUM ESC NOMETA

%destructor { delete $$; } <node>
%destructor { delete[] $$; } <str>


%start program

%%


/* The whole pattern. Stores its tree in `root`; an OR node with a single
   alternative is replaced by that alternative. */
program:
    regex
    {
        root = $1;
        if (root->first == root->last) {
            Node *origRoot = root;
            root = root->first;
            origRoot->first = NULL;
            delete origRoot;
        }
    }
;

/* Alternatives separated by "|" at the top level (regex) or inside
   parentheses (nested). Value: an OR node with one AND node per
   alternative. */
regex:
    regAlt
    {
        $$ = Node::createOr($1);
    }
|   regex OR regAlt
    {
        $$ = $1;
        $$->addChild($3);
    }
;

/* One alternative: a concatenation of parts. Value: an AND node with one
   child per part. */
regAlt:
    regPart
    {
        $$ = Node::createAnd($1);
    }
|   regAlt regPart
    {
        $$ = $1;
        $$->addChild($2);
    }
;

/* A term with an optional quantifier. Value: the term; a TWO node for
   "{m,...}" with m >= 2; a ONE node for "+" and "{1,...}"; a separator
   for "?", "*" and "{0,...}", since the term may then be absent. */
regPart:
    regTerm
    {
        $$ = $1;
    }
|   regTerm MORETHANONE
    {
        $$ = Node::createTwoAndMore($1);
    }
|   regTerm repetOne
    {
        $$ = Node::createOneAndMore($1);
    }
|   regTerm repetZero
    {
        delete $1;
        $$ = Node::createSeparator();
    }
;

/* A single term. Value: for a group, its OR node (or its only
   alternative); a separator for "()"; a STR node for a bracket
   expression (isRegex true) or a character; a separator for the
   separator tokens. */
regTerm:
    LPAREN nested RPAREN
    {
        if ($2->first == $2->last) {
            $$ = $2->first;
            $2->first = NULL;
            delete $2;
        } else {
            $$ = $2;
        }
    }
|   LPAREN RPAREN
    {
        $$ = Node::createSeparator();
    }
|   ENUM
    {
        $$ = Node::createStr($1, true);
        delete[] $1;
    }
|   reStr
    {
        $$ = Node::createStr($1, false);
        delete[] $1;
    }
|   separator
    {
        $$ = Node::createSeparator();
    }
;

/* A literal or escaped character. Value: its string from the lexer. */
reStr:
    NOMETA
    {
        $$ = $1;
    }
|   ESC
    {
        $$ = $1;
    }
;

/* Tokens that match unknown text and interrupt a run of known
   characters. */
separator:
    DOT
|   CARET
|   DOLLAR
|   BACKREF
|   SPECIAL
;

/* Quantifiers requiring at least one occurrence (repetOne) or allowing
   none (repetZero). */
repetOne:
    PLUS
|   ONEANDMORE
;

repetZero:
    QUEST
|   STAR
|   ZEROANDMORE
;

nested:
    regAlt
    {
        $$ = Node::createOr($1);
    }
|   nested OR regAlt
    {
        $$ = $1;
        $$->addChild($3);
    }
;

%%

FastStream *optimize_regex (WordList *attr, const char *regexPattern, const char *encoding) {
    //TODO encoding is ignored (backward compatibility with ANTLR-based parser)
    if (regexPattern == NULL || regexPattern[0] == '\0') {
        return new EmptyStream();
    }
    if (strstr(regexPattern, "(?") || utf8_with_supp_plane (regexPattern)
        || strstr(regexPattern, "\\p") || strstr(regexPattern, "\\x") || getenv ("MANATEE_NOREGEXOPT") != NULL)
        return NULL;
    pattern = regexPattern;
    pos = 0;
    // yydebug = 1;  // set to trace parser state
    if (yyparse())
        throw RegexOptException(regexoptErrMsg);
    FastStream *f = TreeWalker::walk(attr, root);
    delete root;
    return f;
}

// Returns the byte at the lexer position.
char currChar() {
     return pattern[pos];
}

// Returns whether `c` is an ASCII digit.
bool isNumber(char c) {
    return c >= '0' && c <= '9';
}

// If a POSIX character class such as "[:alpha:]" starts at the lexer
// position, moves the position past it and returns true; otherwise
// returns false.
bool tryToReadCharClass() {
    if (pos+1 < pattern.size() && pattern[pos+1] == ':') {
        const int n = 12;
        string charClasses[n] = {"[:alnum:]", "[:alpha:]", "[:blank:]", "[:cntrl:]", "[:digit:]", "[:graph:]", "[:lower:]", "[:print:]", "[:punct:]", "[:space:]", "[:upper:]", "[:xdigit:]"};
        size_t remainingSize = pattern.size()-pos;
        for(int i = 0; i < n; i++) {
            string charClass = charClasses[i];
            if (charClass.size() <= remainingSize && pattern.compare(pos, charClass.size(), charClass) == 0) {
                pos += charClass.size();
                return true;
            }
        }
    }
    return false;
}

#ifdef BISON_OLD
#define REGEXOPTerror BISON_OLD_ERR
#endif

// Reads the decimal number at the lexer position, moves past it and
// returns its value. Returns the error token (and sets regexoptErrMsg) if
// there is no digit at the position.
int parseNumber() {
    if (!isNumber(currChar())) {
        regexoptErrMsg = "invalid number";
        return REGEXOPTerror;
    }
    int from = pos++;
    while (pos < pattern.size() && isNumber(currChar())) {
         pos++;
    }
    string numStr = pattern.substr(from, pos-from);
    return atoi(numStr.c_str());
}

// Returns whether `c` starts a UTF-8 character (is no continuation byte).
inline bool is_utf8char_begin (const unsigned char c)
{
    return (c & 0xc0) != 0x80;
}

// Returns the next token of `pattern` from the lexer position, or 0 at the
// end. For ENUM, ESC and NOMETA, sets yylval.str to the token text,
// allocated with new[] and freed by the grammar. A "[" starts an ENUM if a
// "]" follows after at least one character (POSIX classes and "\]" are
// skipped in the search); a "{" starts a quantifier token if it has the
// form of one; otherwise both are returned as single metacharacters. A
// backslash forms BACKREF, ESC or SPECIAL with the next character. A
// NOMETA token is one whole UTF-8 character.
int yylex() {
    if (pos == pattern.size()) {
        return 0;
    }
    int from = pos;
    char c = pattern[pos++];
    switch (c) {
    case '(':
        return LPAREN;
    case ')':
        return RPAREN;
    case '[':
        // check if it is ENUM: LBRACKET charClass+ RBRACKET
        // fragment charClass: ( (NOMETA|DOT) '-' (NOMETA|DOT)
        //          | ALNUM | ALPHA | BLANK | CNTRL | DIGIT | GRAPH | LOWER
        //          | PRINT | PUNCT | SPACE | UPPER | XDIGIT
        //          | (NOMETA|DOT) )
        if (pos < pattern.size() && currChar() != ']') {
            while (pos < pattern.size()) {
                if (!tryToReadCharClass()) {
                    if (currChar() == '\\' && pos+1 < pattern.size() && pattern[pos+1] == ']') {
                        pos += 2;
                    }
                    if (currChar() != ']') {
                        pos++;
                    } else {
                        pos++;
                        int size = pos-from;
                        char* str = new char[size+1];
                        memcpy(str, &pattern[from], size);
                        str[size] = '\0';
                        yylval.str = str;
                        return ENUM;
                    }
                }
            }
        }
        pos = from+1;
        return LBRACKET;
    case ']':
        return RBRACKET;
    case '{':
        // check if it is ZEROANDMORE: '{0} | {0,}' | '{0,' ('0'..'9')+ '}' | '{,' ('0'..'9')+ '}';
        // or ONEANDMORE:  '{1} | {1,}' | '{1,' ('0'..'9')+ '}';
        // or MORETHANONE:  '{' ('2'..'9')('0'..'9')* ','? '}' | '{' ('2'..'9')('0'..'9')*',' ('0'..'9')+ '}'|'{1' ('0'..'9')+ ','? '}' | '{1' ('0'..'9')+ ',' ('0'..'9')+ '}';
        if (pos+1 < pattern.size()) {
            bool zero = false, one = false, more = false;
            if (isNumber(currChar())) {
                int firstNum = parseNumber();
                switch (firstNum) {
                    case 0:
                        zero = true;
                        break;
                    case 1:
                        one = true;
                        break;
                    default:
                        more = true;
                        break;
                }
            } else if (currChar() == ',') {
                zero = true;
            }
            if (zero || one || more) {
                if (currChar() == ',') {
                    pos++;
                    if (isNumber(currChar()))
                        parseNumber();
                }
                if (currChar() == '}') {
                    pos++;
                    if (zero)
                        return ZEROANDMORE;
                    else if (one)
                        return ONEANDMORE;
                    else
                        return MORETHANONE;
                }
            }
        }
        pos = from+1;
        return LBRACE;
    case '}':
        return RBRACE;
    case '|':
        return OR;
    case '*':
        return STAR;
    case '+':
        return PLUS;
    case '?':
        return QUEST;
    case '.':
        return DOT;
    case '^':
        return CARET;
    case '$':
        return DOLLAR;
    case '\\':
        if (pos < pattern.size()) {
            char next = currChar();
            pos++;
            if (isNumber(next)) {
                return BACKREF;
            }
            if (next == '*' || next == '+' || next == '?' || next == '{' || next == '}' ||
                next == '[' || next == ']' || next == '(' || next == ')' || next == '.' ||
                next == '|' || next == '\\' || next == '^' || next == '$') {
                char *escStr = new char[3];
                escStr[0] = c;
                escStr[1] = next;
                escStr[2] = '\0';
                yylval.str = escStr;
                return ESC;
            }
            return SPECIAL;
        }
        break;
    }
    char *noMetaStr = new char[7]();
    noMetaStr[0] = c;

    for(size_t i = 1; i < 7 && !is_utf8char_begin(currChar()); i++) {
        c = pattern[pos++];
        noMetaStr[i] = c;
    }

    yylval.str = noMetaStr;
    return NOMETA;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
