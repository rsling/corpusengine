# Copyright (c) 2003-2017  Pavel Rychly, Vojtech Kovar, Milos Jakubicek, Vit Baisa


pkgpython_PYTHON = CGIPublisher.py version.py butils.py \
	corplib.py conclib.py conccgi.py usercgi.py daemonize.py gdex_old.py \
	concsrv.py conccache.py pyconc.py jobrunner.py exportlib.py

pkgdata_SCRIPTS = run.cgi
bin_SCRIPTS = setupbonito

EXTRA_DIST = run.cgi.in setupbonito.in $(patsubst %,templates/%.tmpl,$(TEMPLATES))
MOSTLYCLEANFILES = run.cgi setupbonito

mostlyclean-local:
	rm -rf cmpltmpl

SKETEMPLATES=

DIRS  = css css/images js img misc fonts
FILES = index.html
FILES_CSS =	view.css bonito.css print_bonito.css jquery-ui.min.css \
			jquery.dataTables.css font-awesome.min.css cql_builder.css
FILES_CSS_IMAGES = ui-bg_diagonals-thick_90_eeeeee_40x40.png \
			ui-bg_flat_15_cd0a0a_40x100.png ui-bg_glass_100_e4f1fb_1x400.png \
			ui-bg_glass_50_3baae3_1x400.png ui-bg_glass_80_d7ebf9_1x400.png \
			ui-bg_highlight-hard_100_f2f5f7_1x100.png \
			ui-bg_highlight-hard_70_000000_1x100.png \
			ui-bg_highlight-soft_100_deedf7_1x100.png \
			ui-bg_highlight-soft_25_ffef8f_1x100.png \
			ui-icons_ffffff_256x240.png ui-icons_2e83ff_256x240.png \
			ui-icons_2694e8_256x240.png ui-icons_3d80b3_256x240.png \
			ui-icons_72a7cf_256x240.png
FILES_JS = misc.js jquery.periodic.js jquery-1.7.2.js jquery.autocomplete.js \
			jquery.cookies.js jquery.zclip.js d3.v3.js d3.cloud.js \
			jquery.nouislider.js d3.lib.js jquery-ui.min.js \
			jquery.dataTables.min.js jquery.dataTables.aux.js cql_builder.js
FILES_IMG = red.png logo.png lc_logo_new.png search-icon.png \
			favicon.ico beta_favicon.ico search-icon-white.png \
			ske_logo.png
FILES_MISC = ZeroClipboard.swf
FILES_FONTS = FontAwesome.otf fontawesome-webfont.svg fontawesome-webfont.woff \
			fontawesome-webfont.eot fontawesome-webfont.ttf \
			fontawesome-webfont.woff2

pkgdatacssdir=$(pkgdatadir)/css
pkgdatacssimagesdir=$(pkgdatadir)/css/images
pkgdatajsdir=$(pkgdatadir)/js
pkgdataimgdir=$(pkgdatadir)/img
pkgdatamiscdir=$(pkgdatadir)/misc
pkgdatafontsdir=$(pkgdatadir)/fonts
dist_pkgdata_DATA = $(patsubst %,files/%,$(FILES))
dist_pkgdatacss_DATA = $(patsubst %,files/css/%,$(FILES_CSS))
dist_pkgdatacssimages_DATA = $(patsubst %,files/css/images/%,$(FILES_CSS_IMAGES))
dist_pkgdatajs_DATA = $(patsubst %,files/js/%,$(FILES_JS))
dist_pkgdataimg_DATA = $(patsubst %,files/img/%,$(FILES_IMG))
dist_pkgdatamisc_DATA = $(patsubst %,files/misc/%,$(FILES_MISC))
dist_pkgdatafonts_DATA = $(patsubst %,files/fonts/%,$(FILES_FONTS))

SKETEMPLATES=

TEMPLATES = freq freqs fullref reduce_form first_form \
	subcorp subcorp_form subcorp_info fcs jobs \
	sort view viewattrs widectx coll collx wordlist_form wordlist \
	concdesc filter_form saveconc_form \
	savecoll savefreq savewl savecoll_form savefreq_form savewl_form \
	document conc simple_search corp_info freq_distrib \
	trends_form trends $(SKETEMPLATES)

TEMPLATE_MODULES = $(patsubst %,cmpltmpl/%.py,$(TEMPLATES))

BUILT_SOURCES = $(TEMPLATE_MODULES) cmpltmpl/__init__.py
nobase_nodist_pkgpython_PYTHON =  $(TEMPLATE_MODULES) cmpltmpl/__init__.py

cmpltmpl/__init__.py:
	[ ! -d cmpltmpl ] && mkdir cmpltmpl || :
	touch cmpltmpl/__init__.py

cmpltmpl/%.py: templates/%.tmpl
	@cheetah@ compile --odir cmpltmpl --idir templates $(<:templates/%=%)



GETTEXT_LANGS = cs_CZ ga zh_CN zh_TW sl_SI hr ar es fr ru uk_UA sk pl_PL
XGETTEXT_PROCESS = $(GETTEXT_LANGS:%=xgettext --language=Python -j -o locale/%/LC_MESSAGES/ske.po *.py cmpltmpl/*.py;)

nobase_dist_data_DATA = $(GETTEXT_LANGS:%=locale/%/LC_MESSAGES/ske.mo)


%.mo: %.po
	msgfmt -o $@ $<

locale: $(TEMPLATE_MODULES) $(pkgpython_PYTHON)
	for LL in $(GETTEXT_LANGS); do cp locale/$$LL/LC_MESSAGES/ske.po ske.po; grep -v '^#:' <ske.po >locale/$$LL/LC_MESSAGES/ske.po ske.po; done
	$(XGETTEXT_PROCESS)
	rm ske.po


SETUPDIRS = $(DIRS)
SETUPFILES = $(FILES) $(FILES_CSS:%=css/%) $(FILES_CSS_IMAGES:%=css/images/%) $(FILES_JS:%=js/%) $(FILES_IMG:%=img/%) $(FILES_MISC:%=misc/%) $(FILES_FONTS:%=fonts/%)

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
	wget http://www.sketchengine.co.uk/the-sketch-engine-changelog?upm_export=text -O - | dos2unix > ChangeLog

.PHONY:	changelog

