# Copyright (c) 2003-2016  Pavel Rychly, Milos Jakubicek

AM_CPPFLAGS += -I$(top_srcdir)/corp -I$(top_builddir)

noinst_LTLIBRARIES = libquery.la
libquery_la_SOURCES = cqpeval.cc frconcat.cc frstream.cc parsop.cc \
	frsop.hh parsop.hh

query_headers = cqpeval.hh

if MANATEE_CXXLIB
pkginclude_HEADERS = $(query_headers)
else
libquery_la_SOURCES += $(query_headers)
endif

EXTRA_DIST = cqpeval.y

test-grammar:
	./tstquery.sh

:
cqpeval.cc: cqpeval.y
	$(YACC) --output=$@ $<

.PHONY: test-grammar
