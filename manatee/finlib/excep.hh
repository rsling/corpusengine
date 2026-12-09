// Copyright (c) 1999-2020  Pavel Rychly, Milos Jakubicek, Ondrej Herman

// Exception classes of the engine, all derived from std::exception:
// FileAccessError (a file operation failed), MemoryAllocationError,
// CorpInfoNotFound (no corpus configuration file), AttrNotFound (unknown
// attribute, structure or attribute type) and NotImplemented with its
// NOTIMPLEMENTED macro. Each builds its what() message in the constructor.

#pragma once
#include <string>
#include <exception>
#include <cerrno>
#include <cstring>
#include <sstream>

// -------------------- FileAccessError --------------------

// A file could not be opened, read, written or mapped. Throw it right after
// the failing call: the constructor captures errno, and what() reads
// "FileAccessError (<filename>) in <where> [<strerror(errno)>]".
class FileAccessError: public std::exception {
    const std::string _what;
public:
    const std::string filename;
    const std::string where;    // operation or function that failed
    const int err;              // errno at construction, e.g. ENOENT
    FileAccessError (const std::string &filename, const std::string &where)
	:_what ("FileAccessError (" + filename + ") in " + where 
		+ " [" + strerror (errno) + ']'), 
	filename (filename), where (where), err (errno) {}
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~FileAccessError() throw () {};
};

// -------------------- MemoryAllocationError --------------------

// Memory could not be allocated; `where` names the function or buffer.
class MemoryAllocationError: public std::exception {
    const std::string _what;
public:
    const std::string where;
    MemoryAllocationError (const std::string &where)
	:_what ("Cannot allocate memory in " + where), where (where) {}
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~MemoryAllocationError() throw () {};
};

// The corpus configuration (registry) file of a corpus could not be found
// or opened; `name` holds the path that was tried.
class CorpInfoNotFound: public std::exception {
    const std::string _what;
public:
    const std::string name;
    CorpInfoNotFound (const std::string &name)
        :_what ("CorpInfoNotFound (" + name + ")"), name (name) {}
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~CorpInfoNotFound() throw() {}
};

// A requested attribute or structure does not exist in the corpus, or an
// attribute has an unknown storage or dynamic type; `name` holds the
// attribute name, path or a short description.
class AttrNotFound: public std::exception {
    const std::string _what;
public:
    const std::string name;
    AttrNotFound (const std::string &name)
        :_what ("AttrNotFound (" + name + ")"), name (name) {}
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~AttrNotFound() throw() {}
};

// A method is not implemented for this kind of object; the message names
// the function and its source location.
class NotImplemented: public std::exception {
    std::string _what;
public:
    NotImplemented (const std::string func, const std::string file, int line) {
        std::stringstream ss;
        ss << func << " not implemented (" << file << ": " << line << ")";
        _what = ss.str();
    }
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~NotImplemented() throw () {}
};
// Throws NotImplemented for the enclosing function (statement, includes the
// semicolon).
#define NOTIMPLEMENTED throw NotImplemented(__func__,__FILE__,__LINE__);

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
