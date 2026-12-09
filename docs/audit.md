# Audit of the upstream code (first pass)

Note: crystal-open was removed from `main` after this audit; the findings
about it are kept for the record.

State audited: manatee-open 2.238.7, bonito-open 5.87.9, crystal-open 3.0.4,
gdex 4.13.13 (the tip of the `upstream` branch, December 2026).

This is a first pass made with line counts and text searches, followed by a
complete build and a run on the Susanne corpus (see "Build and run"). Items that still need checking are listed at the end.

## Size and shape

| Directory | What it is | Language | Size |
|---|---|---|---|
| `manatee/` | corpus engine, compilation tools, Python bindings (SWIG) | C++, some Python and shell | about 34,000 lines of C++ in 158 files |
| `bonito/` | HTTP API server (CGI) over the engine | Python 3 | about 9,000 lines in 17 files |
| `crystal/` | web interface | Riot 3 components, JavaScript, SCSS | 234 `.tag` files, about 27,000 lines in them |
| `gdex/` | scoring of concordance lines as dictionary examples | Python 3 | under 500 lines |
| `sample-corpora/susanne/` | sample corpus source and configuration | vertical text | 176,000 lines |

Largest files: `manatee/query/cqpeval.cc` (3,400 lines, partly generated from
`cqpeval.y`), `bonito/conccgi.py` (2,900 lines, holds nearly every API method),
`manatee/corp/regexopt.cc` and `manatee/corp/loadconf.cc` (about 2,100 and
2,000 lines).

Manatee ships its own documentation in `manatee/doc/`: corpus configuration
(`corpconf.txt`), vertical format, subcorpus and virtual-corpus definitions,
the server protocol and the statistics used (`ske-stat.tex`). This is the
starting point for our own documentation.

## Comments

Measured with `tools/comment_density.py` over all 79 releases.

| Component | Comment lines per code line |
|---|---|
| manatee-open | 10.5% in 2011, 7.3% now |
| bonito-open | 7% in the 2.x line, 3–4% since 3.x |
| finlib | about 5% throughout |
| gdex | about 1% |

The figures do not show a release where comments were stripped: the density
is low from the earliest tarballs and changes gradually. The two jumps in
manatee are changes in generated code, not in hand-written comments: 2.150
replaced the generated ANTLR query parser with a bison one, and 2.167.8
stopped shipping the generated SWIG wrappers (about 80,000 lines). A large
share of the remaining comments are copyright and editor mode lines.

`manatee/ChangeLog` is shipped and is a further source for the history.

So older releases are not a source of lost comments. Documentation has to be
written from the code, from `manatee/doc/`, and from the diffs between
releases.

## Remnants of commercial features

### Bonito

- `wordlist` and `extract_keywords` import a module `wmap`, and `bootstrap`
  imports `wsclust`. Neither module is shipped. These code paths (word-sketch
  based word lists and keywords, sketch clustering) cannot work.
- API methods whose names point at commercial or external services and that
  need checking one by one: `trends`, `bidict`, `biterms`, `translate_words`,
  `translate_kwic`, `wsposlist`, `poswordlist`, `wipo`, `process_nl2cql_query`,
  `kw_gdex_examples`, `par_gdex_examples`.
- `wikisearch` queries wikipedia.org with a Sketch Engine user-agent string.
- `clear_cache` and `wikisearch` make outbound HTTP requests.

`extract_keywords` itself works in the open version when no word-sketch
options are used: it returned keywords for Susanne against itself. Only its
`wmap` branches are dead.

`bonito/Makefile` names the files that only the commercial build ships:
`wsketchlib.py`, `wsdiff.py`, `wsketchcgi.py`, `wsclust.py`, `wseval.py`,
`translate.py`, `wipo_filters.py`, `cgitb_ske.py`, `theslib.py`,
`tbl_settings.py`, `nl2cql.py` and the `ocd/` directory. Any import of these
in the open code is a dead path. `run.cgi.in` also carries settings for them
(OpenRouter keys for `nl2cql` and `ocd`).

### Crystal

Crystal is the full Sketch Engine interface with features switched off by
configuration (`NO_SKE: true`, `NO_CA: true` in `app/config-template.js`).
The switches are tested in about 40 places.

- `app/src/ca/` (about 5,900 lines) is the client for Corpus Architect, the
  commercial corpus-building service. It talks to `URL_CA`, which the open
  version does not have: 60+ call sites (`corpora`, `users`, `sketch_grammars`,
  `tagsets`, ...).
- Configuration keys for services that do not exist here: `URL_CA`,
  `URL_RASPI`, `URL_PAY`, `URL_SKE_LI`, `URL_API`, `URL_OCT`.
- The core still names the features `thesaurus`, `trends`, `ngrams`, `terms`
  and `ocd`.
- Three Bonito endpoints are called by the UI but have no method in
  bonito-open: `wsdef`, `findx_list`, `annot_listing`.
- `app/src/annotation/` (about 5,600 lines) and `app/src/keywords/` (3,300)
  have Bonito counterparts; whether they work end to end is unverified.

## Build and run

`container/Containerfile` builds everything on Fedora 44 (GCC 16, Python
3.14) without patching any upstream file.

- Engine: configures and compiles cleanly with `--with-pcre2`. The
  `compilecorp` script needs `getopt` (util-linux) at run time, which
  `configure` does not check for.
- Susanne compiles to 150,426 tokens; `corpquery` returns hits.
- Bonito runs as CGI under Apache. It imports `cgi` and `cgitb`, which left
  the standard library in Python 3.13; Fedora's `python3-legacy-cgi` fills the
  gap. This dependency should go when Bonito is restructured.
- Crystal builds with its bundled Node 16 and an `npm install` without a lock
  file, so that stage is not reproducible and depends on the npm registry.
- One request left a traceback in the Apache error log (`OSError: Bad file
  descriptor` while closing an HTTP connection) although the response was
  correct. Not yet investigated.
- Not tested: the Crystal interface in a browser. Only its start page was
  fetched (HTTP 200).

`make test` runs 31 recorded API requests (`tests/golden/`) against a fresh
container: concordance with several CQL constructs, paging and view options,
frequencies, collocations, word lists, keywords, context and reference
lookups, corpus information, and error cases. They pass repeatably.

## Toolchain age

- Crystal: Riot 3 (current is 9, with an incompatible component format),
  webpack 4, and a bundled Node 16 binary tarball (22 MB, end of life since
  2023) that the Makefile unpacks and uses for the build.
- Bonito: plain CGI, installed with a Makefile and a `setupbonito` script; no
  Python packaging metadata.
- Manatee: autotools; bundles `hat-trie` and `fsa3`; needs PCRE2.
- gdex: `setup.py`.
- Upstream supports CentOS 10 only.

## Licences

manatee and bonito: GPLv2 or later. crystal and gdex: GPLv3. Bundled
third-party code (`manatee/hat-trie`, `crystal/app/libs`, fonts) has not been
checked yet.

## Still to check

- Crystal in a browser, view by view.
- Each Bonito API method: does it work with the open engine, and does Crystal
  use it?
- Which Crystal views are reachable with `NO_SKE` and `NO_CA` set.
- Licences of all bundled third-party files.
- Whether the engine contains stubs for word sketches or the thesaurus
  (`doc/wsgen.txt` documents sketch generation, but no generator was found by
  name).
