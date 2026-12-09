/* Parser and evaluator of CQL, the corpus query language (bison grammar;
   bison generates cqpeval.cc, the declarations are in cqpeval.hh).

   eval_cqpquery() and eval_cqponepos() store the query in global variables
   and run the parser. The hand-written lexer yylex() at the end of this file
   first returns a pseudo token that selects the start rule: START_QUERY
   parses a full query, START_ONEPOS only an attribute expression as found
   inside `[...]`.

   There is no separate syntax tree. The rule actions evaluate the query
   bottom-up while it is parsed: each one builds a stream object over the
   streams of its parts, so the parse yields a tree of stream operations
   over the corpus indexes whose root is the result. Most of the search
   happens lazily, when the caller iterates over that stream. Two kinds of
   streams occur:
   - FastStream (finlib/fstream.hh): an ascending stream of single
     positions, e.g. from PosAttr::regexp2poss(), combined by QAndNode,
     QOrNode, QNotNode and QMoveNode (finlib/fsop.hh). Within a structure
     tag (`<s id="1">`) the positions are structure numbers.
   - RangeStream (finlib/frstream.hh): a stream of ranges [beg, end) of
     token positions, end exclusive, combined by the operations of frsop.hh
     and parsop.hh (concatenation, repetition, union, within, containing,
     complement, global conditions).
   Token sequences of a fixed length stay FastStreams of their start
   positions as long as possible, because those operations are cheaper;
   see struct evalResult.

   Semantic values (%union):
   - fs, rs:  a FastStream or RangeStream;
   - evalRes: a (part of a) token sequence, see struct evalResult;
   - fc:      the condition tree of a global condition (parsop.hh);
   - str:     a name or string literal from the lexer, allocated with new[];
              the action that uses it frees it with DELA;
   - num, repData, globop: a number, repetition bounds, the comparison of
     a frequency condition.
   Each action takes ownership of the streams of its right-hand side and
   hands them on to the stream it builds; the %destructor declarations free
   the values that are discarded when parsing fails.

   Outline of a query (`!` negates, `|` separates alternatives):
     query      := sequence [& global-condition]
                 | query [!]within X | query [!]containing X
     sequence   := [!]seq | sequence '|' [!]seq
     seq        := repetition+
     repetition := atom [* + ? {n,m}] | <s> | </s> | <s/>
     atom       := position | ( sequence ) | ( query-with-within )
     position   := [N:] ( "regexp" | [attribute-expression] | []
                         | (meet ...) | (union ...) )

   Names of attributes, structures and aligned corpora are resolved in
   currCorp: the queried corpus, an aligned corpus inside an aligned part
   (`within corpname: ...`) or a structure inside a structure tag. Errors
   thrown by the corpus layer inside TRY ... CATCH actions are turned into
   parse errors; a failed parse makes eval() throw EvalQueryException.
   Thesaurus queries (`~`), ws() and term() are only available when the
   engine is compiled with SKETCH_ENGINE; otherwise they are errors.

   Bison prefixes the generated parser symbols with `cql` (api.prefix), so
   yyparse() is cqlparse() in the generated code.  */

%define api.prefix {cql}
%define parse.error verbose

%{

#include "config.hh"
#include "finlib/fstream.hh"
#include "frsop.hh"
#include "corpus.hh"
#include "parsop.hh"
#include "utf8.hh"
#include "cqpeval.hh"

#include <iostream>

using namespace std;

// Message of the last error, set by yyerror().
string errMsg;

// Lexer state: the query being parsed, the current byte offsets in it and
// the mode (true: attribute expression only, see eval_cqponepos()).
string query;
static ssize_t pos = -1;  // position after the current lexer token
static ssize_t startpos = -1;  // position before the current lexer token
static bool onepos = false;

extern "C" {
     int yyparse(void);
     int yylex(void);
     // Stores the error message `s` in errMsg, extended by the character
     // (not byte) position of the current token in the query.
     void yyerror(char const* s) {
          stringstream ss;
          ss << s << " near position " << utf8pos(query.c_str(), startpos);
          errMsg = ss.str();
     }
     // yywrap() hook of flex lexers: returns 1, i.e. no further input.
     int cqlwrap() {
          return 1;
     }
}

// Evaluation state. defaultCorp is the queried corpus and lastPosition its
// last token position. currCorp is the corpus in which names are resolved:
// defaultCorp, the aligned corpus alCorp inside an aligned part (tmpCorp
// keeps the corpus to return to), or the structure currStruc inside a
// structure tag.
Corpus* currCorp, *alCorp, *tmpCorp;
Corpus* defaultCorp;
Structure* currStruc;
Position lastPosition;

// Returns the attribute `name` of currCorp: a positional attribute, or a
// structure attribute inside a structure tag. Throws if there is none.
PosAttr* getAttr(string name) {
     return currCorp->get_attr(name);
}

// Same as getAttr(string).
PosAttr* getAttr(const char* name) {
     string s(name);
     return getAttr(s);
}

// Copies the first `len` bytes of `s`, replacing the escapes \" and \\ by
// the characters they stand for; other backslashes are kept for the regular
// expression engine. Returns a NUL-terminated string allocated with new[].
char* unescapeString(const char* s, size_t len) {
     char* unescaped = new char[len+1];
     size_t i, j;
     for (i = 0, j = 0; i < len; i++, j++) {
          if (s[i] == '\\' && i + 1 < len && (s[i + 1] == '"' || s[i + 1] == '\\'))
               i++;
          unescaped[j] = s[i];
     }
     unescaped[j] = '\0';
     return unescaped;
}

// Direction arguments of PosAttr::compare2poss() for `<=` and `>=`.
const int WORD_LESS_OR_EQUALS = -1;
const int WORD_GREATER_OR_EQUALS = 1;
// All attribute matches are case-sensitive; the grammar has no case flag.
const bool ignoreCase = false;

// Comparison of a frequency condition `f(N.attr) OP number`: the operator
// and whether its result is negated.
struct globOp {
     FilterCondFreq::Op op;
     int neg;
};

// Bounds of a repetition operator; max -1 means unbounded.
struct rep {
     int min, max;
};

// Value of a (part of a) token sequence. Exactly one of the two streams is
// set:
// - f: the start positions of the matches of a sequence of fixed length,
//   which is fcount tokens;
// - r: the matches as ranges, for everything else (variable length,
//   structures, within, alternatives of different lengths, ...).
// The value owns its stream until it is handed on to another stream.
struct evalResult {
     RangeStream* r;
     FastStream* f;
     int fcount;
     // Returns the matches as a range stream: `r`, or `f` wrapped in a
     // Pos2Range yielding [p, p + fcount). The returned stream takes over
     // `f`, so call this at most once per value.
     RangeStream* toRangeStream() {
          if (f != NULL) {
               return new Pos2Range(f, 0, fcount);
          }
          return r;
     }
     // Returns the complement (`!seq`): the stretches of the queried corpus
     // between the matches, as ranges (RQoutsideNode). Consumes this value.
     evalResult complement() {
          RangeStream* r = toRangeStream();
          evalResult ret;
          ret.f = NULL;
          ret.fcount = 0;
          ret.r = new RQoutsideNode(r, defaultCorp->size());
          return ret;
     }
};

// Returns a value for the start positions `f` of matches of `count` tokens.
evalResult createEvalResult(FastStream* f, int count=1) {
     evalResult ret;
     ret.r = NULL;
     ret.f = f;
     ret.fcount = count;
     return ret;
}

// Returns a value for the matches `r` given as ranges.
evalResult createEvalResult(RangeStream* r) {
     evalResult ret;
     ret.r = r;
     ret.f = NULL;
     ret.fcount = 0;
     return ret;
}

// Concatenates two sequences (`A B`): the matches of e1 directly followed
// by a match of e2. Two fixed-length values stay a FastStream (positions p
// of e1 with e2 at p + e1.fcount); otherwise the result is a range stream
// built by RQConcatNodeUnsort(); if e1 is a range stream, its ranges are
// first sorted by end and the result is sorted by beginning again.
// Consumes both values.
evalResult concat(evalResult e1, evalResult e2) {
     RangeStream* r1 = e1.r;
     RangeStream* r2 = e2.r;
     if (r1 != NULL || r2 != NULL) {
          bool sortBeg = false;
          if (r1 == NULL) {
               r1 = e1.toRangeStream();
          } else {
               r1 = new RQSortEnd(r1);
               sortBeg = true;
          }
          if (r2 == NULL) {
               r2 = e2.toRangeStream();
          }
          RangeStream* c = RQConcatNodeUnsort(r1, r2);
          if (sortBeg) {
               c = new RQSortBeg(c);
          }
          return createEvalResult(c);
     }
     FastStream* c = new QAndNode(e1.f, new QMoveNode(e2.f, -1*e1.fcount));
     return createEvalResult(c, e1.fcount + e2.fcount);
}

// Returns the alternatives `A | B`: the matches of either value. Two
// fixed-length values of the same length stay a FastStream (QOrNode);
// otherwise the result is the union of their ranges (RQUnionNode).
// Consumes both values.
evalResult operationOr(evalResult e1, evalResult e2) {
     RangeStream* r1 = e1.r;
     RangeStream* r2 = e2.r;
     if (r1 != NULL || r2 != NULL || e1.fcount != e2.fcount) {
          if (r1 == NULL) {
               r1 = e1.toRangeStream();
          }
          if (r2 == NULL) {
               r2 = e2.toRangeStream();
          }
          return createEvalResult(new RQUnionNode(r1, r2));
     }
     return createEvalResult(new QOrNode(e1.f, e2.f), e1.fcount);
}


// Returns the positions p of f1 with a position of f2 at p + 1; takes over
// both streams.
FastStream* concatFs(FastStream* f1, FastStream* f2) {
     return new QAndNode(f1, new QMoveNode(f2, -1));
}

// Result of the last successful parse, set by the start rule.
evalResult queryResult;
// Seek string ("n:n:...") collected by the wsseek rules for ws().
stringstream seek;

// Helpers for the actions: DEL and DELA free a semantic value and reset it.
// An action wrapped in TRY ... CATCH turns an exception (e.g. an unknown
// attribute or structure) into a parse error; CATCH1 and CATCH2 also free
// the given lexer strings, which the action would otherwise free itself.
#define DEL(X) delete X; X=NULL;
#define DELA(X) delete[] X; X=NULL;
#define TRY try {
#define CATCH } catch (exception &e) {yyerror(e.what()); YYABORT;}
#define CATCH1(X) } catch (exception &e) {DELA(X); yyerror(e.what()); YYABORT;}
#define CATCH2(X,Y) } catch (exception &e) {DELA(X); DELA(Y); yyerror(e.what()); YYABORT;}
%}

/* Semantic values; see the summary at the top of the file. */
%union {
     long long num;
     const char* str;
     evalResult evalRes;
     FastStream* fs;
     RangeStream* rs;
     rep repData;
     globOp globop;
     int i;
     FilterCond *fc;
}

%type <fs> attval attvaland attvallist thesaurus_default oneposition position muPart meetOp unionOp
%type <rs> within_containing within_containing_sufix within_number aligned_part_labels aligned_part_no_labels structure globCond
%type <num> integer
%type <globop> globCondCmp
%type <repData> repOpt
%type <evalRes> sequence seq atomQuery repetition query
%type <fc> condExpr condConj condAtom

%type <num> NUMBER NNUMBER
%type <str> word //WORD REGEXP KW_MEET KW_UNION KW_WITHIN KW_CONTAINING KW_WS KW_SWAP KW_CCOLL KW_FREQ KW_TERM

%start list

/* Pseudo tokens: the lexer returns one of them first to select the start
   rule (full query or attribute expression). */
%token START_QUERY START_ONEPOS
%token <str> WORD REGEXP
%token LBRACKET RBRACKET LPAREN RPAREN LBRACE RBRACE
%token NOT EQ NEQ LEQ GEQ
%token LSTRUCT RSTRUCT
%token BIN_AND BIN_OR
%token STAR PLUS QUEST SLASH POSNUM COMMA COLON DOT TEQ
%token NNUMBER NUMBER
%token <str> KW_MEET KW_UNION KW_WITHIN KW_CONTAINING KW_WS KW_SWAP KW_CCOLL KW_FREQ KW_TERM
/* Used by no rule: the lexer returns it to signal an error when Bison is
   older than 3.6 and has no CQLerror token. */
%token BISON_OLD_ERR

/* Free the semantic values that are discarded when parsing fails. */
%destructor { DELA($$); } <str>
%destructor { DEL($$); } <rs> <fs> <fc>
%destructor { delete $$.toRangeStream(); } <evalRes>

%%

/* Start rule: a full query or, in onepos mode, an attribute expression.
   The result is stored in queryResult. */
list :
     START_QUERY query { queryResult = $2; }
|    START_ONEPOS attvallist { queryResult = createEvalResult($2); };

/* A complete query: a sequence, a sequence with a global condition, or a
   query restricted by within/containing. Value: evalResult. */
query:
     sequence { $$ = $1; }
|    globCond { $$ = createEvalResult($1); }
|    within_containing { $$ = createEvalResult($1); };

/* Global condition `sequence & condition`, e.g. `1:[] 2:[] & 1.tag = 2.tag`:
   keeps the matches whose labelled positions satisfy the condition
   (RQFilterCond). Value: RangeStream. */
globCond:
     sequence BIN_AND condExpr {
          $$ = new RQFilterCond($1.toRangeStream(), $3);
     };

/* Condition of a global condition: `|` binds weaker than `&`, `!(...)`
   negates. An atom compares the values of attributes at two labelled
   positions (`1.tag = 2.tag`, `!=`; FilterCondVal) or the corpus frequency
   of the value at a labelled position with a number (`f(1.word) >= 100`;
   FilterCondFreq). Value: FilterCond. */
condExpr:
     condExpr BIN_OR condConj { $$ = new FilterCondOr($1, $3); }
|    condConj { $$ = $1; };

condConj:
     condConj BIN_AND condAtom { $$ = new FilterCondAnd($1, $3); }
|    condAtom { $$ = $1; };

condAtom:
     LPAREN condExpr RPAREN { $$ = $2; }
|    NOT LPAREN condExpr RPAREN { $$ = new FilterCondNot($3); }
|    NUMBER DOT word EQ NUMBER DOT word {TRY
         $$ = new FilterCondVal(currCorp, getAttr($3), getAttr($7),
              $1, $5, FilterCondVal::F_EQ);
         DELA($3); DELA($7);
     CATCH2($3,$7)}
|    NUMBER DOT word NEQ NUMBER DOT word {TRY
         $$ = new FilterCondVal(currCorp, getAttr($3), getAttr($7),
               $1, $5, FilterCondVal::F_NEQ);
         DELA($3); DELA($7);
     CATCH2($3,$7)}
|    KW_FREQ LPAREN NUMBER DOT word RPAREN globCondCmp NUMBER {TRY
         $$ = new FilterCondFreq(getAttr($5), $3, $8, $7.op, $7.neg);
         DELA($1); DELA($5);
     CATCH2($1,$5)};

/* Comparison operator of f(): `=`, `!=`, `<=`, `>=`, `<`, `>`, `!<=` and
   `!>=`; `<` is expressed as negated `>=` and `>` as negated `<=`.
   Value: globOp. */
globCondCmp:
     EQ { $$.op = FilterCondFreq::F_EQ; $$.neg = 0; }
|    NEQ { $$.op = FilterCondFreq::F_EQ; $$.neg = 1; }
|    LEQ { $$.op = FilterCondFreq::F_LEQ; $$.neg = 0; }
|    GEQ { $$.op = FilterCondFreq::F_GEQ; $$.neg = 0; }
|    LSTRUCT { $$.op = FilterCondFreq::F_GEQ; $$.neg = 1; }
|    NOT GEQ { $$.op = FilterCondFreq::F_GEQ; $$.neg = 1; }
|    RSTRUCT { $$.op = FilterCondFreq::F_LEQ; $$.neg = 1; }
|    NOT LEQ { $$.op = FilterCondFreq::F_LEQ; $$.neg = 1; };

/* `query within X` keeps the matches of the query that lie within a match
   of X, `query containing X` those that contain a match of X (RQinNode,
   RQcontainNode); with `!` before the keyword, those that do not
   (RQnotInNode, RQnotContainNode). X is a within_containing_sufix or an
   aligned part `corpname: sequence`; for an aligned part, `within !...`
   means the same as `!within ...`. The matches of `within` and
   `containing` carry the labels of both sides. Value: RangeStream. */
within_containing:
     query KW_WITHIN within_containing_sufix
     {TRY $$ = new RQinNode($1.toRangeStream(), $3); DELA($2); CATCH1($2)}
|    query NOT KW_WITHIN within_containing_sufix
     {TRY $$ = new RQnotInNode($1.toRangeStream(), $4); DELA($3); CATCH1($3)}
|    query KW_CONTAINING within_containing_sufix
     {TRY $$ = new RQcontainNode($1.toRangeStream(), $3); DELA($2); CATCH1($2)}
|    query NOT KW_CONTAINING within_containing_sufix
     {TRY $$ = new RQnotContainNode($1.toRangeStream(), $4); DELA($3); CATCH1($3)}
|    query KW_WITHIN aligned_part_labels
     {TRY $$ = new RQinNode($1.toRangeStream(), $3); DELA($2); CATCH1($2)}
|    query KW_WITHIN NOT aligned_part_no_labels
     {TRY $$ = new RQnotInNode($1.toRangeStream(), $4); DELA($2); CATCH1($2)}
|    query NOT KW_WITHIN aligned_part_no_labels
     {TRY $$ = new RQnotInNode($1.toRangeStream(), $4); DELA($3); CATCH1($3)}

|    query KW_CONTAINING aligned_part_labels
     {TRY $$ = new RQcontainNode($1.toRangeStream(), $3); DELA($2); CATCH1($2)}
|    query KW_CONTAINING NOT aligned_part_no_labels
     {TRY $$ = new RQnotContainNode($1.toRangeStream(), $4); DELA($2); CATCH1($2)}
|    query NOT KW_CONTAINING aligned_part_no_labels
     {TRY $$ = new RQnotContainNode($1.toRangeStream(), $4); DELA($3); CATCH1($3)}

/* Right-hand side of within/containing: a number N (so `X within 5` keeps
   the matches of at most 5 tokens), the complement `!N` of its ranges, or
   a sequence such as `<s/>`. Value: RangeStream. */
within_containing_sufix:
     within_number { $$ = $1; }
|    NOT within_number { $$ = new RQoutsideNode($2, defaultCorp->size()); }
|    sequence { $$ = $1.toRangeStream(); };

/* `N`: all ranges of N consecutive tokens of the queried corpus.
   Value: RangeStream. */
within_number:
     NUMBER {
          FastStream* f = new SequenceStream(0, lastPosition, defaultCorp->size());
          $$ = new RQRepeatFSNode(f, $1, $1);
     };

/* Aligned part `corpname: sequence` of a query on a parallel corpus. The
   mid-rule action makes the aligned corpus the current corpus (with the
   default attribute of the queried corpus); the sequence is evaluated in
   it, and Corpus::map_aligned() maps its matches to the ranges of the
   alignment structure of the queried corpus. aligned_part_labels also
   labels the matches with their positions in the aligned corpus;
   aligned_part_no_labels, used under negation, does not.
   Value: RangeStream. */
aligned_part_labels:
     word COLON {TRY
          tmpCorp = currCorp;
          alCorp = currCorp->get_aligned($1);
          alCorp->set_default_attr(currCorp->get_default_attr()->name);
          currCorp = alCorp;
          DELA($1);
          CATCH1($1);
     } sequence {
          currCorp = tmpCorp;
          $$ = currCorp->map_aligned(alCorp, $4.toRangeStream(), true);
     }
;

aligned_part_no_labels:
     word COLON {TRY
          tmpCorp = currCorp;
          alCorp = currCorp->get_aligned($1);
          alCorp->set_default_attr(currCorp->get_default_attr()->name);
          currCorp = alCorp;
          DELA($1);
          CATCH1($1);
     } sequence {
          currCorp = tmpCorp;
          $$ = currCorp->map_aligned(alCorp, $4.toRangeStream(), false);
     }
;

/* Alternatives `A | B` (operationOr). `!seq` is the complement of seq: the
   stretches of the queried corpus between its matches. Value: evalResult. */
sequence:
     seq { $$ = $1; }
|    NOT seq { $$ = $2.complement(); }
|    sequence BIN_OR seq { $$ = operationOr($1, $3); }
|    sequence BIN_OR NOT seq { $$ = operationOr($1, $4.complement()); };

/* Concatenation of repetitions (concat()). Value: evalResult. */
seq:
     repetition { $$ = $1; }
|    seq repetition { $$ = concat($1, $2); };

/* An atom with an optional repetition operator, or a structure tag: `<s>`
   matches empty ranges at the beginnings of the s structures, `</s>` empty
   ranges at their ends, `<s/>` the whole structures; an attribute
   expression in the tag selects structures (`<s id="1"/>`). `?` only marks
   the atom as optional (RQOptionalNode), so that a concatenation also
   matches without it; other operators repeat the atom with RQRepeatFSNode
   (single-token atoms) or RQRepeatNode. Value: evalResult. */
repetition:
     atomQuery { $$ = $1; }
|    atomQuery repOpt {
          RangeStream* r = NULL;
          if ($2.min == 0 && $2.max == 1) {
               if ($1.r == NULL) {
                    r = $1.toRangeStream();
               } else {
                    r = $1.r;
               }
               r = new RQOptionalNode(r);
          } else if ($1.r == NULL && $1.fcount == 1) {
               r = new RQRepeatFSNode($1.f, $2.min, $2.max);
          } else {
               r = new RQRepeatNode($1.toRangeStream(), $2.min, $2.max);
          }
          $$ = createEvalResult(r);
     }
|    LSTRUCT structure RSTRUCT {
          FastStream* begs = new BegsOfRStream($2);
          $$ = createEvalResult(new Pos2Range(begs, 0, 0));
     }
|    LSTRUCT structure SLASH RSTRUCT {
          $$ = createEvalResult($2);
     }
|    LSTRUCT SLASH structure RSTRUCT {
          FastStream* ends = new EndsOfRStream($3);
          $$ = createEvalResult(new Pos2Range(ends, 0, 0));
     }
;

/* A token position, or a sequence or within/containing query in
   parentheses. Value: evalResult. */
atomQuery:
     position { $$ = createEvalResult($1); }
|    LPAREN sequence RPAREN { $$ = $2; }
|    LPAREN within_containing RPAREN { $$ = createEvalResult($2); };

/* Repetition operator: `*`, `+`, `?`, `{n}`, `{n,m}`, `{,m}`, `{n,}`.
   Value: rep; an unbounded maximum (-1) is limited to MAX_RANGE_SIZE by the
   repetition streams. */
repOpt:
     STAR { $$.min = 0; $$.max = -1; }
|    PLUS { $$.min = 1; $$.max = -1; }
|    QUEST { $$.min = 0; $$.max = 1; }
|    LBRACE NUMBER RBRACE { $$.min = $2; $$.max = $2; }
|    LBRACE NUMBER COMMA NUMBER RBRACE { $$.min = $2; $$.max = $4; }
|    LBRACE COMMA NUMBER RBRACE { $$.min = 0; $$.max = $3; }
|    LBRACE NUMBER COMMA RBRACE { $$.min = $2; $$.max = -1; };

/* Contents of a structure tag: the structure name, optionally followed by
   an attribute expression over its structure attributes. The mid-rule
   action makes the structure the current corpus while the expression is
   parsed, so it yields structure numbers; afterwards the current corpus is
   reset to the queried corpus. Value: RangeStream of the (selected)
   structure ranges. */
structure:
     word {TRY $$ = currCorp->get_struct($1)->rng->whole(); DELA($1); CATCH1($1)}
|    word {TRY currStruc = currCorp->get_struct($1); currCorp = currStruc; DELA($1); CATCH1($1)}
     attvallist { $$ = currStruc->rng->part($3); currCorp = defaultCorp; };

/* A token position, optionally labelled `N:` (AddLabel) so that global
   conditions and the concordance can refer to it. Value: FastStream. */
position:
     oneposition { $$ = $1; }
|    NUMBER COLON oneposition { $$ = new AddLabel($3, $1); };

/* A token position: `"regexp"` (on the default attribute), `[attribute
   expression]`, `[]` (any token), a thesaurus lookup, or a `(meet ...)` or
   `(union ...)` query. Value: FastStream. */
oneposition:
     REGEXP { $$ = currCorp->get_default_attr()->regexp2poss($1, ignoreCase); DELA($1); }
|    LBRACKET attvallist RBRACKET { $$ = $2; }
|    thesaurus_default { $$ = $1; }
|    muPart { $$ = $1; }
|    LBRACKET RBRACKET {
           $$ = new SequenceStream(0, lastPosition, defaultCorp->size());
     }
;

/* Thesaurus lookup `~"word"`, `~N "word"`, `~~"word"` or `~~N "word"`;
   only with SKETCH_ENGINE, otherwise an error. N and the doubled `~` are
   passed on to id2thesposs(). Value: FastStream. */
thesaurus_default:
     TEQ NUMBER REGEXP {
          #ifdef SKETCH_ENGINE
          $$ = id2thesposs(currCorp, $3, $2, true);
          DELA($3);
          #else
          yyerror("thesaurus not available in NoSketchEngine");
          YYABORT;
          #endif
     }
|    TEQ REGEXP {
          #ifdef SKETCH_ENGINE
          $$ = id2thesposs(currCorp, $2, 0, true);
          DELA($2);
          #else
          yyerror("thesaurus not available in NoSketchEngine");
          YYABORT;
          #endif
     }
|    TEQ TEQ NUMBER REGEXP {
          #ifdef SKETCH_ENGINE
          $$ = id2thesposs(currCorp, $4, $3, false);
          DELA($4);
          #else
          yyerror("thesaurus not available in NoSketchEngine");
          YYABORT;
          #endif
     }
|    TEQ TEQ REGEXP {
          #ifdef SKETCH_ENGINE
          $$ = id2thesposs(currCorp, $3, 0, false);
          DELA($3);
          #else
          yyerror("thesaurus not available in NoSketchEngine");
          YYABORT;
          #endif
     }
;

/* A meet or union query in parentheses. Value: FastStream. */
muPart:
     LPAREN meetOp RPAREN { $$ = $2; }
|    LPAREN unionOp RPAREN { $$ = $2; };

/* `meet A B [from to]`: the positions of A that have a match of B at an
   offset between from and to (inclusive, may be negative); without the
   offsets, B must be at the next position. Labels of both are kept.
   Value: FastStream. */
meetOp:
     KW_MEET position position { $$ = concatFs($2, $3); DELA($1);}
|    KW_MEET position position integer integer {
          int num1 = $4;
          int num2 = $5;

          if (num1 == num2) {
               $$ = new QAndNode($2, new QMoveNode ($3, -num1));
          } else if (num1 > num2) {
               $$ = new EmptyStream();
          } else {
               RangeStream* r1 = new Pos2Range($2, 0, 1);
               RangeStream* r2 = new Pos2Range($3, -num2, -num1+1);
               $$ = new BegsOfRStream(new RQinNode(r1, r2));
          }
          DELA($1);
     }
;

/* A signed number. Value: num. */
integer:
     NUMBER { $$ = $1; }
|    NNUMBER { $$ = $1; };

/* `union A B`: the positions matching A or B. Value: FastStream. */
unionOp:
     KW_UNION position position { $$ = new QOrNode($2, $3); DELA($1);};

/* Attribute expression, the contents of `[...]`: attvals combined with `&`
   (attvaland), which binds tighter than `|` (attvallist). Value:
   FastStream of the matching positions. */
attvallist:
     attvaland { $$ = $1; }
|    attvallist BIN_OR attvaland { $$ = new QOrNode($1, $3); };

attvaland:
     attval { $$ = $1; }
|    attvaland BIN_AND attval { $$ = new QAndNode($1, $3); };

/* A name (attribute, structure or aligned corpus); the keywords are valid
   names too. Value: the lexer's string, which the using action frees. */
word: WORD | KW_MEET | KW_UNION | KW_WITHIN | KW_CONTAINING | KW_FREQ
           | KW_WS | KW_TERM | KW_SWAP | KW_CCOLL
;

/* Colon-separated, possibly empty numbers of `ws(level, n:n:...)`, written
   to the global `seek` stream. */
wsseekpart:
     NUMBER { seek << $1; }
|    { /* empty */ };

wsseek:
     wsseekpart
|    wsseek COLON { seek << ":"; } wsseekpart;

/* One test of an attribute expression:
     attr="re", attr!="re"       value (not) matching a regular expression
     attr=="s", attr!=="s"       value (not) equal to a fixed string
     attr<="v", attr>="v",       value (not) less or greater than or equal
     attr!<="v", attr!>="v"      to v, compared by strverscmp()
     #N, #N-M                    position N (in a structure tag: structure
                                 number N), or positions N to M
     !test, (expression)         negation, grouping
     swap(N, expression)         makes the position labelled N the match
                                 position and gives the old match position
                                 label N (SwapKwicColl)
     ccoll(N, M, expression)     renames label N to M (ChangeLabel)
     ws(...), term(...), ~...    word sketch, term and thesaurus lookups
                                 (only with SKETCH_ENGINE)
   Negations are complements within the size of the queried corpus.
   Value: FastStream. */
attval:
     word EQ REGEXP {TRY
          $$ = getAttr($1)->regexp2poss($3, ignoreCase);
          DELA($1);
          DELA($3);
     CATCH2($1,$3)}
|    word NEQ REGEXP {TRY
          FastStream* f = getAttr($1)->regexp2poss($3, ignoreCase);
          $$ = new QNotNode(f, defaultCorp->size());
          DELA($1);
          DELA($3);
     CATCH2($1,$3)}
|    word EQ EQ REGEXP {TRY
          PosAttr *pa = getAttr($1);
          $$ = pa->id2poss((pa->str2id($4)));
          DELA($1);
          DELA($4);
     CATCH2($1,$4)}
|    word NEQ EQ REGEXP {TRY
          PosAttr *pa = getAttr($1);
          FastStream *f = pa->id2poss((pa->str2id($4)));
          $$ = new QNotNode(f, defaultCorp->size());
          DELA($1);
          DELA($4);
     CATCH2($1,$4)}
|    word LEQ REGEXP {TRY
          $$ = getAttr($1)->compare2poss($3, WORD_LESS_OR_EQUALS, ignoreCase);
          DELA($1);
          DELA($3);
     CATCH2($1,$3)}
|    word NOT LEQ REGEXP {TRY
          FastStream* f = getAttr($1)->compare2poss($4, WORD_LESS_OR_EQUALS, ignoreCase);
          $$ = new QNotNode(f, defaultCorp->size());
          DELA($1);
          DELA($4);
     CATCH2($1,$4)}
|    word GEQ REGEXP {TRY
          $$ = getAttr($1)->compare2poss($3, WORD_GREATER_OR_EQUALS, ignoreCase);
          DELA($1);
          DELA($3);
     CATCH2($1,$3)}
|    word NOT GEQ REGEXP {TRY
          FastStream* f = getAttr($1)->compare2poss($4, WORD_GREATER_OR_EQUALS, ignoreCase);
          $$ = new QNotNode(f, defaultCorp->size());
          DELA($1);
          DELA($4);
     CATCH2($1,$4)}
|    POSNUM NUMBER {
          $$ = new SequenceStream($2, $2, defaultCorp->size());
     }
|    POSNUM NUMBER NNUMBER {
          $$ = new SequenceStream($2, -1*$3, defaultCorp->size());
     }
|    NOT attval {
          $$ = new QNotNode($2, defaultCorp->size());
     }
|    LPAREN attvallist RPAREN { 
          $$ = $2;
     }
|    KW_WS LPAREN NUMBER COMMA wsseek RPAREN {
          #ifdef SKETCH_ENGINE
          int level = $3;
          $$ = getWMapPoss(currCorp->get_conf("WSBASE"), level, seek.str().c_str());
          seek.str(string());
          seek.clear();
          #else
          yyerror("word sketches not available in NoSketchEngine");
          YYABORT;
          #endif
          DELA($1);
     }
|    KW_WS LPAREN REGEXP COMMA REGEXP COMMA REGEXP RPAREN {
          #ifdef SKETCH_ENGINE
          const char* gr = $5;
          const char *pat1 = (const char *) $3;
          const char *pat2 = (const char *) $7;
          $$ = getWMapPossMatchingRegexp(currCorp->get_conf("WSBASE"), gr, pat1, pat2);
          #else
          yyerror("word sketches not available in NoSketchEngine");
          YYABORT;
          #endif
          DELA($1);
          DELA($3);
          DELA($5);
          DELA($7);
     }
|    KW_TERM LPAREN REGEXP RPAREN {
          #ifdef SKETCH_ENGINE
          const char *term = (const char *) $3;
          $$ = getTermPossMatchingRegexp(currCorp->get_conf("TERMBASE"), term);
          #else
          yyerror("terms not available in NoSketchEngine");
          YYABORT;
          #endif
          DELA($1);
          DELA($3);
     }
|    KW_SWAP LPAREN NUMBER COMMA attvallist RPAREN {
          FastStream* src = $5;
          int coll = $3;
          $$ = new SwapKwicColl(src, coll);
          DELA($1);
     }
|    KW_CCOLL LPAREN NUMBER COMMA NUMBER COMMA attvallist RPAREN {
          FastStream* src = $7;
          int from = $3;
          int to = $5;
          $$ = new ChangeLabel(src, from, to);
          DELA($1);
     }
|    thesaurus_default {
          $$ = $1;
     };

%%

// Bison before 3.6 has no CQLerror token for the lexer to return; use a
// token that no rule accepts instead.
#ifdef BISON_OLD
#define CQLerror BISON_OLD_ERR
#endif

// Returns the query character at the lexer position.
char cqlCurrChar() {
     return query[pos];
}

// Returns the character after the current one, or 0 at the end of the query.
char cqlNextChar() {
     if (pos+1 == (ssize_t) query.size()) {
          return 0;
     }
     return query[pos+1];
}

// Reads a string literal whose opening quote has been consumed: up to the
// next `"` not escaped by a backslash, or to the end of the query if there
// is none. Moves the lexer position past the closing quote and returns the
// contents unescaped by unescapeString(), allocated with new[].
char* readRegexp() {
     // read until another apostrophe (without backslash) is reached
     int from = pos;
     int slashes = 0;
     while (pos < (ssize_t) query.size() && (cqlCurrChar() != '"' || slashes % 2 == 1)) {
          if(cqlCurrChar() == '\\') {
               slashes++;
          } else {
               slashes = 0;
          }
          pos++;
     }
     int size = pos-from;
     pos++;
     return unescapeString(&(query[from]), size);
}

// Tells whether `c` is an ASCII letter.
bool cqlIsAlpha(char c) {
     return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z');
}

// Tells whether `c` is an ASCII digit.
bool cqlIsNumber(char c) {
     return '0' <= c && c <= '9';
}

// Moves the lexer position past spaces and tabs.
void skipSpaces() {
     while (pos < (ssize_t) query.size() && (cqlCurrChar() == ' ' || cqlCurrChar() == '\t')) {
          pos++;
     }
}

// Reads a number: the current character (a digit) and the digits after
// it. Moves the lexer position past it and returns its value.
long long readNumber() {
     int from = pos++;
     while (pos < (ssize_t) query.size() && cqlIsNumber(cqlCurrChar())) {
          pos++;
     }
     string numStr = query.substr(from, pos-from);
     return atoll(numStr.c_str());
}

// Reads a name: the current character and the ASCII letters, digits, `_`
// and `@` after it. Moves the lexer position past it and returns it.
string readWord() {
     int from = pos++;
     while (pos < (ssize_t) query.size() && (cqlIsAlpha(cqlCurrChar()) ||
        cqlCurrChar() == '_' || cqlCurrChar() == '@' || cqlIsNumber(cqlCurrChar()))) {
          pos++;
     }
     return query.substr(from, pos-from);
}

// The lexer called by the parser: returns the next token of `query` and
// sets its value in yylval. The first call returns START_QUERY or
// START_ONEPOS according to `onepos`. Tokens:
// - NUMBER; NNUMBER for a `-` directly followed by digits (negative value);
// - names starting with a letter or `_`: a keyword token (f, meet, union,
//   within, containing, ws, term, swap, ccoll) or WORD; REGEXP for a
//   double-quoted string. All three carry a string allocated with new[].
// - punctuation; `<`, `>` and `!` combine with a following `=`.
// Spaces and tabs separate tokens. Returns 0 at the end of the query or at a
// `;` that is its last character; after any other character it reports an
// error through yyerror() and returns CQLerror.
int yylex() {
     if (pos < 0) {
          pos = 0;
          if (onepos) return START_ONEPOS;
          else return START_QUERY;
     }

     startpos = pos;

     if (pos >= (ssize_t) query.size()) {
          return 0;
     }
     
     bool negativeNumber = (cqlCurrChar() == '-' && cqlIsNumber(cqlNextChar()));
     if (negativeNumber || cqlIsNumber(cqlCurrChar())) {
          if (negativeNumber) {
               pos++;
          }
          yylval.num = readNumber();
          if (negativeNumber) {
               yylval.num *= -1;
               return NNUMBER;
          }
          return NUMBER;
     }
     
     // word
     if (cqlIsAlpha(cqlCurrChar()) || cqlCurrChar() == '_') {
          string word = readWord();
          char* str = new char[word.size()+1];
          word.copy(str, word.size());
          str[word.size()] = '\0';
          yylval.str = str;
          if (word == "f")
               return KW_FREQ;
          if (word == "meet")
               return KW_MEET;
          if (word == "union")
               return KW_UNION;
          if (word == "within")
               return KW_WITHIN;
          if (word == "containing")
               return KW_CONTAINING;
          if (word == "ws")
               return KW_WS;
          if (word == "term")
               return KW_TERM;
          if (word == "swap")
               return KW_SWAP;
          if (word == "ccoll")
               return KW_CCOLL;
          return WORD;
     }

     char c = cqlCurrChar();
     char next = cqlNextChar();
     pos++;

     switch (c) {
          case '"':
          {
               char* s = readRegexp();
               yylval.str = s;
               return REGEXP;
          }
          case '\t': // skip
          case ' ':
               skipSpaces();
               return yylex();
          case '[':
               return LBRACKET;
          case ']':
               return RBRACKET;
          case '=':
               return EQ;
          case '<':
               if (next == '=') {
                    pos++;
                    return LEQ;
               }
               return LSTRUCT;
          case '>':
               if (next == '=') {
                    pos++;
                    return GEQ;
               }
               return RSTRUCT;
          case '&':
               return BIN_AND;
          case '|':
               return BIN_OR;
          case '!':
               if (next == '=') {
                    pos++;
                    return NEQ;
               }
               return NOT;
          case '(':
               return LPAREN;
          case ')':
               return RPAREN;
          case '{':
               return LBRACE;
          case '}':
               return RBRACE;
          case '*':
               return STAR;
          case '+':
               return PLUS;
          case '?':
               return QUEST;
          case '/':
               return SLASH;
          case '#':
               return POSNUM;
          case ',':
               return COMMA;
          case ':':
               return COLON;
          case '.':
               return DOT;
          case '~':
               return TEQ;
          case ';':
               if (pos == (ssize_t) query.size()) {
                    return 0;
               }
               break;
     }

     std::ostringstream ss;
     ss << "unexpected character";
     if(c>=32 && c<=127) ss << " " << c;
     ss << " at position " << utf8pos(query.c_str(), pos);
     yyerror(ss.str().c_str());
     return CQLerror;
}

// Resets the parser state and parses `cqpQuery` against `corp`: as a full
// query, or with `eval_onepos` as an attribute expression.
// Returns the result, owned by the caller. Throws EvalQueryException for a
// NULL or empty argument and when parsing fails.
evalResult eval(const char* cqpQuery, Corpus *corp, bool eval_onepos) {
     if (!corp)
          throw EvalQueryException ("Internal Error: eval_cqpquery(corp==NULL)");
     if (!cqpQuery)
          throw EvalQueryException ("Internal Error: eval_cqpquery(query==NULL)");
     if (!*cqpQuery)
          throw EvalQueryException ("Internal Error: eval_cqpquery(query[0]==NULL)");

     defaultCorp = corp;
     currCorp = defaultCorp;
     lastPosition = defaultCorp->size()-1;
     query = cqpQuery;
     pos = -1;
     startpos = -1;
     onepos = eval_onepos;

     if (yyparse()) {
          throw EvalQueryException(errMsg);
     }
     return queryResult;
}

RangeStream *eval_cqpquery (const char *query, Corpus *corp) {
     evalResult res = eval(query, corp, false);
     return res.toRangeStream();
}

FastStream *eval_cqponepos (const char *query, Corpus *corp) {
     evalResult res = eval(query, corp, true);
     if (res.f == NULL) {
          throw EvalQueryException("Not one pos query");
     }
     return res.f;
}

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
