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
| `gdex/` | gdex: example-sentence scoring (Python) | GPLv3 |
| `sample-corpora/susanne/` | sample corpus | see upstream |
| `tools/` | scripts of this fork | |
| `docs/` | documentation of this fork | |

## Branches

- `upstream`: upstream releases only, one commit per release tarball, from
  2011 to today. Never edited by hand. See [UPSTREAM.md](UPSTREAM.md).
- `main`: this fork.

## Building and testing

Needs podman (or `make ENGINE=docker`).

    make image    # build engine, API server, sample corpus
    make test     # run the golden API tests against a fresh container
    make up       # API on http://127.0.0.1:18080/bonito/run.cgi/ ; `make down` stops it

The golden tests in `tests/golden/` pin the behaviour of the API as recorded
from unmodified upstream code. After an intended change, run
`make update-golden` and review the diff.

## Status

Current state, decisions and open questions: [docs/status.md](docs/status.md).

- Upstream history imported and verified ([UPSTREAM.md](UPSTREAM.md)).
- Everything builds and runs in a Fedora container; 31 golden API tests pass.
- First audit in [docs/audit.md](docs/audit.md).
- The upstream web interface (crystal-open) has been removed from `main`; it
  remains on `upstream`. A new interface is planned:
  [docs/ui-feasibility.md](docs/ui-feasibility.md).
- Bonito code that the removal makes dead is listed in
  [docs/removal.md](docs/removal.md). It has not been removed yet.
