// Copyright (c) 1999-2026  Pavel Rychly

// Pull-style generators of values, used to return sets of attribute value
// IDs or strings (e.g. the IDs matching a regular expression) without
// materializing them:
//   Generator<Value>   abstract interface; EmptyGenerator,
//                      SequenceGenerator and ArrayGenerator implement it
//   IdStrGenerator     (ID, string) pairs from two generators; subclasses
//                      EmptyIdStrGenerator, SingleIdStrGenerator and
//                      ArrayIdStrGenerator
// The two families use different protocols: a Generator returns the next
// value from next() and is tested with end() before each call; an
// IdStrGenerator is positioned on a current pair (getId, getStr) and next()
// moves to the following one.

#ifndef GENERATOR_HH
#define GENERATOR_HH

#include <vector>
#include <string>

// Abstract generator of Value items: `while (!g->end()) use (g->next());`.
template <class Value>
class Generator {
protected:
    Generator() {}
public:
    // Same as next().
    Value operator()() {return next();}
    // Returns the next value; call only while end() is false.
    virtual Value next() = 0;
    // Tests whether all values have been returned.
    virtual bool end() = 0;
    // Returns the total number of values, or an estimate of it (the
    // default implementation returns 1).
    virtual const int size() const {return 1;}
    virtual ~Generator() {}
};


// Generator without values; next() returns `v` all the same.
template <class Value>
class EmptyGenerator: public Generator<Value> {
protected:
    const Value val; 
public:
    EmptyGenerator (Value v=Value()): val(v) {}
    virtual Value next() {return val;}
    virtual bool end() {return true;}
    virtual const int size() const {return 0;}
    virtual ~EmptyGenerator() {}
};


// Generator of the consecutive values first, first+1, ..., last.
template <class Value>
class SequenceGenerator: public Generator<Value> {
protected:
    Value curr; 
    const Value last;
    const int count;
public:
    SequenceGenerator (Value first, Value last): curr(first), last(last), count(last - curr +1) {}
    virtual Value next() {return curr++;}
    virtual bool end() {return curr > last;}
    virtual const int size() const {return count;}
    virtual ~SequenceGenerator() {}
};

// Generator of the `size` values of an array allocated with new[]; takes
// ownership of the array and deletes it.
template <class Value>
class ArrayGenerator: public Generator<Value> {
protected:
    Value *array, *curr, *last;
    const int count;
public:
    ArrayGenerator (Value *a, unsigned size):
        array (a), curr (a), last (a + size), count (size) {}
    virtual Value next() {return *curr++;}
    virtual bool end() {return curr >= last;}
    virtual const int size() const {return count;}
    virtual ~ArrayGenerator() {delete[] array;}
};

// Generator of (ID, string) pairs, e.g. attribute value IDs with their
// strings: `for (; !g->end(); g->next()) use (g->getId(), g->getStr());`.
// This base class pairs the values of an ID generator and a string
// generator, which it owns; the ID generator determines the end. The
// default constructor (for subclasses) leaves both generators NULL.
class IdStrGenerator {
    Generator <int> *intGen = NULL;
    Generator <std::string> *strGen = NULL;
    int currId;
    std::string currStr;
    bool finished;
public:
    IdStrGenerator () {}
    // Takes ownership of `igen` and `sgen` and moves to the first pair.
    IdStrGenerator (Generator<int> *igen, Generator<std::string> *sgen):
        intGen(igen), strGen(sgen), finished(false) { next(); }
    // Moves to the next pair.
    virtual void next() {
        if (intGen->end()) {
            finished = true;
            return;
        }
        currId = intGen->next();
        currStr = strGen->next();
    }
    // Returns the ID of the current pair.
    virtual int getId() {return currId;}
    // Returns the string of the current pair.
    virtual std::string getStr() {return currStr;}
    // Tests whether there is no current pair any more.
    virtual bool end() {return finished;}
    // Returns the (estimated) number of pairs.
    virtual const int size() const {return intGen->size();}
    virtual ~IdStrGenerator() {delete intGen; delete strGen;}
};

// IdStrGenerator without pairs.
class EmptyIdStrGenerator: public IdStrGenerator {
public:
    EmptyIdStrGenerator () {}
    virtual void next() {}
    virtual int getId() {return 0;}
    virtual std::string getStr() {return "";}
    virtual bool end() {return true;}
    virtual const int size() const {return 0;}
};

// IdStrGenerator of the single pair (i, s).
class SingleIdStrGenerator: public IdStrGenerator {
protected:
    int id;
    std::string str;
    bool finished;
public:
    SingleIdStrGenerator (int i, const char *s): id(i), str(s), finished(false) {}
    virtual void next() {finished = true;}
    virtual int getId() {return id;}
    virtual std::string getStr() {return str;}
    virtual bool end() {return finished;}
    virtual const int size() const {return 1;}
    virtual ~SingleIdStrGenerator() {}
};

// IdStrGenerator of the pairs (i[k], (*v)[k]) for k = 0 .. v->size()-1.
// Does not take ownership of `v` and `i`, which must outlive it. `v` must
// not be empty.
class ArrayIdStrGenerator: public IdStrGenerator {
protected:
    std::vector<std::string> *strs;
    int* ids;
    bool finished;
    size_t curr;
public:
    ArrayIdStrGenerator (std::vector<std::string> *v, int *i): strs(v), ids(i), finished(false), curr(0) {}
    virtual void next() {finished = (++curr >= strs->size());}
    virtual int getId() {return ids[curr];}
    virtual std::string getStr() {return (*strs)[curr];}
    virtual bool end() {return finished;}
    virtual const int size() const {return strs->size();}
    virtual ~ArrayIdStrGenerator() {}
};

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
