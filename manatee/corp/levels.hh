//  Copyright (c) 2010-2013  Pavel Rychly, Milos Jakubicek
//  Multi Level Tokenization

// Token levels: a mapping between two numberings of a sequence, the
// original and the new one, stored as a series of changes (keep n items
// 1:1, concatenate n into 1, delete n, insert n, map n to m).
//
// The engine uses levels for parallel corpora whose alignment structures
// do not correspond one to one (the ALIGNDEF option): the level file
// PATH/align.OTHER of a corpus, made by mkalign from an alignment
// definition, maps its alignment structure numbers (original) to those of
// aligned corpus OTHER (new); see Corpus::get_aligned_level and
// map_aligned. TokenLevel itself is defined in levels.cc.

#ifndef LEVEL_HH
#define LEVEL_HH

#include "fstream.hh"
#include <string>

// The data of one level, read from its files (levels.cc).
class TokenLevel;

// A cursor over the changes of a level, in order. Each change maps the
// original items orgpos()..orgpos()+change_size()-1 to the new items
// newpos()..newpos()+change_newsize()-1.
class MLTStream {
public:
    typedef enum {KEEP=1, CONCAT=2, DELETE=3, INSERT=4, MORPH=5} change_type_t;
    // KEEP -- keep tokens -- 1-1 mapping of the whole region [n*(1-1)]
    // CONCAT -- concatenate the whole range into one token  [n-1]
    // DELETE -- delete all tokens in the region  [n-0]
    // INSERT -- insert new tokens  [0-n]
    // MORPH -- n->m change of tokens  [n-m]
    
    // info about the current change
    virtual change_type_t change_type() =0;
    // Number of original items of the change.
    virtual NumOfPos change_size() =0;
    // Number of new items of the change.
    virtual NumOfPos change_newsize() =0;
    virtual int concat_value(int attrn) =0;
    //  -- defined for CONCAT type only
    //     0=concatenate; 1,2,...=from that token
    //     -n = attribute value n [id2str(n)]

    // First original and first new item of the change.
    virtual Position orgpos() =0;
    virtual Position newpos() =0;

    // True after the last change.
    virtual bool end() =0;
    // Returns the number of new items.
    virtual Position newfinal() =0;
    // Moves to the next change.
    virtual void next() =0;
    // Moves to the change that contains original item `pos` (skipping
    // INSERT changes) and returns its orgpos().
    virtual Position find_org(Position pos) =0;
    // Moves to the change that contains new item `pos` (skipping DELETE
    // changes) and returns its newpos().
    virtual Position find_new(Position pos) =0;
    virtual ~MLTStream() {};
};

// Opens the level stored in the files `path` and `path`.idx; free it with
// delete_TokenLevel. Throws FileAccessError if a file is missing.
TokenLevel *new_TokenLevel (const std::string &path);
// Frees a level opened by new_TokenLevel.
void delete_TokenLevel (TokenLevel *level);
// Returns a new stream over all changes of `level`, owned by the caller.
MLTStream *full_level (TokenLevel *level);
// Maps the original positions of `src` to new positions through `level`:
// a kept item maps to its new position, the items of a deleted change are
// dropped, and an item of an n:m change yields all new items of the change.
// Takes ownership of `src`.
FastStream *tolevelfs (TokenLevel *level, FastStream *src);

#endif

// vim: ts=4 sw=4 sta et sts=4 si cindent tw=80:
