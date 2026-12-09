// Copyright (c) 1999-2002  Pavel Rychly

// A minimal reference-counting smart pointer (RefCount) and an iterator
// wrapper built on it (CRefIter), predating std::shared_ptr.

#ifndef REFCOUNT_HH
#define REFCOUNT_HH

// viz /home/pary/proj/cqm/tools/src/cqs-base.h

// Shared-ownership pointer to a C object allocated with new: copies share
// one counter, and the object is deleted when the last copy is destroyed.
// Not thread-safe.
template<class C>
class RefCount {
private:
    // The shared counter with the owned pointer; deletes both when the
    // count drops to zero.
    class RefCounted {
    public:
	C *ptr;
	RefCounted (C *p): ptr (p), count (1) {}
	int count;
	void take() { count++; }
	void drop() { if (!--count) {delete ptr; delete this;} }
    };
    RefCounted *ref;
public:
    // Takes ownership of `p`. Must not be NULL: the counter pointer is then
    // left uninitialized.
    RefCount (C *p) { if (p) ref = new RefCounted (p); }
    RefCount (const RefCount &c) : ref (c.ref) { if (ref) ref->take(); }
    RefCount& operator= (const RefCount &c) {
	if (ref) ref->drop();
	ref = c.ref;
	if (ref) ref->take();
	return *this;
    }

    ~RefCount() { if (ref) ref->drop(); }
    C& operator*() { return *(ref->ptr); }
    C* operator->() { return ref->ptr; }
    const C& operator*() const { return *(ref->ptr); }
    const C* operator->() const { return ref->ptr; }
    // Tests whether a counter is attached.
    operator bool() { return (ref!=0); }
};


// Copyable iterator handle: all copies share one underlying Iterator
// (owned through RefCount), so advancing any copy advances them all.
template<class Iterator>
class CRefIter {
protected:
    RefCount<Iterator> iter;
public:
    // Takes ownership of the iterator `i`.
    CRefIter (Iterator *i) : iter (i) {}
    typename Iterator::value_type& operator*() {return **iter;}
    CRefIter& operator++ () {++*iter; return *this;}
};
 
    
    


#endif
