# Copyright (c) 2003-2007  Pavel Rychly

bin_PROGRAMS = mkdrev mkdtext mkbgr lslex lsbgr dumpdtext

noinst_HEADERS = message.hh

mkdrev_SOURCES = mkdrev.cc
mkdtext_SOURCES = mkdtext.cc
mkbgr_SOURCES = mkbgr.cc message.cc
lslex_SOURCES = lslex.cc message.cc
lsbgr_SOURCES = lsbgr.cc message.cc
dumpdtext_SOURCES = dumpdtext.cc

AM_CPPFLAGS = -I$(top_srcdir) -I$(top_builddir)
LDADD = $(top_builddir)/finlib/libfin.la
