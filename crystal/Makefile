SHELL=bash
export PATH := `pwd`/node-v16.16.0-linux-x64/bin/:$(PATH)
build: bundle.js
VERSION ?= `git describe --tags --always`
INSTALLDIR=/var/www/crystal

bundle.js: node_modules/.bin/webpack webpack.prod.js
	export PATH=$(PATH) && node ./node_modules/.bin/webpack --config webpack.prod.js --output-filename bundle.js --output-path .

node-v16.16.0-linux-x64.tar.xz:
	wget https://nodejs.org/dist/v16.16.0/node-v16.16.0-linux-x64.tar.xz

node_modules/.bin/webpack: node-v16.16.0-linux-x64.tar.xz
	tar xf node-v16.16.0-linux-x64.tar.xz
	export PATH=$(PATH) && npm install

install: bundle.js
	mkdir -p $(DESTDIR)$(INSTALLDIR)
	cp app/config-template.js app/config.js
	cp viz.js vendors-viz.js 2.js $(DESTDIR)$(INSTALLDIR) || :
	cp -r bundle.js vendors-main.js app/{index.html,config.js,favicon.ico,robots.txt,images,libs,locale,styles,texts} LICENSE $(DESTDIR)$(INSTALLDIR)
	sed -i "s/@VERSION@/$(VERSION)/" $(DESTDIR)$(INSTALLDIR)/index.html
	echo $(VERSION) > $(DESTDIR)$(INSTALLDIR)/version.txt
