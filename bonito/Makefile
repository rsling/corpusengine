DESTDIR ?= 
PREFIX ?= /usr/local
VERSION ?= $(shell git describe --tags --always)

ifdef RPM_BUILD_ROOT
	DESTDIR=$(RPM_BUILD_ROOT)
	PREFIX=/usr
	VERSION = $(RPM_PACKAGE_VERSION)
endif

BONITO_SITEDIR ?= $(PREFIX)$(shell python3 -c "import sysconfig; print(sysconfig.get_path('purelib', vars={'base': ''}))"| sed "s|^/local||")/bonito
BONITO_SHAREDIR ?= $(PREFIX)/share/bonito
CGIPATH ?= /var/www/bonito
MANATEE_MINVERSION ?= 2.237

# bonito-open (NoSkE) settings:
PACKAGE_NAME ?= bonito-open
BONITO_DATADIR ?= /var/lib/bonito
MANATEE_REGISTRY ?= /var/lib/manatee/registry
SCRIPTS = bonito_clear_cache setupbonito
BONITO_SOURCE_FILES := CGIPublisher.py version.py butils.py \
		       corplib.py conclib.py conccgi.py usercgi.py daemonize.py \
		       concsrv.py conccache.py pyconc.py jobrunner.py exportlib.py annotlib.py \
		       registration.py cql_checker.py __init__.py
LICENCE = files/NOSKE_COPYING
EXTRA_FILES := misc/bonito_clear_cache.cron misc/skejobserver.conf misc/htaccess misc/skejobserver.service run.cgi.in registration.cgi.in
TESTS := 

# bonito (SkE) settings:
ifdef SKETCH_ENGINE
	PACKAGE_NAME = bonito
	BONITO_DATADIR = /var/lib/ske
	MANATEE_REGISTRY = /var/lib/ske/registry
	SCRIPTS += $(wildcard ocd/ocd-* misc/compare_only.py misc/compare_token.py)
	BONITO_SOURCE_FILES += wsketchlib.py wsdiff.py wsketchcgi.py \
		       wsclust.py wseval.py translate.py wipo_filters.py \
		       cgitb_ske.py theslib.py tbl_settings.py ocd/ocdutil.py ocd/nvh.py nl2cql.py
	LICENCE = files/COPYING
	TESTS += tests/bonito.conf tests/eurlex.conf tests/export.conf tests/test_bonito.py
endif

local_install: BONITO_SITEDIR=$(realpath .)
local_install: $(SCRIPTS) $(BONITO_SOURCE_FILES) $(EXTRA_FILES) $(TESTS)
	sed "s|^import bonito|#import bonito|;s|^bonito_path.*|bonito_path = '$(BONITO_SITEDIR)'|" run.cgi.in > run.cgi
	sed "s|@PYTHON_SITELIB_BONITO@|$(BONITO_SITEDIR)|" registration.cgi.in > registration.cgi
	chmod +x run.cgi registration.cgi
	@echo "To create run.cgi that uses bonito in this folder, use:"
	@echo 'DESTDIR="$(DESTDIR)" MANATEE_REGISTRY="$(MANATEE_REGISTRY)" ./setupbonito <CGIPATH> <DATAPATH>'

install:
	mkdir -p "$(DESTDIR)$(BONITO_SHAREDIR)"
	$(MAKE) local_install BONITO_SITEDIR="$(BONITO_SITEDIR)"
	cp run.cgi* registration.cgi* "$(DESTDIR)$(BONITO_SHAREDIR)"
	
	mkdir -p "$(DESTDIR)$(PREFIX)/bin"
	sed -i "s|datadir=.*|datadir=$$\{3-$(BONITO_SHAREDIR)\}|" setupbonito
	install -m 0755	$(SCRIPTS) "$(DESTDIR)$(PREFIX)/bin"

	mkdir -p "$(DESTDIR)$(BONITO_SITEDIR)"
	install -m 0644 $(BONITO_SOURCE_FILES) "$(DESTDIR)$(BONITO_SITEDIR)"

	if [ -n "$(SKETCH_ENGINE)" ]; then \
		mkdir -p "$(DESTDIR)$(BONITO_SHAREDIR)/tests"; \
		cp $(TESTS) "$(DESTDIR)$(BONITO_SHAREDIR)/tests"; \
	fi

	install -m 0644 $(EXTRA_FILES) "$(DESTDIR)$(BONITO_SHAREDIR)"

rpm_install: install
	# use default run.cgi.in
	cp run.cgi.in "$(DESTDIR)$(BONITO_SHAREDIR)/run.cgi"
	DESTDIR=$(DESTDIR) MANATEE_REGISTRY=$(MANATEE_REGISTRY) ./setupbonito "$(CGIPATH)" "$(BONITO_DATADIR)" "$(DESTDIR)$(BONITO_SHAREDIR)"

	mkdir -p "$(DESTDIR)/etc/httpd/conf.d"
	mv "$(DESTDIR)$(BONITO_DATADIR)/bonito.conf" "$(DESTDIR)/etc/httpd/conf.d/"

	mkdir -p "$(DESTDIR)/etc/cron.d"
	sed "s|@cgipath@|$(CGIPATH)|" misc/bonito_clear_cache.cron > "$(DESTDIR)/etc/cron.d/bonito_clear_cache"
	
	mkdir -p "$(DESTDIR)/usr/lib/systemd/system"
	sed 's|@PYTHON_SITELIB_BONITO@|$(BONITO_SITEDIR)|' misc/skejobserver.service > "$(DESTDIR)/usr/lib/systemd/system/skejobserver.service"

	mkdir -p "$(DESTDIR)/etc"
	sed 's|@BONITO_DATADIR@|$(BONITO_DATADIR)|' misc/skejobserver.conf > "$(DESTDIR)/etc/skejobserver";
	
	if [ -n "$(SKETCH_ENGINE)" ] ; then \
rm -f "$(DESTDIR)$(CGIPATH)/registration.cgi"; \
	else \
		sed -i 's|Group=.*|Group=apache|' "$(DESTDIR)/usr/lib/systemd/system/skejobserver.service"; \
	fi

version.py:
	echo "version = '$(VERSION)'" > $@
	echo "manatee_minversion = '$(MANATEE_MINVERSION)'" >> $@

dist-gzip: $(SCRIPTS) $(BONITO_SOURCE_FILES) $(EXTRA_FILES) $(TESTS) Makefile
	cp $(LICENCE) LICENCE
	tar -cvzf $(PACKAGE_NAME)-$(VERSION).tar.gz --transform 's|^|$(PACKAGE_NAME)-$(VERSION)/|' $^ LICENCE
