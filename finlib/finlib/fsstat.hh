// $Id: fsstat.hh,v 2.0.1.1 2004-03-16 23:28:42 pary Exp $
//  Copyright (c) 2002,2003  Pavel Rychly

#ifndef FINLIB_FSSTAT_HH
#define FINLIB_FSSTAT_HH

#include <finlib/fstream.hh>

// compute Average Reduced Frequency
double compute_ARF (FastStream *s, int freq, Position size);

// compute Average Logarithmic Distance corrected frequency 
double compute_fALD (FastStream *s, Position size);


#endif
