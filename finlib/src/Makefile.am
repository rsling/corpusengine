# Copyright (c) 2003-2016  Pavel Rychly, Milos Jakubicek

bin_PROGRAMS = mkdrev mkdtext mkbgr mklex lslex lsbgr dumpdtext dumpdrev dumpbits

noinst_HEADERS = message.hh

mkdrev_SOURCES = mkdrev.cc
mkdtext_SOURCES = mkdtext.cc
mklex_SOURCES = mklex.cc
mkbgr_SOURCES = mkbgr.cc message.cc
lslex_SOURCES = lslex.cc message.cc
lsbgr_SOURCES = lsbgr.cc message.cc
dumpdtext_SOURCES = dumpdtext.cc
dumpdrev_SOURCES= dumpdrev.cc
dumpbits_SOURCES = dumpbits.cc

AM_CPPFLAGS += -I$(top_srcdir) -I$(top_builddir)
LDADD = $(top_builddir)/finlib/libfin.la
