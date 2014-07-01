# Copyright (c) 2003-2014  Pavel Rychly, Vojtech Kovar, Milos Jakubicek, Vit Baisa


pkgpython_PYTHON = CGIPublisher.py version.py butils.py \
	corplib.py conclib.py conccgi.py usercgi.py daemonize.py gdex_old.py \
	concsrv.py conccache.py pyconc.py

nobase_pkgpython_PYTHON = simplejson/decoder.py simplejson/encoder.py \
	simplejson/scanner.py simplejson/__init__.py 

pkgdata_SCRIPTS = run.cgi
bin_SCRIPTS = setupbonito

EXTRA_DIST = run.cgi.in setupbonito.in $(patsubst %,templates/%.tmpl,$(TEMPLATES))
MOSTLYCLEANFILES = run.cgi setupbonito

mostlyclean-local:
	rm -rf cmpltmpl

DIRS  = css js img misc
FILES = index.html
FILES_CSS =	view.css bonito.css print_bonito.css
FILES_JS = misc.js jquery.periodic.js jquery-1.7.2.js jquery.autocomplete.js \
			jquery.cookies.js jquery.zclip.js d3.v3.js d3.cloud.js \
			jquery.nouislider.js d3.lib.js
FILES_IMG =	minus.png plus.png red.png grey.png copy.png help.png \
			sortleft.png sortnode.png sortright.png logo.png lc_logo_new.png\
			error-icon.png close-icon.png roll_down.png roll_up.png \
			loading.gif ok.png printer-icon.png
FILES_MISC = ZeroClipboard.swf


pkgdatacssdir=$(pkgdatadir)/css
pkgdatajsdir=$(pkgdatadir)/js
pkgdataimgdir=$(pkgdatadir)/img
pkgdatamiscdir=$(pkgdatadir)/misc
dist_pkgdata_DATA = $(patsubst %,files/%,$(FILES))
dist_pkgdatacss_DATA = $(patsubst %,files/css/%,$(FILES_CSS))
dist_pkgdatajs_DATA = $(patsubst %,files/js/%,$(FILES_JS))
dist_pkgdataimg_DATA = $(patsubst %,files/img/%,$(FILES_IMG))
dist_pkgdatamisc_DATA = $(patsubst %,files/misc/%,$(FILES_MISC))

SKETEMPLATES=

TEMPLATES = freq freqs fullref reduce_form first_form \
	subcorp subcorp_form subcorp_info fcs \
	sort view viewattrs widectx coll collx wordlist_form wordlist \
	concdesc filter_form saveconc_form saveconc \
	savecoll savefreq savewl savecoll_form savefreq_form savewl_form \
	document conc simple_search corp_info freq_distrib $(SKETEMPLATES)

TEMPLATE_MODULES = $(patsubst %,cmpltmpl/%.py,$(TEMPLATES))

BUILT_SOURCES = $(TEMPLATE_MODULES) cmpltmpl/__init__.py
nobase_nodist_pkgpython_PYTHON =  $(TEMPLATE_MODULES) cmpltmpl/__init__.py

cmpltmpl/__init__.py:
	[ ! -d cmpltmpl ] && mkdir cmpltmpl || :
	touch cmpltmpl/__init__.py

cmpltmpl/%.py: templates/%.tmpl
	@cheetah@ compile --odir cmpltmpl --idir templates $(<:templates/%=%)



GETTEXT_LANGS = cs_CZ ga zh_CN zh_TW sl_SI hr
XGETTEXT_PROCESS = $(GETTEXT_LANGS:%=xgettext --language=Python -j -o locale/%/LC_MESSAGES/ske.po *.py cmpltmpl/*.py;)

nobase_dist_data_DATA = $(GETTEXT_LANGS:%=locale/%/LC_MESSAGES/ske.mo)


%.mo: %.po
	msgfmt -o $@ $<

locale: $(TEMPLATE_MODULES) $(pkgpython_PYTHON)
	for LL in $(GETTEXT_LANGS); do cp locale/$$LL/LC_MESSAGES/ske.po ske.po; grep -v '^#:' <ske.po >locale/$$LL/LC_MESSAGES/ske.po ske.po; done
	$(XGETTEXT_PROCESS)
	rm ske.po


SETUPDIRS = $(DIRS)
SETUPFILES = $(FILES) $(FILES_CSS:%=css/%) $(FILES_JS:%=js/%) $(FILES_IMG:%=img/%) $(FILES_MISC:%=misc/%)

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

changelog:
	wget http://www.sketchengine.co.uk/documentation/wiki/SkE/Changelog?format=txt -O - | dos2unix > ChangeLog

.PHONY:	changelog

