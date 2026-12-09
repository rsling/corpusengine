# Project status and decisions

Entry point for picking the work up again. Last updated 2026-12-09.

## Goal

Fork NoSketch Engine into a documented, maintainable corpus query system:
remove leftovers of commercial Sketch Engine features and of lexicography
tooling, replace the web interface, add our own features.

## Where things stand

Done:

- Upstream history imported: 79 release tarballs (2011 to September 2026) as
  one commit and tag each on the `upstream` branch, verified against the
  tarballs. See [../UPSTREAM.md](../UPSTREAM.md).
- Reference build in a Fedora 44 container; engine, Bonito and the Susanne
  sample corpus build and run without patching upstream code.
- 37 golden API tests (`make test`), first recorded from unmodified upstream
  code and since updated only for intended changes.
- First audit: [audit.md](audit.md).
- Crystal (upstream web interface) removed from `main`.
- Bonito slimming pass ([removal.md](removal.md)): gdex, annotation, stored
  concordances, line groups, parallel corpora, word sketches and terms, the
  non-CQL query modes, self-registration and several smaller leftovers are
  gone. Bonito shrank from about 9,000 to about 6,700 lines. Every change
  of API output is listed in `removal.md`.
- Pushed to `git@github.com:rsling/corpusengine.git` (`main`, `upstream`,
  all tags), including the slimming pass.
- Documentation comments, on branch `code-comments` (not merged): every
  hand-written source file in `bonito/`, `manatee/` (without the
  third-party `hat-trie`), `tools/` and `tests/` has a summary at the top
  and comments on its classes and functions (purpose, parameters, return
  value). Only comments changed: checked file by file against `main` with
  comments and docstrings removed; the three bison parsers were
  regenerated from the commented grammars; `make test` passes. Suspected
  bugs found on the way: [suspected-bugs.md](suspected-bugs.md).

Not started:

- Any change to the engine.
- The application server and the new web interface.
- Documentation of the engine and of the API.
- CI.

**Next step: decide the open Bonito questions below** (user options,
background jobs, `exportlib.py`, `poswordlist`); they are what is left of
the slimming pass. Independent of them, the documentation of the Bonito API
as it now stands can start.

## Decisions made

Scope:

- Crystal is dropped entirely. Bonito code that only served Crystal goes.
- Out: annotation, parallel concordance, Wikipedia lookups, word sketches,
  thesaurus, the commercial corpus-building client, gdex, and in general
  anything that serves lexicography only.
- Kept for the time being: keywords, trends, n-grams, and the CLARIN
  federated content search code (unused, but harmless).
- Little is expected to be added to the back end; the new work is the web
  interface and an application server in front of Bonito.

New web interface (evaluated in [ui-feasibility.md](ui-feasibility.md)):

1. User management with plain, secure login. No Shibboleth.
2. CQL only, no other query modes.
3. Configurable LLM assistant for writing queries. The prompt includes the
   corpus's annotation, hints on searching (for example in dependency
   information) and, if needed, the CQL syntax.
4. Query history with deep links, kept across sessions.
5. Visualisation of dependencies and other hierarchical structures emulated
   in the corpus format (compare `github.com/rsling/seacow`).
6. Post-filters, sorting, random sample and random subset, applied
   successively.
7. Configurable CSV export with configurable targets (download, Nextcloud,
   Git, SCP and similar).
8. Later: connection to R and Shiny, with ready-made Shiny code for kinds of
   visualisation and room for user-defined code. Nothing built now may block
   this; the conditions are listed in `ui-feasibility.md`.

Architecture:

- Browser UI → application server → Bonito (internal only) → engine.
- Bonito has no authentication and trusts a user name in a request header,
  so only the application server may reach it. User-supplied code (R) must
  never be able to reach Bonito directly.
- The application server's API is public, versioned and complete; the UI
  uses only what an external client could use. It issues access tokens as
  well as cookie sessions.
- Tabular results are a service of the application server; CSV is one
  output format of it.

Repository conventions:

- `upstream` holds verbatim upstream releases only and is never edited by
  hand. New releases are imported there with `tools/import_upstream.py`.
- `upstream` is not merged into `main`: this is a fork with major changes,
  removals and additions. Each new release is analysed, and what `main`
  needs is taken over selectively.
- Import commits on `upstream` are authored as "NoSketch Engine upstream"
  and carry no co-author line.
- Original tarballs are kept locally in `_upstream/tarballs/` (git-ignored).

## Defaults chosen without an explicit decision

Change these if they are wrong.

- Monorepo with one directory per upstream component.
- Licence of the combined work: GPLv3 or later (manatee and bonito are
  GPLv2 or later, which permits this).
- "corpusengine" as working name. Binaries, modules and settings still carry
  upstream names (`manatee`, `bonito`, `ske...`); a rename is planned but
  not scheduled. "Sketch Engine" is Lexical Computing's product name and
  should not appear as ours.
- Fedora as the reference build platform.
- Python for the application server.
- Order of documentation work: Bonito first, the engine last, and in the
  engine the on-disk formats and public API before any restructuring.

## Open questions

For the user:

- Merge `code-comments` into `main`? The comments touch nearly every
  engine file, so later upstream releases will conflict in those files;
  the move from merging to cherry-picking upstream comes sooner.
- Which of the suspected bugs in [suspected-bugs.md](suspected-bugs.md) to
  fix, and when. Most are in the engine, which has not been touched yet.
  One is a leftover of the slimming pass (`create_subcorp_under` in
  `subcorp`).
- Front-end stack and application-server framework.
- Database (SQLite would do for a single server).
- A test corpus with dependency annotation; Susanne has none.
- How the "other hierarchical structures" are encoded. seacow only covers
  dependencies.
- User options in Bonito: they were to be removed as Crystal's display
  settings, but subcorpus names are stored in them. Keep, hide, or move the
  names to the application server? See `removal.md`.
- The context filters of the old query form (`fc_lemword*`, `fc_pos*` in
  `set_first_query`) and the error blocks that `freqs` adds for learner
  corpora were left in place. Remove?
- Background jobs in Bonito (`jobrunner.py`, about 900 lines): keep, or
  replace with one job mechanism in the application server.
- `exportlib.py` (1,350 lines): remove once export lives in the application
  server?
- `poswordlist`: keep or remove.
- Which export targets beyond download and Nextcloud are really needed.
- Project name.

Technical, to investigate:

- One request left `OSError: Bad file descriptor` in the Apache error log
  although its response was correct.
- Bonito depends on `cgi` and `cgitb`, removed from Python 3.13; currently
  covered by `python3-legacy-cgi`.
- `trends` and n-gram functions are untested (Susanne lacks the data).
- Licences of bundled third-party code (`manatee/hat-trie`, `manatee/fsa3`)
  have not been checked.
- Removed code for parallel corpora, n-grams with terms and learner corpora
  could not be tested: Susanne has none of these. What the tests cover is
  that plain concordances, frequencies, collocations, word lists, keywords
  and subcorpora still give the same output.
- `get_conc_desc` in `conclib.py` still builds URLs for the old HTML
  interface (`churl` in `Desc`), including a `queryselector` argument that
  no longer exists.
- Smaller leftovers in Bonito that no list covered: the `ifdef
  SKETCH_ENGINE` branches of `bonito/Makefile` (commercial build), the
  `session` method in `usercgi.py` (account data for Crystal), and the
  rewriting of word-list entries for terms (`_` and `-x` variants) at the
  start of `extract_keywords`.
- An explicit seed for random samples needs a small engine change; samples
  are currently seeded with the sample size.
- Engine leftovers of gdex: the `-g`/`-m` options of `manatee/api/corpquery`
  and the `GDEXDEFAULTCONF` corpus option. Remove when the engine is first
  touched.
- The sort specification `s*` used to mean "sort by gdex score" and now
  reaches the engine's sort unchanged. Check what it does there and reject
  it if it is meaningless.
