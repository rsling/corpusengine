# Copyright (c) 2003-2015  Pavel Rychly, Milos Jakubicek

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

AM_CPPFLAGS += -I$(top_srcdir) -I$(top_builddir)

# CURRENT = The most recent interface number that this library implements.
CURRENT = 11
# REVISION = The implementation number of the current interface.
REVISION = 0
# AGE = The difference between the newest and oldest interfaces that this library implements. In other words, the library implements all the interface numbers in the range from number current - age to current.
AGE = 4
# See http://www.gnu.org/software/libtool/manual/html_node/Updating-version-info.html#Updating-version-info

libfin_la_LIBADD = $(regexlibs)
libfin_la_LDFLAGS = -version-info $(CURRENT):$(REVISION):$(AGE)
