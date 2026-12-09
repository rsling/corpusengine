/* -*- C++ -*- */
//  Copyright (c) 1999-2020  Pavel Rychly, Milos Jakubicek

// Common part of the Manatee SWIG interface, included by manatee.i: the
// integer types Position, NumOfPos and ConcIndex; the exception classes and
// the %exception handler that turns C++ exceptions into target-language
// exceptions; FastStream (finlib/fstream.hh); the STL vector templates
// IntVector, NumVector and StrVector; for Python, the typemaps that convert
// between Python strings and C strings in the encoding set by setEncoding;
// the DisownFastStream/DisownRangeStream argument types; version();
// Frequency and WordList (corp/wordlist.hh).

%{
//  Copyright (c) 1999-2020  Pavel Rychly, Milos Jakubicek
#include "concord/concord.hh"
#include "finlib/log.hh"
#include "query/cqpeval.hh"
#include "wordlist.hh"
%}

// Token position, count of positions, index of a concordance line.
typedef long long int Position;
typedef long long int NumOfPos;
typedef int ConcIndex;

// Exception classes: those named in the throw() specifications of the
// declarations become exception classes of the module (for example
// manatee.CorpInfoNotFound); str() of one gives the C++ what() message.
%include exception.i 
%include std_string.i
%include std_vector.i

%feature("exceptionclass") EvalQueryException;
/** Exception thrown for CQL parsing errors */
class EvalQueryException {
public:
    EvalQueryException (const std::string &name);
    %extend {
        // Returns the error message.
        const char* __str__() {
            return self->what();
        }
    }
};

%feature("exceptionclass") IndexError;
/** Exception thrown for index out of range */
// Defined in the wrapper code only and raised as the target language's
// IndexError by the %exception handler below; it ends Python iteration
// over IDIterator.
%{
class IndexError: public std::exception {
    const std::string _what;
public:
    IndexError (const std::string &where)
        :_what (where + " index out of range") {}
    virtual const char* what () const throw () {return _what.c_str();}
    virtual ~IndexError() throw () {};
};
%}

%feature("exceptionclass") FileAccessError;
/** Exception thrown for failure of a file operation */
class FileAccessError {
public:
    FileAccessError(const char *filename, const char *where);
    %extend {
        // Returns the error message.
        const char* __str__() {
            return self->what();
        }
    }
};

%feature("exceptionclass") AttrNotFound;
/** Exception thrown if attribute was not found */
class AttrNotFound {
public:
    AttrNotFound(const std::string &name);
    %extend {
        // Returns the error message.
        const char* __str__() {
            return self->what();
        }
    }
};

%feature("exceptionclass") ConcNotFound;
/** Exception thrown if concordance was not found */
class ConcNotFound {
public:
    ConcNotFound(const std::string &name);
    %extend {
        // Returns the error message.
        const char* __str__() {
            return self->what();
        }
    }
};

%feature("exceptionclass") CorpInfoNotFound;
/** Exception thrown if corpus configuration information was not found */
class CorpInfoNotFound {
public:
    CorpInfoNotFound(const std::string &name);
    %extend {
        // Returns the error message.
        const char* __str__() {
            return self->what();
        }
    }
};

// A FastStream (finlib/fstream.hh) yields token positions in ascending
// order, for example the positions of an attribute value (PosAttr.id2poss).
// Positions may carry labels like the ranges of a RangeStream.
/** Stream of positions */
class FastStream {
public:
    /** Get current position and move to the next one */
    virtual Position next()=0;
    /** Get current position */
    virtual Position peek()=0;
    /** Move to the first position after the indicated one */
    virtual Position find (Position pos) = 0;
    %extend {
        /** Tests end of stream */
        bool end() {
            return self->peek() >= self->final();
        }
        /** Fills in a list of collocations, odd positions are label numbers,
         * even positions are collocation positions relative to KWIC beg */
        void collocs (std::vector<int> &colls) {
            Labels lab;
            self->add_labels (lab);
            for (Labels::iterator it = lab.begin(); it != lab.end(); it++) {
                colls.push_back ((*it).first);
                colls.push_back ((*it).second - self->peek());
            }
        }
    }
};

// Handler around every wrapped call: IndexError becomes the target
// language's IndexError, any other std::exception a RuntimeError. Declared
// exceptions (throw specifications) are handled before, as the classes
// above.
%exception {
  try {
    $action
  }
  catch (IndexError &e) {
      SWIG_exception(SWIG_IndexError, (char *)e.what());
  }
  catch (std::exception &e) {
      SWIG_exception(SWIG_RuntimeError, (char *)e.what());
  }
}

// Python only: __str__ of the vector classes formats them as a list. The
// string variant returns bytes when an encoding is set (Python 2 style).
#ifdef SWIGPYTHON
/* must be extended before %template(StrVector/IntVector/NumVector) */
%extend std::vector<std::string> {
    %pythoncode {
    def __str__ (self):
        if getEncoding():
            s = u"[" + u", ".join(self) + u"]"
            return s.encode(getEncoding())
        else:
            return "[" + ", ".join(self) + "]"
    }
}
%extend std::vector<int> {
    %pythoncode {
    def __str__ (self):
        return "[" + ", ".join(map(str,self)) + "]"
    }
}
%extend std::vector<NumOfPos> {
    %pythoncode {
    def __str__ (self):
        return "[" + ", ".join(map(str,self)) + "]"
    }
}

#endif

%include std_string.i
%include std_vector.i
%include std_pair.i
// Vector classes for output parameters, e.g. manatee.IntVector(n) for
// Concordance.distribution; std::vector<Frequency*> for WordList
// frequencies passed to wordlist().
%template(IntVector)    std::vector<int>;
%template(NumVector)    std::vector<NumOfPos>;
%template(StrVector)    std::vector<std::string>;
%template()    std::vector<Frequency*>;

// Python only: string conversion. Input: a Unicode str is encoded in the
// encoding set by setEncoding (UTF-8 if none is set), invalid characters
// replaced; a byte string is passed as it is; None becomes NULL. Output:
// C strings are decoded with that encoding (invalid bytes replaced) or,
// without an encoding, created with PyString_FromString;
// std::vector<std::string> results become tuples.
#ifdef SWIGPYTHON
/* both str and unicode are considered to be string/char* */
%typecheck(SWIG_TYPECHECK_UNISTRING) std::string, char *{
    $1 = (PyString_Check($input) || PyUnicode_Check($input) || $input == Py_None) ? 1 : 0;
}
/* possible input conversion from Unicode */
// UniToStr returns the C string of `obj` (NULL for None, or with a
// ValueError set for a NULL object). A Unicode object is encoded in `enc`
// (UTF-8 if empty) into a new bytes object stored in *encString, which the
// freearg typemap releases after the call.
%fragment("UniToStr", "header") {
    char * UniToStr (PyObject *obj, PyObject **encString, const char *enc) {
        if (!obj) {
            PyErr_SetString(PyExc_ValueError, "UniToStr: NULL pointer passed instead of str, unicode or None object");
            return NULL;
        }
        if (obj == Py_None)
            return NULL;
        if (PyUnicode_Check(obj)) {
            if (enc[0])
                *encString = PyUnicode_AsEncodedString(obj, enc, "replace");
            else
                *encString = PyUnicode_AsEncodedString(obj, "UTF-8", "replace");
            if (!encString)
                PyErr_SetString(PyExc_ValueError, "UniToStr: Failed to decode Unicode string");
            return PyString_AsString(*encString);
        } else {
            return PyString_AsString(obj);
        }
    }
}
%typemap(in, fragment = "UniToStr") char * (PyObject* encString = NULL) {
    $1 = UniToStr($input, &encString, encoding);
}
%typemap(in, fragment = "UniToStr") char (PyObject* encString = NULL) {
    $1 = UniToStr($input, &encString, encoding)[0];
}
%typemap(freearg) char * {
    Py_XDECREF(encString$argnum);
}
%typemap(in) std::string = char*;
%typemap(freearg) std::string = char*;

/* output conversion into Unicode*/
%typemap(out) char* {
if (encoding[0])
    $result = PyUnicode_Decode($1, strlen($1), encoding, "replace");
else
    $result = PyString_FromString($1);
}
%typemap(out) std::string
{
if (encoding[0])
    $result = PyUnicode_Decode($1.c_str(), strlen($1.c_str()), encoding, "replace");
else
    $result = PyString_FromString($1.c_str());
}
%typemap(out) std::vector<std::string> {
    $result = PyTuple_New($1.size());
    for (size_t i = 0; i < $1.size(); i++) {
        PyObject *o = NULL;
        if (encoding[0])
            o = PyUnicode_Decode($1[i].c_str(), strlen($1[i].c_str()), encoding, "replace");
        else
            o = PyString_FromString($1[i].c_str());
        if (!o) {
            $result = NULL;
            break;
        }
        PyTuple_SET_ITEM($result, i, o);
    }
}

/* apply conversions to const qualified variants as well */
%apply char * { const char * };
%apply std::string { const std::string };

/** Sets encoding, if set, Unicode objects are retrieved */
// None or "" resets it; at most 31 characters are kept. The encoding is
// global to the module, not per corpus.
void setEncoding(const char* enc);
// Returns the encoding set by setEncoding, "" if none.
const char * getEncoding();
%{
static char encoding[32] = "";
void setEncoding(const char * enc) {
    if (!enc)
        encoding[0] = '\0';
    else {
        strncpy(encoding, enc, 32);
        encoding[31]= '\0';
    }
}
/** Get current encoding */
const char * getEncoding() {return encoding;}
%}
#endif

/* all DisownRS/FS arguments will be automatically disowned */
// A method with such a parameter takes over the stream: the target-language
// object gives up ownership and the C++ side deletes the stream.
%inline %{
typedef FastStream DisownFastStream;
typedef RangeStream DisownRangeStream;
%}
%apply SWIGTYPE *DISOWN { DisownFastStream *, DisownRangeStream * };

// Returns the version string "<finlib version>-<manatee version>".
const std::string version();
%{
const std::string version() {
    std::stringstream version;
    version << finlib_version() << "-" << manatee_version();
    return version.str();
}
%}

// A frequency of each attribute value ID (corp/wordlist.hh), read from a
// frequency file; returned by WordList.get_stat.
%nodefaultctor Frequency;
class Frequency
{
public:
    // Returns the frequency of the value with ID `id`.
    virtual double freq (int id);
};

// The lexicon of an attribute with its frequency files (corp/wordlist.hh):
// the base class of PosAttr, and what Corpus.get_wordlist opens.
/** WordList - see PosAttr for method description */
%nodefaultctor WordList;
class WordList
{
public:
    int id_range ();
    const char* id2str (int id);
    int str2id(const char *str);
    FastStream *id2poss (int id);
    IDPosIterator *idposat (Position pos);
    Generator<int> *regexp2ids (const char *pat, bool ignorecase, const char *filter_pat = NULL);
    // Like regexp2ids, but yields the matching values with their IDs.
    IdStrGenerator *regexp2strids (const char *pat, bool ignorecase, const char *filter_pat = NULL);
    IdStrGenerator *dump_str();
    const std::string attr_path;
    // Opens a frequency of the values. frqtype is "frq", "docf", "arf",
    // "aldf" or "NAME:FORMAT" for the file <path>.NAME with values of
    // FORMAT d (32-bit integer), l (64-bit integer) or f (float). Raises
    // FileAccessError if the file is missing.
    Frequency *get_stat (const char *frqtype) throw (FileAccessError);
};

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
