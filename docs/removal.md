# Bonito: code marked for removal

Decided on 2026-12-09: the Crystal web interface is dropped, and with it
annotation, parallel concordance, Wikipedia lookups and anything that serves
lexicography only. This list marks what that makes dead in Bonito
(bonito-open 5.87.9). The removal pass is done except for the items under
"Still needs a decision". Bonito went from about 9,000 lines to about
6,700.

The original classification was based on method names, imports, docstrings
and the first lines of each method. Reading the code during removal
corrected it in two places, both noted below (`check_wl_compatibility` and
the user options). Each removal kept `make test` green; where output
changed on purpose, the golden files were updated and the difference is
listed under "Changes in behaviour".

## Removed

**Annotation, stored concordances, line groups, sketch clustering.** One
commit, because all of them go through the `Annotation` class and the
stored `.conc` files:

- `annotlib.py`; the `annot_*` methods, `purge_annotations`, `storeconc`,
  `get_stored_conc`, `storedconcs`, `delstored`, the `*lngroup*` methods,
  `lngroupinfo` and `bootstrap` in `conccgi.py`, with the `annotconc`,
  `annotation_group` and `_conc_dir` settings;
- in `pyconc.py` the concordance source `s` (load a stored concordance),
  the operations `g` (sort by label) and `L` (filter by label), and the
  unused `linegroup_info_select` and `linegroup_info_subset`;
- the `labelmap` arguments in `conclib.py`, the "Label" columns in
  `exportlib.py`, `HTTP_X_ANNOTATIONGROUP` in `usercgi.py`;
- `strkwiclines` in `conclib.py`, unused since gdex went.

Changes in behaviour: concordance lines no longer carry the `linegroup` and
`linegroup_id` keys (always `"_"` and `0` in the golden tests); the XML
export of a concordance loses the `label` attribute of `<line>`; the
operations `s<name>`, `g` and `L` now give an error.

**Features whose modules are not shipped.** `wipo` (needs `wipo_filters`),
`process_nl2cql_query` and the `_nl2cql_*` settings (need `nl2cql`),
`compare_attr` and `compare_token` (need `misc/compare_*.py`), the `_ocd_*`
settings and the `WSEval` fallback in `run.cgi.in`. No change in behaviour
for anything that worked.

**Wikipedia lookup.** `wikisearch`.

**Parallel corpora.** Everything that displays, queries or filters by an
aligned corpus:

- `translate_words`, `translate_kwic`, `bidict`, `biterms` in `conccgi.py`,
  with the `align`, `sel_aligned`, `maincorp` and `within` settings, the
  `l1q`/`l2q` shortcut and the `align` view mode in `view`, the
  aligned-corpus parts of `set_first_query`, `filter` and `collx`;
- `translate_words`, `translate_kwic` and `add_aligns` in `conclib.py`;
- the operation `X` (filter by aligned corpus) and the `x-<corpus>` form of
  `x` (switch to an aligned corpus) in `pyconc.py` and `conccache.py`;
  `x<number>` (swap KWIC and collocate) stays;
- `get_biterms` and `line_counter` in `corplib.py`;
- the `create_subcorp_under` argument of `subcorp` (store the subcorpus
  under an aligned corpus and switch to it with `x-<corpus>`), removed
  later, after the commenting pass found it: with the `x-` form gone, a
  subcorpus from a query failed with a ValueError when it was given, and
  its value went into the subcorpus path unchecked;
- the `tmx` export format, the bilingual-term exports and the aligned lines
  in the concordance exports.

Changes in behaviour: the concordance response loses `Aligned_rtl` (and
`Aligned` and the `Align` key of lines, which only appear for parallel
corpora); `corp_info` loses `aligned`, `aligned_details`,
`aligned_with_biterms` and `alsizes`; `corpora` loses `aligned`;
`subcorp` ignores `create_subcorp_under` like any unknown parameter and
stores the subcorpus under the corpus itself. A CQL query
can still contain `within <corpus>:`, which the engine evaluates; Bonito
just no longer shows the aligned side. None of this could be tested, since
Susanne has no aligned corpus.

**Feedback mail.** `feedback` in `usercgi.py` and its mail settings.

**Self-registration.** `registration.py`, `registration.cgi.in`, the
registration directory and `htpasswd` file that `setupbonito` created, and
the commented basic-auth example in `misc/htaccess`.

**Old HTML helpers.** The blocks marked "TODO remove when moved to crystal"
in `pyconc.py` and `mlsortx`. Change in behaviour: frequency items lose
`fbar`, `relbar` and `freqbar` (bar widths in pixels).

**Word sketches and terms.** Everything that needs the `wmap` module, which
is not shipped, and the two pseudo-attributes built on it:

- `WSCOLLOC` and `TERM` as attributes of `wordlist`, `struct_wordlist` and
  `extract_keywords`, with the `filter_singleword` parameter;
- the concordance sources `w` (word sketch item) and `t` (term) in
  `pyconc.py`;
- `wsposlist`; `get_wsposlist`, `get_alt_lposes` and the `TERM`/`WSCOLLOC`
  cases of `get_freqpath`, `create_mkstats_cmd` and `has_fsa` in
  `corplib.py`;
- the `gramrels` parameter of `corp_info`.

`check_wl_compatibility` was on the list as a whole but mostly checks
n-gram and text-type combinations; only its two word-sketch checks went.

Changes in behaviour: `corp_info` loses `gramrels`, `terms_compiled`,
`termdef`, `wsattr`, `wsdef`, `wsposlist`, `wsstrip` and `wsttattrs`;
`corpora` loses `sketch_grammar_id`, `term_grammar_id`, `termdef` and
`wsdef`.

**Simple-query modes.** `_compile_basic_query` with its simple, lemma,
phrase, word and character query types, and the `queryselector`, `iquery`,
`lemma`, `lpos`, `phrase`, `word`, `wpos`, `char` and `qmcase` parameters.
`_compile_query` now returns the `cql` parameter and nothing else.

Gone with them, because it was built on the simple query: the query form
for learner corpora with error annotation (`cup_err`, `cup_corr`,
`cup_err_code`, `errcorr_switch`, `cup_hl`), which wrapped the query in
`<err/>` and `<corr/>` structures. Such queries can still be written in
CQL, and the error blocks that `freqs` adds for such corpora are untouched.

Still in `set_first_query`: the context filters of the old query form
(`fc_lemword*`, `fc_pos*`), which add positive or negative filters to a
query. They work with CQL queries, so they were left; the `filter` method
does the same more generally.

Change in behaviour: `first`, `query` and `filter` take `cql` and ignore
`queryselector`; a request without `queryselector` used to mean a simple
query and now means CQL. Requests in another query mode get "No query
entered."

## Decided on 2026-12-09 (second round)

**gdex: removed.** The whole `gdex/` component is gone, and with it in
Bonito: `import gdex`, `gdex_examples`, `get_n_gdex_examples`,
`kw_gdex_examples`, `par_gdex_examples` and the `gdex*` options in
`conccgi.py`; the `e`/`E` operations in `pyconc.py`; `get_gdex_conf_path`
and `gdexpath` in `corplib.py`; `user_gdex_path` in `usercgi.py` and
`run.cgi.in`; the `gdex_scores` and `gdex_examples` columns in
`exportlib.py`. Also gone because nothing else used them: the `sentence`
helper in `conccgi.py` and the `examples_no` parameter of
`extract_keywords`.

Changes in behaviour:

- The concordance response no longer has a `gdex_scores` key (it was always
  an empty list in the golden tests).
- The concordance operation `e` (and `E`) now gives the error
  `'PyConc' object has no attribute 'command_e'`.
- The sort specification `s*` used to be rewritten into a gdex sort. It is
  now passed to the engine's sort like any other; the request succeeds, and
  what order results has not been examined.

Not touched, because they are in the engine: the `-g` and `-m` options of
`manatee/api/corpquery`, which import `gdex` only when used and now fail
with an import error, and the `GDEXDEFAULTCONF` corpus option
(`manatee/corp/corpconf.cc`, `manatee/api/corpconfcheck`).

**Kept for the time being:**

| What | Where | Lines | Note |
|---|---|---|---|
| Keywords | `extract_keywords` | 200 | minus its `wmap` branches |
| Trends | `trends` | 51 | untested: needs precomputed data that Susanne does not have |
| N-grams | `do_nest_ngrams`, n-gram options of `wordlist` | about 60 | |
| Federated content search | `fcs`, `fcs_search`, `fcs_scan` | 270 | CLARIN endpoint; unused but harmless |

## Still needs a decision

| What | Where | Lines | Question |
|---|---|---|---|
| User options | `get_user_options`, `set_user_options`, `reset_user_options`, the options files in `usercgi.py` | about 80 | Was listed for removal as Crystal's display settings. But `subcorp_rename` and the subcorpus list of `corp_info` store the names of subcorpora there (`subcorp_id2name`). Options: keep as is; keep the storage but stop exposing the three methods; or move subcorpus names to the application server's database. |
| Part-of-speech word lists | `poswordlist` | 22 | needs `lempos`-style attributes |
| Background jobs | `jobrunner.py`, `jobs`, `all_jobs`, `jobproxy`, `misc/skejobserver.*` | about 900 | Used for long computations (large word lists, keywords). Decide together with the export design: one job mechanism, not two. |
| Export formats | `exportlib.py` | 1,350 | Mostly formatting of word-sketch, thesaurus and term output. If export moves to the new application server, nearly all of it can go. |

## Keep

Concordance (`concordance`, `view`, `first`, `filter`, `reduce`, `sortx`,
`concdesc`, `get_conc_sizes`), context and references (`widectx`, `structctx`,
`fullref`), frequencies (`freqs`, `freqml`, `freqtt`, `freqdist`,
`freq_distrib`), collocations (`collx`), word lists (`wordlist`,
`struct_wordlist`), text types (`texttypes_with_norms`, `attr_vals`,
`struct_attr_values`), subcorpora (`subcorp`, `subcorp_info`,
`subcorp_rename`, `rebuild_subc`), keywords (`extract_keywords`), corpus information (`corp_info`,
`corpora`, `languages`), `check_cql`, and the cache (`conccache.py`,
`concsrv.py`, `clear_cache`).
