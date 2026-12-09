// $Id: dynfun.hh,v 2.0.1.1 2004-03-17 00:07:59 pary Exp $
//  Copyright (c) 1999-2003  Pavel Rychly

// Transformation functions of dynamic attributes (DYNAMIC, DYNLIB, FUNTYPE,
// ARG1 and ARG2 in the corpus configuration, see doc/corpconf.txt): the
// abstract DynFun interface and the factory createDynFun. Implementations
// are in dynfun.cc, the built-in functions in stddynfun.c.

#ifndef DYNFUN_HH
#define DYNFUN_HH


// A function that maps an attribute value to a new string, with any fixed
// extra arguments already bound.
class DynFun {
public:
    DynFun () {}
    virtual ~DynFun (){}
    // Returns the transformed value of `x`. The result usually points to a
    // buffer of the function (or the object) that the next call overwrites.
    virtual const char * operator () (const char *x) = 0;
};

// Creates a transformation function object.
//   type:    FUNTYPE: "" or "0" for no extra argument, otherwise one or two
//            of the letters c (char), i (int) and s (string) giving the
//            types of the extra arguments, e.g. "s" or "ci"
//   libpath: DYNLIB: "internal" for a built-in function of stddynfun.c,
//            "pipe" to run `funname` as a shell command, or the path of a
//            shared library to load `funname` from
//   funname: DYNAMIC: function name, or the shell command for "pipe"
//   ...:     the extra arguments ARG1 and ARG2 as const char*; they are
//            converted to int (atol) or char (first character) as `type`
//            says. Both must be passed if `type` has two letters.
// Returns a new object owned by the caller, or NULL if `type` is not
// valid. Throws CorpInfoNotFound for an unknown internal function.
DynFun *createDynFun (const char *type, const char *libpath, 
		      const char *funname, ...);

#endif
