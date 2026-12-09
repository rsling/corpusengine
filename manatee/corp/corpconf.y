/* Bison grammar and hand-written lexer of the corpus configuration
   (registry) file; bison generates loadconf.cc from it.

   The file consists of option lines "NAME value" and definitions
   "ATTRIBUTE name", "STRUCTURE name" and "PROCESS name", each optionally
   followed by a block: "{", a newline, nested lines and "}". NAME is
   [A-Z][A-Za-z0-9]*. A value is an unquoted word
   [a-z0-9/.][a-zA-Z0-9/._-]*, a string in double or single quotes that
   contains no such quote and no newline, or "AT word", which stands for
   "@word". "#" starts a comment up to the end of the line. The options are
   described in manatee/doc/corpconf.txt.

   loadCorpInfo (declared in corpconf.hh) finds the file, parses it into a
   tree of CorpInfo nodes and fills in default option values. The parser
   keeps its state in global variables and is not reentrant. */

%define parse.error verbose

%{
#include <fstream>
#include <iostream>
#include <cstring>
#include <cerrno>
#include "corpconf.hh"
#include "config.hh"
#include "sys/stat.h"

using namespace std;

// The node that options are currently added to: the corpus node, or the
// node of the definition whose { } block is being parsed.
CorpInfo* result;

string s;               // content of the file being parsed
static size_t pos;      // lexer position in `s`
static size_t lineno;   // current line number, from 1
string fname;           // path of the file being parsed
string corpConfErrMsg;  // message of the last syntax error

const int errorCtxLen = 30; // length of printed context

// Returns the text before the error position for an error message: up to
// `errorCtxLen` characters, cut at the start of the line if that is closer.
string errorLeftCtx() {
    size_t ctxStart = 0;
    if (pos > errorCtxLen) {
        // print from the beginning of line or just previous `errorCtxLen` chars
        ctxStart = pos - errorCtxLen;
        size_t lineEnd = s.find('\n', ctxStart);
        if (lineEnd != string::npos) {
            size_t lineStart = lineEnd+1;
            if (lineStart < pos)
                ctxStart = lineStart;
        }
    }
    auto u = s.substr(ctxStart, pos-ctxStart);
    return u;
}

// Returns the text from the error position for an error message: up to
// `errorCtxLen` characters, cut at the end of the line if that is closer.
string errorRightCtx() {
    size_t ctxLen = s.size() - pos;
    if (pos+errorCtxLen < s.size()) {
        // print the line from the end or just previous `errorCtxLen` chars
        ctxLen = errorCtxLen;
        size_t lineEnd = s.find('\n', pos + 1);
        if (lineEnd != string::npos && lineEnd <= pos + errorCtxLen)
            ctxLen = lineEnd - pos;
    }
    return s.substr(pos, ctxLen);
}

// Stores the error message for error `s` in `corpConfErrMsg`: file name,
// line number and the context, with "<*>" marking the error position.
void setErrorMsg(const char *s) {
    stringstream ss;
    ss << "error '" << s << "' while parsing corp conf " << fname
        << " on line " << lineno << ": " << endl;
    ss << errorLeftCtx() << "<*>" << errorRightCtx();
    corpConfErrMsg = ss.str();
}

extern "C" {
     int yyparse(void);
     int yylex(void);
     // Called by the parser on a syntax error; records the message.
     void yyerror(const char* s) {
         setErrorMsg(s);
     }
     // Returns 1 (no further input), like a flex yywrap function.
     int corpconfwrap() {
        return 1;
     }
}
%}

/* Semantic values: `ci` a CorpInfo node, `val` a string allocated with
   new[]. */
%union{
    CorpInfo* ci;
    const char* val;
}

/* Tokens: the keywords ATTRIBUTE, STRUCTURE, PROCESS and AT; braces;
   PATH an unquoted word, ATTR an option name, STR the content of a quoted
   string; NL a newline. BISON_OLD_ERR stands in for the error token YYerror
   of bison versions before 3.6 (see BISON_OLD below). */
%token KW_ATTRIBUTE KW_STRUCTURE KW_PROCESS KW_AT
%token LBRACE RBRACE PATH ATTR STR NL
%token BISON_OLD_ERR

%type <val> value PATH ATTR STR
%type <ci> statement outerBlock

/* Free semantic values that the parser discards during error recovery. */
%destructor { delete $$; } <ci>
%destructor { delete[] $$; } <val>

%start config

%%

/* The whole file; creates the corpus node in `result`. */
config:
    {
        result = new CorpInfo();
    }
    block
;

/* A sequence of lines separated by newlines; empty lines are allowed. */
block:
    /* empty */
|   line
|   line NL block
|   NL block
;

/* A definition "ATTRIBUTE name", "STRUCTURE name" or "PROCESS name": adds
   a new node to the attributes, structures or processes of `result`; the
   semantic value is the new node. */
statement:
    KW_ATTRIBUTE value
    {
        $$ = new CorpInfo();
        result->attrs.push_back (std::pair<std::string,CorpInfo*>($2, $$));
        delete [] $2;
    }
|   KW_STRUCTURE value
    {
        $$ = new CorpInfo();
        result->structs.push_back (std::pair<std::string,CorpInfo*>($2, $$));
        delete [] $2;
    }
|   KW_PROCESS value
    {
        $$ = new CorpInfo();
        result->procs.push_back (std::pair<std::string,CorpInfo*>($2, $$));
        delete [] $2;
    }
;

/* A definition followed by "{": makes the new node the current `result`;
   the semantic value is the previous `result`, restored after the block. */
outerBlock: // block before nested block: outerBlock { block }
    statement
    {
        $$ = result;
        result = $1;
    }
;

/* A definition, a definition with a { } block, or an option "NAME value",
   which sets option NAME of `result`. On a syntax error inside a { }
   block, error recovery skips the rest of the line and parsing goes on; a
   syntax error outside blocks makes the parse fail. */
line:
    statement
|   outerBlock LBRACE NL block RBRACE
    {
        result = $1;
    }
|   ATTR value
    {
        result->opts[$1] = $2;
        delete [] $1;
        delete [] $2;
    }
|   error // consume error
;

/* An option value or definition name: an unquoted word, the content of a
   quoted string, or "AT word" giving "@word". The semantic value is a new
   string allocated with new[]. */
value:
    PATH
    {
        $$ = $1;
    }
|   STR
    {
        $$ = $1;
    }
|   KW_AT PATH
    {
        char* c = new char[strlen($2)+2];
        c[0] = '@';
        c[1] = '\0';
        strcat(c, $2);
        delete [] $2;
        $$ = c;//"@" + $2;
    }
;

%%

// Returns the character at the lexer position.
char corpconfCurrChar() {
     return s[pos];
}

// True for an ASCII letter.
bool corpconfIsAlpha(char c) {
     return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z');
}

// True for an ASCII digit.
bool corpconfIsNumber(char c) {
     return '0' <= c && c <= '9';
}

// If `keyword` follows at the lexer position and is not followed by a
// letter (nor by the end of the file), moves past it and returns true.
bool tryToReadKeyword(string keyword) {
     size_t end = pos + keyword.size();
     if (end < s.size() && s.substr(pos, keyword.size()) == keyword && !corpconfIsAlpha(s[end])) {
          pos = end;
          return true;
     }
     return false;
}

// Returns a copy of `str` allocated with new[].
char* copyStr(string str) {
    char* cstr = new char[str.size()+1];
    str.copy(cstr, str.size());
    cstr[str.size()] = '\0';
    return cstr;
}

// The lexer: returns the next token of `s` from the lexer position and
// sets `yylval` for tokens with a value (a new[] string). Skips blanks and
// comments and counts lines. Returns 0 at the end of the input and the
// error token YYerror, with an error message set, for an unterminated
// string or an unexpected character. With bison before 3.6 (BISON_OLD),
// BISON_OLD_ERR is returned instead of YYerror.
#ifdef BISON_OLD
#define YYerror BISON_OLD_ERR
#endif
int yylex() {
    if (pos == s.size()) {
        return 0;
    }
    // skip white spaces
    while (corpconfCurrChar() == ' ' || corpconfCurrChar() == '\t') {
        pos++;
        if (pos == s.size()) {
            return yylex();
        }
    }
    // keywords
    if (tryToReadKeyword("ATTRIBUTE"))
        return KW_ATTRIBUTE;
    if (tryToReadKeyword("STRUCTURE"))
        return KW_STRUCTURE;
    if (tryToReadKeyword("PROCESS"))
        return KW_PROCESS;
    if (tryToReadKeyword("AT"))
        return KW_AT;

    char c = corpconfCurrChar();
    int start = pos++;

    // skip comment
    if (c == '#') {
        while (pos < s.size() && corpconfCurrChar() != '\n'){
            pos++;
        }
        return yylex();
    }

    if (c == '\n' || c == '\r') {
        lineno += 1;
        return NL;
    }
    if (c == '{')
        return LBRACE;
    if (c == '}')
        return RBRACE;

    // attr ('A'..'Z') ('A'..'Z'|'0'..'9')*
    if (c >= 'A' && c <= 'Z') {
        for (; pos < s.size() && (corpconfIsAlpha(corpconfCurrChar()) || corpconfIsNumber(corpconfCurrChar())); pos++){
            // empty
        }
        yylval.val = copyStr(s.substr(start, pos-start));
        return ATTR;
    }

    // path
    // ('a'..'z'|'0'..'9'|'/'|'.') ('a'..'z'|'A'..'Z'|'0'..'9'|'/'|'.'|'-'|'_')*
    if ((c >= 'a' && c <= 'z') || corpconfIsNumber(c) || c == '/' || c == '.') {
        for (; pos < s.size(); pos++) {
            c = s[pos];
            if (!corpconfIsAlpha(c) && !corpconfIsNumber(c) && c != '/' && c != '.' && c != '-' && c != '_')
                break;
        }
        yylval.val = copyStr(s.substr(start, pos-start));
        return PATH;
    }

    // str ('"' (~('"'|'\n'))* '"' | '\'' (~('\''|'\n'))* '\'')
    // str = string between quotes
    bool simple = (c == '\'');
    bool doubled = (c == '"');
    if (simple || doubled) {
        char apostrophe = c;
        int strBeg = pos;
        while(true) {
            if (pos == s.size() || s[pos] == '\n') {
                setErrorMsg("wrong format of PATH!");
                return YYerror;
            }
            if (s[pos] == apostrophe)
                break;
            pos++;
        }
        yylval.val = copyStr(s.substr(strBeg, pos-strBeg));
        pos++;
        return STR;
    }

    setErrorMsg("Unexpected end of input!");
    return YYerror;
}

// Returns the content of file `filename`; throws errno (an int) if it
// cannot be opened.
string getFileContent(const char *filename) {
    ifstream in(filename, ios::in | ios::binary);
    if (in) {
        std::string contents;
        in.seekg(0, std::ios::end);
        contents.resize(in.tellg());
        in.seekg(0, std::ios::beg);
        in.read(&contents[0], contents.size());
        in.close();
        return(contents);
    }
    throw(errno);
}

// Default registry directory list, used if MANATEE_REGISTRY is not set;
// configure can set it.
#ifndef MANATEE_REGISTRY_STR
#define MANATEE_REGISTRY_STR "/corpora/registry"
#endif

CorpInfo *loadCorpInfoDefaults (const std::string &corp_name_or_path) {
    return loadCorpInfo(corp_name_or_path, false);
}

CorpInfo *loadCorpInfoNoDefaults (const std::string &corp_name_or_path) {
    return loadCorpInfo(corp_name_or_path, true);
}

CorpInfo *loadCorpInfo (const std::string &corp_name_or_path, bool no_defaults) {
    string configPath;
    ifstream input;
    struct stat dirstat;
    const char *registry = MANATEE_REGISTRY_STR;
    if (getenv ("MANATEE_REGISTRY") != NULL) {
        registry = getenv ("MANATEE_REGISTRY");
    }
    if (corp_name_or_path[0] != '.' && corp_name_or_path[0] != '/' && strlen(registry) > 0) {
        // find first config in ':' separated list of directories
        istringstream rs (registry);
        string regdir;
        while (getline (rs, regdir, ':')) {
            configPath = regdir + "/" + corp_name_or_path;
            if (stat(configPath.c_str(), &dirstat) != -1) {
                if ((dirstat.st_mode & S_IFMT) == S_IFDIR) {
                    continue; // skip directories since they succeed to be "opened" and !fail()
                }
            }
            input.open (configPath.c_str());
            if (!input.fail()) {
                break;
            }
        }
    } else {
        configPath = corp_name_or_path;
        if (stat(configPath.c_str(), &dirstat) != -1) {
            if ((dirstat.st_mode & S_IFMT) != S_IFDIR) {
                input.open (configPath.c_str());
            }
        }
    }
    if (input.fail() || !input.is_open()) {
        throw CorpInfoNotFound (configPath);
    }
    input.close();

    pos = 0;
    lineno = 1;
    s = getFileContent(configPath.c_str());
    fname = configPath;

    int ret = yyparse();
    if (ret != 0) {
        delete result;
        throw runtime_error(corpConfErrMsg);
    }

    result->conffile = configPath;
    if (!no_defaults) {
        result->set_defaults(result, CorpInfo::Corpus_type);
    }
    return result;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
