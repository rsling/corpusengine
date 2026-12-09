//  Copyright (c) 1999-2015  Pavel Rychly, Milos Jakubicek

// Formatting of concordance lines and corpus regions for display: KWICLines
// (left context, KWIC, right context and references of each line of a
// RangeStream) and CorpRegion (any range of positions), implemented in
// concget.cc. Both produce token lists of alternating text and class
// strings. The class describes the text: "strc" for structure tags, "attr"
// for the values of further attributes, "coll" and "col0" for the KWIC,
// "coll" and "collN" for collocation N, DISPLAYCLASS values of structures;
// "{}" stands for no class and several classes are given as "{a b}".

#ifndef CONCGET_HH
#define CONCGET_HH

#include "concord.hh"


//--------------------  --------------------
typedef std::vector<PosAttr*> PAvec;
class OutStruct;
class OutRef;
typedef std::vector<OutRef*> ORvec;
typedef std::vector<OutStruct*> OSvec;
// Alternating text and class strings (see above).
typedef std::vector<std::string> Tokens;

//-------------------- KWICLines --------------------
// Iterator over the lines of a RangeStream (usually Concordance::RS()) that
// formats each line as token lists of the left context, the KWIC and the
// right context, plus references. Call nextline() before reading the first
// line. Owns the stream, the contexts, structures and references.
class KWICLines {
protected:
    Corpus *corp;
    RangeStream *rstream;
    Concordance::context *leftctx, *rightctx;
    // Attributes shown in the KWIC and in the contexts: the first gives the
    // text, the others are appended with '/' as "attr" tokens.
    PAvec kwicattrs, ctxattrs;
    OSvec structs;
    ORvec refs;
    bool inutf8; // the corpus ENCODING is UTF-8 (for counting characters)

    // KWIC range and context range [ctxbeg, ctxend) of the current line.
    Position kwbeg, kwend, ctxbeg, ctxend;
    Tokens outrefs, outleft, outkwic, outright;
    ConcIndex lineidx;
    Labels lab; // labels of the current line (collocations, line group)

    // Return the context beginning or end moved towards the KWIC so that
    // the context has at most leftctx->chars or rightctx->chars characters
    // (spaces not counted).
    Position reduce_ctxbeg();
    Position reduce_ctxend();
public:
    //   r:      the lines; taken over
    //   left, right: context specifications, see prepare_context()
    //   kwica:  attributes shown in the KWIC, separated by commas
    //   ctxa:   attributes shown in the contexts; empty: as kwica
    //   struca: structures whose tags are shown, separated by commas;
    //           "STRUCT.ATTR" or "STRUCT.*" adds structure attributes to
    //           the tags; items starting with '-' are skipped
    //   refa:   references, separated by commas: "#" = position as "#N",
    //           "STRUCT" = structure number as "STRUCT#N", "STRUCT.ATTR" =
    //           attribute value as "STRUCT.ATTR=v" (or "LABEL=v" if the
    //           attribute has a LABEL), "=STRUCT.ATTR" = bare value,
    //           "STRUCT.*" = "<STRUCT a=v ...>"; items starting with '-'
    //           are skipped; if no item remains, SHORTREF of the corpus is
    //           used
    //   maxctx: maximum context in tokens, 0 = MAXCONTEXT of the corpus
    //   ignore_nondef: skip unknown attributes and structures (unknown
    //           references yield empty strings) instead of throwing
    //           AttrNotFound or CorpInfoNotFound
    KWICLines (Corpus *corp, RangeStream *r, const char *left,
               const char *right,  const char *kwica, const char *ctxa,
               const char *struca, const char *refa, int maxctx=0,
               bool ignore_nondef=true);
    ~KWICLines();
    // Moves to the next line, setting only the KWIC and context ranges and
    // the labels. Returns false at the end of the stream.
    bool nextcontext (); // setting {kw,ctx}{beg,end} only
    // Moves to the next line and fills the references and token lists;
    // they stay empty for an undefined KWIC or an empty context. Returns
    // false at the end of the stream.
    bool nextline ();  // nexcontext + setting out*
    // Skips `count` lines, then moves on like nextcontext().
    bool skip (ConcIndex count); // skip count lines
    bool is_defined(); // is the current line defined?
    // KWIC beginning, KWIC length in tokens, context range of the line.
    const Position get_pos() {return kwbeg;}
    const int get_kwiclen() {return kwend - kwbeg;}
    const Position get_ctxbeg() {return ctxbeg;}
    const Position get_ctxend() {return ctxend;}
    // One string per reference of refa, empty if not defined at the line.
    const Tokens &get_ref_list() {return outrefs;}
    // Returns the non-empty references joined by commas.
    std::string get_refs();
    // Token lists of the left context, the KWIC and the right context.
    const Tokens &get_left() {return outleft;}
    const Tokens &get_kwic() {return outkwic;}
    const Tokens &get_right() {return outright;}
    // Line group of the current line, 0 if none.
    const int get_linegroup();
};

//-------------------- CorpRegion --------------------
// Formats arbitrary ranges of corpus positions as token lists with
// structure tags, like the contexts of KWICLines. Owns its structures.
class CorpRegion {
protected:
    Corpus *corp;
    PAvec attrs;
    OSvec structs;
    bool ignore_nondef;
    Tokens output;
public:
    // `attra` and `struca` as `kwica` and `struca` of KWICLines.
    CorpRegion (Corpus *corp, const char *attra, const char *struca,
                bool ignore_nondef=true);
    ~CorpRegion();
    // Returns the token list of positions [frompos, topos), clipped to the
    // corpus; it is overwritten by the next call. `posdelim` separates the
    // positions if several attributes are shown (a space is used for a
    // single attribute), `attrdelim` the values of the attributes.
    const Tokens &region (Position frompos, Position topos,
                          char posdelim = ' ', char attrdelim = '/');
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
