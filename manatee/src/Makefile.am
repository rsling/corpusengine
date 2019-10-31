# Copyright (c) 2003-2019  Pavel Rychly, Milos Jakubicek

bin_PROGRAMS = manateesrv corpinfo encodevert mkdynattr lscbgr lsclex mknorms \
	mkvirt mkalign dumpattrtext dumpattrrev dumpstructrng mkregexattr lsalsize\
	mknormattr filterquery2attr
dist_bin_SCRIPTS = filterquery2attr.sh
noinst_PROGRAMS = tstcqpgr dumplevel dumpvirt tstregexopt
filterquery2attr_SOURCES = filterquery2attr.cc
corpinfo_SOURCES = corpinfo.cc
encodevert_SOURCES = encodevert.cc
mkdynattr_SOURCES = mkdynattr.cc
mkregexattr_SOURCES = mkregexattr.cc
lsalsize_SOURCES = lsalsize.cc
lscbgr_SOURCES = lscbgr.cc
lsclex_SOURCES = lsclex.cc
manateesrv_SOURCES = manateesrv.cc
mknorms_SOURCES = mknorms.cc
mknormattr_SOURCES = mknormattr.cc
mkvirt_SOURCES = mkvirt.cc
mkalign_SOURCES = mkalign.cc
dumpattrtext_SOURCES = dumpattrtext.cc
dumpattrrev_SOURCES = dumpattrrev.cc
dumpstructrng_SOURCES = dumpstructrng.cc
dumplevel_SOURCES = dumplevel.cc
dumplevel_LDADD = $(top_builddir)/corp/libcorp.la
dumpvirt_SOURCES = dumpvirt.cc
dumpvirt_LDADD = $(top_builddir)/corp/libcorp.la \
	$(top_builddir)/finlib/libfin.la $(top_builddir)/query/libquery.la

lib_LTLIBRARIES = libmanatee.la
libmanatee_la_SOURCES = 
libmanatee_la_LIBADD = $(top_builddir)/concord/libconcord.la \
	$(top_builddir)/query/libquery.la $(top_builddir)/corp/libcorp.la \
	$(top_builddir)/finlib/libfin.la $(REGEX_LDFLAG)

noinst_LTLIBRARIES = libbuiltinmanatee.la
libbuiltinmanatee_la_SOURCES = 
libbuiltinmanatee_la_LIBADD = $(top_builddir)/concord/libconcord.la \
	$(top_builddir)/query/libquery.la $(top_builddir)/corp/libcorp.la

AM_CPPFLAGS += -I$(top_srcdir)/corp -I$(top_srcdir)/query \
	-I$(top_srcdir)/concord

LDADD = libbuiltinmanatee.la $(top_builddir)/finlib/libfin.la $(REGEX_LDFLAG)

manateesrv_LDADD = $(LDADD) $(PTHREAD_LIBS)
manateesrv_LDFLAGS = $(LDFLAGS) 

tstcqpgr_SOURCES = tstcqpgr.cc
tstcqpgr_LDADD = $(top_builddir)/query/libquery.la $(top_builddir)/corp/libcorp.la \
	$(top_builddir)/finlib/libfin.la $(REGEX_LDFLAG)

tstregexopt_SOURCES = tstregexopt.cc
tstregexopt_LDADD = $(top_builddir)/corp/libcorp.la $(top_builddir)/query/libquery.la \
	$(top_builddir)/finlib/libfin.la $(REGEX_LDFLAG)


if ADDPCREPOSIX
encodevert_LDADD = $(LDADD) -lpcreposix $(PCRE_LDFLAG)
else
encodevert_LDADD = $(LDADD)
endif

test:
	./tstquery.sh testsuite_susanne
	./tstquery.sh testsuite_dcep_cs_1to1 testsuite_dcep_en_1to1
	./tstquery.sh testsuite_dcep_cs_n2m testsuite_dcep_en_n2m


bin_PROGRAMS += mkdrev mkdtext mkbgr mklex lslex lsbgr dumpdtext dumpdrev dumpbits dumplevel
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

#AM_CPPFLAGS += -I$(top_srcdir) -I$(top_builddir)
#LDADD = $(top_builddir)/finlib/libfin.la
