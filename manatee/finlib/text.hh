// Copyright (c) 1999-2007  Pavel Rychly

// Readers of the text of a positional attribute: the sequence of lexicon
// IDs (attribute value IDs) by token position, stored in ATTR.text and
// written by TextConsumer (consumer.cc, mkdtext). Which class is used
// depends on the TYPE of the attribute in the corpus configuration file
// (see createPosAttr in corp/posattr.cc). All provide pos2id(pos); all but
// cqp_text also size() (number of tokens) and at(pos), an iterator whose
// next() returns the IDs from `pos` on and -1 after the last token.
//
// Delta formats: ATTR.text starts with a 16-byte header (signature
// "\243finDT" and zero padding), followed at byte 16 by the bit stream
// delta(seg_size+1), delta(text_size+1) and, from byte 32, delta(id+1) for
// each token (codes from bitio.hh, byte atoms). A segment index gives the
// start of every block of seg_size tokens:
//   delta_text       .text.seg: uint32 bit offset per block of 128 tokens
//                    (limits .text to 512 MB)
//   big_delta_text   .text.seg: uint32 byte offset and .text.seg2: int8
//                    bit offset per block of 128 tokens
//   giga_delta_text  .text.off: uint16 bit offset per block of 64 tokens,
//                    relative to a base; .text.seg: uint32 base per 16
//                    blocks, in units of 2048 bytes
// Uncompressed formats:
//   int_text         .text: 16-byte header ("\243finIT"), then one int32 ID
//                    per token
//   cqp_text         CWB/CQP .corpus file: one big-endian int32 ID per token

#ifndef TEXT_HH
#define TEXT_HH

#include "binfile.hh"
#include "fstream.hh"

// Delta-compressed text with a .text.seg file of uint32 bit offsets.
//   TextFileClass: binary file class of unsigned char atoms for .text
//                  (MapBinFile or BinCachedFile)
template <class TextFileClass>
class delta_text {
protected:
    int seg_size;       // tokens per segment (block) of .text.seg
    NumOfPos text_size; // number of tokens

    TextFileClass wordseq;
    MapBinFile<uint32_t> segments;
public:
    // Sequential decoder of IDs.
    class const_iterator {
	typedef typename TextFileClass::const_iterator iter;
	read_bits<iter> rb;
	NumOfPos rest;
    public:
	// Decodes up to `count` IDs starting `skipbits` bits into the atom
	// at `i`.
	const_iterator (iter i, NumOfPos count, int skipbits=0)
	    : rb (i, skipbits), rest (count) {}
	// Returns the next ID, or -1 after `count` IDs.
	int next() {return rest-- > 0 ? rb.delta() -1 : -1;}
    };
    // Opens FILENAME.text and FILENAME.text.seg and reads the header;
    // `ts` is ignored. Throws FileAccessError if a file is missing.
    delta_text (const std::string &filename, NumOfPos ts=0)
	:wordseq (filename + ".text"), segments (filename + ".text.seg") {
	const_iterator t (wordseq.at (16), 3);
	seg_size = t.next();
	text_size = t.next();
    }
    // Returns an iterator yielding the IDs from position `pos` (clamped to
    // 0..size()) to the end of the text. Decodes from the start of the
    // segment of `pos`.
    const_iterator at (Position pos) {
	if (pos < 0) pos = 0;
	if (pos > text_size) pos = text_size;
	NumOfPos rest = pos % seg_size;
	uint32_t seek = segments [pos / seg_size];
	const_iterator t (wordseq.at (seek/8), text_size - pos + rest, seek%8);
	while (rest--)
	    t.next();
	return t;
    }
    // Returns the ID at position `pos`.
    int pos2id (Position pos) {
	return at(pos).next();
    }
    // Returns the number of tokens.
    NumOfPos size () {
	return text_size;
    }
};

// Delta-compressed text whose segment index is split into byte offsets
// (.text.seg) and bit offsets (.text.seg2), for files over 512 MB. at() and
// pos2id() hide those of delta_text.
template <class TextFileClass>
class big_delta_text : public delta_text<TextFileClass> {
protected:
    MapBinFile<int8_t> segments_bits;
public:
    typedef typename delta_text<TextFileClass>::const_iterator const_iterator;
    // Opens FILENAME.text, .text.seg and .text.seg2; `ts` is ignored.
    big_delta_text (const std::string &filename, NumOfPos ts=0)
	: delta_text<TextFileClass> (filename),
	segments_bits (filename + ".text.seg2") {}
    // Returns an iterator yielding the IDs from position `pos` (clamped to
    // 0..size()) to the end of the text.
    const_iterator at (Position pos) {
	if (pos < 0) pos = 0;
	if (pos > this->text_size) pos = this->text_size;
	NumOfPos rest = pos % this->seg_size;
	const_iterator t (this->wordseq.at(this->segments[pos/this->seg_size]),
			  this->text_size - pos + rest, 
			  segments_bits [pos / this->seg_size]);
	while (rest--)
	    t.next();
	return t;
    }
    // Returns the ID at position `pos`.
    int pos2id (Position pos) {
	return at(pos).next();
    }
};


// Instantiations: map_ maps .text into memory, file_ reads it through a
// buffer.
typedef delta_text<MapBinFile<unsigned char> > map_delta_text;
typedef delta_text<BinCachedFile<unsigned char> > file_delta_text;
typedef big_delta_text<MapBinFile<unsigned char> > map_big_delta_text;
typedef big_delta_text<BinCachedFile<unsigned char> > file_big_delta_text;

// Delta-compressed text with a two-level index of 64-token blocks, for
// large texts: the bit position of block b in .text is
// 8 * 2048 * segments[b / 16] + offsets[b]. The segment size stored in the
// header is not used.
//   TextFileClass: binary file class of uint8_t atoms for .text
//   OffsetClass:   binary file class of uint16_t for .text.off
//   SegmentClass:  binary file class of uint32_t for .text.seg
template<class TextFileClass, class OffsetClass=MapBinFile<uint16_t>,
	 class SegmentClass=MapBinFile<uint32_t> >
class giga_delta_text {
protected:
    NumOfPos text_size;
    TextFileClass wordseq;
    OffsetClass offsets;
    SegmentClass segments;
public:
    // Sequential decoder of IDs (as delta_text::const_iterator).
    class const_iterator {
	typedef typename TextFileClass::const_iterator iter;
	read_bits<iter> rb;
	NumOfPos rest;
    public:
	const_iterator (iter i, NumOfPos count, int skipbits=0)
	    : rb (i, skipbits), rest (count) {}
	// Returns the next ID, or -1 after `count` IDs.
	int next() {return rest-- > 0 ? rb.delta() -1 : -1;}
    };
    // Opens FILENAME.text, .text.off and .text.seg and reads the text size
    // from the header; `ts` is ignored. Throws FileAccessError if a file
    // is missing.
    giga_delta_text (const std::string &filename, NumOfPos ts=0)
	:wordseq (filename + ".text"), offsets (filename + ".text.off"),
	 segments (filename + ".text.seg") {
	read_bits<typename TextFileClass::const_iterator, 
	    unsigned char, NumOfPos> rb (wordseq.at (16));
	rb.delta(); // skip seg_size
	text_size = rb.delta() -1;
     }
    // Returns an iterator yielding the IDs from position `pos` (clamped to
    // 0..size()) to the end of the text.
    const_iterator at (Position pos) {
	if (pos < 0) pos = 0;
	if (pos > text_size) pos = text_size;
	NumOfPos rest = pos % 64;
	off_t  seek = offsets [pos / 64];
	int skipbits = seek % 8;
	seek = (seek / 8) + off_t (segments [pos / (64 * 16)]) * 2048;
	const_iterator t (wordseq.at (seek), text_size - pos + rest, skipbits);
	while (rest--)
	    t.next();
	return t;
    }
    // Returns the ID at position `pos`.
    int pos2id (Position pos) {
	return at(pos).next();
    }
    // Returns the number of tokens.
    NumOfPos size () {
	return text_size;
    }
};

// Instantiations with .text read through a buffer (file_), the indexes
// read from file (file_file_) or everything mapped (map_map_).
typedef giga_delta_text<BinCachedFile<uint8_t> > file_giga_delta_text;
typedef giga_delta_text<BinCachedFile<uint8_t>,
			BinFile<uint16_t>,
			BinFile<uint32_t> > file_file_giga_delta_text;
typedef giga_delta_text<MapBinFile<uint8_t>,
			MapBinFile<uint16_t>,
			MapBinFile<uint32_t> > map_map_giga_delta_text;


// Text in the CWB/CQP format: FILENAME.corpus of big-endian int32 IDs,
// mapped into memory. Provides only pos2id() besides the MapNetIntFile
// interface.
class cqp_text: public MapNetIntFile {
public:
    cqp_text (const std::string &filename, int =0) 
	: MapNetIntFile (filename + ".corpus") {}
    // Returns the ID at position `pos`.
    int pos2id (Position pos) {return (*this)[pos];}
};

// Uncompressed text: FILENAME.text with a 16-byte header and one int ID per
// token, mapped into memory. Fast random access at 4 bytes per token.
class int_text {
protected:
    MapBinFile<int> textf;
    static const int head_size = 16 / sizeof(int);
public:
    // Iterator over the IDs up to the end of the text.
    class const_iterator {
	const int *p;
	const int *last;
    public:
	const_iterator (const int *init, const int *last) 
	    : p(init), last (last) {}
	// Returns the next ID, or -1 at the end of the text.
	int next() {return p < last ? *p++ : -1;}
    };
    // Maps FILENAME.text and skips its header; the second argument is
    // ignored. Throws FileAccessError if the file cannot be mapped.
    int_text (const std::string &filename, int =0)
	: textf (filename + ".text") {
	textf.skip_header (head_size);
    }
    // Returns the ID at position `pos` (not bounds-checked).
    int pos2id (Position pos) {return textf [pos];}
    // Returns an iterator yielding the IDs from position `pos` on.
    const_iterator at (Position pos) {
	return const_iterator (textf.at (pos), textf.at (textf.size()));
    }
    // Returns the number of tokens.
    NumOfPos size () {return textf.size();}
};

#endif
