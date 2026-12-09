# corpusengine

A fork of [NoSketch Engine](https://nlp.fi.muni.cz/trac/noske), the open-source
corpus management system by Pavel Rychlý, Miloš Jakubíček and Lexical
Computing. The aim is a documented, maintainable code base without the
leftovers of commercial Sketch Engine features. "corpusengine" is a working
name.

This project is not affiliated with or endorsed by Lexical Computing.
"Sketch Engine" is their product.

## Layout

| Directory | Upstream component | Licence |
|---|---|---|
| `manatee/` | manatee-open: corpus engine and tools (C++) | GPLv2 or later |
| `bonito/` | bonito-open: HTTP API server (Python) | GPLv2 or later |
| `crystal/` | crystal-open: web interface (JavaScript) | GPLv3 |
| `gdex/` | gdex: example-sentence scoring (Python) | GPLv3 |
| `sample-corpora/susanne/` | sample corpus | see upstream |
| `tools/` | scripts of this fork | |
| `docs/` | documentation of this fork | |

## Branches

- `upstream`: upstream releases only, one commit per release tarball, from
  2011 to today. Never edited by hand. See [UPSTREAM.md](UPSTREAM.md).
- `main`: this fork.

## Status

Upstream history imported and verified. First audit in
[docs/audit.md](docs/audit.md). Nothing has been built or changed yet.
