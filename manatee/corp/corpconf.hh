//  Copyright (c) 1999-2016  Pavel Rychly, Milos Jakubicek

// CorpInfo, the parsed corpus configuration (registry) file, and the
// functions that load it.
//
// A configuration file holds option lines "NAME value" and ATTRIBUTE,
// STRUCTURE and PROCESS definitions, each with an optional { } block of
// further options; a STRUCTURE block may define structure attributes (see
// manatee/doc/corpconf.txt). It is parsed into a tree of CorpInfo nodes:
// the corpus node, with child nodes for its attributes, structures and
// processes and grandchild nodes for structure attributes. The parser is in
// corpconf.y (generated into loadconf.cc), the rest of CorpInfo and the
// default option values in corpconf.cc.

#ifndef CORPCONF_HH
#define CORPCONF_HH

#include "excep.hh"
#include <map>
#include <vector>
#include <exception>

// A node of a parsed corpus configuration: the options of the corpus, of
// one attribute, structure or process, and its child nodes. A node owns
// its children and frees them when deleted.
class CorpInfo {
    bool no_defaults;  // set_defaults only copies `conffile`
public:
    // The kind of node; set_defaults sets an Unset_type node to the kind
    // it is called for.
    typedef enum {Unset_type, Corpus_type, Attr_type, Struct_type, 
                  Proc_type} type_t;
    type_t type;
    typedef std::map<std::string,std::string> MSS;
    // Child nodes with their names, in the order of the configuration.
    typedef std::vector<std::pair<std::string,CorpInfo*> > VSC;
protected:
    // Returns the node named `val` in `v`; throws CorpInfoNotFound if
    // there is none.
    CorpInfo* find_sub (const std::string &val, VSC &v);
public:
    MSS opts;              // options, by name
    VSC attrs;             // attributes (structure attributes in a structure)
    VSC structs;           // structures
    VSC procs;             // processes
    std::string conffile;  // path of the configuration file

    // Creates an empty node.
    CorpInfo (type_t t=Unset_type, bool no_defaults=false);
    // Creates a deep copy of `x`.
    CorpInfo (CorpInfo *x);
    ~CorpInfo ();
    // Returns the node in configuration file syntax, every line indented by
    // `indent` spaces; values are quoted.
    std::string dump (int indent=0);
    // Fills in default values of unset options in this node and,
    // recursively, its child nodes (see corpconf.cc for the values), sets
    // the PATH of each structure to the corpus PATH + NAME + ".", and
    // resolves the paths in PATH, SUBCBASE, SUBCDEF, VERTICAL, VIRTUAL and
    // DYNLIB that start with '.' against the directory of the
    // configuration file. A node of Unset_type becomes `d_type`.
    //   global: the parent node (the node itself for the corpus); for an
    //           attribute it provides ENCODING, NESTED, DEFAULTLOCALE and
    //           LANGUAGE, from which LOCALE is derived
    // Does nothing but copy `conffile` if the node was created with
    // `no_defaults`.
    void set_defaults(CorpInfo *global, type_t d_type);
    // Returns the options of attribute `attr`, or of structure attribute
    // "STRUCT.ATTR"; throws CorpInfoNotFound if it is not defined.
    MSS& find_attr (const std::string &attr);
    // Returns the node of structure `attr`; throws CorpInfoNotFound if it
    // is not defined.
    CorpInfo* find_struct (const std::string &attr)
        {return find_sub (attr, structs);}
    // Adds attribute `path` ("NAME", or "STRUCT.NAME", which also adds the
    // structure if needed) with default options, unless it exists, and
    // updates ATTRLIST or STRUCTATTRLIST. Returns the attribute node.
    CorpInfo* add_attr (const std::string &path);
    // Adds structure `path` unless it exists and updates STRUCTLIST.
    // Returns the structure node.
    CorpInfo* add_struct (const std::string &path);
    // Removes and frees attribute `path` ("NAME" or "STRUCT.NAME") and
    // updates ATTRLIST or STRUCTATTRLIST. Throws CorpInfoNotFound if the
    // attribute does not exist.
    void remove_attr (const std::string &path);
    // Removes and frees structure `struc` and updates STRUCTLIST. Throws
    // CorpInfoNotFound if the structure does not exist.
    void remove_struct (const std::string &struc);
    // Sets option `path` to `val`. A dotted path "X.REST" sets option REST
    // of attribute X if there is one, else of process X, else (recursively)
    // of structure X, so "doc.LABEL" and "doc.id.LABEL" name options of
    // structure doc and of its attribute id. Throws CorpInfoNotFound if X
    // is none of them.
    void set_opt (const std::string &path, const std::string &val);
    // Returns a reference to option `path`, which may be dotted as in
    // set_opt; an unset option is created empty. The following options
    // are computed and stored when empty: ATTRLIST, STRUCTLIST,
    // STRUCTATTRLIST and PROCLIST (comma-separated names of the defined
    // attributes, structures, structure attributes and processes);
    // FULLREF (STRUCTATTRLIST, or "#" if that is empty); SHORTREF
    // ("=DOC.website" if the DOCSTRUCTURE structure DOC has attribute
    // website, else DOC if that structure exists, else "=" and the first
    // structure attribute, else "#"). Throws CorpInfoNotFound for a dotted
    // path naming nothing.
    std::string &find_opt (const std::string &path);
    // Returns true for "y", "yes", "t", "true" and "1", false for anything
    // else.
    static bool str2bool (const std::string &str);

};


// Reads and parses a corpus configuration file (corpconf.y).
//   corp_name_or_path: a path if it starts with '.' or '/', otherwise a
//       corpus name looked up in the colon-separated list of registry
//       directories in the environment variable MANATEE_REGISTRY (default:
//       set at build time, else /corpora/registry)
//   no_defaults: do not fill in default option values (set_defaults)
// Returns a new CorpInfo owned by the caller. Throws CorpInfoNotFound if
// no file is found and std::runtime_error with the line and context on a
// syntax error. Not reentrant: the parser uses global state.
CorpInfo *loadCorpInfo (const std::string &corp_name_or_path,
                        bool no_defaults = false);
// loadCorpInfo with and without default option values.
CorpInfo *loadCorpInfoDefaults (const std::string &corp_name_or_path);
CorpInfo *loadCorpInfoNoDefaults (const std::string &corp_name_or_path);

// Appends to `out` the language names accepted by the LANGUAGE option, for
// which a default LOCALE is known (langcodes.cc).
void languages (std::vector<std::string> &out);

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
