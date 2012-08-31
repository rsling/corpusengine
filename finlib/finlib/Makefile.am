# Copyright (c) 2003-2012  Pavel Rychly

lib_LTLIBRARIES = libfin.la
libfin_la_SOURCES = lexicon.cc range.cc fstream.cc fsstat.cc \
	huffman.cc regpref.cc writelex.cc replacement.cc \
	consumer.cc revcons.cc log.cc

pkginclude_HEADERS = bitio.hh bititer.hh binfile.hh \
	revidx.hh compstream.hh text.hh fsop.hh refcount.hh regexplex.hh \
	srtruns.hh bigram.hh excep.hh fingetopt.hh fromtof.hh  \
	generator.hh lexicon.hh range.hh frstream.hh fstream.hh fsstat.hh \
	huffman.hh regpref.hh writelex.hh log.hh \
	consumer.hh seek.hh config.hh

AM_CPPFLAGS = -I$(top_srcdir) -I$(top_builddir)

libfin_la_LIBADD = $(regexlibs)

