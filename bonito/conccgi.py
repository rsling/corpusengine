# Copyright (c) 2003-2024  Pavel Rychly, Vojtech Kovar, Milos Jakubicek, Milos Husak, Vit Baisa

"""The HTTP API endpoints of Bonito: class ConcCGI and its helpers.

ConcCGI extends UserCGI (user identity, user options, background jobs),
which extends CGIPublisher (request parsing, dispatch and output). The
installation subclass BonitoCGI in run.cgi.in adds the local settings.
Every public method is reachable as run.cgi/<method>; the methods
documented as API endpoints return a dict (in a few cases a string or a
generator) that becomes the response.

How a request reaches a method (see CGIPublisher.py):

- Every request parameter is stored as an instance attribute, converted to
  the type of the class-level default of the same name. A parameter json
  holds a JSON object whose keys are added as further parameters.
- Parameters that match an argument of the method are also passed as
  arguments, converted to the type of the argument's default.
- Functions of conclib (and PyConc.collocs) are called through
  call_function, which passes every instance attribute that matches a
  parameter of the called function (for example q, fromp, pagesize, attrs
  and structs for conclib.get_conc and conclib.kwicpage).
- The returned dict is serialised by exportlib: JSON unless the parameter
  format names another format; api_version and manatee_version are added,
  and for JSON also the request parameters (key request). Any exception,
  for example ConcError, yields the response {'error': message}.

A concordance is described by the parameter q, a list of operations
applied in order. The first character of each names the operation:
q<CQL> (query), a<attr>,<CQL> (query with default attribute <attr>), an R
prefix on the first operation (random sample of the result instead of its
first hits), r<n> (random sample of n lines, or n%), s<crit> (sort), S
(reverse), f (shuffle), p, n, P, N (positive and negative filters, the
upper-case ones excluding the KWIC), x<n> (swap KWIC and collocation n)
and a few more (see pyconc.PyConc). Concordances and their sizes are
cached on disk under _cache_dir (conccache.py).

The module-level helpers build sort and frequency criteria (onelevelcrit,
multilevel_sort_crit), summarise queries (nicearg), group frequency items
(group_freqs_result) and format background-job status (bgjob_info).
"""

from CGIPublisher import correct_types
from usercgi import UserCGI
import corplib, conclib
from corplib import corpconf_pairs
import os
import sys
import manatee
import time
import glob
from butils import *
import cql_checker


def onelevelcrit (prefix, attr, ctx, pos, fcode, icase, bward='', empty=''):
    """Build one level of a sort or frequency criterion.

    The result has the form '<prefix><attr>[/<flags>] <ctx>', for example
    'word/i 0~0>0' or 'slemma -1<0'.

    Args:
        prefix: text put before the attribute, e.g. 's' for a sort
            operation or '' for a frequency criterion.
        attr: positional attribute or structure attribute (struct.attr).
        ctx: position or range relative to the hit, e.g. '-1<0' or
            '0~0>0'. If empty, it is built from pos and fcode.
        pos: token offset used when ctx is empty.
        fcode: decides the anchor appended to pos when ctx is empty: 'lc'
            or 'kl' give '<0' (first token of the hit), 'rc' or 'kr' give
            '>0' (last token of the hit), anything else gives '0'.
        icase: 'i' or True to ignore case.
        bward: 'r' or True to compare backwards (retrograde).
        empty: further flags, usually 'e' (empty value when the end of
            the range lies before its beginning).

    For a structure attribute only the beginning of a range ctx is kept.
    """
    fromcode = {'lc': '<0', 'rc': '>0', 'kl': '<0', 'kr': '>0'}
    if type(icase) == type(True):
        icase = {True: 'i', False: ''}[icase]
    if type(bward) == type(True):
        bward = {True: 'r', False: ''}[bward]
    suffix = '%s%s%s' % (icase, bward, empty)
    attrpart = '%s%s%s%s ' % (prefix, attr, '/' if suffix != '' else '', suffix)
    if not ctx:
        ctx = '%i%s' % (pos, fromcode.get (fcode, '0'))
    if '~' in ctx and '.' in attr:
        ctx = ctx.split('~')[0]
    return attrpart + ctx

def multilevel_sort_crit(mlsort_options):
    """Build a multilevel sort operation for q (multilevel sort for Platypus).

    Args:
        mlsort_options: list of dicts, one per sort level, with the keys
            attr, ctx ('0' for the KWIC, a positive number n for the n-th
            token after the hit, any other value used as it is, e.g.
            '-1<0'), and optionally icase and bward (see onelevelcrit).

    Returns:
        The operation string 's<crit1> <crit2> ...'.
    """
    prefix = 's'
    result = ''
    for opt in mlsort_options:
        if opt['ctx'] == '0': ctx = '0<0~0>0' # 0 == KWIC
        elif int(opt['ctx']) > 0: ctx = opt['ctx'] + '>0' # 0 == KWIC
        else: ctx = opt['ctx']
        result += onelevelcrit(prefix, opt['attr'], ctx, '', '',
                               opt.get('icase', ''), opt.get('bward', ''))
        prefix = ' '
    return result

def nicearg(arg):
    """Return a short readable form of a CQL query for the Desc entries.

    The result lists the quoted values of the query in order, without
    duplicates, surrounding backslashes and '(?i)', separated by ', ' (for
    '[lemma="house"]' it is 'house'). An unquoted part that starts with
    'within' adds the word 'within'.
    """
    args = arg.split('"');
    niceargs = []
    niceargsset = set()
    for i in range(len(args)):
        if (i % 2):
            tmparg = args[i].strip('\\').replace('(?i)', '')
            if tmparg not in niceargsset:
                niceargs.append(tmparg)
                niceargsset.add(tmparg)
        else:
            if args[i].startswith('within'):
                niceargs.append('within')
    return ', '.join(niceargs)

def group_freqs_result(items):
    """Group frequency items by the value of their first level.

    Items with the same first-level value are placed directly after the
    first of them in the input order; the groups are ordered by the
    frequency ('frq') of that first item, highest first. Used for the
    group parameter of freqs. Sorts and modifies the input list.

    Args:
        items: non-empty list of frequency items (dicts with 'Word' and
            'frq') as produced by PyConc.xfreq_dist.

    Returns:
        A new flat list of the same items in grouped order.
    """
    items.sort(key=lambda x: x['Word'][0]['n'])
    i = 1
    prev_w = items[0]['Word'][0]['n']
    items[0]['Subitems'] = []
    while i < len(items):
        w = items[i]['Word'][0]['n']
        if w == prev_w:
            items[i-1]['Subitems'].append(items[i])
            del items[i]
        else:
            prev_w = w
            items[i]['Subitems'] = []
            i += 1
    items.sort(key=lambda x: -x['frq'])
    newitems = []
    for item in items:
        newitems.append(item)
        for subitem in item['Subitems']:
            newitems.append(subitem)
        del item['Subitems']
    return newitems

def bgjob_info(out):
    """Convert a background-job status into the response format.

    Args:
        out: dict returned by corplib.run_bgjob (progress, notifyme,
            jobid, esttime, desc).

    Returns:
        Dict with processing (progress in percent, '100' reported as
        '99'), bgjob_notification ('checked' if the user is to be
        notified, else ''), jobid, esttime and desc.
    """
    return { 'processing': out["progress"] == '100' and '99' or out["progress"],
             'bgjob_notification': out['notifyme'] and 'checked' or '',
             'jobid': out["jobid"], 'esttime': out["esttime"],
             'desc': out["desc"]}


class ConcError (Exception):
    """Error in the request parameters, e.g. a missing query.

    The dispatcher returns its message as the response {'error': message}.
    """
    def __init__ (self, msg):
        """Store the error message msg."""
        self.message = msg
    def __str__ (self):
        """Return the error message."""
        return self.message


class ConcCGI (UserCGI):
    """The Bonito API: concordances, frequencies, collocations, word lists.

    Public methods are API endpoints (see the module docstring); some public
    methods are helpers for the others and return no response dict. In the
    docstrings, "Args" are method arguments and "Request attributes" are
    request parameters read as instance attributes. One instance serves one
    request: methods change instance attributes (and, in place, mutable
    class-level defaults such as q and reflinks) as they go.

    __init__ does not call UserCGI.__init__. The installation subclass must
    call UserCGI.__init__ first, because the corpus manager needs the job
    client self._job, and must set _cache_dir (concordance cache directory).

    The class attributes are the defaults of the request parameters and fix
    their types. Main groups:

    Installation: corplist (available corpora), corpname (default corpus)
        and subcpath (subcorpus directories; new subcorpora go to the last
        one, the user's), all set in run.cgi.in; wssensesurl. The size
        limits _wordlist_max_size, _keyword_max_size and _trends_max_size
        (0 means unlimited) can be set by the X-Wordlist-Max-Size,
        X-Keyword-Max-Size and X-Trends-Max-Size headers (UserCGI).
    Corpus: corpname, usesubcorp (subcorpus name), complement_subc (use
        the complement of the subcorpus), wlusesubcorp (word lists).
    Query: q (list of concordance operations), cql, default_attr,
        concordance_query (JSON list of query, filter and sort steps, see
        process_concordance_query), sca_<struct>.<attr> and
        fsca_<struct>.<attr> (text types, see _texttype_query), fc_lemword*
        and fc_pos* (context filters, see set_first_query), asyn (compute
        the concordance in a background process), save (use the
        concordance cache), samplesize (most hits kept in a concordance;
        fullsize still counts all).
    KWIC view: viewmode ('kwic' or 'sen'), kwicleftctx, kwicrightctx,
        senleftctx, senrightctx (context widths), attrs (attributes shown
        for the KWIC), ctxattrs (for the context), attr_allpos ('all' shows
        attrs in the context too), structs (structures shown), refs
        (references shown per line), reflinks, pagesize, fromp (page
        number, from 1), tbl_template, hidenone.
    Sorting (sortx): sattr, skey ('lc', 'kw' or 'rc'), spos, sicase,
        sbward.
    Filtering (filter): pnfilter ('p' or 'n'), filfpos, filtpos, inclkwic,
        partial_match.
    Frequencies (freqs): fcrit, flimit, freq_sort, fpage, fmaxitems, group,
        examples, hitlen, ftt_include_empty.
    Collocations (collx): cattr, cfromw, ctow, cminfreq, cminbgr, cbgrfns,
        csortfn, cmaxitems, collpage.
    Word lists (wordlist, struct_wordlist): wlattr, wlpat, wlicase,
        wlminfreq, wlmaxfreq, wlmaxitems, wlpage, wlsort, wlnums, wlfile or
        wlcache (words to include), wlblacklist or blcache (words to
        exclude), include_nonwords, usengrams, ngrams_n, ngrams_max_n,
        nest_ngrams, wlstruct_attr1 to wlstruct_attr3.
    Keywords and trends: re_alnum, re_onealpha, ngrams_n, ngrams_max_n;
        most options are arguments of extract_keywords and trends.
    Text types: subcnorm, hidenone.
    """

    _global_vars = ['corpname', 'viewmode', 'attrs', 'attr_allpos', 'ctxattrs',
                    'structs', 'refs', 'pagesize',
                    'usesubcorp',
                    'complement_subc', 'attr_tooltip']
    error = ''
    fc_lemword_window_type = 'both'
    fc_lemword_type = 'all'
    fc_lemword_wsize=5
    fc_lemword=''
    fc_pos_window_type = 'both'
    fc_pos_type = 'all'
    fc_pos_wsize=5
    fc_pos=[]
    ml = 0
    concarf = ''
    concsize = ''
    samplesize = 10000000 #10M
    fromp = '1'
    fromc = ''
    ml1icase = ''
    ml2icase = ''
    ml3icase = ''
    ml4icase = ''
    ml1bward = ''
    ml2bward = ''
    ml3bward = ''
    freq_sort = ''
    heading = 0
    saveformat = 'text'
    wlattr = ''
    wlpat = ''
    wlpage = 1
    wlcache = ''
    wlicase = 0
    re_alnum = r"^[\w\-\t ']+$"
    re_onealpha = r"^.*(?![\d])\w.*$"
    blcache = ''
    simple_n = 1.0
    usearf = 0
    collpage = 1
    fpage = 1
    fmaxitems = 50
    ftt_include_empty = ''
    subcsize = 0
    processing = 0
    ref_usesubcorp = ''
    wlsort = 'frq'
    keywords = ''
    Keywords = []
    ref_corpname = ''
    Items = []
    selected = ''
    saved_attrs = 0
    # save options
    pages = 0
    leftctx = ''
    rightctx = ''
    numbering = 0
    righttoleft = False
    stored = ''
    # end

    corpname = 'susanne'
    corplist = ['susanne', 'bnc']
    usesubcorp = ''
    wlusesubcorp = ''
    obsolete_subcorp = ''
    obsolete_has_subcdef = False
    subcname = ''
    subcpath = []
    _home_url = '../index.html'
    files_path = '..'
    css_prefix = ''
    logo_prefix = ''
    cql = ''
    default_attr = None
    save = 1
    asyn = 1
    rlines = '250'
    attrs = 'word'
    ctxattrs = 'word'
    attr_allpos = 'kw'
    allpos = 'kw'
    attr_tooltip = 'nott'
    structs = 'p,g,err,corr'
    q = []
    pagesize = 20
    _avail_tbl_templates = ''
    wlsendmail = ''

    sortlevel=1
    flimit = 0
    freqlevel=1
    ml1pos = 1
    ml2pos = 1
    ml3pos = 1
    ml4pos = 1
    ml1ctx = '0~0>0'
    ml2ctx = '0~0>0'
    ml3ctx = '0~0>0'
    ml4ctx = '0~0>0'
    tbl_template = 'none'
    errcodes_link = ''
    hidenone = 1
    shorten_refs = 0
    err_types_select = False
    _majorversionerr = []
    _minorversionerr = []

    # trends
    trends_re = ''
    trends_maxp = 0.1
    trends_method = 'mkts_all'
    trends_sort_by = 't'
    trends_minfreq = 5
    trends_order = 'desc'
    trends_attr = 'word'
    trends_max_items = 1000
    filter_by_trend = 0
    filter_nonwords = 1
    filter_capitalized = 1

    # URL of an external service; clear_cache sends it DELETE <url>/cmaps/
    wssensesurl = None

    def __init__ (self):
        """Create the corpus manager (self.cm); needs self._job (UserCGI)."""
        self.cm = corplib.CorpusManager (self.corplist, self.subcpath,
                                         self._job,
                                         abs_corpname=self.abs_corpname)
        self._curr_corpus = None

    def corpora(self):
        """List the available corpora with their metadata. API endpoint.

        Request attributes:
            corplist: the corpora to list. Corpora without a corpus
                configuration file are left out.

        Returns:
            Dict with data, a list with one dict per corpus: corpname,
            name, info, language_id and language_name (both LANGUAGE),
            sizes (tokencount, wordcount, doccount, ... from the sizes
            file), compilation_status ('COMPILED' if sizes exist, else
            'READY'), new_version, diachronic, docstructure, and fixed
            placeholder values for keys such as id, owner_id, tags,
            user_can_read or is_shared.
        """
        l = []
        defs = {
            'id': None,
            'owner_id': None,
            'owner_name': None,
            'tagset_id': None,
            '_is_sgdev': False,
            'is_featured': False,
            'access_on_demand': False,
            'terms_of_use': None,
            'sort_to_end': None,
            'tags': [],
            'created': None,
            'needs_recompiling': False,
            'user_can_read': True,
            'user_can_upload': False,
            'user_can_manage': False,
            'is_shared': False,
            'is_error_corpus': False
        }
        for c in self.corplist:
            o = dict(defs)
            try:
                mc = conclib.manatee.Corpus(self.abs_corpname(c))
                sizes, _ = corplib.parse_sizes(mc.get_sizes())
                o.update({
                    'corpname': c,
                    'language_id': mc.get_conf('LANGUAGE'),
                    'language_name': mc.get_conf('LANGUAGE'),
                    'sizes': sizes,
                    'compilation_status': sizes and 'COMPILED' or 'READY',
                    'new_version': mc.get_conf('NEWVERSION'),
                    'name': mc.get_conf('NAME'),
                    'info': mc.get_conf('INFO'),
                    'diachronic': bool(mc.get_conf('DIACHRONIC')),
                    'docstructure': mc.get_conf('DOCSTRUCTURE')
                })
                l.append(o)
            except corplib.manatee.CorpInfoNotFound as e:
                pass
        return {'data': l}

    def languages(self):
        """List the languages of the available corpora. API endpoint.

        Request attributes:
            corplist: the corpora whose LANGUAGE values are collected.

        Returns:
            Dict with data, a list with one dict per distinct language: id
            and name (both the LANGUAGE value) and the placeholders
            default_tagset_id, reference_corpus, term_reference_corpus
            (None) and has_term_grammar (False).
        """
        langs = set()
        for c in self.corplist:
            try:
                mc = conclib.manatee.Corpus(self.abs_corpname(c))
                lang = mc.get_conf('LANGUAGE')
            except corplib.manatee.CorpInfoNotFound:
                continue
            langs.add(lang)
        data = []
        for lang in langs:
            data.append({
                'id': lang,
                'name': lang,
                'default_tagset_id': None,
                'reference_corpus': None,
                'term_reference_corpus': None,
                'has_term_grammar': False,
            })
        return {'data': data}

    def abs_corpname(self, corpname):
        """Return the name or path to open corpus corpname with.

        Returns corpname unchanged; run.cgi.in overrides it to reject
        paths.
        """
        return corpname

    def now(self):
        """Return the current local time as 'YYYY-MM-DD_HH:MM:SS'."""
        return time.strftime('%Y-%m-%d_%H:%M:%S')

    def self_encoding(self):
        """Return the ENCODING of the current corpus, or 'utf-8'.

        Opens the corpus (see _corp) if it is not open yet.
        """
        return (not self._curr_corpus is None) and self._curr_corpus.get_conf('ENCODING') or\
                (self._corp().get_conf('ENCODING') or "utf-8")

    def _corp (self):
        """Return the corpus the request works on, opening it if necessary.

        Opens corpname, or its subcorpus usesubcorp (the complement if
        complement_subc is set), through the corpus manager and caches it
        in self._curr_corpus; it is reopened if a subcorpus is requested
        but the cached object is a whole corpus. If the subcorpus file is
        older than the corpus and has a definition file, the subcorpus is
        rebuilt (rebuild_subc).

        Returns:
            A manatee Corpus or SubCorpus object.

        Raises:
            RuntimeError: the subcorpus does not exist (usesubcorp is reset
                to '' first).
        """
        if (not self._curr_corpus or
            (self.usesubcorp and not hasattr(self._curr_corpus, 'subcname'))):
            self._curr_corpus = self.cm.get_Corpus (self.corpname,
                                         self.usesubcorp, self.complement_subc)
            if self.cm.obsolete_subcorp:
                self.obsolete_subcorp = self.cm.obsolete_subcorp
                self.obsolete_has_subcdef = self.cm.obsolete_has_subcdef
                if self.obsolete_has_subcdef:
                    self.rebuild_subc(self.usesubcorp)
            if self.cm.missing_subc_error:
                self.usesubcorp = ''
                raise RuntimeError(self.cm.missing_subc_error)
        return self._curr_corpus

    def _ensure_fsa (self, corplist, source, sourcetype):
        """Start building a missing FSA index for word list lookups.

        The FSA (finite-state automaton over the lexicon) of an attribute
        or n-gram list is needed for regular-expression word lists.

        Args:
            corplist: corpus objects to check.
            source: attribute name, or n-gram list name ('<attr>.ngr').
            sourcetype: 'ATTR' or 'NGRAM' (see corplib.has_fsa).

        Returns:
            The bgjob_info dict of the job started for the first corpus
            without the FSA, or None if all corpora have it.
        """
        for corpus in corplist:
            cmd = corplib.has_fsa(corpus, source, sourcetype)
            if cmd: # non-None cmd indicates FSA missing, otherwise pair (cmd, desc) is returned
                return bgjob_info(corplib.run_bgjob(self._user, corpus, cmd[0], cmd[1], self.get_url()))

    def _ensure_ngrams (self, corplist, attr):
        """Start computing missing n-grams of attribute attr.

        Returns:
            The bgjob_info dict of the job started for the first corpus in
            corplist without the file <PATH><attr>.ngr.rev, or None if all
            corpora have it.
        """
        import os
        for corpus in corplist:
            if not os.path.isfile(corpus.get_conf("PATH") + attr + ".ngr.rev"):
                return bgjob_info(corplib.compute_ngrams (self._user, corpus, attr, self.get_url()))

    def desc(self, conc=None):
        """Describe the operations in q for the Desc key of responses.

        Sizes come from the concordance cache map. With conc, a size of -1
        (not computed yet) is replaced by the full size of conc, as is the
        size of a first operation that was cut at samplesize.

        Args:
            conc: the computed concordance, or None to leave sizes as they
                are and rel empty.

        Returns:
            List with one dict per operation: op (label such as 'Query' or
            'Positive filter'), arg (operation argument), nicearg (see
            nicearg), size (number of hits, '' if unknown), rel (hits per
            million tokens of the searched corpus, or '') and tourl (URL
            parameters q=... of the operations up to this one).
        """
        out = []
        conc_desc = conclib.get_conc_desc (self.q,
                          corpname=self.corpname, _cache_dir=self._cache_dir,
                          subchash=getattr(self._corp(), "subchash", None))
        csize = self._corp().search_size()
        for o,a,u1,u2,s,f,da in conc_desc:
            rel = ''
            if conc and s != '':
                fullsize = conc.fullsize()
                if float(s) == float(-1): # not computed yet
                    s = fullsize
                if (not out and s == self.samplesize # trimmed, show full size
                            and fullsize > self.samplesize):
                    s = fullsize
                rel = round(float(s) * 1000000.0 / csize, 2)
            out.append({'op': o, 'arg': a, 'nicearg': nicearg(a),
                                'rel': rel, 'size': s,
                                'tourl': self.urlencode(u2)})
        return out


    # context widths for viewmode 'kwic' ('40#': 40 characters) and 'sen'
    # (from the start to the end of the s structure around the hit)
    kwicleftctx = '40#'
    kwicrightctx = '40#'
    senleftctx = '-1:s'
    senrightctx = '1:s'
    viewmode = 'kwic'
    refs_up = 0

    def set_default_refs (self):
        """Set refs and reflinks from the corpus configuration if not given.

        Without a refs parameter, refs becomes SHORTREF, or
        '=<DOCSTRUCTURE>.urldomain' if that structure attribute exists, or
        '#' (token number). Without a reflinks parameter, every structure
        attribute with a URLTEMPLATE is appended to reflinks, so that
        concordance lines get links built from its value.
        """
        if 'refs' not in self.__dict__:
            if self._corp().get_conf('SHORTREF'):
                self.refs = self._corp().get_conf('SHORTREF')
            else:
                sal = self._corp().get_conf('STRUCTATTRLIST').split(',')
                docs = self._corp().get_conf('DOCSTRUCTURE')
                if docs + '.urldomain' in sal:
                    self.refs = '=' + docs + '.urldomain'
                else:
                    self.refs = '#'
        if 'reflinks' not in self.__dict__:
            c = self._corp()
            sal = c.get_conf('STRUCTATTRLIST').split(',')
            for sa in sal:
                if sa and c.get_conf(sa + '.URLTEMPLATE'):
                    self.reflinks.append(sa)

    reflinks = []
    concordance_query = []

    def process_concordance_query(self):
        """Append the operations described by concordance_query to q.

        concordance_query (usually passed in the json parameter) is a list
        of dicts, processed in order. A dict {'q': op} appends op as it
        is. Any other dict is applied as request parameters: its keys are
        set as instance attributes (converted to the types of the
        defaults), it adds one operation, and afterwards its keys are
        reset to their defaults (or deleted). The operation depends on the
        keys: pnfilter gives a filter (see filter), sattr a simple sort
        (see sortx), mlsort_options a multilevel sort
        (multilevel_sort_crit), reverse the operation 'S'; otherwise the
        dict is a query (cql etc.) and q is replaced by the result of
        set_first_query, made a random sample ('R' prefix) if random is
        true.
        """
        for obj in self.concordance_query:
            if 'q' in obj:
                self.q.append(obj['q'])
            else:
                correct_types(obj, self.defaults)
                for k, v in list(obj.items()): # set attributes
                    setattr(self, k, v)
                if 'pnfilter' in obj: # filter
                    self.q.append(self.filter(return_q=True))
                elif 'sattr' in obj: # simple sort
                    self.q.append(self.sortx(return_q=True))
                elif 'mlsort_options' in obj: # multilevel sort
                    self.q.append(multilevel_sort_crit(obj['mlsort_options']))
                elif 'reverse' in obj: # reverse existing sort
                    self.q.append("S")
                else: # first form
                    self.set_first_query()
                    if obj.get('random', 0):
                        self.q[0] = 'R' + self.q[0]
                for k, v in list(obj.items()): # clean up
                    if k in self.defaults: setattr(self, k, self.defaults[k])
                    else: delattr(self, k)

    def reformat_conc_line(self, line):
        """Convert the segments of a KWIC line to the compact format.

        Rewrites the lists Left, Kwic and Right of line (segments
        {'str', 'class'} from conclib.kwiclines) in place. Structure tags
        become {'strc': tag}; KWIC and collocation segments ('coll' in the
        class) become {'str', 'coll': 1}, with coll_label n for a class
        'coll<n>'; an attribute segment (class 'attr', the values of
        further attributes) is stored as 'attr' of the preceding segment;
        a class '#...' or 'conc...' becomes color ('#...' or the part
        after 'conc'), with any other classes kept in 'class'; all other
        segments become {'str'}. If only one attribute is shown (no comma
        in attrs for the KWIC, in ctxattrs for the context), every segment
        is split into one dict per whitespace-separated token.
        """
        for k in ['Left', 'Kwic', 'Right']:
            split = (k == 'Kwic' and not ',' in self.attrs) or \
                    (k != 'Kwic' and not ',' in self.ctxattrs)
            newsegments = []
            for i, segment in enumerate(line[k]):
                newsegment = {}
                if segment['class'] == 'strc':
                    newsegment['strc'] = segment['str']
                elif 'coll' in segment['class']:
                    newsegment['coll'] = 1
                    newsegment['str'] = segment['str']
                    if re.search(r'coll\d+', segment['class']):
                        newsegment['coll_label'] = int(re.search(r'coll(\d+)', segment['class']).group(1))
                elif segment['class'] == 'attr' and i>0:
                    newsegments[-1]['attr'] = segment['str']
                elif '#' in segment['class']:
                    c = [x for x in segment['class'].split() if x.startswith('#')][0]
                    newsegment['color'] = c
                    newsegment['str'] = segment['str']
                    rem = segment['class'].replace(c, '').strip()
                    if rem:
                        newsegment['class'] = rem
                elif 'conc' in segment['class']:
                    c = [x for x in segment['class'].split() if x.startswith('conc')][0]
                    newsegment['color'] = c[4:]
                    newsegment['str'] = segment['str']
                    rem = segment['class'].replace(c, '').strip()
                    if rem:
                        newsegment['class'] = rem
                else:
                    newsegment['str'] = segment['str']
                if newsegment and split:
                    if 'str' in newsegment: str_c = 'str'
                    else: str_c = 'strc'
                    keys = [x for x in list(newsegment.keys())
                              if x not in ('str', 'strc')]
                    parts = [{str_c: x} for x in newsegment[str_c].split()]
                    for part in parts:
                        for key in keys:
                            part[key] = newsegment[key]
                    newsegments += parts
                elif newsegment:
                        newsegments.append(newsegment)
            line[k] = newsegments

    def get_ref_list(self):
        """
        Computes list of all possible struc.attr values to be able to export only the required columns
        return: list of struct.attr
        """
        result = []
        for struct in self.corp_info()['structures']:
            for attr in struct['attributes']:
                result.append(struct['name'] + '.' + attr['name'])
        return result

    def concordance (self):
        """Compute a concordance and return a page of it. API endpoint.

        The concordance API originally written for Platypus. Like view,
        but the operations may also come from concordance_query, and the
        segments of the lines are converted by reformat_conc_line.

        Request attributes:
            concordance_query: steps to append to q, see
                process_concordance_query.
            format: output format, 'json' if empty.
            All request attributes of view.

        Returns:
            The dict of view with reformatted Lines. If it contains an
            error key, concsize and fullsize are set to 0 and Lines to [].
        """
        self.format = self.format or 'json'
        self.process_concordance_query()
        out = self.view()
        if 'error' in out:
            out.update({'concsize': 0, 'fullsize': 0, 'Lines': []})
            return out
        for line in out['Lines']: # reformat the output
            self.reformat_conc_line(line)
        return out

    def view (self):
        """Compute the concordance q and return a page of KWIC lines.

        API endpoint (KWIC view), also the last step of most concordance
        endpoints. The concordance is taken from the cache or computed
        (conclib.get_conc), asynchronously if asyn is set.

        Request attributes:
            q: list of concordance operations (see the module docstring).
            corpname, usesubcorp, complement_subc: the corpus (see _corp).
            viewmode: 'kwic' (contexts kwicleftctx and kwicrightctx) or
                any other value for sentence view (senleftctx and
                senrightctx).
            attrs, ctxattrs, attr_allpos: attributes shown for the KWIC
                and the context; attr_allpos 'all' sets ctxattrs to attrs.
            structs: structures whose tags are shown.
            refs, reflinks: references and links per line (defaults from
                set_default_refs).
            pagesize, fromp: page size and page number. With
                _wordlist_max_size set, pagesize is at most ten times it
                (and that limit if pagesize is 0).
            asyn, save, samplesize: see the class docstring.
            tbl_template, hidenone: passed to conclib.kwicpage.

        Returns:
            Dict with Lines (one dict per line: toknum, hitlen, Refs,
            Tbl_refs, Left, Kwic, Right as lists of {'str', 'class'}
            segments, Links), concsize (hits computed so far), fullsize
            (all hits), relsize (hits per million tokens), finished,
            fromp (only if there is more than one page), Sort_idx
            (where the sort keys of the last sort start, for navigation;
            see conclib.get_sort_idx), numofcolls, righttoleft,
            concordance_size_limit, q, Desc (see desc), port (port of the
            process computing the concordance, see get_conc_sizes) and
            sc_strcts ([structure, label] pairs). If the corpus defines
            DOCSTRUCTURE and STARATTR and the concordance is finished, also
            star (average numeric STARATTR value of the documents with
            hits), docf (number of those documents) and reldocf (their
            percentage). An empty concordance gives only Lines, finished,
            concsize, fullsize, asyn and Desc.
        """

        # attr_allpos: all attrs should be applied to all resulting tokens (left and right), default "word"
        if self.attr_allpos == 'all':
            self.ctxattrs = self.attrs

        self.set_default_refs()
        if self._corp().get_conf('RIGHTTOLEFT') == '1':
            self.righttoleft = True
        if self.viewmode == 'kwic':
            self.leftctx = self.kwicleftctx
            self.rightctx = self.kwicrightctx
        else:
            self.leftctx = self.senleftctx
            self.rightctx = self.senrightctx

        conc = self.call_function (conclib.get_conc, (self._corp(),))

        if not conc.size():
            return {'Lines': [], 'finished': 1, 'concsize': 0, 'fullsize': 0,
                    'asyn': 0, 'Desc': self.desc(conc)}
        concordance_size_limit = 10 * self._wordlist_max_size
        if self._wordlist_max_size > 0:
            if self.pagesize == 0:
                self.pagesize = concordance_size_limit
            else:
                self.pagesize = min(self.pagesize, concordance_size_limit)

        out = self.call_function(conclib.kwicpage, (conc,),
                                 pagesize=self.pagesize,
                                 tbl_template=self.tbl_template,
                                 reflinks=self.reflinks)
        out['concordance_size_limit'] = concordance_size_limit
        out['Sort_idx'] = self.call_function (conclib.get_sort_idx, (conc,),
                                              enc=self.self_encoding())
        out['righttoleft'] = self.righttoleft
        out['numofcolls'] = conc.numofcolls()
        # get sizes
        relsize = float(1000000) * conc.fullsize() / conc.corp().search_size()
        out.update({'concsize': not self.error and conc.size() or 0,
                    'finished': int(conc.finished()),
                    'fullsize': conc.fullsize(),
                    'relsize': round(relsize, 2) })
        docstruct = conc.corp().get_conf("DOCSTRUCTURE")
        starattr = conc.corp().get_conf("STARATTR")
        if docstruct and starattr and conc.finished():
            star, docf = conclib.manatee.calc_average_structattr(conc.corp(), docstruct, starattr, conc.RS())
            sc = self.cm.get_Corpus (self.corpname, self.usesubcorp)
            size = sc.get_struct(sc.get_conf("DOCSTRUCTURE")).search_size()
            out.update({"star": star, "docf": docf, 'reldocf': round(docf * 100 / size, 5)})
        out['q'] = self.q
        out['Desc'] = self.desc(conc)
        out['port'] = conc.port
        out['sc_strcts'] = [(st, self._corp().get_conf(st + '.LABEL') or st)
                for st in self._corp().get_conf('STRUCTLIST').split(',') if st]
        return out


    def struct_attr_values(self, struct, attr):
        """Return the sorted values of struct.attr that occur in the corpus.

        Returns an empty list if the structure or attribute does not exist
        or any other error occurs.
        """
        try:
            a = self._corp().get_struct(struct).get_attr(attr)
            return sorted([a.id2str(i) for i in range(a.id_range()) if a.freq(i) > 0])
        except:
            return []


    def get_conc_sizes (self, q=[], port=0):
        """Report the progress of a concordance computation. API endpoint.

        Asks the process computing the concordance (on port) for the
        current sizes; if it cannot be reached, the sizes are read from
        the concordance cache.

        Args:
            q: the concordance operations.
            port: the port returned by view for the concordance.

        Returns:
            Plain text with four lines: finished (0 or 1), concsize (hits
            so far), relconcsize (fullsize per million tokens) and
            fullsize (concsize if the full size is not known).
        """
        self._headers['Content-Type']= 'text/plain'
        cs = self.call_function (conclib.get_conc_sizes, (self._corp(),),
                                 q=q or self.q, server_port=port)
        return "\n".join(map(str,[cs["finished"], cs["concsize"],
                                  cs["relconcsize"], cs["fullsize"]]))

    def concdesc (self):
        """Describe the operations of the concordance q. API endpoint.

        Unlike desc, it reads only the cache map (no concordance is
        computed) and returns the raw sizes.

        Request attributes:
            q, corpname, usesubcorp: the concordance and its corpus.

        Returns:
            Dict with Desc, a list with one dict per operation: op (label),
            arg (operation argument), size (number of hits from the cache,
            or ''), tourl (URL parameters of the operations up to this
            one), churl (URL parameters of the operations before it plus
            the form fields that recreate it, for queries and random
            samples; else ''), formname ('first_form', 'reduce_form' or
            '') and da (default attribute of a query).
        """
        return {'Desc': [{'op': o, 'arg': a, 'churl': self.urlencode(u1), 'da': da,
                          'tourl': self.urlencode(u2), 'size': s, 'formname': f}
                         for o, a, u1, u2, s, f, da in
                         conclib.get_conc_desc (self.q,
                                                corpname=self.corpname,
                                                _cache_dir=self._cache_dir,
                                                subchash=getattr(self._corp(),
                                                             "subchash", None))]
                }

    # sortx options
    sattr = 'word'
    spos = 3
    skey = 'rc'
    sicase = ''
    sbward = ''
    def sortx (self, return_q=False):
        """Sort the concordance by one attribute (simple sort). API endpoint.

        Builds the operation 's<sattr>/<sicase><sbward> <ctx>', where ctx
        depends on skey: 'lc' sorts by the spos tokens before the hit
        (nearest first), 'kw' by the hit, 'rc' by the spos tokens after
        it. For a structure attribute only the first position is used.

        Args:
            return_q: if true, only return the operation string.

        Request attributes:
            sattr: attribute to sort by.
            skey: 'lc', 'kw' or 'rc'; other values raise an exception.
            spos: number of context tokens for 'lc' and 'rc'.
            sicase: 'i' to ignore case.
            sbward: 'r' to compare the values backwards.

        Returns:
            The operation string if return_q is true, otherwise the result
            of view for q with the sort appended.
        """
        if self.skey == 'lc':
            ctx = '-1<0~-%i<0' % self.spos
        elif self.skey == 'kw':
            ctx = '0<0~0>0'
        elif self.skey == 'rc':
            ctx = '1>0~%i>0' % self.spos
        if '.' in self.sattr:
            ctx = ctx.split('~')[0]
        lastq = 's%s/%s%s %s' % (self.sattr, self.sicase, self.sbward, ctx)
        if return_q:
            return lastq
        self.q.append (lastq)
        return self.view()

    def is_err_corpus(self):
        """Return True if the corpus has both err and corr structures."""
        availstruct = self._corp().get_conf('STRUCTLIST').split(',')
        if not ('err' in availstruct and 'corr' in availstruct):
            return False
        return True

    def _compile_query (self):
        """Return the CQL query of the request (cql, stripped).

        Raises:
            ConcError: cql is empty ('No query entered.').
        """
        cql = (self.cql or '').strip()
        if not cql:
            raise ConcError('No query entered.')
        return cql

    def query (self):
        """Run the CQL query cql and return its first page. API endpoint.

        Replaces q by the query operation: 'q<cql>', or
        'a<default_attr>,<cql>' if default_attr is set. Unlike first, it
        ignores text types and context filters.

        Request attributes:
            cql: the CQL query; ConcError if empty.
            default_attr: attribute for query parts without one, e.g.
                '"house"'.
            All request attributes of view except q.

        Returns:
            The result of view.
        """
        if self.default_attr:
            qbase = 'a%s,' % self.default_attr
        else:
            qbase = 'q'
        self.q = [qbase + self._compile_query()]
        return self.view()

    def set_first_query (self):
        """Replace q by the query of the request and its context filters.

        The first operation is 'q<cql>' (or 'a<default_attr>,<cql>'),
        followed by one 'within <struct .../>' clause per structure with
        text type restrictions (see _texttype_query). Then the context
        filters of the old query form are appended as filter operations:

        - fc_lemword: space-separated lemmas (words if the corpus has no
          lemma attribute) to look for around the hit;
        - fc_pos: list of part-of-speech labels, translated to tag values
          by the WPOSLIST of the corpus and matched against tag;
        - fc_*_window_type: window 'left', 'right' or 'both', of
          fc_*_wsize tokens;
        - fc_*_type: 'all' (each item must occur: one positive filter
          per item), 'any' (one positive filter for all items) or 'none'
          (one negative filter).

        Raises:
            ConcError: cql is empty.
        """
        def append_filter (attrname, items, ctx, fctxtype):
            """Append filters for items of attrname in window ctx to q.

            fctxtype is 'any', 'none' or 'all' (see set_first_query); ctx
            gives window and rank of the filter operation, e.g. '-5 5 1'.
            """
            if not items:
                return
            if fctxtype == 'any':
                self.q.append ('P%s [%s]' %
                               (ctx, '|'.join (['%s="%s"' % (attrname, i)
                                                for i in items])))
            elif fctxtype == 'none':
                self.q.append ('N%s [%s]' %
                          (ctx, '|'.join (['%s="%s"' % (attrname, i)
                                           for i in items])))
            elif fctxtype == 'all':
                for i in items:
                    self.q.append ('P%s [%s="%s"]' % (ctx, attrname, i))

        if 'lemma' in self._corp().get_conf('ATTRLIST').split(','):
            lemmaattr = 'lemma'
        else:
            lemmaattr = 'word'
        wposlist = dict (corpconf_pairs (self._corp(), 'WPOSLIST'))
        if self.default_attr:
            qbase = 'a%s,' % self.default_attr
        else:
            qbase = 'q'
        texttypes = self._texttype_query()
        if texttypes:
            ttquery = ' ' + ' '.join (['within <%s %s />' % nq for nq in texttypes])
        else:
            ttquery = ''
        self.q = [qbase + self._compile_query() + ttquery]

        if self.fc_lemword_window_type == 'left':
            append_filter (lemmaattr,
                           self.fc_lemword.split(),
                           '-%i -1 -1' % self.fc_lemword_wsize,
                           self.fc_lemword_type)
        elif self.fc_lemword_window_type == 'right':
            append_filter (lemmaattr,
                           self.fc_lemword.split(),
                           '1 %i 1' % self.fc_lemword_wsize,
                           self.fc_lemword_type)
        elif self.fc_lemword_window_type == 'both':
            append_filter (lemmaattr,
                           self.fc_lemword.split(),
                           '-%i %i 1' % (self.fc_lemword_wsize,
                                         self.fc_lemword_wsize),
                           self.fc_lemword_type)
        if self.fc_pos_window_type == 'left':
            append_filter ('tag',
                           [wposlist.get(t,'') for t in self.fc_pos],
                           '-%i -1 -1' % self.fc_pos_wsize,
                           self.fc_pos_type)
        elif self.fc_pos_window_type == 'right':
            append_filter ('tag',
                           [wposlist.get(t,'') for t in self.fc_pos],
                           '1 %i 1' % self.fc_pos_wsize,
                           self.fc_pos_type)
        elif self.fc_pos_window_type == 'both':
            append_filter ('tag',
                           [wposlist.get(t,'') for t in self.fc_pos],
                           '-%i %i 1' % (self.fc_pos_wsize, self.fc_pos_wsize),
                           self.fc_pos_type)


    def first (self):
        """Run the query of the query form and return its first page.

        API endpoint. Builds q with set_first_query (cql, default_attr,
        text types sca_* and fsca_*, context filters fc_*) and returns
        view.

        Request attributes:
            See set_first_query and view.

        Returns:
            The result of view; {'error': 'No query entered.'} if cql is
            empty.
        """
        self.set_first_query()
        return self.view()

    # filter settings
    pnfilter = 'p'
    partial_match = 1
    filfpos = '-5'
    filtpos = '5'
    inclkwic = False

    def filter (self, return_q=False):
        """Add a positive or negative filter to q. API endpoint.

        Builds the operation '<pnfilter><filfpos> <filtpos> <rank>
        <cql><within clauses>': keep (p) or remove (n) the hits with a
        match of cql in the window from filfpos to filtpos around them.
        Text type restrictions (sca_*, fsca_*) are appended as 'within'
        clauses; with text types but no cql, the query is '[]' and the
        window 0 0.

        Args:
            return_q: if true, only return the operation string.

        Request attributes:
            cql: the CQL query of the filter.
            pnfilter: 'p' (positive) or 'n' (negative); upper-cased (the
                KWIC is excluded from the window) unless inclkwic is set.
            filfpos, filtpos: start and end of the window, token offsets
                relative to the hit, e.g. '-5' and '5'.
            partial_match: rank of the match (1: any match in the window;
                0: a match that covers exactly the window).
            sca_*, fsca_*: text types, see _texttype_query.
            All request attributes of view.

        Returns:
            The operation string if return_q is true, otherwise the result
            of view; if view fails, the filter is removed from q again and
            the exception re-raised.

        Raises:
            ConcError: neither cql nor text types are given.
        """
        if not self.inclkwic:
            self.pnfilter = self.pnfilter.upper()
        rank = self.partial_match
        texttypes = self._texttype_query()
        try:
            query = self._compile_query()
        except ConcError:
            if texttypes: query = '[]'; self.filfpos='0'; self.filtpos='0'
            else: raise ConcError ('No query entered.')
        query +=  ' '.join (['within <%s %s />' % nq for nq in texttypes])
        lastq = '%s%s %s %i %s' % (self.pnfilter, self.filfpos,
                                   self.filtpos, rank, query)
        if return_q:
            return lastq
        self.q.append(lastq)
        try:
            return self.view()
        except:
            del self.q[-1]
            raise


    def reduce (self, rlines='250'):
        """Reduce the concordance to a random sample. API endpoint.

        Args:
            rlines: number of lines to keep, or a percentage such as
                '10%'.

        Request attributes:
            All request attributes of view.

        Returns:
            The result of view for q with the operation 'r<rlines>'
            appended.
        """
        self.q.append ('r' + rlines)
        return self.view()

    # frequency options (freqs)
    fcrit = []
    examples = 0
    group = 0
    hitlen = 0
    def freqs(self, fcrit=[], flimit=0, freq_sort='', ml=0):
        """Compute frequency distributions of the concordance. API endpoint.

        Counts the hits of the concordance q (computed synchronously, at
        most samplesize hits) by each criterion in fcrit, one result
        block per criterion, and adds filter operations for each item.

        Args:
            fcrit: frequency criteria, each a sequence of '<attr>[/<flags>]
                <position>' pairs, one per level, e.g. 'word/e 0~0>0',
                'lemma/i -1<0' or 'doc.file 0' (flags: i ignore case, r
                backwards, e see onelevelcrit).
            flimit: minimum frequency of a listed item.
            freq_sort: sort key: 'frq' (default), 'rel', or the index of
                a level (from 0) to sort by its values.
            ml: if true, no relative values (rel, reltt) are computed
                from text type sizes.

        Request attributes:
            q, concordance_query: the concordance (concordance_query is
                processed first if given).
            fpage, fmaxitems: page number and items per page; paging only
                applies to a single criterion and not with examples set.
                fmaxitems is at most _wordlist_max_size if that is set.
            group: with a single criterion, group items by their first
                level (group_freqs_result).
            hitlen: length of the hits; if 0, the longest hit on the
                first page of the concordance.
            ftt_include_empty: with flimit 0 and a structure attribute,
                also list values with frequency 0.
            wlmaxfreq: maximum frequency of a listed item (0: none).
            format: for formats other than JSON ref_list is added.

        Returns:
            Dict with Blocks (one dict per criterion: Head (column heads),
            Items, total (number of items), totalfrq; possibly unprecise
            for a nested structure, note if cut at _wordlist_max_size),
            fcrit (the criteria as URL parameters), FCrit, paging,
            lastpage, concsize, fullsize, Desc, numofcolls, hitlen and
            wllimit. Each item has Word (one {'n': value} per level), frq,
            norm (size of the text type), rel and reltt (relative to the
            text type size), poc (percent of the concordance), fpm (per
            million tokens; 0 if the concordance was cut at samplesize),
            pfilter and pfilter_list (positive filter operations selecting
            the item's hits; pfilter as ';q=...' URL parameters) and, for
            single-level criteria, nfilter. For err.type and corr.type
            criteria in one request, 'no error' and 'no correction' items
            are added. Blocks is [] if there are no hits. If the
            statistics needed for a structure attribute are missing, a
            background job computing them is started and its status
            returned instead (see corplib.run_bgjob).
        """
        import operator
        def parse_fcrit(fcrit):
            """Split a criterion into its attributes and positions."""
            attrs, marks, ranges = [], [], []
            for i, item in enumerate(fcrit.split()):
                if i % 2 == 0: attrs.append(item)
                if i % 2 == 1: ranges.append(item)
            return attrs, ranges
        if self._wordlist_max_size:
            if not self.fmaxitems:
                self.fmaxitems = self._wordlist_max_size
            else:
                self.fmaxitems = min(self.fmaxitems, self._wordlist_max_size)
        elif not self.fmaxitems:
            self.fmaxitems = 10000000
        corp = self._corp()
        csize = corp.search_size()
        if self.concordance_query: self.process_concordance_query()
        conc = self.call_function (conclib.get_conc, (corp, self.samplesize), asyn=0)
        if not self.hitlen:
            kwcls = self.call_function(conclib.kwicpage, (conc,))['Lines']
            if len(kwcls):
                self.hitlen = max([line['hitlen'] for line in kwcls])

        # For freqml computed on multiple attributes this is not appicable
        for cr in fcrit:
            attr = cr.split()[0].split('/')[0]
            if not '.' in attr:
                continue
            missing_norms = not corplib.are_subcorp_stats_compiled(corp, attr,
                                                                   'token:l')
            if missing_norms:
                subcpath = getattr(self._corp(), 'spath', '')
                return corplib.compute_norms(self._corp(), self._user,
                                  attr.split('.')[0], subcpath, self.get_url())
        result = {'fcrit': self.urlencode ([('fcrit', self.rec_recode(cr))
                                            for cr in fcrit]),
                  'FCrit': [{'fcrit': cr} for cr in fcrit],
                  'Blocks': [conc.xfreq_dist (cr, flimit, freq_sort, ml,
                             self.ftt_include_empty, self.wlmaxfreq) for cr in fcrit],
                  'paging': 0,
                  'concsize':conc.size(),
                  'fullsize':conc.fullsize(),
                  'Desc': self.desc(conc),
                  'numofcolls': conc.numofcolls(),
                  'hitlen': self.hitlen,
                  'wllimit': self._wordlist_max_size }
        if not result['Blocks'][0]:
            result['Blocks'] = []
            return result
        if len(result['Blocks']) == 1 and self.group:
            result['Blocks'][0]['Items'] = group_freqs_result(
                                                    result['Blocks'][0]['Items'])
        if len(result['Blocks']) == 1 and not self.examples: # paging
            fstart = (self.fpage - 1) * self.fmaxitems
            self.fmaxitems = self.fmaxitems * self.fpage + 1
            result['paging'] = 1
            if len(result['Blocks'][0]['Items']) < self.fmaxitems:
                result['lastpage'] = 1
            else:
                result['lastpage'] = 0
            result['Blocks'][0]['Items'] = \
               result['Blocks'][0]['Items'][fstart:self.fmaxitems-1]
        for b in result['Blocks']:
            if self._wordlist_max_size and (self._wordlist_max_size
                                                 < len(b['Items'])):
                b['Items'] = b['Items'][:self._wordlist_max_size]
                result['lastpage'] = 1
                b['note'] = 'You are allowed to see only %s items.' \
                               % self._wordlist_max_size
            for item in b['Items']:
                item['pfilter'], item['nfilter'] = '', ''
                item['pfilter_list'] = []
                item['poc'] = (item.get('frq', 0) / float(conc.size())) * 100  # 10M restriction: conc.size() instead of conc.fullsize()
                item['fpm'] = (item.get('frq', 0) / float(csize)) * 1000000
                if conc.size() < conc.fullsize():  # 10M restriction: fpm value does not correspond to reality use "poc" instead
                    item['fpm'] = 0

        ## generating positive and negative filter references
        for b_index, block in enumerate(result['Blocks']):
            curr_fcrit = fcrit[b_index]
            attrs, ranges = parse_fcrit(curr_fcrit)
            for level, (attr, range) in enumerate(zip(attrs, ranges)):
                begin = range.split('~')[0]
                if '~' in range: end = range.split('~')[1]
                else: end = begin
                attr = attr.split("/")
                if len(attr) > 1 and "i" in attr[1]: icase = '(?i)'
                else: icase = ''
                attr = attr[0]
                for ii, item in enumerate(block['Items']):
                    if not item['frq']: continue
                    if not '.' in attr:
                        if attr in corp.get_conf('ATTRLIST').split(','):
                            wwords = item['Word'][level]['n'].split('  ') # two spaces
                            fquery = '%s %s 0 ' % (begin, end)
                            fquery += ''.join(['[%s="%s%s"]'
                                % (attr, icase, escape(w)) for w in wwords ])
                        else: # structure number
                            if '#' in item['Word'][0]['n']:
                                fquery = '0 0<0 1 [] within <%s #%s/>' % \
                                      (attr, item['Word'][0]['n'].split('#')[1])
                            else:
                                fquery = '0 0<0 1 [] !within <%s/>' % attr
                    else: # text types
                        structname, attrname = attr.split('.')
                        if corp.get_conf(structname + '.NESTED'):
                            block['unprecise'] = True
                        fquery = '0 0<0 1 [] within <%s %s="%s" />' \
                                 % (structname, attrname,
                                    escape(item['Word'][level]['n']))
                    if not item['frq']: continue
                    efquery = self.urlencode(fquery)
                    item['pfilter'] += ';q=p%s' % efquery
                    item['pfilter_list'].append('p%s' % fquery)
                    if len(attrs) == 1 and item['frq'] <= conc.size():
                        item['nfilter'] += ';q=n%s' % efquery
        # adding no error, no correction (originally for CUP)
        errs, corrs, err_block, corr_block = 0, 0, -1, -1
        for b_index, block in enumerate(result['Blocks']):
           curr_fcrit = fcrit[b_index]
           if curr_fcrit.split()[0] == 'err.type':
               err_block = b_index
               for item in block['Items']: errs += item['frq']
           elif curr_fcrit.split()[0] == 'corr.type':
               corr_block = b_index
               for item in block['Items']: corrs += item['frq']
        freq = conc.size() - errs - corrs
        if freq > 0 and err_block > -1 and corr_block > -1:
            pfilter = ';q=p0 0<0 1 ([] within ! <err/>) within ! <corr/>'
            cc = self.call_function(conclib.get_conc, (corp,),
                                    q=self.q + [pfilter[3:]])
            freq = cc.size()
            err_nfilter, corr_nfilter = '', ''
            if freq != conc.size():
                err_nfilter = ';q=p0 0<0 1 ([] within <err/>) within ! <corr/>'
                corr_nfilter = ';q=p0 0<0 1 ([] within! <err/>) within <corr/>'
            result['Blocks'][err_block]['Items'].append(
                              {'Word': [{'n': 'no error' }], 'frq': freq,
                               'pfilter': pfilter, 'nfilter': err_nfilter,
                               'norel': 1} )
            result['Blocks'][corr_block]['Items'].append(
                         {'Word': [{'n': 'no correction' }], 'frq': freq,
                          'pfilter': pfilter, 'nfilter': corr_nfilter,
                          'norel': 1} )
        if self.format != 'json':
            result['ref_list'] = self.get_ref_list()
        return result

    def freqdist(self, wordlist = [], diaattr='word', ctx='0', threshold=0):
        """Yield frequencies per period of words or of a concordance.

        API endpoint for server-sent events: it is a generator, and the
        dispatcher streams each yielded dict as one event (request
        parameter sse), followed by {"finish": 1}. The periods are the
        values of diaattr, usually a structure attribute such as a year;
        their sizes are the token counts of the values (token:l
        statistics). Periods smaller than threshold times the average
        period size are reported separately.

        Args:
            wordlist: words to look up as values of wlattr; one result
                per word.
            diaattr: attribute holding the period.
            ctx: position of diaattr relative to the hit (see
                onelevelcrit).
            threshold: fraction of the average period size below which a
                period goes to removed_freqdist.

        Request attributes:
            wlattr: attribute for the words of wordlist.
            concordance_query: used instead of wordlist if that is empty
                (with q, see freqs); one result for the concordance.
            freq_sort: passed to freqs.

        Yields:
            Dicts with the word under the key wlattr (or the
            concordance_query under 'q'), freqdist and removed_freqdist
            (period value: {'frq', 'rel_frq' (per million tokens of the
            period), 'period_size'}), average_norm (average period size),
            norm_limit (the size threshold), k (factor by which
            frequencies were scaled up because the concordance was cut at
            samplesize; 1 for words) and random (1 if so). On failure a
            dict with error 1 and error_msg instead. If the token:l
            statistics of diaattr are missing, a background job computing
            them is started and nothing is yielded.
        """
        from butils import escape_nonwild

        def threshold_filter(period_freqs, period_sizes, size_limit):
            """Split per-period frequencies by period size.

            Returns two dicts (kept, removed) mapping every period in
            period_sizes to its entry from period_freqs (zero
            frequencies if none); periods smaller than size_limit go to
            removed. Takes the entries out of period_freqs.
            """
            result_items = {}
            removed_items = {}
            for period_name, period_size in period_sizes.items():
                if period_freqs.get(period_name):
                    if period_size < size_limit:
                        removed_items[period_name] = period_freqs.pop(period_name)
                    else:
                        result_items[period_name] = period_freqs.pop(period_name)
                else:
                    if period_size < size_limit:
                        removed_items[period_name] = {'frq': 0, 'rel_frq': 0, 'period_size': period_size}
                    else:
                        result_items[period_name] = {'frq': 0, 'rel_frq': 0, 'period_size': period_size}
            return result_items, removed_items

        def conc_pfrq(fcrit, diaattr, item, wlattr, period_sizes, size_limit, average_size):
            """Return the per-period result for the concordance (freqs)."""
            # Word per period frequencies
            try:
                freqs = self.freqs([fcrit], 0, self.freq_sort, '.' not in diaattr)

                # adjusment for concordances exeeding 10M hits
                k = 1
                if freqs['fullsize'] > freqs['concsize']:
                    k = freqs['fullsize'] / freqs['concsize']

                conc_freqs = {}
                for i in freqs['Blocks'][0]['Items']:
                    conc_freqs[i['Word'][0]['n']] = {'frq': round(i['frq'] * k, 0), 'rel_frq': i['reltt'] * k,
                                                   'period_size': period_sizes.get(i['Word'][0]['n'], 0)}

                # filter according to the threshold
                result_items, removed_items = threshold_filter(conc_freqs, period_sizes, size_limit)

                return {wlattr: item, 'freqdist': result_items, 'removed_freqdist': removed_items,
                        'average_norm': average_size, 'norm_limit': size_limit, 'k': k,
                        'random': 1 if freqs['concsize'] < freqs['fullsize'] else 0}
            except:
                return {wlattr: item, 'error': 1, 'error_msg': f'Error in the query: {self.concordance_query}'}

        def wl_pfrq(fcrit, item, wlattr, period_sizes, size_limit, average_size):
            """Return the per-period result for word item of self.wlattr."""
            # Word per period frequencies
            try:
                rs = self._corp().eval_query('[%s="%s"]' % (self.wlattr, escape_nonwild(item)))
                words = manatee.StrVector()
                freqs = manatee.NumVector()
                norms = manatee.NumVector()
                self._corp().freq_dist(rs, fcrit, 0, words, freqs, norms)

                wl_freqs = {}
                for w,f,nf in zip (words, freqs, norms):
                    if nf > 0:
                        reltt = float(f)/float(nf) * 1000000
                        wl_freqs[w] = {'frq': f, 'rel_frq': reltt, 'period_size': period_sizes.get(w, 0)}
                    else:
                        wl_freqs[w] = {'frq': f, 'rel_frq': 0, 'period_size': period_sizes.get(w, 0)}

                # filter according to the threshold
                result_items, removed_items = threshold_filter(wl_freqs, period_sizes, size_limit)

                return {wlattr: item, 'freqdist': result_items, 'removed_freqdist': removed_items, 'k':1,
                        'average_norm': average_size, 'norm_limit': size_limit, 'random': 0}
            except:
                return {wlattr: item, 'error': 1, 'error_msg': f'Error in the query: [{self.wlattr}="{escape_nonwild(item)}"]'}

        period_sizes = {}
        exclude_period_names = ['===NONE===', '']

        # ========================================
        # get all possible diachronic values
        # ========================================
        sc = self._corp()
        wl = sc.get_attr(diaattr)
        try:
            sortfreq = wl.get_stat('token:l')
        except corplib.manatee.FileAccessError:
            bgjob = corplib.compute_freqfile (self._user, sc, diaattr, 'token:l', self.get_url())
            if bgjob: return bgjob_info(bgjob)

        for sid in range(wl.id_range()):
            name = wl.id2str(sid)
            if name not in exclude_period_names:
                period_sizes[name] = sortfreq.freq(sid)

        # ========================================
        # build results
        # ========================================
        average_size = sum(period_sizes.values()) / len(period_sizes.keys())
        size_limit = average_size * float(threshold)
        self.fmaxitems = wl.id_range()
        fcrit = ' '.join([onelevelcrit('', diaattr, ctx, 1,'rc', '', 'e')])

        if not wordlist and self.concordance_query:
            yield conc_pfrq(fcrit, diaattr, self.concordance_query, 'q', period_sizes, size_limit, average_size)

        elif wordlist:
            for item in wordlist:
                yield wl_pfrq(fcrit, item, self.wlattr, period_sizes, size_limit, average_size)
        else:
            yield {'error': 1, 'error_msg': f'Need to specify wordlist or concordance_query in the request.'}

    def freqml (self, flimit=0, freqlevel=1,
                ml1attr='word', ml1pos=1, ml1icase='', ml1fcode='rc',
                ml2attr='word', ml2pos=1, ml2icase='', ml2fcode='rc',
                ml3attr='word', ml3pos=1, ml3icase='', ml3fcode='rc',
                ml4attr='word', ml4pos=1, ml4icase='', ml4fcode='rc',
                ml5attr='word', ml5pos=1, ml5icase='', ml5fcode='rc',
                ml6attr='word', ml6pos=1, ml6icase='', ml6fcode='rc',
                ml1ctx='0', ml2ctx='0', ml3ctx='0', ml4ctx='0', ml5ctx='0',
                ml6ctx='0', ml1bwarde=1, ml2bwarde=1, ml3bwarde=1,
                ml4bwarde=1, ml5bwarde=1, ml6bwarde=1):
        """Compute a multilevel frequency distribution. API endpoint.

        Builds one frequency criterion with freqlevel levels from the
        arguments ml<N>... (N from 1 to 6) and returns freqs for it.

        Args:
            flimit: minimum frequency of a listed item.
            freqlevel: number of levels (1 to 6).
            ml<N>attr: attribute of level N.
            ml<N>ctx: position of level N relative to the hit, e.g.
                '0~0>0' (the whole hit) or '-1<0'; if empty, it is built
                from ml<N>pos and ml<N>fcode (see onelevelcrit).
            ml<N>icase: 'i' to ignore case.
            ml<N>bwarde: 1 adds the flag e (see onelevelcrit), other
                values omit it.

        Request attributes:
            freq_sort and the request attributes of freqs.

        Returns:
            The dict of freqs plus ml: true if ml1attr is a positional
            attribute, in which case no relative values are computed.
        """
        l = locals()
        fcrit = ' '.join([onelevelcrit ('', l['ml%dattr'%i], l['ml%dctx'%i], l['ml%dpos'%i],
                                        l['ml%dfcode'%i], l['ml%dicase'%i],
                                        'e' if l['ml%dbwarde'%i] == 1 else '') for i in range(1, freqlevel+1)])
        ml = '.' not in ml1attr
        result = self.freqs([fcrit], flimit, self.freq_sort, ml)
        result['ml'] = ml
        return result

    def freqtt (self, flimit=0, fttattr=[]):
        """Compute the frequencies of the hits by text type. API endpoint.

        Args:
            flimit: minimum frequency of a listed item.
            fttattr: structure attributes (struct.attr), one result block
                each (criterion '<attr> 0'); ConcError if empty.

        Request attributes:
            The request attributes of freqs.

        Returns:
            The dict of freqs.
        """
        if not fttattr:
            raise ConcError('No text type selected')
        return self.freqs (['%s 0' % a for a in fttattr], flimit)

    # collocation options (collx)
    cattr = 'word'
    csortfn = 'd'
    cbgrfns = 'mtd'
    cfromw = -5
    ctow = 5
    cminfreq = 5
    cminbgr = 3
    cmaxitems = 50
    def collx (self, cattr='', csortfn='d', cbgrfns=['t','m', 'd'], usesubcorp=''):
        """List the collocations of the concordance hits. API endpoint.

        Counts the values of cattr in the window from cfromw to ctow
        around the hits of q (computed synchronously) and scores them
        with association measures (PyConc.collocs).

        Args:
            cattr: attribute of the collocation candidates (the instance
                attribute, default 'word', is used for the counting).
            csortfn: code of the statistic to sort by (see cbgrfns).
            cbgrfns: codes of the statistics to compute: t T-score, m MI,
                3 MI3, l log likelihood, s minimum sensitivity, p
                MI.log_f, r relative frequency, f absolute frequency, d
                logDice.
            usesubcorp: subcorpus; if its frequency statistics for cattr
                are missing, a job computing them is started.

        Request attributes:
            q, concordance_query: the concordance (see freqs).
            cfromw, ctow: window, token offsets relative to the hit.
            cminfreq: minimum frequency of a candidate in the corpus.
            cminbgr: minimum co-occurrence count.
            cmaxitems, collpage: items per page and page number;
                cmaxitems is at most _wordlist_max_size if that is set.
            wlnums: frequency type of the statistics job.

        Returns:
            Dict with Head (column heads: '', co-occurrence count,
            candidate count, one per statistic), Items (str, freq
            (co-occurrence count), coll_freq (candidate frequency), Stats
            (list of {'n': code, 's': value as string}), pfilter and
            nfilter ('q=' and the URL-encoded P or N filter operation for
            the candidate in the window)), lastpage, wllimit, note (if cut
            at _wordlist_max_size), concsize and Desc. While a statistics
            job runs: its status (see bgjob_info) plus new_maxitems.
        """
        corp = self._corp()
        if usesubcorp and not corplib.are_subcorp_stats_compiled (corp, cattr):
            out = corplib.compute_freqfile (self._user, corp, cattr,
                                            self.wlnums, self.get_url())
            if out:
                return { 'processing': out["progress"] == '100' and '99' \
                                       or out["progress"],
                         'bgjob_notification': out['notifyme'] and 'checked' or '',
                         'jobid': out["jobid"], 'esttime': out["esttime"],
                         'new_maxitems': self.wlmaxitems, 'desc': out["desc"]}
        if self._wordlist_max_size:
            if not self.cmaxitems:
                self.cmaxitems = self._wordlist_max_size
            else:
                self.cmaxitems = min(self.cmaxitems, self._wordlist_max_size)
        elif not self.cmaxitems:
            self.cmaxitems = 10000000
        collstart = (self.collpage - 1) * self.cmaxitems
        self.cmaxitems = self.cmaxitems * self.collpage + 1
        self.cbgrfns = ''.join (cbgrfns)
        if not csortfn and cbgrfns:
            self.csortfn = cbgrfns[0]
        if self.concordance_query: self.process_concordance_query()
        conc = self.call_function (conclib.get_conc, (self._corp(),), asyn=0)
        result = self.call_function (conc.collocs, ())
        if len(result['Items']) < self.cmaxitems:
            result['lastpage'] = 1
        else:
            result['lastpage'] = 0;
            result['Items'] = result['Items'][:-1]
        result['wllimit'] = self._wordlist_max_size
        if result['wllimit'] and (result['wllimit'] < len(result['Items'])):
                result['Items'] = result['Items'][:self._wordlist_max_size]
                result['lastpage'] = 1
                result['note'] = 'You are allowed to see only %s items.' \
                                 % self._wordlist_max_size
        result['Items'] = result['Items'][collstart:]
        for item in result['Items']:
            item["pfilter"] = 'q=' + self.urlencode(item["pfilter"])
            item["nfilter"] = 'q=' + self.urlencode(item["nfilter"])
        result['concsize'] = conc.size()
        result['Desc'] = self.desc(conc)
        return result

    def structctx (self, pos=0, struct='doc'):
        """Return the structure around a position as context. API endpoint.

        Like widectx, with the context extending to the beginning and end
        of the structure that contains pos (as far as MAXDETAIL allows).

        Args:
            pos: token position.
            struct: name of the structure.

        Returns:
            The dict of widectx plus no_display_links (True).
        """
        s = self._corp().get_struct(struct)
        struct_id = s.num_at_pos(pos)
        beg, end = s.beg(struct_id), s.end(struct_id)
        self.detail_left_ctx = pos - beg
        self.detail_right_ctx = end - pos - 1
        result = self.widectx(pos)
        result ['no_display_links'] = True
        return result

    def widectx (self, pos=0):
        """Return a hit in a wider context. API endpoint.

        Args:
            pos: token position where the hit starts.

        Request attributes (passed to conclib.get_detail_context):
            hitlen: length of the hit in tokens (the class default is 0,
                which gives an empty KWIC).
            detail_left_ctx, detail_right_ctx: context sizes in tokens
                (default 40), at most MAXDETAIL of the corpus.
            detail_ctx_incr: increase of the context for the links
                (default 60).
            addattrs: further attributes to show besides word.
            structs: structures whose tags are shown.

        Returns:
            Dict with content (list of {'str', 'class'} segments of left
            context, hit (class 'coll' if it has no other class) and right
            context), leftlink and rightlink (URL parameters for a context
            widened to the left or right), wrapdetail, pos, maxcontext
            (MAXDETAIL, 0 if not set), and righttoleft and deletewrap where
            they apply.
        """
        return self.call_function (conclib.get_detail_context, (self._corp(),
                                                                pos))

    def fullref (self, pos=0):
        """Return the full reference of a token position. API endpoint.

        Args:
            pos: token position.

        Returns:
            Dict with Refs (list of {'name' (label), 'id', 'val'} for the
            structure attributes in FULLREF, preceded by the token number
            and the document number unless FULLREF contains them) and one
            key per FULLREF entry with '.' replaced by '_' (e.g.
            doc_file) holding its value.
        """
        return self.call_function (conclib.get_full_ref, (self._corp(), pos))

    def freq_distrib(self, fcrit='', flimit=0, res=100, ampl=101, format='', normalize=1):
        """Return the distribution of the hits over the corpus. API endpoint.

        Data for a graph of where the hits occur: the corpus is divided
        into res equal parts by token position, and the hits of the
        concordance (q after concordance_query, computed synchronously)
        are counted per part. fcrit is stored in self.fcrit; flimit and
        format do not affect the result.

        Args:
            res: number of parts.
            ampl: with normalize, counts are scaled to 0 .. ampl-1.
            normalize: scale the counts (see ampl).

        Returns:
            Dict with granularity (res) and dots, one dict per part: frq
            (count, possibly scaled), pos (index of the part / res), beg
            (position of its first hit, -1 if none) and end (for a
            non-empty part the position before the first hit of the next
            non-empty part, or the end of the last concordance line; 0 for
            an empty part).

        Raises:
            RuntimeError: the concordance is empty.
        """
        self.process_concordance_query()
        self.fcrit = fcrit
        conc = self.call_function(conclib.get_conc, (self._corp(),), asyn=0)
        if not conc.size():
            raise RuntimeError('Concordance is empty.')
        values = conclib.manatee.IntVector([0]*res)
        begs = conclib.manatee.IntVector([0]*res)
        conc.distribution(values, begs, ampl, normalize)
        begs2 = [j and conc.beg_at(i) or -1 for i, j in zip(begs, values)]
        ends = [0]*res
        i, j = 0, 1
        while j < res:
            if values[i]:
                if values[j]:
                    ends[i] = begs2[j]-1
                    j += 1
                    i = j-1
                else:
                    j += 1
            else:
                j += 1
                i += 1
        ends[i] = conc.end_at(conc.size()-1)
        return {
                'dots': [{
                    'frq': v[0],
                    'pos': i/float(len(values)),
                    'beg': int(v[1]),
                    'end': int(v[2]),
                    } for i, v in enumerate(zip(values, begs2, ends))],
                'granularity': res
        }

    def clear_cache (self, corpname=''):
        """Delete the cached concordances of a corpus. API endpoint.

        Removes the directory <_cache_dir>/<corpname>. If wssensesurl is
        set, also sends DELETE <wssensesurl>/cmaps/.

        Args:
            corpname: the corpus; the request's corpname if empty. Names
                containing '..' are refused.

        Returns:
            Dict with message ('Cache cleared: <corpname>'), or error.
        """
        import shutil, urllib
        if not corpname: corpname = self.corpname
        cache_path = '%s/%s' % (self._cache_dir, corpname)
        if '..' in corpname or len(cache_path.strip('/')) == 0:
            return {'error': 'This action is not allowed.'}
        shutil.rmtree(cache_path, ignore_errors=True)
        if self.wssensesurl:
            r = urllib.request.Request(self.wssensesurl + '/cmaps/', method='DELETE')
            urllib.request.urlopen(r)
        return {'message': 'Cache cleared: %s' % corpname}

    # word list options; size limits of results (0: unlimited)
    wlminfreq = 5
    wlmaxfreq = 0
    wlmaxitems = 100
    wlwords = []
    blacklist = []
    _wordlist_max_size = 0
    _keyword_max_size = 100
    _trends_max_size = 1000

    def get_wl_words(self, attrnames=('wlfile', 'wlcache')):
        """Return a list of words given in the request, one per line.

        If the attribute named attrnames[0] (default wlfile) holds text,
        it is saved in _cache_dir as <md5>.wordlist and its lines are
        used. If the attribute named attrnames[1] (default wlcache) holds
        the name of such a file, its lines are read instead.
        ('wlblacklist', 'blcache') reads the list of excluded words.

        Returns:
            Tuple (list of stripped lines, base name of the cache file or
            '').
        """
            # gets arbitrary list of words for wordlist
        wlfile = getattr(self, attrnames[0], '')
        wlcache = getattr(self, attrnames[1], '')
        filename = wlcache; wlwords = []
        if wlfile: # save a cache file
            try:
                from hashlib import md5
            except ImportError:
                from md5 import new as md5
            filename = os.path.join(self._cache_dir,
                                    md5(wlfile.encode()).hexdigest() + '.wordlist')
            if not os.path.isdir(self._cache_dir): os.makedirs (self._cache_dir)
            cache_file = open(filename, 'w')
            cache_file.write(wlfile)
            cache_file.close()
            wlwords = [w.strip() for w in wlfile.splitlines()]
        if wlcache: # read from a cache file
            filename = os.path.join(self._cache_dir, wlcache)
            cache_file = open(filename)
            wlwords = [w.strip()
                       for w in cache_file.read().splitlines()]
            cache_file.close()
        return wlwords, os.path.basename(filename)


    # word list and n-gram options; n-grams have ngrams_n to ngrams_max_n
    # tokens
    include_nonwords = 0
    usengrams = 0
    ngrams_n = 2
    ngrams_max_n = 2
    nest_ngrams = 0
    wltype = 'simple'
    wlnums = 'frq'
    complement_subc = 0
    max_keywords = 100

    def check_wl_compatibility (self, wltype, ref_subcorp):
        """Reject word list options that cannot be combined.

        Args:
            wltype: 'simple' or 'multilevel' output.
            ref_subcorp: reference subcorpus; '== the rest of the corpus
                ==' stands for the complement of the current subcorpus.

        Request attributes:
            usengrams, wlattr, wlnums.

        Raises:
            ConcError: n-grams or the rest of the corpus are combined with
                multilevel output or a structure attribute, n-grams with
                the rest of the corpus, or a structure attribute (text
                type) with multilevel output or ARF.
        """
        if self.usengrams or ref_subcorp == '== the rest of the corpus ==':
            if wltype == 'multilevel':
                raise ConcError('N-grams are not compatible with changing '
                                  'output attribute(s)')
            if '.' in self.wlattr:
                raise ConcError('N-grams and "rest of corpus" can use only '
                                  'positional attributes')
        if self.usengrams and ref_subcorp == '== the rest of the corpus ==':
            raise ConcError(_('N-grams and "rest of corpus" cannot be used'
                              'together'))
        if '.' in self.wlattr:
            if wltype != 'simple':
                raise ConcError('Text types are limited to simple output')
            if self.wlnums == 'arf':
                raise ConcError('ARF cannot be used with text types')

    def do_nest_ngrams(self, items, frqtype, itemkey='str'): # items must be sorted by freq
        """Link n-grams with the shorter n-grams they contain.

        Every item gets the keys children and nested. Its children are the
        (n-1)-grams before it in items that it contains; they are marked
        nested. It also becomes a child, and is marked nested, of every
        (n+1)-gram before it with the same frequency that contains it.
        The items are modified in place.

        Args:
            items: n-gram items (tokens separated by tabs), sorted by
                frqtype, highest first.
            frqtype: key of the frequency, e.g. 'frq' or 'frq1'.
            itemkey: key of the n-gram string.

        Returns:
            The 2- to 6-grams, sorted by frqtype (highest first) if wlsort
            is 'frq', else by the n-gram string.
        """
        from operator import itemgetter
        ngrams = [[], [], [], [], [], [], [], []]
             # (0-), (1-), 2-, 3-, 4-, 5-, 6-, (7-)grams
        for item in items:
            n = item[itemkey].count('\t') + 1
            item[itemkey] = '\t' + item[itemkey] + '\t'
            item['children'] = []
            item['nested'] = False
            for ng in reversed(ngrams[n+1]): # find superior n+1-gram
                if ng[frqtype] > item[frqtype]:
                    break
                if item[itemkey] in ng[itemkey]: # ng['freq'] == item['freq']
                    item['nested'] = True
                    ng['children'].append(item)
            for ng in ngrams[n-1]: # find subordinate (n-1)-grams
                if ng[itemkey] in item[itemkey]:
                    item['children'].append(ng)
                    ng['nested'] = True
            ngrams[n].append(item)
        result = ngrams[2]+ngrams[3]+ngrams[4]+ngrams[5]+ngrams[6]
        if self.wlsort == 'frq': result.sort(key=itemgetter(frqtype), reverse=True)
        else: result.sort(key=itemgetter(itemkey))
        for item in result:
            item[itemkey] = item[itemkey][1:-1]
        return result


    def wordlist (self, wlpat='.*', wltype='simple', corpname='', usesubcorp='',
                  ref_corpname='', ref_usesubcorp='', wlpage=1, relfreq=1,
                  hierarchical_top_only=0, reldocf=1):
        """Return a page of the word list of an attribute. API endpoint.

        Lists the values of wlattr (a positional attribute, a structure
        attribute or, with usengrams, n-grams of a positional attribute)
        that match wlpat, with their frequencies. Missing data (FSA index,
        n-grams, frequency files) is computed by a background job, whose
        status is returned instead. The corpus is the request's corpus
        (see _corp); the arguments corpname, usesubcorp and ref_corpname
        have no effect.

        Args:
            wlpat: regular expression the whole value must match; a
                leading one-letter inline flag such as '(?i)' is kept, and
                a space matches any whitespace.
            wltype: 'simple' or 'multilevel'; only checked for
                compatibility (check_wl_compatibility).
            ref_usesubcorp: only checked for compatibility.
            wlpage: page number.
            relfreq: add relfreq (per million tokens) if frq is listed.
            hierarchical_top_only: for a HIERARCHICAL structure attribute,
                list only the top-level values.
            reldocf: add reldocf (percent of documents) if docf is listed.

        Request attributes:
            wlattr: the attribute; with wlicase the lower-case variant
                (lc, <attr>_lc) is used if it exists, else the pattern
                ignores case.
            wlsort: frequency type to sort and filter by ('frq', 'docf',
                'arf', ...).
            wlnums: comma-separated further frequency types to list.
            wlminfreq, wlmaxfreq: frequency range (wlmaxfreq 0: no
                maximum).
            wlmaxitems: items per page; at most _wordlist_max_size if
                that is set.
            wlfile or wlcache, wlblacklist or blcache: words to include
                or exclude (see get_wl_words).
            include_nonwords: unless set, values matching NONWORDRE are
                left out.
            usengrams, ngrams_n, ngrams_max_n, nest_ngrams: n-gram lists
                of ngrams_n to ngrams_max_n tokens, nested with
                do_nest_ngrams if nest_ngrams is set.
            wlusesubcorp: if set, copied to usesubcorp (after the corpus
                for the list has been opened).

        Returns:
            Dict with Items (one dict per value: str, one key per
            frequency type, relfreq and reldocf where added, children and
            nested for nested n-grams), total (number of matching values),
            totalfrq (their total frequency), lastpage, new_maxitems,
            wllimit, wlattr_label, frtp (description of wlsort), and where
            they apply note, wlcache, blcache, nested and
            show_hierarchical_switch.
        """
        sc = self._corp()
        regex_inline_flags = ""
        if self.wlicase and not self.wlattr.endswith("_lc") and self.wlattr != "lc":
            attrlist = sc.get_conf('ATTRLIST').split(',')
            if self.wlattr == "word" and "lc" in attrlist:
                self.wlattr = "lc"
            elif self.wlattr + '_lc' in attrlist:
                self.wlattr += '_lc'
            else:
                regex_inline_flags += "i"
        if self.wlusesubcorp: usesubcorp = self.usesubcorp = self.wlusesubcorp
        if wlpat and wlpat != '.*':
            m = re.match(r'(\(\?[a-zA-Z]\))?(.*)', wlpat)
            if m.group(1):
                regex_inline_flags += m.group(1)[1:-1]
            wlpat = '^%s$' % re.sub(' ', r'\\s+', m.group(2))
        self.check_wl_compatibility(wltype, ref_usesubcorp)
        result= { 'new_maxitems': self.wlmaxitems,
                  'wllimit': self._wordlist_max_size }
        wlstart = (wlpage - 1) * self.wlmaxitems
        self.wlmaxitems =  self.wlmaxitems * wlpage + 1 # +1 = end detection
        if self._wordlist_max_size and (self._wordlist_max_size < self.wlmaxitems):
            self.wlmaxitems = self._wordlist_max_size + 1
            result['lastpage'] = 1
            result['note'] = 'You are allowed to see only %s items.' \
                               % self._wordlist_max_size
        self.wlwords, self.wlcache = self.get_wl_words()
        self.blacklist, self.blcache = self.get_wl_words(('wlblacklist',
                                                                'blcache'))
        if self.include_nonwords:
            nwre = None
        else:
            nwre = sc.get_conf('NONWORDRE')
        if self.usengrams:
            bgjob = self._ensure_ngrams ((sc, ), self.wlattr)
            if bgjob: return bgjob
            self.wlattr += ".ngr"
            ngr = corplib.manatee.NGram(sc.get_conf('PATH') + self.wlattr,
                                        corplib.get_freqpath(sc, self.wlattr))
            bgjob = self._ensure_fsa ((sc, ), self.wlattr, 'NGRAM')
            if bgjob: return bgjob
            gram = "[^\t]+"
            ngr_re = "\t".join(self.ngrams_n * [gram])

            exclude_re = ''
            for blacklist_item in self.blacklist:
                if self.wlicase:
                    exclude_re += '(?i)(?!^.*\\b%s\\b.*$)(?-i)' % re.sub(' ', '\t', blacklist_item)
                else:
                    exclude_re += '(?!^.*\\b%s\\b.*$)' % re.sub(' ', '\t', blacklist_item)

            self.blacklist = []

            for i in range (self.ngrams_n, self.ngrams_max_n):
                ngr_re += "|" + "\t".join((i+1) * [gram])
            if wlpat and wlpat != '.*':
                wlpat = "(?=%s)%s(%s)" % (wlpat, exclude_re, ngr_re)
            else:
                wlpat = "%s(%s)" % (exclude_re, ngr_re)

            wl = ngr.get_wordlist()
            if nwre:
                nwre = "%s\t.*|.*\t%s\t.*|.*\t%s" % (nwre, nwre, nwre)
            if self.nest_ngrams:
                wlstart = 0
                self.wlmaxitems = max(self.wlmaxitems, self.wlpage*1000)
                if self._wordlist_max_size \
                      and self._wordlist_max_size < self.wlpage * 1000:
                    self.wlmaxitems = self._wordlist_max_size
                result['nested'] = self.nest_ngrams
        else: # plain attribute
            bgjob = self._ensure_fsa((sc, ), self.wlattr, 'ATTR')
            if bgjob: return bgjob
            if "." in self.wlattr:
                struc, strucattr = self.wlattr.split(".")
                struc = sc.get_struct (struc)
                multisep = ''
                if sc.get_conf(self.wlattr + '.MULTIVALUE').startswith(('y', 'Y', '1')):
                    multisep = sc.get_conf(self.wlattr + '.MULTISEP')
                hierarch = sc.get_conf('%s.HIERARCHICAL' % self.wlattr)
                if multisep: # only values without MULTISEP
                    wlpat = ('(?!.*%s)' % re.escape(multisep)) + wlpat
                if hierarch:
                    result['show_hierarchical_switch'] = 1
                    if hierarchical_top_only: # only top-hierarchy values
                        wlpat = ('(?!.*%s)' % re.escape(hierarch)) + wlpat
                wl = struc.get_attr (strucattr)
            else:
                wl = sc.get_attr (self.wlattr)
        if regex_inline_flags:
            wlpat = "(?%s)%s" % (regex_inline_flags, wlpat)
        try:
            sortfreq = wl.get_stat(self.wlsort)
        except corplib.manatee.FileAccessError:
            bgjob = corplib.compute_freqfile (self._user, sc, self.wlattr, self.wlsort, self.get_url())
            if bgjob: return bgjob_info(bgjob)
            sortfreq = wl.get_stat(self.wlsort)


        self.wlnums = self.wlnums and self.wlnums.split(",") or []
        self.wlnums = [f for f in self.wlnums if f != self.wlsort]
        addfreqs = []
        for f in self.wlnums:
            try:
                af = wl.get_stat(f)
            except corplib.manatee.FileAccessError:
                bgjob = corplib.compute_freqfile (self._user, sc, self.wlattr, f, self.get_url())
                if bgjob: return bgjob_info(bgjob)
                af = wl.get_stat(f)
            addfreqs.append(af)

        result_list, cnt, f = corplib.manatee.wordlist (wl, wlpat, addfreqs,
                              sortfreq, self.wlwords, self.blacklist, self.wlminfreq,
                              self.wlmaxfreq, self.wlmaxitems, nwre)
        def split_wlist_item (i):
            """Turn a vertical-tab separated result line into an item.

            The fields are the value and one frequency per type in wlsort
            and wlnums; frq, docf, token:l and norm:l become integers.
            """
            vals = i.split("\v")
            ret = {'str': vals[0]}
            for fi, f in enumerate([self.wlsort] + self.wlnums):
                freq = float(vals[fi + 1])
                if f in ["frq", "docf", "token:l", "norm:l"]:
                    freq = int(freq)
                ret[f] = freq
            return ret
        result_list = list(map(split_wlist_item, result_list))

        if relfreq and (self.wlsort == 'frq' or 'frq' in self.wlnums):
            size = sc.search_size()
            for item in result_list:
                if self.usengrams:
                    item['relfreq'] = round(item['frq'] * 1000000 / min([size, 1000000000]), 5)  # TODO - hack, because of 1 bilion restriction, fix when item['frq'] is computed for whole corpus
                else:
                    item['relfreq'] = round(item['frq'] * 1000000 / size, 5)
        if reldocf and (self.wlsort == 'docf' or 'docf' in self.wlnums):
            size = sc.get_struct(sc.get_conf("DOCSTRUCTURE")).search_size()
            for item in result_list:
                item['reldocf'] = round(item['docf'] * 100 / (size if size >= 1 else 1), 5)
        result['total'] = cnt
        result['totalfrq'] = f
        if self.wlwords: result['wlcache'] = self.wlcache
        if self.blacklist: result['blcache'] = self.blcache
        if self.nest_ngrams:
            result_list = self.do_nest_ngrams(result_list, self.wlsort)
        if len(result_list) < self.wlmaxitems: result['lastpage'] = 1
        else: result['lastpage'] = 0; result_list = result_list[:-1]
        result_list = result_list[wlstart:]
        result['Items'] = result_list
        self.wlmaxitems -= 1
        try:
            result['wlattr_label'] = sc.get_conf(
                                   self.wlattr+'.LABEL') or self.wlattr
        except:
            result['wlattr_label'] = self.wlattr
        result['frtp'] = corplib.get_stat_desc (self.wlsort)
        return result

    # output attributes (levels) of struct_wordlist
    wlstruct_attr1 = ''
    wlstruct_attr2 = ''
    wlstruct_attr3 = ''

    def make_wl_query(self, random=0):
        """Set q to a one-token query for the word list conditions.

        The query requires wlattr to match wlpat (if set), not to match
        NONWORDRE (unless include_nonwords), to equal one of wlwords (if
        any) and none of blacklist: 'q[cond&cond...]', or 'Rq[...]' (a
        random sample) if random is true.
        """
        qparts = []
        if self.wlpat: qparts.append('%s="%s"' % (self.wlattr, self.wlpat))
        if not self.include_nonwords:
            qparts.append('%s!="%s"' % (self.wlattr,
                                        self._corp().get_conf('NONWORDRE')))
        if self.wlwords:
            qq = ['%s=="%s"' % (self.wlattr, w.strip()) for w in self.wlwords]
            qparts.append('(' + '|'.join(qq) + ')')
        for w in self.blacklist:
            qparts.append('%s!=="%s"' % (self.wlattr, w.strip()))
        if random: prefix = 'R'
        else: prefix = ''
        self.q = [prefix + 'q[' + '&'.join(qparts) + ']']

    def struct_wordlist (self, random=0):
        """Return a word list computed as frequencies of a query. API endpoint.

        Builds q with make_wl_query (tokens whose wlattr matches the word
        list conditions) and counts the hits: by fcrit with freqs if fcrit
        is given, otherwise by up to three attributes of the hit
        (wlstruct_attr1 to wlstruct_attr3) with freqml.

        Args:
            random: use a random sample of the hits ('R' prefix).

        Request attributes:
            wlattr, wlpat, include_nonwords, wlfile or wlcache,
                wlblacklist or blcache: the word list conditions (see
                wordlist).
            wlusesubcorp: if set, used as usesubcorp.
            fcrit, flimit, freq_sort: criteria for freqs.
            wlstruct_attr1 to wlstruct_attr3: levels of the multilevel
                list; wlstruct_attr1 is required.
            wlminfreq, wlmaxitems: minimum frequency and items per page
                of the multilevel list.

        Returns:
            The dict of freqs or freqml.

        Raises:
            ConcError: for the multilevel list, if wlattr is a structure
                attribute, wlnums is not 'frq', wlstruct_attr1 is empty,
                or neither wlpat nor a word list is given.
        """
        if self.wlusesubcorp: usesubcorp = self.usesubcorp = self.wlusesubcorp
        if self.fcrit:
            self.wlwords, self.wlcache = self.get_wl_words()
            self.blacklist, self.blcache = self.get_wl_words(('wlblacklist',
                                                                    'blcache'))
            self.make_wl_query(random)
            return self.freqs (self.fcrit, self.flimit, self.freq_sort, 1)

        if '.' in self.wlattr:
            raise ConcError('Text types are limited to Simple output')
        if self.wlnums != 'frq':
            raise ConcError('Multilevel lists are limited to Word counts frequencies')
        level = 3
        self.wlwords, self.wlcache = self.get_wl_words()
        self.blacklist, self.blcache = self.get_wl_words(('wlblacklist',
                                                                    'blcache'))
        if not self.wlstruct_attr1:
            raise ConcError('No output attribute specified')
        if not self.wlstruct_attr3: level = 2
        if not self.wlstruct_attr2: level = 1
        if not self.wlpat and not self.wlwords:
            raise ConcError('You must specify either a regular expression or a file to get the multilevel wordlist')
        self.make_wl_query(random)
        self.flimit = self.wlminfreq
        self.fmaxitems = self.wlmaxitems
        return  self.freqml (flimit=self.wlminfreq, freqlevel=level,
                ml1attr=self.wlstruct_attr1, ml2attr=self.wlstruct_attr2,
                ml3attr=self.wlstruct_attr3)

    subcnorm = 'freq'

    def texttypes_with_norms(self, subcorpattrs='', list_all=False, ret_nums=True):
        """Return the text types of the corpus with sizes. API endpoint.

        Lists the values of the structure attributes used for text type
        selection, with the size of each value (corplib.texttype_values).

        Args:
            subcorpattrs: the structure attributes, ',' between lines and
                '|' between attributes of a line as in SUBCORPATTRS (the
                default, else FULLREF).
            list_all: list the values even of attributes with more than
                MAXLISTSIZE values, which otherwise get textboxlength
                instead of Values.
            ret_nums: add the sizes (xcnt) and Normslist.

        Request attributes:
            subcnorm: size measure: 'freq' (number of structures with the
                value), 'tokens' (their tokens), or a norm name (see
                get_normslist), for which the attribute's stored norms
                (PosAttr.norm) are used. If the structure has no
                attribute of that name, 'freq' is used and self.error set.
            hidenone: leave out empty values and '===NONE==='.

        Returns:
            Dict with Blocks (one {'Line': [...]} per line of
            subcorpattrs, each a list of dicts for its attributes: name,
            label, attr_doc, attr_doc_label, and Values (list of {'v',
            'xcnt'}; a nested dict without sizes for a HIERARCHICAL
            attribute) or textboxlength) and Normslist (see
            get_normslist, [] without ret_nums). For a corpus without a
            sizes file: {'Normlist': [], 'Blocks': []}.
        """
        corp = self._corp()
        if not os.path.exists(os.path.join(corp.get_conf('PATH'), 'sizes')):
            # corpus not compiled
            return {'Normlist': [], 'Blocks': []}
        if not subcorpattrs:
            subcorpattrs = corp.get_conf ('SUBCORPATTRS') \
                               or corp.get_conf ('FULLREF')
        if not subcorpattrs or subcorpattrs == '#':
            return {'Normslist': [], 'Blocks': []}
        tt = corplib.texttype_values(corp, subcorpattrs, list_all, self.hidenone)
        if not ret_nums: return {'Blocks': tt, 'Normslist': []}
        basestructname = subcorpattrs.split('.')[0]
        struct = corp.get_struct (basestructname)
        normvals = {}
        if self.subcnorm not in ('freq', 'tokens'):
            try:
                nas = struct.get_attr (self.subcnorm).pos2str
            except conclib.manatee.AttrNotFound as e:
                self.error = str(e)
                self.subcnorm = 'freq'
        # TODO: do we need norms here in Bonito4?
        for item in tt:
            for col in item['Line']:
                if 'textboxlength' in col: continue
                if not col['name'].startswith(basestructname + '.'): # new structure
                    basestructname = col['name'].split('.')[0]
                    struct = corp.get_struct (basestructname)
                    normvals = {}
                    if self.subcnorm not in ('freq', 'tokens'):
                        try:
                            nas = struct.get_attr (self.subcnorm).pos2str
                        except conclib.manatee.AttrNotFound as e:
                            self.error = str(e)
                            self.subcnorm = 'freq'
                attr = struct.get_attr(col['name'].split('.')[-1])
                p2i = attr.pos2id
                xcnt_dict = dict([(i, 0) for i in range(attr.id_range())])
                if self.subcnorm == 'freq':
                    for vid in range(attr.id_range()):
                        xcnt_dict[vid] = attr.freq(vid)
                elif self.subcnorm == 'tokens':
                    for sid in range(struct.size()):
                        vid = p2i(sid)
                        xcnt_dict[vid] += struct.end(sid) - struct.beg(sid)
                else:
                    for vid in range(attr.id_range()):
                        xcnt_dict[vid] = attr.norm(vid)
                if not col.get('hierarchical', ''):
                    for val in col['Values']:
                        val['xcnt'] = xcnt_dict.get(attr.str2id(str(val['v'])), 0)
        return {'Blocks': tt, 'Normslist': self.get_normslist(basestructname)}

    def get_normslist(self, structname):
        """Return the size measures available for text types of structname.

        Returns:
            List of {'n': name, 'label'}: 'freq' (document counts) and
            'tokens', followed by the norms in DOCNORMS (labels from
            <structname>.<norm>.LABEL) or, without DOCNORMS, 'wordcount'
            if the corpus has the attribute <structname>.wordcount.
        """
        corp = self._corp()
        normsliststr = corp.get_conf ('DOCNORMS')
        normslist = [{'n':'freq', 'label': 'Document counts'},
                     {'n':'tokens', 'label': 'Tokens'}]
        if normsliststr:
            normslist += [{'n': n, 'label': corp.get_conf (structname + '.'
                                                          + n + '.LABEL') or n}
                          for n in normsliststr.split(',')]
        else:
            try:
                corp.get_attr(structname + ".wordcount")
                normslist.append({'n':'wordcount', 'label': 'Word counts'})
            except:
                pass
        return normslist

    def _texttype_query (self):
        """Collect the text type restrictions of the request.

        Request attributes:
            sca_<struct>.<attr>: value or list of values (checkboxes),
                matched literally; several values are alternatives.
            sca_<struct>: '' for a plain 'within <struct/>', or a
                structure number given as '<struct>#<n>' (or a list).
            fsca_<struct>.<attr>: regular expression (free text input).

        Returns:
            Tuple of (structure name, query) pairs, the query joining all
            conditions on that structure with '&', ready for
            'within <struct query/>'.
        """
        scas = [(a[4:], getattr (self, a))
                for a in dir(self) if a.startswith ('sca_')]
        fscas = [(a[5:], getattr (self, a))
                 for a in dir(self) if a.startswith ('fsca_')]
        structs = {}
        for sa, v in scas: # checkbox input
            if '.' in sa:
                s, a = sa.split('.')
                if type(v) is type([]):
                    query = '(%s)' % ' | '.join (['%s="%s"' % (a,escape(v1))
                                                  for v1 in v])
                else:
                    query = '%s="%s"' % (a,escape(v))
            elif v == '': # just a struct, no attr (-> add 'within <struct/>')
                s, query = sa, ''
            else: # structure number
                s = sa
                if type(v) is type([]):
                    query = '(%s)' % ' | '.join (['#%s' % x.split('#')[1] for x in v])
                else:
                    query = '#%s' % v.split('#')[1]
            if s not in structs: structs[s] = []
            structs[s].append (query)
        for sa, v in fscas: # free text input (allows REs)
            s, a = sa.split('.')
            query = '%s="%s"' % (a, v)
            if s not in structs: structs[s] = []
            structs[s].append (query)
        return tuple([(sname, ' & '.join(subquery)) for
                sname, subquery in list(structs.items())])

    def subcorp (self, subcname='', delete='', create=False, q='', struct='', ttq='',
                 create_subcorp_under='', instantSubCorp=''):
        """List, create or delete subcorpora. API endpoint.

        Without subcname, or with neither delete nor create, it lists the
        subcorpora of corpname. With delete, it removes all files of the
        subcorpus from the user's directory <subcpath[-1]>/<corpname>/ and
        then lists the subcorpora or, if text types are given, creates the
        subcorpus again from them. With create, it builds the subcorpus
        file
        <subcpath[-1]>/<corpus>/<subcname>.subc and a definition file
        (.subcdef, see corplib.save_subcdef), from one of:

        - the concordance (when q is given): the structures struct that
          contain a hit of the request attribute q;
        - text types (ttq or the sca_*/fsca_* parameters): the structures
          matching the restrictions of the first structure only.

        Args:
            subcname: name of the subcorpus.
            delete: delete the subcorpus.
            create: create the subcorpus.
            q: if non-empty, create from the concordance.
            struct: structure for a subcorpus from the concordance.
            ttq: text type restrictions as returned by _texttype_query.
            create_subcorp_under: corpus directory to create the
                subcorpus in instead of the corpus's own.
            instantSubCorp: create an instant subcorpus (see
                CGIPublisher.parse_parameters); an identical existing
                instant subcorpus is reused. Anonymous users can create
                only these.

        Returns:
            Listing: dict with subcname (the given or the first one) and
            SubcorpList (list of {'n', 'name', 'user'}). Text types: dict
            with subcorp ('<corpus>:<subcname>'), subcorp_deffile,
            corpsize, subcsize and SubcorpList. Concordance: dict with
            subcorp and message, or error if the subcorpus is empty.
            Anonymous users get an error dict.

        Raises:
            ConcError: create without subcname, nothing to create from,
                or an empty text type subcorpus.
        """
        if delete:
            base = os.path.join (self.subcpath[-1], self.corpname,
                                 self.urlencode(subcname))
            for e in glob.glob(base + '.*'):
                if os.path.isfile(e):
                    os.unlink(e)
        tt_query = ttq or self._texttype_query()
        if create and not subcname:
            raise ConcError ('No subcorpus name specified!')
        if (not subcname or (not tt_query and delete)
            or (not delete and not create)):
            subcList = self.cm.subcorp_names (self.corpname)
            if subcList and not subcname:
                subcname = subcList[0]['n']
            return {'subcname': subcname,
                    'SubcorpList': self.cm.subcorp_names (self.corpname)}
        if self._anonymous and not instantSubCorp:
            return {'error': 'Anonymous users are not allowed to create subcorpora.'}
        basecorpname = create_subcorp_under or self.corpname.split(':')[0]
        path = os.path.join (self.subcpath[-1], basecorpname)
        if not os.path.isdir (path):
            os.makedirs (path)
        path = os.path.join (path, self.urlencode(subcname)) + '.subc'
        if self._curr_corpus is None:
            self._corp()
        # XXX ignoring more structures
        if q:
            if create_subcorp_under:
                self.q.append('x-%s' % create_subcorp_under.split('/')[-1])
            conc = self.call_function (conclib.get_conc,
                    (self._curr_corpus, self.samplesize), asyn=0)
            s = self._curr_corpus.get_struct(struct)
            cs = conclib.manatee.create_subcorpus (path, conc.RS(), s)
            if cs:
                corplib.save_subcdef(path, subcname,
                                struct or '--NONE--', 'Q:' + '\v'.join(self.q))
                return {'subcorp': subcname, 'message': "Subcorpus saved."}
            else:
                return {'error': "Nothing saved: empty subcorpus!"}
        else:
            if not tt_query:
                raise ConcError('Nothing specified!')
            structname, subquery = tt_query[0]
            if conclib.manatee.create_subcorpus(path, self._curr_corpus,
                    structname, subquery):
                subcdeff = None
                if instantSubCorp:
                    existing_path = self.cm.find_same_subcorp_file(basecorpname, path, "###INSTANT###", None, None, self.urlencode("###") + "*" + self.urlencode("###"))
                    if existing_path:
                        from urllib.parse import unquote_plus
                        subcname = unquote_plus(os.path.splitext(os.path.basename(existing_path))[0])
                        subcdeff = existing_path + "def"
                        os.unlink(path)
                if not subcdeff: # save subc def file if necessary
                    subcdeff = path + "def"
                    if not os.path.isfile(subcdeff):
                        subcdeff = corplib.save_subcdef(path,
                                subcname, structname, subquery)
                finalname = '%s:%s' % (basecorpname, subcname)
                sc = self.cm.get_Corpus (finalname)
                return {'subcorp': finalname,
                        'subcorp_deffile': subcdeff,
                        'corpsize': sc.size(),
                        'subcsize': sc.search_size(),
                        'SubcorpList': self.cm.subcorp_names (self.corpname)}
            else:
                raise ConcError('Empty subcorpus!')

    def subcorp_info (self, subcname=''):
        """Return the size of a subcorpus of corpname. API endpoint.

        Returns:
            Dict with subcorp (subcname), corpsize (tokens of the whole
            corpus) and subcsize (tokens of the subcorpus).
        """
        sc = self.cm.get_Corpus (self.corpname, subcname)
        return {'subcorp': subcname,
                'corpsize': sc.size(),
                'subcsize': sc.search_size()}

    def rebuild_subc(self, subcname=''):
        """Recreate a subcorpus from its definition file.

        Reads <subcpath[-1]>/<corpname>/<subcname>.subcdef, deletes the
        other files of the subcorpus and creates it again with subcorp,
        from the stored concordance operations ('Q:' definitions) or the
        stored structure and text type query.

        Returns:
            The dict of subcorp.

        Raises:
            RuntimeError: the definition file has no usable definition.
        """
        import urllib.request, urllib.parse, urllib.error
        qsubcname = urllib.parse.quote_plus(subcname)
        subcp = os.path.join(self.subcpath[-1], self.corpname,
                qsubcname + '.subcdef')
        subcn, subcs, subcq = corplib.parse_subcdef(subcname, subcp)
        for e in glob.glob(subcp.replace('.subcdef', '.*')):
            if os.path.isfile(e) and not e.endswith('.subcdef'):
                os.unlink(e)
        if all([subcn, subcs, subcq]):
            subcs = subcs.replace('--NONE--', '')
            self._curr_corpus.spath = subcp[:-3]
            if subcq.startswith('Q:'):
                self.q = subcq[2:].split('\v')
                return self.subcorp(subcname, False, True, subcq[2:], subcs, '')
            else:
                return self.subcorp(subcname, False, True, '', '', [(subcs, subcq)])
        else:
            raise RuntimeError('Failed to rebuild subcorpus')

    def corp_info(self, corpcheck=0, registry=0, subcorpora=0,
            struct_attr_stats=0):
        """Return information on the corpus. API endpoint.

        Args:
            corpcheck: add last_corpcheck, the messages of the last corpus
                check in the corpus log.
            registry: add registry_dump (parsed corpus configuration) and
                registry_text (the configuration file).
            subcorpora: add the subcorpora with their sizes.
            struct_attr_stats: add the sizes of structures and the
                number of values of structure attributes.

        Returns:
            The dict of corplib.get_corp_info (name, lang, info, encoding,
            sizes, attributes, structures, docstructure, defaultattr,
            shortref, wposlist, lposlist, subcorpattrs, freqttattrs,
            righttoleft, compiled and further configuration values) plus
            subcorpora (list of {'n', 'name' (from the user option
            subcorp_id2name), 'user', 'tokens', 'relsize' (percent of the
            corpus), 'words' (estimated), 'struct', 'query'}; [] unless
            requested and the corpus is compiled), wllimit and limits (the
            size limits derived from _wordlist_max_size,
            _keyword_max_size and _trends_max_size).
        """
        out = corplib.get_corp_info(self._corp(), registry,
                corpcheck, struct_attr_stats)
        compiled = out['sizes'].get('tokencount', 0) > 1
        if compiled and subcorpora:
            tokens = out['sizes']['tokencount']
            words = out['sizes'].get('wordcount', tokens)
            wtr = words / tokens
            subcorp_id2name = self.get_user_options(options=['subcorp_id2name'], corpus=self.corpname)['user'].get('subcorp_id2name', {})
            scs = self.cm.subcorp_names(self.corpname, subcorp_id2name)
            for sc in scs:
                sub = self.cm.get_Corpus(self.corpname, sc['n'])
                subc_size = sub.search_size()
                sc['tokens'] = subc_size
                sc['relsize'] = subc_size / float(tokens) * 100
                sc['words'] = int(subc_size * wtr)
                sc['struct'] = hasattr(sub, 'subcdef') and sub.subcdef[1] or ""
                sc['query'] = hasattr(sub, 'subcdef') and sub.subcdef[2] or ""
            out['subcorpora'] = scs
        else:
            out['subcorpora'] = []

        out['wllimit'] = int(self._wordlist_max_size / 10)

        out['limits'] = {'_wordlist_max_size': int(self._wordlist_max_size),
                         '_colloc_max_size': int(self._wordlist_max_size / 10),
                         '_conc_max_size': int(self._wordlist_max_size * 10),
                         '_keyword_max_size': int(self._keyword_max_size),
                         '_trends_max_size': int(self._trends_max_size)}

        return out

    def subcorp_rename(self, subcorp_id='', new_subcorp_name=''):
        """Set the display name of a subcorpus. API endpoint.

        Stores the name in the user option subcorp_id2name of corpname
        (see UserCGI.set_user_options); corp_info shows it.

        Args:
            subcorp_id: subcorpus name as used in usesubcorp.
            new_subcorp_name: the display name.

        Returns:
            Dict with status 'OK', corpus and subcorp_id2name (all
            display names of the corpus).
        """
        current_names = self.get_user_options(options=['subcorp_id2name'], corpus=self.corpname)['user'].get('subcorp_id2name', {})
        current_names[subcorp_id] = new_subcorp_name
        self.set_user_options(options={'subcorp_id2name': current_names}, corpus=self.corpname)
        return {'status': 'OK', 'corpus': self.corpname, 'subcorp_id2name': current_names}

    def attr_vals(self, avattr='', avpat='.*', avmaxitems=20, avfrom=0, icase=1):
        """List values of an attribute matching a pattern. API endpoint.

        Searches the lexicon of avattr in the whole corpus corpname (not
        a subcorpus), e.g. for autocompletion.

        Args:
            avattr: positional or structure attribute (struct.attr).
            avpat: regular expression the values must match.
            avmaxitems: maximum number of values returned.
            avfrom: number of matching values to skip.
            icase: ignore case.

        Returns:
            Dict with query (avpat), suggestions (list of values) and
            no_more_values; or error if avattr is missing.
        """
        if not avattr:
            return {'error': 'Parameter avattr is required'}
        return corplib.attr_vals(self.abs_corpname(self.corpname), avattr,
                avpat, avmaxitems, avfrom, icase)

    def fcs(self, operation='explain', version='', recordPacking='xml',
            extraRequestData='', query='', startRecord='', responsePosition='',
            recordSchema='', maximumRecords='', scanClause='', maximumTerms='',
            stylesheet=''):
        """Federated content search API function (www.clarin.eu/fcs).

        API endpoint for CLARIN FCS clients (SRU 1.2) on corpname. The
        response is rendered as XML by exportlib (the output format of
        fcs is always XML). Operations:

        - explain (default): the positional attributes of the corpus;
        - scan: values of an index (conclib.fcs_scan), or, for a
          scanClause starting with 'fcs.resource', the available corpora;
        - searchRetrieve: hits of query (conclib.fcs_search).

        A request parameter the operation does not support is an error.

        Args:
            operation, version, recordPacking ('xml' or 'string'),
            extraRequestData, query, startRecord (from 1),
            responsePosition, recordSchema, maximumRecords (default 250),
            scanClause, maximumTerms (default 100), stylesheet: the SRU
            request parameters.

        Request attributes:
            x-cmd-resource-info: 'true' adds DESCRIPTION, INFOHREF and
                LANGUAGE to the corpus list of an fcs.resource scan.
            x-cmd-context: corpus from corplist to search instead of
                corpname.

        Returns:
            Dict with operation, version, recordPacking, result (list of
            records, terms or attributes), numberOfRecords, error,
            server_name, server_port, database, xml_stylesheet,
            pretty_corpname, corpname, maximumRecords, maximumTerms,
            startRecord, responsePosition, for an fcs.resource scan
            FCSCorpora and resource_info, and if error is true code,
            details and msg.
        """

        # default values
        self._headers['Content-Type'] = 'application/xml'
        numberOfRecords = 0
        current_version = 1.2
        maximumRecords_ = 250
        maximumTerms_ = 100
        startRecord_ = 1
        responsePosition_ = 0
        # supported parameters for all operations
        sup_pars = ['operation', 'stylesheet', 'version', 'extraRequestData', 'format']
        try:
            mc = manatee.Corpus(self.abs_corpname(self.corpname))
            pretty_corp_name = mc.get_conf('NAME')
        except:
            pretty_corp_name = self.corpname

        out = {'operation': operation, 'version': current_version,
               'recordPacking': recordPacking, 'result': [],
               'error': False, 'numberOfRecords': numberOfRecords,
               'server_name': self.environ.get('SERVER_NAME', ''),
               'server_port': self.environ.get('SERVER_PORT', '80'),
               'database': self.environ.get('SCRIPT_NAME', '')[1:] + '/fcs',
               'xml_stylesheet': stylesheet,
               'pretty_corpname': pretty_corp_name,
               'corpname': self.corpname,
               }
        fcs_err = None
        try:
            # check version
            if version and current_version < float(version):
                fcs_err = Exception(5, version, 'Unsupported version')

            # check integer parameters
            if maximumRecords != '':
                try:
                    maximumRecords_ = int(maximumRecords)
                except:
                    fcs_err = Exception(6, 'maximumRecords',
                                        'Unsupported parameter value')
                if maximumRecords_ < 0:
                    fcs_err = Exception(6, 'maximumRecords',
                                        'Unsupported parameter value')

            out['maximumRecords'] = maximumRecords_
            if maximumTerms != '':
                try:
                    maximumTerms_ = int(maximumTerms)
                except:
                    fcs_err = Exception(6, 'maximumTerms',
                                        'Unsupported parameter value')
            out['maximumTerms'] = maximumTerms_
            if startRecord != '':
                try:
                    startRecord_ = int(startRecord)
                except:
                    fcs_err = Exception(6, 'startRecord',
                                        'Unsupported parameter value')
                if startRecord_ <= 0:
                    fcs_err = Exception(6, 'startRecord',
                                        'Unsupported parameter value')
            out['startRecord'] = startRecord_
            if responsePosition != '':
                try:
                    responsePosition_ = int(responsePosition)
                except:
                    fcs_err = Exception(6, 'responsePosition',
                                        'Unsupported parameter value')
            out['responsePosition'] = responsePosition_

            # set content-type in HTTP header
            if recordPacking == 'string':
                self._headers['Content-Type'] = 'text/plain'
            elif recordPacking == 'xml':
                self._headers['Content-Type'] = 'application/xml'
            else:
                fcs_err = Exception(71, 'recordPacking',
                                    'Unsupported record packing')

            # provide info about service
            if operation == 'explain' or not operation:
                sup_pars.append('recordPacking') # other supported parameters
                unsup_pars = list(set(self._url_parameters) - set(sup_pars))
                if unsup_pars:
                    raise Exception(8, unsup_pars[0], 'Unsupported parameter')
                #if extraRequestData:
                #    corpname = extraRequestData
                corp = self._corp()
                out['result'] = corp.get_conf('ATTRLIST').split(',')
                out['numberOfRecords'] = len(out['result'])

            # wordlist for a given attribute
            elif operation == 'scan':
                # special handling of fcs.resource = root
                if scanClause.startswith('fcs.resource'):
                    out['operation'] = 'fcs.resource'
                    out['resource_info'] = False
                    copts = []
                    if (hasattr(self, 'x-cmd-resource-info')
                        and getattr(self, 'x-cmd-resource-info') == 'true'):
                        copts = ['DESCRIPTION', 'INFOHREF', 'LANGUAGE']
                        out['resource_info'] = True
                    corps = self.cm.corplist_with_names(copts)
                    out['FCSCorpora'] = corps[:maximumTerms_]
                else:
                    # check supported parameters
                    sup_pars.extend(['scanClause', 'responsePosition',
                                     'maximumTerms'])
                    unsup_pars = list(set(self._url_parameters) - set(sup_pars))
                    if unsup_pars:
                        raise Exception(8, unsup_pars[0], 'Unsupported parameter')
                    #if extraRequestData:
                    #    corpname = extraRequestData
                    out['result'] = conclib.fcs_scan(
                        self.abs_corpname(self.corpname), scanClause,
                        maximumTerms_, responsePosition_)

            # simple concordancer
            elif operation == 'searchRetrieve':
                # check supported parameters
                sup_pars.extend(['query', 'startRecord', 'maximumRecords',
                        'recordPacking', 'recordSchema', 'resultSetTTL',
                                 'x-cmd-context'])
                unsup_pars = list(set(self._url_parameters) - set(sup_pars))
                if unsup_pars:
                    raise Exception(8, unsup_pars[0], 'Unsupported parameter')
                if hasattr(self, 'x-cmd-context'):
                    corpname = getattr(self, 'x-cmd-context')
                    if corpname in self.corplist:
                        self._curr_corpus = None
                        self.corpname = corpname
                out['result'] = conclib.fcs_search(self._corp(), query,
                        maximumRecords_, startRecord_ -1)
                out['numberOfRecords'] = len(out['result'])

            # unsupported operation
            else:
                out['operation'] = 'explain' # show within explain template
                raise Exception(4, 'operation', 'Unsupported operation')
            if fcs_err:
                out['error'] = True
                out['code'], out['details'], out['msg'] = (
                    fcs_err[0], fcs_err[1], fcs_err[2])
            return out

        # catch exception and amend diagnostics in template
        except Exception as e:
            out['error'] = True
            try: # concrete error, catch message from lower levels
                out['code'], out['details'], out['msg'] = e[0], e[1], e[2]
            except: # general error
                out['code'], out['details'] = 1, repr(e)
                out['msg'] = 'General system error'
            return out

    def extract_keywords(self, ref_corpname='', simple_n=1.0, reldocf=1,
            attr='lc', alnum=0, onealpha=1, ref_usesubcorp='', icase=0,
            minfreq=5, maxfreq=0, max_keywords=100, lang_code='en', wlpat='.*',
            include_nonwords=0, usengrams=0, addfreqs=''):
        """Extract the keywords of the corpus against a reference corpus.

        API endpoint. Compares the frequencies of the items of attr in the
        focus corpus (corpname and usesubcorp) with the reference corpus
        and returns the items with the highest simple-maths score
        (fpm1 + N) / (fpm2 + N), fpm being frequencies per million tokens
        and N simple_n (manatee.Keyword). Missing data (FSA index,
        n-grams, frequency files) is computed by a background job, whose
        status is returned instead. lang_code has no effect.

        Args:
            ref_corpname: reference corpus (required).
            ref_usesubcorp: reference subcorpus; '== the rest of the
                corpus ==' uses the complement of usesubcorp in the
                reference corpus.
            simple_n: smoothing constant N of the score.
            attr: attribute of the items; with icase the lower-case
                variant (lc, <attr>_lc) is used if it exists, else the
                patterns ignore case.
            minfreq, maxfreq: frequency range in the focus corpus (0: no
                limit).
            max_keywords: number of keywords; at most _keyword_max_size
                if that is set (0: unlimited), with a note.
            wlpat: regular expression the items must match.
            alnum: items must match re_alnum (only word characters, '-',
                apostrophes, spaces and tabs).
            onealpha: items must match re_onealpha (a word character
                other than a digit).
            include_nonwords: unless set, items matching NONWORDRE are
                left out.
            usengrams: compare n-grams of attr (ngrams_n to ngrams_max_n
                tokens), nested with do_nest_ngrams if nest_ngrams is set.
            addfreqs: comma-separated further frequency types to report
                (e.g. 'docf', 'arf'); a type that cannot be computed for
                a corpus (docf without DOCSTRUCTURE, star:... without
                STARATTR) gives -1.
            reldocf: with docf in addfreqs, add rel_docf1 and rel_docf2
                (percent of documents).

        Request attributes:
            wlfile or wlcache, wlblacklist or blcache: items to allow or
                exclude (see get_wl_words); for each listed item the
                variants with '_' for spaces, with and without '-x', are
                added.
            usesubcorp, ngrams_n, ngrams_max_n, nest_ngrams, re_alnum,
                re_onealpha.

        Returns:
            Dict with keywords (one dict per item: item, score, frq1 and
            frq2 (focus and reference frequency), rel_frq1 and rel_frq2
            (per million tokens), query (CQL query for the item),
            <type>1 and <type>2 for each type in addfreqs, rel_docf1 and
            rel_docf2 where added), reference_corpus_name,
            reference_corpus_size, reference_subcorpus_size, corpus_size,
            subcorpus_size, total, totalfrq1, totalfrq2 (number and total
            frequencies of the items within the frequency limits),
            wllimit (max_keywords) and note; or error if ref_corpname is
            missing.
        """

        note = ''
        if self._keyword_max_size and max_keywords > self._keyword_max_size: # 0=unlimited
            note = f'You requested {max_keywords} items but you are allowed to see only {self._keyword_max_size} items.'
            max_keywords = self._keyword_max_size

        self.wlwords, self.wlcache = self.get_wl_words()
        self.blacklist, self.blcache = self.get_wl_words(('wlblacklist', 'blcache'))

        self.blacklist += [s.replace(" ", "_") + "-x" for s in self.blacklist]
        self.blacklist += [s.replace(" ", "_") for s in self.blacklist]
        self.wlwords += [s.replace(" ", "_") + "-x" for s in self.wlwords]
        self.wlwords += [s.replace(" ", "_") for s in self.wlwords]

        if minfreq == "auto": # XXX see wsketchcgi :-(
            minfreq = 5
        if not ref_corpname:
            return {'error': "Reference corpus required"}

        nwre = "" if include_nonwords else self._corp().get_conf("NONWORDRE")
        neg_filters = []

        if usengrams:
            ngr_re = "\t".join(self.ngrams_n * ["[^\t]+"])
            for i in range (self.ngrams_n, self.ngrams_max_n):
                ngr_re += "|" + "\t".join((i+1) * ["[^\t]+"])
            filters = ["(?=^%s$)(%s)" % (wlpat, ngr_re)]
            if nwre:
                neg_filters = ["%s\t.*|.*\t%s\t.*|.*\t%s" % (nwre, nwre, nwre)]
        else:
            filters = [wlpat]

            if nwre:
                neg_filters = [nwre]

        addfreqs = addfreqs and addfreqs.split(",") or []
        if alnum:
            filters.append(self.re_alnum)
        if onealpha:
            filters.append(self.re_onealpha)
        if icase and not attr.endswith("_lc") and attr != "lc":
            attrlist = self._corp().get_conf('ATTRLIST').split(',')
            if attr == "word" and "lc" in attrlist:
                attr = "lc"
            elif attr + '_lc' in attrlist:
                attr += '_lc'
            else:
                filters = ["(?i)" + f for f in filters]
        c = self._corp() # both must have the same encoding
        if ref_usesubcorp == '== the rest of the corpus ==':
            rc = self.cm.get_Corpus (ref_corpname, self.usesubcorp,
                                     complement=True)
        else:
            rc = self.cm.get_Corpus(ref_corpname, ref_usesubcorp)
        if usengrams:
            bgjob = self._ensure_ngrams ((c, rc), attr)
            if bgjob: return bgjob
            c_freqpath = rc_freqpath = ''
            attr += ".ngr"
            if hasattr(c, 'spath'):
                c_freqpath = c.spath[:-4] + attr
            if hasattr(rc, 'spath'):
                rc_freqpath = rc.spath[:-4] + attr
            c_ngr = corplib.manatee.NGram(c.get_conf("PATH") + attr, c_freqpath)
            rc_ngr = corplib.manatee.NGram(rc.get_conf("PATH") + attr, rc_freqpath)
            bgjob = self._ensure_fsa ((c, rc), attr, 'NGRAM')
            if bgjob: return bgjob
            c_wl = c_ngr.get_wordlist()
            rc_wl = rc_ngr.get_wordlist()
        else:
            bgjob = self._ensure_fsa((c, rc), attr, 'ATTR')
            if bgjob: return bgjob
            c_wl = c.get_attr(attr)
            rc_wl = rc.get_attr(attr)

        # difference from plain wordlist: the required frequency does not need to be present in both corpora (focus and reference)
        # so we allow missing frequencies which we cannot calculate (e.g. star without STARATTR or docf without DOCSTRUCTURE)
        for cc, ww in [(c, c_wl), (rc, rc_wl)]:
            for freqtype in addfreqs + ["frq"]:
                try:
                    _f = ww.get_stat(freqtype)
                except corplib.manatee.FileAccessError:
                    notavail = False
                    if freqtype.startswith("star:"):
                        try:
                            _a = cc.get_attr(cc.get_conf("DOCSTRUCTURE") + "." + cc.get_conf("STARATTR"))
                        except conclib.manatee.AttrNotFound:
                            notavail = True
                    elif freqtype == "docf":
                        try:
                            _a = cc.get_struct(cc.get_conf("DOCSTRUCTURE"))
                        except conclib.manatee.AttrNotFound:
                            notavail = True
                    if not notavail:
                        bgjob = corplib.compute_freqfile (self._user, cc, attr, freqtype, self.get_url())
                        if bgjob: return bgjob_info(bgjob)
        keyword = corplib.manatee.Keyword(c, rc, c_wl, rc_wl, simple_n, max_keywords,
                                          minfreq, maxfreq, self.blacklist, self.wlwords, 'frq', addfreqs,
                                          filters, neg_filters, None)

        result_list = []
        kw = keyword.next()
        while kw:
            s = kw.str
            item = {}
            if usengrams:
                ngr = s.split("\t")
                cql = "".join(['[%s="%s"]' % (attr[:-4], escape(x)) for x in ngr])
            else:
                cql = '[%s="%s"]' % (attr, escape(s))
            freqs = kw.get_freqs(2*len(addfreqs) + 4)
            item.update({'item': s,
                    'score': round(kw.score, 3),
                    'frq1': int(freqs[0]),
                    'frq2': int(freqs[1]),
                    'rel_frq1': round(float(freqs[2]), 5),
                    'rel_frq2': round(float(freqs[3]), 5),
                    'query': cql})
            for fi, f in enumerate(addfreqs):
                f = f.split(":")[0]
                item[f + "1"] = freqs[2*fi+4]
                item[f + "2"] = freqs[2*fi+5]
            result_list.append(item)

            kw = keyword.next()

        if reldocf and 'docf' in addfreqs:
            size1 = c.get_struct(c.get_conf("DOCSTRUCTURE")).search_size()
            size2 = rc.get_struct(rc.get_conf("DOCSTRUCTURE")).search_size()
            for item in result_list:
                item['rel_docf1'] = round(item['docf1'] * 100 / size1, 5)
                item['rel_docf2'] = round(item['docf2'] * 100 / size2, 5)
        if usengrams and self.nest_ngrams:
            result_list = self.do_nest_ngrams(result_list, 'frq1', 'item')
        total, totalfrq1, totalfrq2 = keyword.get_totals()


        return {'keywords': result_list,
                'reference_corpus_name': rc.get_conf('NAME'),
                'reference_corpus_size': rc.size(),
                'reference_subcorpus_size': rc.search_size(),
                'subcorpus_size': c.search_size(),
                'corpus_size': c.size(),
                'total': total,
                'totalfrq1': totalfrq1,
                'totalfrq2': totalfrq2,
                'wllimit': max_keywords,
                'note': note}


    def trends(self, structattr='', trends_attr='word', usesubcorp='',
            trends_method='mkts_all', trends_re='.*', trends_sort_by='t',
            filter_capitalized=1, trends_maxp=0.1, filter_nonwords=1,
            trends_minfreq=5, trends_max_items=1000, filter_by_trend=0,
            trends_order='asc'):
        """List words whose frequency rises or falls over time. API endpoint.

        Reads the precomputed trends of trends_attr over the periods given
        by structattr (files made by mktrends, see corplib.get_trends) and
        filters and sorts them. If they are missing, a background job
        computing them (or the frequencies or token counts they need) is
        started and its status returned instead.

        Args:
            structattr: structure attribute holding the period, e.g.
                'doc.year'.
            trends_attr: positional attribute of the words.
            usesubcorp: the subcorpus (opened by _corp); also returned.
            trends_method: method of the trend computation, e.g.
                'mkts_all'.
            trends_re: regular expression the words must match.
            trends_sort_by: 'w' (word), 't' (absolute trend), 'p'
                (p-value) or 'f' (frequency).
            trends_order: 'asc' or 'desc'.
            filter_capitalized: leave out words starting with a capital.
            filter_nonwords: leave out words matching NONWORDRE.
            trends_maxp: maximum p-value.
            trends_minfreq: minimum frequency.
            trends_max_items: number of words; at most _trends_max_size
                if that is set (0: unlimited), with a note.
            filter_by_trend: positive for rising, negative for falling
                trends only, 0 for both.

        Request attributes:
            wlfile or wlcache: if given, only these words (see
                get_wl_words).

        Returns:
            Dict with result (list of [id, word, trend (slope), p-value,
            frequency, simple trend from -2 to 2]), samples (ID: encoded
            minigraph string), structattr, trends_attr, usesubcorp,
            trends_attr_label, trends_maxp, trends_method, trends_sort_by
            and note; {'result': [], 'message': ...} if no word passes
            the filters.
        """

        note = ''
        if self._trends_max_size and trends_max_items > self._trends_max_size: # _trends_max_size=0 (unlimited)
            note = f'You requested {trends_max_items} items but you are allowed to see only {self._trends_max_size} items.'
            trends_max_items = self._trends_max_size

        self.wlwords, self.wlcache = self.get_wl_words()

        subcpath = getattr(self._corp(), 'spath', '')
        result, samples = corplib.get_trends(self._corp(), structattr,
                trends_attr, subcpath, trends_re, trends_sort_by,
                filter_nonwords, filter_capitalized, trends_method, trends_maxp,
                trends_minfreq, trends_max_items, filter_by_trend, trends_order,
                set(self.wlwords))
        if result is None: # trends not computed
            missing_norms = False
            missing_freqs = False
            if usesubcorp:
                missing_norms = not os.path.exists(subcpath[:-5] + '.' +\
                        structattr + '.token')
                missing_freqs = not os.path.exists(subcpath[:-5] + '.' +\
                        trends_attr + '.frq')
            else:
                missing_norms = not os.path.exists(os.path.join(self._corp().get_conf('PATH'),\
                        structattr + '.token'))
            if missing_freqs:
                bgjob = corplib.compute_freqfile(self._user, self._corp(),
                        trends_attr, 'frq', self.get_url())
                if bgjob:
                    return bgjob
            if missing_norms:
                return corplib.compute_norms(self._corp(), self._user,\
                        structattr.split('.')[0], subcpath, self.get_url())
            return corplib.compute_trends(self._corp(), self._user,
                    structattr, trends_attr, trends_method, subcpath, self.get_url())
        if result is False: # computing
            return {'processing': 1, 'result': []}
        if not result: # empty result
            return {'result': [], 'message': "No data for these parameters"}
        attr_label = self._corp().get_conf(trends_attr + '.LABEL') or trends_attr
        return {'result': result, 'samples': samples, 'structattr': structattr,
                'trends_attr': trends_attr, 'usesubcorp': usesubcorp,
                'trends_attr_label': attr_label, 'trends_maxp': trends_maxp,
                'trends_method': trends_method, 'trends_sort_by':trends_sort_by,
                'note': note}

    def poswordlist(self, wlpat='', wltype='simple', ref_corpname='',
            ref_usesubcorp='', wlpage=1, lpos=''):
        """Return a word list restricted to one part of speech. API endpoint.

        Runs wordlist on the first of the attributes lempos, wordpos and
        stempos that the corpus has (its _lc variant if wlicase is set and
        it exists), with the pattern wlpat followed by lpos, and removes
        the two-character part-of-speech suffix (e.g. '-n') from the
        items.

        Args:
            wlpat: regular expression for the word part ('.*' if empty).
            lpos: part-of-speech suffix, e.g. '-n'.
            wltype, ref_corpname, ref_usesubcorp, wlpage: passed to
                wordlist.

        Request attributes:
            wlicase and the request attributes of wordlist.

        Returns:
            The dict of wordlist, or error if the corpus has none of the
            attributes.
        """
        attrlist = self._corp().get_conf('ATTRLIST').split(',')
        wlattr = None
        for attr in ['lempos', 'wordpos', 'stempos']:
            if attr in attrlist:
                wlattr = attr
                break;
        if not wlattr:
            return {'error': 'PoS wordlist not available for this corpus'}
        self.wlpat = (wlpat or '.*') + lpos
        if wlattr + '_lc' in attrlist and self.wlicase:
            self.wlpat = self.wlpat.lower()
            self.wlattr = wlattr + '_lc'
        else:
            self.wlattr = wlattr
        poswl = self.wordlist(self.wlpat, wltype, self.corpname, self.usesubcorp,
                ref_corpname, ref_usesubcorp, wlpage=wlpage)
        for i in poswl.get('Items', []):
            i['str'] = i['str'][:-2]
        return poswl

    def check_cql(self, cql=''):
        """Check the syntax of a CQL query. API endpoint.

        Evaluates cql on an empty corpus with the configuration of the
        current corpus (cql_checker.check_cql), so that attribute and
        structure names are checked too, without searching.

        Args:
            cql: the CQL query.

        Returns:
            {'result': 'ok'}; an invalid query raises an exception, which
            gives the response {'error': message}.
        """
        corpname = self._corp().get_confpath()
        cql_checker.check_cql(corpname, cql)
        return {"result": "ok"}
