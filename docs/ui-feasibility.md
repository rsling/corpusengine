# New web interface: feasibility and components affected

Written 2026-12-09, after the decision to drop Crystal. It evaluates the
seven requested features against what the engine (`manatee/`) and the API
server (`bonito/`) can already do. Claims marked "tested" were run against
the Susanne corpus in the reference container; the rest comes from reading
code.

## Summary

All seven features are feasible. None of them requires a change to the C++
engine, with one optional exception (a seed for random samples). The work is
almost entirely in components that do not exist yet.

| Feature | Feasible | Engine | Bonito | New application server | New browser UI | Effort |
|---|---|---|---|---|---|---|
| (i) User management, login | yes | none | small: trust boundary | all of it | login, account, admin pages | medium |
| (ii) CQL only | yes | none | removal only | none | query editor | small |
| (iii) LLM query assistant | yes | none | none | provider client, prompt builder | assistant panel | medium |
| (iv) Query history, deep links | yes | none | none | history store | history view, URLs | small |
| (v) Dependency and tree visualisation | yes, for dependencies; constituency needs your encoding spec | none | none | per-corpus configuration | tree renderer | medium |
| (vi) Successive post-filters, sampling, sorting | yes, already in the API | optional: sample seed | none | none | filter-chain UI | small |
| (vii) Configurable CSV export, storage targets | yes; targets differ a lot in cost | none | none | export jobs, target drivers, credential store | export dialog | medium to large |

## Proposed architecture

    browser UI  ──►  application server  ──►  Bonito (internal only)  ──►  manatee
                         │
                         ├─ database: users, sessions, history, export jobs
                         ├─ LLM provider(s)
                         └─ export targets (WebDAV, SFTP, Git)

Bonito has no authentication of its own. It takes the user name from
`REMOTE_USER` or from an `X-Username` request header (`usercgi.py`,
`_setup_user`) and ships with `_anonymous = True`. So the new application
server has to be the only thing that can reach Bonito, and Bonito must listen
on localhost or an internal network only. Everything user-facing then goes
through one place that knows who the user is.

Bonito stays, slimmed down (see `removal.md`). Its concordance cache and its
handling of long-running queries are worth keeping. Replacing CGI with a
persistent server process is a later, separate improvement.

Language for the application server: Python, because Bonito and the engine
bindings are Python and one runtime is easier to maintain. Framework and
front-end stack are still open.

## (i) User management with plain login

Entirely new code in the application server.

- Password hashing with Argon2id, server-side sessions, cookies with
  `HttpOnly`, `Secure` and `SameSite`, CSRF protection, login rate limiting.
- Personal access tokens for non-browser clients (see the R and Shiny
  section).
- Accounts created by an administrator or by invitation. Password reset
  needs outgoing mail; without mail, reset is an administrator action.
- Per-corpus access rights. Bonito only has a static `corplist` in `run.cgi`,
  so the application server decides which corpora a user may query and
  refuses the rest before calling Bonito.
- Bonito: remove `registration.py` and the htpasswd setup; nothing to add.

Risk: this is security-relevant code. Using an established authentication
library is preferable to writing session handling by hand.

## (ii) CQL only

A simplification. A CQL query is passed to Bonito unchanged as `q=q<CQL>`.
Bonito's other query modes (simple, lemma, phrase, word, character) become
removable.

Syntax errors come back with a character position, for example
`syntax error, unexpected end of file, expecting RBRACKET or BIN_OR near
position 15` (tested), so the editor can mark the error location. `check_cql`
exists for checking without running, though it returned the same message as
running the query.

## (iii) Configurable LLM assistant

Feasible, and upstream had the same idea: bonito-open contains the call site
of a `nl2cql` module (natural language to CQL through OpenRouter) whose code
is not shipped. Ours would be a new module in the application server.

Prompt material, all obtainable today:

- attributes and structures of the corpus from `corp_info` (tested: returns
  every attribute, including derived ones such as lowercase variants);
- the tagset with frequencies, from `wordlist` on the tag attribute (tested),
  and values of structure attributes from `attr_vals` (tested);
- a per-corpus hints file written by the corpus maintainer: how dependencies
  are encoded, typical query patterns, pitfalls;
- the CQL syntax: `manatee/query/cqpeval.y` is the grammar, and a prose
  description can be derived from it once.

Design points:

- Provider configuration by the administrator: endpoint, model, key, with
  support for OpenAI-compatible endpoints so that a locally hosted model
  works.
- The proposed query is validated by Bonito before it is shown; on a syntax
  error the error text goes back to the model once.
- The assistant proposes; the user runs. No automatic execution.

Risks: user queries leave the institution unless a local model is used
(needs a clear notice and an off switch per installation); cost, so per-user
limits; quality on dependency queries depends on the hints file.

## (iv) Query history with deep links

Fits the existing design well. In Bonito a result is fully described by the
corpus name plus an ordered list of operations (`q` parameters): the query,
then filters, samples and sorts. There is no server-side session state
needed to reproduce a result, so every state is a URL.

- History: a table in the application database (user, corpus, operation
  list, time, hit count, optional label). Small.
- Deep links: the operation list goes into the URL of the UI.
- Random samples are repeatable (tested in two fresh containers: same query
  and sample size give the same lines), because the engine seeds its random
  generator with the sample size (`manatee/concord/concedit.cc`). Links to
  sampled results therefore stay valid.

Limit: a link reproduces the result only as long as the corpus is not
recompiled with different content.

## (v) Visualisation of dependencies and other hierarchies

Dependencies: feasible in the browser, no server change.

- The approach of `rsling/seacow` carries over: per-token attributes for the
  token's index in the sentence, the head's index and the relation label
  (there `depind`, `dephd`, `deprel`), with the tree built inside one `<s>`.
- Bonito returns whole sentences with several attributes per token
  (`viewmode=sen` with `attrs` and `ctxattrs`; tested, each token comes back
  as e.g. `/house/NNL1c`). That is all the renderer needs.
- A per-corpus configuration names the attributes that hold index, head and
  relation and the sentence structure. This is the same file that feeds the
  assistant's hints.
- Rendering as SVG, either arcs over the sentence or a tree. The tree
  building is a few dozen lines; seacow's version should not be copied as is
  (it searches linearly per token and silently drops tokens whose head is
  missing).

Not yet assessable: "other hierarchical structures". seacow contains only
dependencies. For constituency or similar, the encoding has to be specified
(nested structures, or bracket attributes on tokens). Nested structures of
the same name are a known weak point of the engine's structure model, so
this needs a look at a real corpus before promising anything.

Susanne has no dependency attributes, so this feature needs a second test
corpus.

## (vi) Successive post-filters, sampling, sorting

Already present in the API; only the interface is missing.

Tested as one request: query (104 hits) → positive filter "lemma *the*
within 3 tokens" (75) → random sample of 4 → sort by node word. Bonito
returns the size after every step in `Desc`, which is what a filter-chain
display needs.

Available operations: positive and negative filter with a context window or
on the match itself, random sample of N lines, sort by attribute on node or
left/right context (single and multi-level), shuffle. Each step is appended
to the operation list, so chains are deep-linkable and each prefix is cached.

Gaps:

- "Random subset by percentage" has to be converted to a line count by the
  interface. Trivial.
- Because the seed is the sample size, a user cannot draw a second,
  different sample of the same size. If that matters, the engine needs an
  explicit seed in the sample operation. Small C++ change, the only engine
  change in this document.
- Removing or reordering a step in the middle of a chain means re-running
  the chain from that point. Cheap, thanks to the cache.

## (vii) Configurable CSV export with storage targets

Export itself: build it in the application server from Bonito's JSON, with
user-chosen columns (context width, attributes, references, one row per hit).
Bonito's own `exportlib.py` is 1,350 lines aimed mostly at word-sketch and
term output and is not worth adapting.

Large exports need a background job with progress and a size limit, since
Bonito delivers results page by page.

Targets, in order of cost:

| Target | How | Cost and risks |
|---|---|---|
| Download | streamed response | trivial |
| Nextcloud | WebDAV upload with an app password | small |
| SCP/SFTP | SSH library, host-key pinning | medium |
| Git | clone, commit, push per export | largest: credentials, repository growth, concurrent pushes |

Common to all remote targets:

- Per-user credentials must be stored encrypted on the server. This is the
  main security cost of the feature.
- Letting users enter arbitrary hosts turns the server into a tool for
  reaching internal systems. Targets should be defined or allow-listed by
  the administrator, with users supplying only their own credentials and
  path.

Recommendation: download and Nextcloud first, SFTP next, Git last and only
if there is a concrete workflow behind it.

## Later: R and Shiny (keeping the road open)

Planned for later: connect the interface to R and Shiny for analyses
(counts, correlations and similar) and visualisation, with ready-made Shiny
modules and the option of user-defined code. This section checks the plan
above for anything that would make that harder than necessary.

Result: nothing in the plan blocks it. Five points in the plan need to be
built in a particular way, and one of them is a real hazard if overlooked.

What already fits:

- R needs tables, and the API produces them. A three-way frequency table
  (word by tag by document) comes back from a single `freqs` request
  (tested), so counting can be left to the engine instead of pulling raw
  hits into R.
- Raw hits are available in bulk when needed: all 9,641 hits of a query with
  three attributes and a reference came back in one request in 1.5 seconds
  (tested; 4.8 MB of JSON, so a leaner format is worth having for R).
- Every hit carries its token number, so a point in a plot can link back to
  the concordance line.
- A result is identified by corpus plus operation list. R can refer to
  exactly the result the user sees in the browser, including filters and
  samples, and samples are repeatable.
- The methods R would use are on the keep list: frequencies, text-type
  norms (needed for normalised frequencies), word lists, keywords,
  subcorpora.
- The application server being Python is irrelevant to R; the connection is
  HTTP.

What has to be built accordingly:

1. **Tokens besides cookie sessions (affects i).** R scripts and Shiny apps
   are not browsers. User management needs personal access tokens with the
   same per-corpus rights as the user. Cheap to include from the start,
   awkward to retrofit.
2. **The application server's API is a product, not a private back end of
   the UI (affects everything).** Versioned, documented, and complete: the
   browser UI should use only what an R client could also use.
3. **Tabular results as a service, CSV as one output of it (affects vii).**
   The column specification built for export (context, attributes,
   references, one row per hit) is the same thing R needs as a data frame.
   Build it once in the application server with CSV as the first
   serialisation, not as code inside an export dialog.
4. **Shareable login (affects i and deployment).** Shiny apps run as
   separate R processes behind the same reverse proxy. The application
   server needs an endpoint the proxy can ask "who is this request?", and it
   must not assume it is the outermost web server. Same origin with path
   routing (`/shiny/...`) avoids cross-site cookie and framing problems;
   security headers must allow same-origin framing.
5. **Explicit sample seed (affects vi).** For statistics, drawing several
   independent samples of the same size matters. This raises the priority of
   the small engine change described under (vi).

The hazard: **user-defined R code must never be able to reach Bonito.**
Bonito believes whatever user name the request header claims. Code running
on the server inside the internal network could read any corpus as any
user. So user code either runs on the user's own machine through an R
client package and a token (no server risk at all), or in a per-user
container whose network can reach only the application server's public API.
The ready-made Shiny modules are our code and can be hosted normally.

Suggested shape, when the time comes: an R package that wraps the API and
returns data frames; a set of Shiny modules built on it; hosting through a
launcher that starts one container per user session. User-defined code
plugs in as additional modules.

## Suggested order of work

1. Slim Bonito (`removal.md`), golden tests staying green.
2. Application server skeleton with login, corpus list and a CQL query page
   with results: features (i), (ii).
3. Filter chain, history and deep links: (vi), (iv). These share the
   operation-list model and are best built together.
4. CSV export with download: first part of (vii).
5. Per-corpus configuration file, then the assistant and the dependency
   view, which both read it: (iii), (v).
6. Remote export targets.

## Open questions

- Front-end stack and application-server framework.
- Database: SQLite is enough for a single-server installation.
- A test corpus with dependency annotation, and the encoding of the other
  hierarchical structures.
- The remaining decisions in `removal.md` (background jobs, export formats,
  part-of-speech word lists).
