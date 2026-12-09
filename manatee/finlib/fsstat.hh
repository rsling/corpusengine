//  Copyright (c) 2002,2003  Pavel Rychly

// Dispersion-aware frequency measures computed from a stream of token
// positions (for example the occurrences of an attribute value or the hits
// of a concordance): average reduced frequency (ARF) and frequency
// corrected by average logarithmic distance (fALD). Both treat the corpus
// as a circle, so the gap before the first and after the last occurrence
// count as one. Implemented in fsstat.cc.

#ifndef FSSTAT_HH
#define FSSTAT_HH

#include "fstream.hh"

// compute Average Reduced Frequency
// ARF is the sum of min(d, v) / v over the `freq` gaps d between
// consecutive occurrences, where v = size / freq.
//   s:    ascending positions; exactly `freq` of them are read. The stream
//         is consumed but not deleted.
//   freq: number of occurrences in `s`
//   size: corpus size in tokens
// Returns ARF, a value between 1 and `freq`; 0.0 if `freq` <= 0.
double compute_ARF (FastStream *s, int freq, Position size);

// compute Average Logarithmic Distance corrected frequency 
// fALD is exp(-sum(d/size * ln(d/size))) over the gaps d between
// consecutive occurrences.
//   s:    ascending positions, read up to s->final(); the stream is consumed
//         but not deleted
//   size: corpus size in tokens
// Returns fALD; 0.0 if `s` is empty.
double compute_fALD (FastStream *s, Position size);


#endif
