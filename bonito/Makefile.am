# Copyright (c) 2003-2020  Pavel Rychly, Vojtech Kovar, Milos Jakubicek, Vit Baisa

pkgpython_PYTHON = CGIPublisher.py version.py butils.py \
	corplib.py conclib.py conccgi.py usercgi.py daemonize.py \
	concsrv.py conccache.py pyconc.py jobrunner.py exportlib.py

pkgdata_SCRIPTS = run.cgi
bin_SCRIPTS = setupbonito

EXTRA_DIST = run.cgi.in setupbonito.in bonito_clear_cache misc/bonito_clear_cache.cron misc/skejobserver.conf misc/skejobserver.service
MOSTLYCLEANFILES = run.cgi setupbonito

SKETEMPLATES=

DIRS  = misc
FILES =
FILES_MISC =

pkgdatamiscdir=$(pkgdatadir)/misc
dist_pkgdata_DATA = $(patsubst %,files/%,$(FILES))
dist_pkgdatamisc_DATA = $(patsubst %,files/misc/%,$(FILES_MISC))

SKETEMPLATES=

SETUPDIRS = $(DIRS)
SETUPFILES = $(FILES) $(FILES_MISC:%=misc/%)

edit = sed \
	-e 's,@libdir\@,$(pkgpythondir),g' \
	-e 's,@datadir\@,$(pkgdatadir),g' \
	-e 's,@pythonpath\@,$(PYTHON),g' \
	-e 's,@setupfiles\@,$(SETUPFILES),g' \
	-e 's,@setupdirs\@,$(SETUPDIRS),g'


run.cgi: Makefile $(srcdir)/run.cgi.in
	rm -f $@ $@.tmp
	$(edit) $(srcdir)/run.cgi.in >$@.tmp
	chmod +x $@.tmp
	mv $@.tmp $@

setupbonito: Makefile $(srcdir)/setupbonito.in
	rm -f $@ $@.tmp
	$(edit) $(srcdir)/setupbonito.in >$@.tmp
	chmod +x $@.tmp
	mv $@.tmp $@
