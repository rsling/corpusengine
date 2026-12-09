# Suspected bugs and leftovers found while commenting the code

Collected on 2026-12-09 while adding documentation comments to every source
file (branch `code-comments`). Each item comes from reading the code, not
from testing, unless it is marked **reproduced**. Nothing here has been
fixed. Line numbers refer to the files on `code-comments` and drift with
every change; the function names are the stable reference.

All items are inherited from upstream unless marked **fork**: those come
from this fork's own removal work.

## Read first

The items most likely to affect results or safety in normal use:

- **Wrong hits for some exact values** (**reproduced**). `find_number` in
  `fsa3/fsa.c` returns `pref_end` as minus the last word number when the
  string is only a prefix of lexicon entries. If that number is 0, the
  result looks like a match, and `str2id` (`finlib/lexicon.cc`) returns the
  ID of the first lexicon entry in sort order. CQL values without regular
  expression characters and without `/i` go through `str2id`
  (`regexplex.cc`), so `[word="x"]` finds that entry when "x" is not in the
  lexicon but is a prefix of that entry and of no other.
- **Missed hits for some regular expressions.** `walkOrNode` in
  `corp/regexoptwalker.cc` drops an alternative without literal characters.
  For `abc|.*` the prefilter keeps only values containing "abc", and
  `regexp2poss` applies it unconditionally.
- **Regular-expression prefix extraction** (`finlib/regpref.cc`): outer
  parentheses are stripped even when they do not match each other
  (`(un)?(do)` gets the prefix "un"; `(a)(b)` gets "a)"); `REG_NOSUB`, a
  pcre2posix flag, is passed to `pcre2_compile`, where its value means
  `PCRE2_DOTALL`; with `USE_REGEX` (the configure default) `regcomp` runs
  without `REG_EXTENDED`.
- **Overlapping ranges in `within`/`containing`** (worked out by hand,
  unsure): with outer ranges `[0,5),[3,10)` and inner `[1,8),[2,4)`,
  `within` seems to miss `[2,4)`.
- **Complement subcorpora**: `SubCorpus::filter_idpos` (`corp/subcorp.cc`)
  ignores the complement flag, so the `compile_*` statistics of a
  complement subcorpus count the subcorpus itself.
- **Subcorpus statistics of a dynamic attribute's source**: `setup_attr`
  (`corp/corpus.cc`) opens the FROMATTR attribute without the subcorpus
  wrapper and caches it under its own name; if the dynamic attribute is
  opened first, the source attribute later reports whole-corpus
  statistics.
- **Corpus configuration parser crash** (**reproduced**): the
  `%destructor` on `<ci>` in `corp/corpconf.y` together with `outerBlock`
  frees a block twice; a one-line block such as
  `ATTRIBUTE word { LOCALE "x" }` crashes. A syntax error inside `{ }` is
  skipped silently, one at top level fails the parse.
- **Bonito accepts more than intended** (matters only if something other
  than the application server can reach it): every public method is an
  endpoint, including helpers (`clone_self?safe=0` ends in a cgitb page
  showing the CGI environment); the `MethodType` check in `CGIPublisher`
  never fires, so a request parameter named like a method replaces it; the
  request parameter `subcpath` chooses where subcorpora are written and
  deleted; `wlcache` and `blcache` are joined to the cache path unchecked
  (absolute paths and `..` work); `delete` in `subcorp` runs before the
  anonymous-user check. In `jobrunner.py` any handler can be called by URL,
  `cleanup_job` and `restart_jobs` skip `has_access`, and `superuser`
  arrives as the string "False", which is true. `manateesrv` puts client
  input into a shell command (`passwd`).

## Bonito

`conccgi.py`:

- **fork**: `subcorp` with `create_subcorp_under` and a query appends
  `x-<corpus>` to `q`. The aligned-corpus branch of `PyConc.command_x` was
  removed with parallel corpora, so this now fails with a ValueError.
  `create_subcorp_under` should go.
- `extract_keywords` (n-grams with "rest of corpus", :1948) calls `_()`,
  which is not defined.
- `fcs` (:2896, :2903) indexes exception objects, which fails in Python 3;
  every FCS error comes back as code 1, "General system error".
- `freqdist` (:1543) is a generator: `return bgjob_info(...)` drops the job
  status, and `sortfreq` is unassigned if no job starts.
- `wordlist` (:2068) applies `wlusesubcorp` after the corpus is opened, so
  it has no effect.
- `norms` (:2341) returns the key `Normlist`; other branches use
  `Normslist`.
- `widectx` and `structctx`: the class default `hitlen=0` gives an empty
  KWIC (visible in the golden tests).
- `subcorp_rename` (:2690) ignores the error of `set_user_options`.
- `struct_attr_values` and `is_err_corpus` return no dict and fail as
  endpoints; `get_conc_sizes` and `fcs` set a Content-Type that
  `output_headers` overwrites; the `result is False` branch in `trends`
  cannot be reached.

Other modules:

- `CGIPublisher.py`: a `str` result (`get_conc_sizes`, :619) raises
  TypeError because the output writer expects bytes; with
  `_keep_blank_values` set no parameter is stored (:349); `choose_selector`
  runs before the request parameters are merged (:367), so
  `corpus:param` parameters have no effect (same in bonito-open 5.87.9).
- `conclib.py:734`: `segment` is not defined.
- `concsrv.py:64, :123`: str/bytes mix-ups in `conc_info` and
  `get_server_conc_sizes`.
- `corplib.py`: a hierarchical attribute without MULTISEP loses all its
  values (:397); subcorpus names are looked up quoted but written unquoted
  by `save_subcdef` (:147, :156).
- `pyconc.py`: operation `d` calls `delete_lines`, which the engine no
  longer defines (removed upstream in 2.107.1) and `manatee.i` does not
  wrap; the condition at :146 can never be true.
- `conccache.py:201`: `cache_val` may be None.
- The tools `genngr`, `mktrends` and `ngr2fsa` are not in the repository,
  so n-gram and trends background jobs cannot run.
- `exportlib.py`: in `xml()` a loop variable `c` shadows the outer one, so
  the trends XML export raises NameError (:902, :1142) and would close
  `<trends>` with `</wordlist>`; every keyword goes into every TBX
  `<termEntry>` (:1207); an XLSX block name is appended as a string, one
  character per cell (:620); duplicate key `'rel'` (:147); `LTR`/`RTL` are
  Python 2 byte strings and come out as mojibake (:33); `usengrams == 1`
  compares with a string, so nested n-grams are never exported (:450,
  :683, :1115); operator precedence leaves the first header empty when
  `trends_attr` is missing (:698).
- `jobrunner.py`: `ionice` runs without `-p pid` (:434); logging crashes
  when the server runs without `-l` (:688); any HTTP error makes the client
  start a second server, which ends in RuntimeError (:914).

Leftovers: in `conccgi.py` `_global_vars`, `wssensesurl`, about 40 class
defaults nothing reads (`concarf`, `ml*icase`, `_home_url`, `sortlevel`,
...), the term variants (`_`, `-x`) in `extract_keywords`; in `conclib.py`
`printkwic`, `pos_ctxs` and the `L` branch; `PyConc.xdistribution`; in
`CGIPublisher.py` the `replacedot` handler, `_set_defaults`, `reload`,
`_tmp_dir`, `_request_method`, and the `tsv` format that `exportlib` lacks;
in `usercgi.py` `_lexonomy_url`, `attrs2save`, `user_options`;
`err_types_select` in `run.cgi.in`; `manatee_minversion` in `version.py`;
`daemonize.py` is installed but nothing imports it; `exportlib.py` still
has word-sketch, thesaurus, `wsdiff` and `WSCOLLOC` branches and an unread
`cgi_publisher`; "Sketch Engine" appears in the TBX title and in XLSX and
job mail texts.

## Engine: query evaluation (`manatee/query`)

- `cqpeval.y:556`: after `<s attr=...>` the parser resets `currCorp` to
  `defaultCorp`, so inside an aligned part the rest of the sequence is
  evaluated in the main corpus. `[]`, `!`, `#N` and `within N` use the
  main corpus size even inside aligned parts.
- `frconcat.cc:395`: the `RSFindBack` constructor buffers the first range
  without advancing the source, so the first range comes out twice.
- `frstream.cc:535`: `RQUnionNode::nesting()` adds `src[0]` to itself
  (probably meant `src[1]`).
- `frstream.cc:709`: `RQRepeatNode::find_beg` returns `pos` instead of the
  current beginning in one branch.
- `RQoutsideNode::find_end` and `NonEmptyRS::find_end` (:846) return an end
  where other streams return a beginning; `RQoutsideNode` yields an empty
  range `[maxend, maxend)` when the source covers the end.
- Unsure: `RQSortBeg` may leave concatenation output unsorted when a long
  left range spans later matches; `readRegexp` accepts a string literal
  without a closing quote.
- Leftovers: `cqlwrap()` (:99); `r1` wrapped in `RQSortEnd` twice (:223);
  `RQoutsideNode::create` declared but not defined; `RQConcatNode()`
  unused.

## Engine: corpus model (`manatee/corp`)

- `virtcorp.cc:134`: `SingleValueAttr::regexp2ids` returns the IDs
  0..corpsize-1 instead of {0}.
- `virtcorp.cc:302, 308, 318`: `CombineFS` `rest_min`, `rest_max` and
  `add_labels` loop over `i` but read `srcs[sg]`.
- `corpstat.cc:81`: `write_freqs` restarts the 64-bit file from the 32-bit
  temporary file when a second value exceeds 32 bits; values written in
  between are lost.
- `corpstat.cc:420`: `compile_star` in a subcorpus uses the document's
  number within the subcorpus as its structure number.
- `corpus.cc:242`: `erase(0, p)` leaves a leading "/" in the word list
  name; `corpus.cc:294`: with a blacklist, `wordlist()` can return more
  than `wlmaxitems` items.
- `virtstruc.cc:282`: `back()` on an empty transition list for a segment
  without the structure.
- `posattr.hh:53`: `IDPosIterator` counts positions from 0 whatever its
  start.
- `keyword.cc`: `throw new` throws a pointer nothing catches (:55, :65;
  also `regexoptwalker.cc:288`); `f1`, `f2` are integers, so float
  statistics such as ARF are truncated (:92, :97); `totalcount` subtracts
  filtered items only if they score high enough to enter the list.
- `dynfun.cc:149`: a failed `dlopen` leaves `fn` uninitialised and is not
  reported; a failed `dlsym` leaves it NULL; the first call crashes.
- `stddynfun.c`: the `setlocale` "restore" does nothing (:155, :270);
  one byte past the buffer when iconv fills it (:298).
- Empty MULTISEP: `encodevert.cc:574` and `mkdynattr.cc:65` loop forever;
  `wordlist.cc:100` and `mktokencov.cc:64` skip the last byte.
- `utf8.cc`: `uni_toupper` misses mappings where its table is out of order
  (U+00FF stays unchanged).
- Unsure: `VirtualRanges` numbers structures by where they end, `whole()`
  selects them by where they start.
- Leftovers: `friend SubcNums` names no class (`subcorp.hh:28`); in
  `levels.cc` `level_attr`, `tolevelfs` and `tobase` are declared but not
  defined, `LevelPosAttr` is never instantiated and would loop forever in
  `concat_from_ti`, `ToLevelFStream::locate` loops forever on CONCAT;
  `corpconfwrap` is never called; `bgr_known_fun_codes` lacks 'F' and is
  unused; unused template parameters in `DynAttr` and `VirtualPosAttr`.

## Engine: concordances (`manatee/concord`)

- `concsave.cc:325`: `save()` writes `added` as the view length but writes
  `view->size()` entries; after `sort(uniq=true)` the file cannot be read
  back. `concsave.cc:301`: append mode seeks to header field [4], which is
  always 0, and `save(filename)` empties the file first.
- `concsort.cc:175, :215`: `count_sort` and `relfreq_sort` score lines in
  `RS()` order but pair the scores with view entries.
- `concfreq.cc:24`: hits in a document starting at position 0 never add to
  docf.
- `concedit.cc`: the line-deleting helpers select lines separately for
  each aligned corpus, so aligned data can get out of step; in
  `delete_subpart_lines` `newcolls[i][newl]` should probably be
  `[newl-1]`; `extend_kwic_coll` (:203) does not shift other collocations
  and gets the end wrong when the collocation spans the KWIC.
- `concord.cc:237-251`: collocations of aligned corpora: label numbers off
  by one, end stored absolute, arrays NULL until the next reallocation;
  collocation offsets are not range-checked for int8.
- `concget.cc:740`: `tcl_get()` prints an empty first line and drops the
  last one.
- Memory: `delete` on `malloc` memory (`concgrp.cc:128`, `message.cc:24,
  42`); `delete` instead of `delete[]` (`concstat.cc:296`,
  `writelex.cc:204`); leaks in `max_context` (`concctx.cc:155`),
  `~Concordance` (`aligned`) and `Concordance::compute_ARF` (its stream).
- `manatee.i:672`: `save_with_linegroup` saves without line groups and
  `save_without_linegroup` with them; `manatee.i:1161`: label numbers are
  not checked against `maxcoll`.
- Leftovers: `delete_lines(const char*)`, `delete_view_lines` and
  `reduce_view_lines` are declared but not defined; the friend
  `evaluate_query` has no definition; `KWICLines::lineidx` and
  `ctx_identity` are unused.

## Engine: low-level library (`manatee/finlib`, `manatee/fsa3`)

- `revidx.hh:114, :153`: a failed open of `.rev.cnt` or `.rev.idx1` is
  caught but not rethrown (NULL dereference or use after free).
- `regexplex.cc:177`: the switch in `regexp2strids` has no `break`s; case
  0 reads an uninitialised `str_ids[0]`.
- `lexicon.cc`: `.tc.midx` is indexed by rank in `id2str` but by ID in
  `FSAPrefixGenerator`.
- `revcons.cc`: append mode renames `.rev.cnt`/`.rev.idx`, which the
  format written by `encodevert` lacks (:178); `join_id_part_sort` drops
  duplicates without decrementing `total`, so `.rev.cnt` overcounts; an ID
  with no positions writes `delta(0)`, which cannot be encoded (:491).
- `writelex.cc`: `.lex.ovf` thresholds grow by 2^32-1 instead of 2^32
  (only for a `.lex` over 8 GB); `write_unique_lexicon` ignores an existing
  `.lex` over 4 GB; `write_lexicon` with `app=false` keeps a stale
  `.lex.ovf`; `cache_miss` and `cache_queries` are never initialised.
- `fsop.hh`: `MemFastStream(FastStream*, size)` builds a temporary and
  leaves its members uninitialised (:196, reached only if
  `RevFileClass::buffsize > 0`); `FileFastStream` assigns `file.size()` to
  the parameter (:252); `Fast2Gen::size` always returns INT_MAX (:134);
  `Gen2Fast::find` can return a position below `pos` (:113).
- `bigram.hh:48, :70`: `value()` reads past `.idx` when `id1 == size-1`.
- `refcount.hh:31`: `ref` is uninitialised for NULL; self-assignment is a
  use after free.
- `bitio.hh`: `pdelta`'s writer and reader do not match (:220, :414);
  `write_bits::load` mishandles some inputs its one caller does not use.
- `fstream.cc`: `SwapKwicColl::updatefirst` (:727) looks inverted and its
  `next()` returns the new position; `FastBuffStream` leaks its buffer.
- `replacement.cc:26`: getopt compares the option with '-', so no option
  matches.
- `fsa3`: `sortuniq.c` and `mkhatlex.c` lose the last byte of a last line
  without newline (**reproduced**); `mkhatlex.c:52` writes 8-byte entries
  where `.lex.srt` has 4-byte ones.
- Unused: `plain_strcmp`, `prefstrcmp`, `Ids2Str`,
  `regexp_pattern::disjunct`, the `BUILDIN_PCRE_TABLES` path,
  `GolombPosStream`, `FIFastStream`, `FileFastStream`, `FastBuffStream`,
  `QOrVNode_clean`, `QFilterFnNode`, `cqp_text`/`MapNetIntFile`,
  `RefCount`/`CRefIter`, `InFileBits`, `SafeInBits`, `golomb_log`,
  `pdelta`.
- Unclear: which tool writes `.tc.midx` and `.tc.lex`.

## Engine: command-line tools (`manatee/src`, `manatee/api`)

- `mkdrev.cc:130`: with `-j`, the reverse index types for `-c` and plain
  input are swapped.
- `encodevert.cc:863`: with `-s` and without `-x`, the last structure of a
  tag without text is lost; the `.token` sizes assume new IDs arrive in
  order (:562, :706; `mktokencov` rewrites them anyway).
- `mknorms.cc:104`: deletes `pos`, which `rs` owns, and leaks `rs`.
- `mknormattr.cc:27`: checks `argc < 3` but uses `argv[3]`.
- `mkdynattr.cc:162`: `WEXITSTATUS` applied twice; `mkalign.cc:263`:
  result ignored when reading from stdin; `mkvirt.cc:273`: repeated `-a`
  joins names without a comma; `mkbgr.cc:338`: `-t` accepted and ignored;
  `mkdrev.cc:90`, `mkdtext.cc:82`: `fopen` unchecked.
- `lskw.cc:97`: the argument check is inverted; missing arguments lead to
  reads past `argv`. `lscbgr.cc:104`: writes past `stat_funs` and
  overflows `show_stat` after 15 `-s` options.
- `filterlexrev.cc:52`: without `-c` it creates empty `.arf`, `.aldf`,
  `.docf` and appends to an existing lexicon at DSTPATH; `-s` is accepted
  by getopt, then rejected.
- `manateesrv.cc`: `erase` always ends with an error (:526); `rebuild`
  overwrites the corpus entry instead of freeing the subcorpus (:808);
  `subcorp` writes the `.subc` file to another directory than the one
  scanned at startup (:580); the `SKETCH_ENGINE` blocks call functions not
  in this tree.
- `compilecorp:232`: `NO_SKE=1` is set unconditionally, so the commercial
  options are dead and the usage text is stale; `--no-ske` is missing from
  the getopt list; `--parallel` ignores FILENAME (:537).
- `corpus4fsa` calls `ws2fsa`, `terms2fsa` and `ngr2fsa`, which are not in
  the repository; `example.java` no longer matches the bindings.
- `common.i:229`: `if (!encString)` should test `*encString`; Python 2
  leftovers in `manatee.i:65` (`unicode`) and `common.i:169` (`__str__`
  returns bytes); `IDIterator.__len__` returns -1, which Python 3 rejects.
- Python scripts with errors in rarely used paths: `concinfo:66`,
  `corpquery:76`, `corpconfcheck:112, :155`, `corpdatacheck:112`
  (`e.message`), `decodevert:98`, `mkstats:76`, `mksubc:43` (`OsError`),
  `:85`, `vertfork:143`; `tokens2dict` drops the last term. Word-sketch,
  n-gram and gdex leftovers in `mkstats`, `corpdatacheck`, `corpconfcheck`
  and `corpquery`.

## Sample corpus

`sample-corpora/susanne/trsusanne.awk` does not reproduce the shipped
`source` file: that file is UTF-8 with quoted attribute values and closed
`<p>` and `<doc>`, while the script writes Latin-1, unquoted values and
leaves them unclosed. The script also maps `<ccedil>` to byte 247 ("§",
hence "fa§ade" in `source`) and seems to swap the single quotes.
