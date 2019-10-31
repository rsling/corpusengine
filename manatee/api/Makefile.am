# Copyright (c) 2003-2015  Pavel Rychly, Milos Jakubicek

pkglib_LTLIBRARIES =

dist_bin_SCRIPTS = addwcattr concinfo corpquery decodevert freqs lslexarf \
   lsslex mksubc compilecorp mksizes devirt parencodevert mkstats corpcheck \
   corpconfcheck corpdatacheck par2tokens tokens2dict dumpalign mkbidict \
   vertfork parmkdynattr

if PYTHON_API_ENABLED
pyexec_LTLIBRARIES = _manatee.la
nodist_pyexec_PYTHON = manatee.py
endif
if JAVA_API_ENABLED
pkglib_LTLIBRARIES += libmanatee_jni.la
endif
if RUBY_API_ENABLED
rubysitepkgdir=@RUBY_SITE_PKG@
rubysitepkg_LTLIBRARIES = manatee_ruby.la
endif
if PERL_API_ENABLED
perlsitepkgdir=@PERL_SITE_PKG@
perlsitepkg_LTLIBRARIES = manatee.la
nodist_perlsitepkg_DATA = manatee.pm
endif

nodist__manatee_la_SOURCES = manatee_py_wrap.cc
_manatee_la_LDFLAGS = -module -avoid-version -no-undefined $(PTHREAD_LIBS)

nodist_manatee_la_SOURCES = manatee_pe_wrap.cc
manatee_la_LDFLAGS = -module -avoid-version -no-undefined $(PTHREAD_LIBS)

nodist_manatee_ruby_la_SOURCES = manatee_rb_wrap.cc
manatee_ruby_la_LDFLAGS = -module -avoid-version -no-undefined $(PTHREAD_LIBS)

nodist_libmanatee_jni_la_SOURCES = manatee_java_wrap.cc
libmanatee_jni_la_LDFLAGS = -module -avoid-version -no-undefined $(PTHREAD_LIBS)

SWIGAPI = manatee.i common.i

manatee.py manatee_py_wrap.cc: $(SWIGAPI)
	$(SWIG) $(AX_SWIG_PYTHON_OPT) -c++ -DSWIG_PYTHON_LEGACY_BOOL -o $@ $<

manatee.pm manatee_pe_wrap.cc: $(SWIGAPI)
	$(SWIG) -perl -c++ -shadow -o $@ $<

manatee_rb_wrap.cc: $(SWIGAPI)
	$(SWIG) -ruby  -c++ -o $@ $<

JAVA_PACKAGE_NAME=com.sketchengine.manatee

manatee_java_wrap.cc: $(SWIGAPI)
	mkdir -p java
	$(SWIG) -java -c++ -package $(JAVA_PACKAGE_NAME)  -o $@ -outdir java $<

EXTRA_DIST = corpquery.pl example.java manatee.i common.i

NEEDED_LIBS =  $(top_builddir)/finlib/libfin.la $(REGEX_LDFLAG)

_manatee_la_CPPFLAGS = $(AM_CPPFLAGS) $(PYTHON_CPPFLAGS) \
	-I$(top_srcdir)/corp -I$(top_srcdir)/query \
	-I$(top_srcdir)/concord -I$(top_srcdir)/stat
_manatee_la_LIBADD = ../src/libbuiltinmanatee.la $(NEEDED_LIBS)

manatee_la_CPPFLAGS = $(AM_CPPFLAGS) $(PERL_CPPFLAGS) \
	-I$(top_srcdir)/corp -I$(top_srcdir)/query \
	-I$(top_srcdir)/concord -I$(top_srcdir)/stat
manatee_la_LIBADD = ../src/libbuiltinmanatee.la $(NEEDED_LIBS)

manatee_ruby_la_CPPFLAGS = $(AM_CPPFLAGS) $(RUBY_CPPFLAGS) \
	-I$(top_srcdir)/corp -I$(top_srcdir)/query \
	-I$(top_srcdir)/concord -I$(top_srcdir)/stat
manatee_ruby_la_LIBADD = ../src/libbuiltinmanatee.la $(NEEDED_LIBS)

libmanatee_jni_la_CPPFLAGS = $(AM_CPPFLAGS) $(JAVA_CPPFLAGS) \
	-I$(top_srcdir)/corp -I$(top_srcdir)/query \
	-I$(top_srcdir)/concord -I$(top_srcdir)/stat
libmanatee_jni_la_LIBADD = ../src/libbuiltinmanatee.la $(NEEDED_LIBS)
