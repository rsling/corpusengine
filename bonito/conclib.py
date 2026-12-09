#!/usr/bin/python3
# Copyright (c) 2003-2024  Pavel Rychly, Vojtech Kovar, Milos Jakubicek,
#                          Milos Husak, Vit Baisa

"""Concordances for the API: computation, caching, KWIC lines.

A concordance is described by a query chain q, a list of operation
strings, each an operation code followed by its argument. The first one
creates the concordance: 'q<CQL>' evaluates a CQL query, 'a<attr>,<CQL>' a
CQL query with <attr> as default attribute; with an 'R' in front
('Rq...', 'Ra...') a random sample of the whole result is taken. Each
further operation changes the concordance, e.g. 's' sort, 'r' random
sample, 'p'/'n' positive/negative filter; PyConc (pyconc.py) implements
them as command_<code> methods.

get_conc returns the concordance of a chain. It uses the concordance cache
(conccache.py), in which every computed prefix of a chain is stored per
corpus and subcorpus. A new concordance is computed either synchronously
or, for a chain of one query with asyn set, in a forked background
process. While the computation runs, the computing process serves the
lines found so far through a ConcServer (concsrv.py): the first page can
be shown before the query has finished, and other requests share the
running computation.

The other functions turn a concordance into KWIC lines (kwicpage,
kwiclines), describe the operations of a chain (get_conc_desc), return the
context and the references of a single hit (get_detail_context,
get_full_ref), index a sorted concordance (get_sort_idx), and implement
the FCS (CLARIN federated content search) operations searchRetrieve and
scan (fcs_search, fcs_scan).

API methods usually call these functions through
CGIPublisher.call_function, which fills their keyword arguments from
request parameters and settings (q, fromp, pagesize, _cache_dir ...).
"""

import manatee
import os, re, sys
from butils import set_proctitle
from conccache import add_to_map, del_from_map, load_map, get_cached_conc,\
                      get_existing_conc, get_existing_conc_sizes
from pyconc import PyConc

def tokens2strclass (tokens):
    """Convert a KWICLines/CorpRegion token list to a list of dicts.

    Args:
        tokens: flat list alternating a text segment and its class (e.g.
            'strc' for a structure tag, 'coll' for a collocate), the class
            possibly enclosed in braces.

    Returns:
        List of {'str': text, 'class': class without braces}.
    """
    return [{'str': tokens[i], 'class': tokens[i+1].strip ('{}')}
            for i in range(0, len(tokens), 2)]


def printkwic (conc, froml=0, tol=5, leftctx='15#', rightctx='15#',
               attrs='word', refs='#', maxcontext=0):
    """Print all lines of a concordance as plain-text KWIC to stdout.

    Each line is 'refs left <kwic> right'. `froml` and `tol` are ignored;
    the other arguments are passed to manatee.KWICLines (see kwiclines).
    """
    def strip_tags (tokens):
        return ''.join ([tokens[i] for i in range(0, len(tokens), 2)])
    kl = manatee.KWICLines (conc.corp(), conc.RS (True), leftctx, rightctx,
                            attrs, 'word', 'p', refs, maxcontext)
    while kl.nextline ():
        print('%s %s <%s> %s' % (kl.get_refs(), strip_tags (kl.get_left()),
                                 strip_tags (kl.get_kwic()),
                                 strip_tags (kl.get_right())))


def pos_ctxs (min_hitlen, max_hitlen, max_ctx=3):
    """Return labelled position specifications around a hit.

    Args:
        min_hitlen: ignored.
        max_hitlen: length of the longest hit; positions inside the hit are
            listed as 'Node 1', 'Node 2' ..., or as 'Node' for one-token
            hits.
        max_ctx: number of positions listed left and right of the hit.

    Returns:
        List of {'n': label such as '3L', 'Node', '1R', 'ctx': position
        specification such as '-3<0', '0~0>0', '1>0'}.
    """
    ctxs = [{'n': '%iL' % -c, 'ctx':'%i<0' % c} for c in range (-max_ctx, 0)]
    if max_hitlen == 1:
        ctxs.append ({'n': 'Node', 'ctx': '0~0>0'})
    else:
        ctxs.extend ([{'n':'Node %i' % c, 'ctx':'%i<0' % c}
                      for c in range (1,max_hitlen+1)])
    ctxs.extend ([{'n': '%iR' % c, 'ctx':'%i>0' % c}
                  for c in range (1, max_ctx+1)])
    return ctxs


def kwicpage (conc, fromp=1, leftctx='40#', rightctx='40#', attrs='word',
              ctxattrs='word', refs='#', structs='p', pagesize=20,
              righttoleft=False,
              tbl_template='none', hidenone=0, viewmode='kwic', reflinks=[]):
    """Return one page of KWIC lines of a concordance.

    Args:
        conc: the concordance (PyConc).
        fromp: page number, counted from 1; invalid values mean 1.
        pagesize: number of lines per page.
        tbl_template: if not 'none', each line also gets its sentence
            context (Sen_Left, Sen_Kwic, Sen_Right) and Tbl_refs, using
            reference and structure settings of that name from the module
            tbl_settings if it can be imported.
        hidenone: if true, remove '===NONE===' from the texts.
        leftctx, rightctx, attrs, ctxattrs, refs, structs, righttoleft,
        viewmode, reflinks: see kwiclines.

    Returns:
        {'Lines': lines as returned by kwiclines, 'concsize': number of
        lines of the concordance, 'fromp': page number (only if the
        concordance has more than one page)}.
    """
    try:
        fromp = int(fromp)
        if fromp < 1:
            fromp = 1
    except:
        fromp = 1
    kwcl = kwiclines (conc, (fromp -1) * pagesize, fromp * pagesize,
                      leftctx, rightctx, attrs, ctxattrs, refs, structs,
                      righttoleft, viewmode, reflinks)
    out = {'Lines': kwcl}
    if tbl_template != 'none':
        try:
            from tbl_settings import tbl_refs, tbl_structs
            sen_refs = tbl_refs.get(tbl_template, '') + ',#'
            sen_structs = tbl_structs.get(tbl_template, '') or 'g'
        except ImportError:
            sen_refs = ',#'
            sen_structs = 'g'
        sen_lines = kwiclines(conc, (fromp -1) * pagesize, fromp * pagesize,
                             '-1:s', '1:s', refs=sen_refs, structs=sen_structs,
                             viewmode=viewmode)
        for old, new in zip(out['Lines'], sen_lines):
            old['Sen_Left'] = new['Left']
            old['Sen_Right'] = new['Right']
            old['Sen_Kwic'] = new['Kwic']
            old['Tbl_refs'] = new['Refs']
    if conc.size() > pagesize:
        out['fromp'] = fromp
    out['concsize'] = conc.size()
    if hidenone:
        for line in out['Lines']:
            for part in ('Kwic', 'Left', 'Right'):
                for item in line[part]:
                    item['str'] = item['str'].replace('===NONE===', '')
    return out

def kwiclines (conc, fromline, toline, leftctx='40#', rightctx='40#',
               attrs='word', ctxattrs='word', refs='#', structs='p',
               righttoleft=False, viewmode='kwic', reflinks=[]):
    """Return KWIC lines of a concordance, in its current (sorted) order.

    Args:
        conc: the concordance (PyConc).
        fromline, toline: line indices; toline is excluded.
        leftctx, rightctx: context sizes for manatee.KWICLines, e.g. '40#'
            (40 characters) or '-1:s' and '1:s' (to the start and to the
            end of the sentence).
        attrs: comma-separated positional attributes shown in the KWIC.
        ctxattrs: positional attributes shown in the contexts.
        refs: comma-separated references (structure attributes, '#' for
            the token number), e.g. '=doc.id,#'.
        structs: structures whose tags are shown.
        righttoleft: the corpus is written right to left. In KWIC view
            the keys Left and Right are swapped; the structure ltr is added
            to `structs`, and if the KWIC is marked ltr, the adjacent ltr
            tokens of both contexts change sides.
        viewmode: 'kwic' or another value for sentence view; only used
            with righttoleft.
        reflinks: structure attributes with a URLTEMPLATE in the corpus
            configuration; their values become links.

    Returns:
        List of dicts, one per line: toknum (position of the hit), hitlen,
        Refs and Tbl_refs (values of `refs`), Left, Kwic and Right (lists
        of {'str', 'class'}, see tokens2strclass), Links (list of {'url',
        'mediatype'} from `reflinks`, skipping empty values).
    """
    lines = []
    # TODO: should be probably refs and refs.count(',') + 1 or 0
    refslen = refs.count(',') + 1
    if len(reflinks):
        refs = refs + ',=' + ',='.join(reflinks)
    leftlabel, rightlabel = 'Left', 'Right'
    if righttoleft:
        if viewmode == 'kwic':
            rightlabel, leftlabel = 'Left', 'Right'
        structs += ',ltr'
        #from unicodedata import bidirectional
        def isengword (strclass):
            #return bidirectional(word[0]) in ('L', 'LRE', 'LRO')
            return 'ltr' in strclass['class'].split()

    kl = manatee.KWICLines (conc.corp(), conc.RS (True, fromline, toline),
                            leftctx, rightctx, attrs, ctxattrs, structs, refs)
    while kl.nextline():
        leftwords = tokens2strclass (kl.get_left())
        rightwords = tokens2strclass (kl.get_right())
        kwicwords = tokens2strclass (kl.get_kwic())
        if righttoleft and kwicwords:
            # change order for "English" context of "English" keywords
            if isengword(kwicwords[0]):
                # preceding words
                nprev = len(leftwords) -1
                while nprev >= 0 and isengword (leftwords[nprev]):
                    nprev -= 1
                if nprev == -1:
                    # move whole context
                    moveleft = leftwords
                    leftwords = []
                else:
                    moveleft = leftwords[nprev+1:]
                    del leftwords[nprev+1:]

                # following words
                nfollow = 0
                while (nfollow < len(rightwords)
                       and isengword (rightwords[nfollow])):
                    nfollow += 1
                moveright = rightwords[:nfollow]
                del rightwords[:nfollow]

                leftwords = leftwords + moveright
                rightwords = moveleft + rightwords

        reflist = list(kl.get_ref_list())
        links = []
        for i, ref in enumerate(reflist[refslen:]):
            if ref in ('', '===NONE==='):
                continue
            link_tmpl = conc.corp().get_conf(reflinks[i] + '.URLTEMPLATE')
            mtype = conc.corp().get_conf(reflinks[i] + '.MEDIATYPE')
            links.append({'url': link_tmpl % ref, 'mediatype': mtype})
        lines.append ({'toknum': kl.get_pos(),
                       'hitlen': kl.get_kwiclen(),
                       'Refs': reflist[:refslen],
                       'Tbl_refs': reflist[:refslen],
                       leftlabel: leftwords,
                       'Kwic': kwicwords,
                       rightlabel: rightwords,
                       'Links': links,
                       })
    return lines


def get_sort_idx (conc, q=[], pagesize=20, enc='latin1'):
    """Return an index of a sorted concordance for jumping to a sort key.

    Uses the criterion of the last sort operation ('s', but not 's*') in
    `q`. For a positional attribute the index lists the first letters of
    the sort keys, for a structure attribute the whole values.

    Args:
        conc: the concordance.
        q: the query chain.
        pagesize, enc: ignored.

    Returns:
        List of {'pos': index of the first line with this key, 'label':
        letter or value}; empty if `q` has no sort operation.
    """
    crit = ''
    for qq in q:
        if qq.startswith('s') and not qq.startswith('s*'): crit = qq[1:]
    if not crit: return []
    vals = manatee.StrVector(); idx = manatee.IntVector()
    if '.' in crit.split('/')[0]: just_letters = False
    else: just_letters = True
    conc.sort_idx(crit, vals, idx, just_letters)
    out = list(zip(vals, idx))
    if just_letters:
        result = []; keys = []
        for v, p in out:
            if not v[0] in keys:
                result.append((v[0], p)); keys.append(v[0])
        out = result
    return [{'pos': p, 'label': v} for v, p in out]

def get_conc_sizes (corp, q=[], _cache_dir="cache", server_port=None):
    """Return the current sizes of a concordance that may be unfinished.

    Asks the ConcServer on `server_port`, or reads the cached concordance
    if that fails. See conccache.get_existing_conc_sizes.

    Returns:
        {'finished', 'concsize', 'fullsize', 'relconcsize' (hits per
        million tokens)}.
    """
    return get_existing_conc_sizes (corp, q, _cache_dir, server_port)

def compute_conc (corp, q, _cache_dir, subchash, samplesize, fullsize, pid_dir,
                  save):
    """Start computing the concordance of the first operation of `q`.

    The result is limited to the first `samplesize` hits (0: no limit).
    For an 'R' operation, `samplesize` hits are taken at random from the
    whole result instead; if `fullsize` is -1, the full concordance is
    computed first (get_sync_conc, using the cache if `save`) to learn its
    size.

    Args:
        corp: the corpus or subcorpus.
        q: the query chain; only q[0] is used here.
        _cache_dir, pid_dir, subchash, save: see get_conc.
        samplesize: maximum number of hits.
        fullsize: size of the full result if known, else -1.

    Returns:
        A PyConc, possibly still being computed in a Manatee thread.
    """
    q = tuple (q)
    if q[0][0] == "R": # online sample
        if fullsize == -1: # need to compute original conc first
            q_copy = list(q)
            q_copy[0] = q[0][1:]
            q_copy = tuple(q_copy)
            conc = get_sync_conc (corp, q_copy, save, _cache_dir, pid_dir,
                                  subchash, samplesize, fullsize)
            fullsize = conc.fullsize()
        return PyConc (corp, q[0][1], q[0][2:], samplesize, fullsize)
    else:
        return PyConc (corp, q[0][0], q[0][1:], samplesize)

def get_sync_conc (corp, q, save, _cache_dir, pid_dir, subchash, samplesize,
                   fullsize):
    """Compute the concordance of the first operation of `q` and wait.

    With `save`, the concordance is registered in the cache map first. If
    another process has registered it already, it is taken from that
    process or from the cache. Otherwise this process computes it, serves
    it to other processes through its ConcServer while doing so, then
    saves it to the cache and records its size. On an error the map entry
    is removed and the exception re-raised.

    Args: see get_conc and compute_conc.

    Returns:
        The finished PyConc.
    """
    conc = None
    if save: # save=0 => processes entirely independent
        cachefile, pidfile, server = add_to_map (_cache_dir, pid_dir,
                                                 subchash, q[:1], -1)
        if type(server) == int: # computation got started meanwhile
            conc = get_existing_conc (corp, subchash, q[:1], _cache_dir,
                                      pid_dir, -1, server)
    if not conc:
        try:
            conc = compute_conc (corp, q, _cache_dir, subchash, samplesize,
                                 fullsize, pid_dir, save)
            if save:
                server.timeout = 1
                server.conc = conc
                while True:
                    server.handle_request()
                    if conc.finished():
                        conc.save (cachefile)
                        add_to_map (_cache_dir, pid_dir, subchash, q[:1],
                                    conc.size()) # update size in map file
                        os.remove (pidfile.encode("utf-8"))
                        break
            else:
                conc.sync()
        except:
            del_from_map (_cache_dir, subchash, q[:1])
            raise
    return conc

def get_async_conc (corp, q, save, _cache_dir, pid_dir, subchash, samplesize,
                    fullsize, minsize):
    """Compute a concordance in a forked process; return its first lines.

    The child process closes stdin, stdout and stderr (so that the web
    server can finish the response), sets its process title to
    'conc;<corpus>;<operation>;<query>;' and registers `q` in the cache
    map. If another process has registered it already, the child only
    passes on that process's server port. Otherwise it computes the
    concordance, passes on the port of its own ConcServer and serves
    requests until the concordance is finished, then saves it to the cache
    and records its size. An exception in the child is sent to the parent
    (pickled with its traceback) and appended to the pid file, and the map
    entry is removed.

    The parent reads the port from the pipe and fetches the concordance
    from that server (or from the cache) once it has `minsize` lines.

    Args: see get_conc and compute_conc.

    Returns:
        A PyConc with the lines computed so far and `port` set to the
        server port.

    Raises:
        ValueError: the child ended without passing on a port.
        Exception: the computation failed in the child. The message is
            that of the child's exception, followed by its traceback if
            the message is shorter than three characters.
    """
    r, w = os.pipe()
    r, w = os.fdopen(r,'rb'), os.fdopen(w,'wb')
    if os.fork() == 0: # child
        r.close() # child writes
        title = "conc;%s;%s;%s;" % (corp.get_conffile(), q[0][0], q[0][1:])
        set_proctitle(title)
        # close stdin/stdout/stderr so that the webserver closes
        # connection to client when parent ends, comment for debugging
        os.close(0); os.close(1); os.close(2)
        try:
            cachefile, pidfile, server = add_to_map(_cache_dir, pid_dir,
                                                    subchash, q, -1)
            if type(server) == int:
                # conc got started meanwhile by another process
                w.write (str(server).encode())
                w.close()
                os._exit(0)
            sys.stderr = server.logfile
            conc = compute_conc (corp, q, _cache_dir, subchash,
                                 samplesize, fullsize, pid_dir, save)
            w.write (str(server.server_port).encode())
            w.close()
            server.timeout = 5
            server.conc = conc
            while True:
                server.handle_request()
                if conc.finished():
                    conc.save (cachefile)
                    break
            # update size in map file
            add_to_map (_cache_dir, pid_dir, subchash, q, conc.size())
            os.remove (pidfile)
            os._exit(0)
        except Exception as e:
            import traceback, pickle
            if not w.closed:
                stack = traceback.format_exception(*sys.exc_info())
                e = (e, stack)
                w.write (pickle.dumps(e))
                w.close()
            traceback.print_exc (None, open(pidfile, "a"))
            del_from_map (_cache_dir, subchash, q)
            os._exit(0)
    else: # parent
        w.close() # parent reads
        server_port = r.read()
        try:
            server_port = int (server_port.decode())
        except ValueError as msg:
            if not server_port:
                raise ValueError('Error while computing concordance')
            else:
                import pickle
                e = pickle.loads (server_port)
                args = ' '.join(e[0].args)
                if len(args) < 3:
                    args = args + '\n' + ''.join(e[1])
                raise Exception(args)
        r.close()
        conc = get_existing_conc (corp, subchash, q, _cache_dir, pid_dir,
                                  minsize, server_port)
        conc.port = server_port
        return conc

def get_conc (corp, minsize=None, q=[], fromp=0, pagesize=0, asyn=0, save=0, \
              _cache_dir='cache', samplesize=0, debug=False):
    """Return the concordance of a query chain, using the cache.

    With `save`, the longest prefix of `q` found in the cache is loaded
    (or fetched from the process still computing it), and only the rest of
    the chain is applied; the result of each further operation is added
    to the cache. Without `save` the cache is not used and the
    concordance is computed synchronously.

    Args:
        corp: the corpus or subcorpus (from CorpusManager.get_Corpus); its
            subchash, if any, keys the cache entries.
        minsize: number of lines needed before returning; -1: the finished
            concordance. Default: -1 if `q` has more than one operation or
            `asyn` is false, else fromp * pagesize.
        q: the query chain (see the module docstring).
        fromp, pagesize: page wanted, for the default of `minsize`.
        asyn: compute a single query in a background process and return
            as soon as `minsize` lines are there (only with `save`).
        save: use the cache.
        _cache_dir: root of the concordance cache; the corpus uses the
            subdirectory named after corp.corpname.
        samplesize: maximum number of hits of the query (0: no limit).
        debug: ignored.

    Returns:
        The PyConc, or None if `q` is empty.
    """
    if not q:
        return None
    q = tuple (q)
    if not minsize:
        if len(q) > 1 or not asyn: # subsequent concordance processing
                                    # by its methods needs whole concordance
            minsize = -1
        else:
            minsize = fromp * pagesize
    _cache_dir = _cache_dir + '/' + corp.corpname + '/'
    pid_dir = _cache_dir + "/run/"
    subchash = getattr(corp, 'subchash', None)
    conc = None
    fullsize = -1

    # try to locate concordance in cache
    if save:
        toprocess, conc = get_cached_conc(corp, subchash, q, _cache_dir,
                                          pid_dir, minsize)
        if toprocess == len(q):
            save = 0
        if not conc and q[0][0] == "R": # online sample
            q_copy = list(q)
            q_copy[0] = q[0][1:]
            t, c = get_cached_conc (corp, subchash, q_copy, _cache_dir,
                                    pid_dir, -1)
            if c:
                fullsize = c.fullsize()
    else:
        asyn = 0

    # cache miss or not used
    if not conc:
        toprocess = 1
        if asyn and len(q) == 1: # asynchronous processing
            conc = get_async_conc (corp, q, save, _cache_dir, pid_dir,
                                   subchash, samplesize, fullsize, minsize)
        else: # synchronous processing
            conc = get_sync_conc (corp, q, save, _cache_dir, pid_dir,
                                  subchash, samplesize, fullsize)

    # process subsequent concordance actions
    for act in range(toprocess, len(q)):
        command = q[act][0]
        getattr (conc, 'command_' + command) (q[act][1:]) # call command_*(query) from pyconc
        if command == 'a':# user specific/volatile actions, cannot save
            save = 0
        if save:
            cachefile, pidfile, server = add_to_map (_cache_dir, pid_dir,
                                                     subchash, q[:act + 1],
                                                     conc.size())
            if type(server) != int: # nobody started the computation yet
                conc.save (cachefile)
                os.remove (pidfile)
    return conc


def get_conc_desc (q=[], _cache_dir='cache', corpname='', subchash=None):
    """Describe the operations of a query chain.

    Operations without a description (e.g. 'd') are left out.

    Args:
        q: the query chain.
        _cache_dir: root of the concordance cache, for the sizes.
        corpname: corpus name (cache subdirectory).
        subchash: subcorpus hash of the cache entries.

    Returns:
        List of tuples (operation name, argument, url1p, url2p, size,
        form name, default attribute): size is the cached number of lines
        after the operation ('' if not cached); url2p is a list of
        ('q', operation) pairs reproducing the chain up to this
        operation; url1p (for query and random sample operations, else
        '') and form name refer to the form of the old HTML interface
        that created the operation.
    """
    desctext = {'q': 'Query',
                'a': 'Query',
                'R': 'Query',
                'r': 'Random sample',
                's': 'Sort',
                'S': 'Reverse',
                'f': 'Shuffle',
                'D': 'Subparts filter',
                'F': 'Filter all but first hit in the structure',
                'n': 'Negative filter',
                'N': 'Negative filter (excluding KWIC)',
                'p': 'Positive filter',
                'P': 'Positive filter (excluding KWIC)',
                'x': 'Switch KWIC',
                }
    forms = {'q': ('first_form', 'cql'),
             'a': ('first_form', 'cql'),
             'r': ('reduce_form', 'rlines'),
             }
    desc = []
    saved = load_map (_cache_dir + '/' + corpname + '/')
    q = tuple (q)

    for i in range (len(q)):
        size = saved.get ((subchash, q[:i+1]), ('',''))[1]
        # TODO: L operation is missing size
        opid = q[i][0]
        if opid == 'L':
            args = str(abs(int(q[i].split()[-1])))
        else:
            args = q[i][1:]
        url1p = [('q', qi) for qi in q[:i]]
        url2p = [('q', qi) for qi in q[:i+1]]
        op = desctext.get (opid)
        formname = forms.get(opid, ('',''))
        da = ''
        if formname[1]:
            if formname[1] == 'cql':
                if opid == 'a':
                    default_attr, url1args = args.split(',', 1)
                    args = url1args
                else: default_attr, url1args = 'word', args
                url1p.append (('queryselector', 'cqlrow'))
                url1p.append (('default_attr', default_attr))
                da = default_attr
            else:
                url1args = args
            url1p.append ((formname[1], url1args))
        if opid == 's' and args[0] != '*' and i > 0 and len (args.split()) > 2:
            op = 'Multilevel Sort'
        if op:
            if not formname[0]: url1p = ''
            desc.append ((op, args, url1p, url2p, size, formname[0], da))
    return desc

def get_full_ref (corp, pos):
    """Return the full reference of a token position.

    The reference consists of the attributes listed in FULLREF of the
    corpus configuration ('#' is the token number), preceded by the token
    number and the document number if FULLREF lacks them.

    Returns:
        {'Refs': list of {'name': label, 'id': attribute, 'val': value}},
        plus one key per FULLREF attribute (dots replaced by underscores)
        with its value.
    """
    data = {}
    fullref = corp.get_conf('FULLREF').split(',')
    ds = corp.get_conf('DOCSTRUCTURE')
    refs = [(n, str(pos) if n == '#' else corp.get_attr(n).pos2str(pos))
            for n in fullref]
    data['Refs'] = [{'name': n == '#' and 'Token number'
                             or corp.get_conf (n+'.LABEL') or n,
                     'id': n,
                     'val': v}
                    for n,v in refs]
    if ds + '#' not in fullref:
        data['Refs'].insert(0, {
            'name': 'Document number',
            'id': ds + '#',
            'val': str(corp.get_struct(ds).num_at_pos(pos))})
    if '#' not in fullref:
        data['Refs'].insert(0, {
            'name': 'Token number',
            'id': '#',
            'val': str(pos)})
    for n, v in refs:
        data[n.replace('.','_')] = v
    return data


def get_detail_context (corp, pos, hitlen=1,
                        detail_left_ctx=40, detail_right_ctx=40,
                        addattrs=[], structs='', detail_ctx_incr=60):
    """Return a wider context of a hit.

    The contexts are limited by MAXDETAIL of the corpus configuration
    (except for corpora whose name starts with 'user/') and by the start
    of the corpus. If WRAPDETAIL names a structure, its tags are shown.

    Args:
        corp: the corpus.
        pos: position of the first token of the hit.
        hitlen: number of tokens of the hit.
        detail_left_ctx, detail_right_ctx: context sizes in tokens.
        addattrs: positional attributes shown besides word.
        structs: comma-separated structures whose tags are shown.
        detail_ctx_incr: by how many tokens the links extend a context.

    Returns:
        {'content': list of {'str', 'class'[, 'color']} segments of left
        context, hit and right context (hit segments without a class get
        'coll'), 'leftlink' and 'rightlink' (parameter strings for a wider
        left or right context), 'wrapdetail' ('<structure>' or ''),
        'deletewrap' (if WRAPDETAIL is not in `structs`), 'pos',
        'maxcontext' (MAXDETAIL or 0), 'righttoleft' (if set for the
        corpus)}.
    """
    data = {}
    wrapdetail = corp.get_conf ('WRAPDETAIL')
    if wrapdetail:
        data['wrapdetail'] = '<%s>' % wrapdetail
        if not wrapdetail in structs.split(','): data['deletewrap'] = True
        structs = wrapdetail + ',' + structs
    else:
        data['wrapdetail'] = ''
    try:
        maxdetail = int (corp.get_conf ('MAXDETAIL'))
    except:
        maxdetail = 0
    if corp.corpname.startswith('user/'):
        maxdetail = 0
    if maxdetail:
        if detail_left_ctx > maxdetail:
            detail_left_ctx = maxdetail
        if detail_right_ctx > maxdetail:
            detail_right_ctx = maxdetail
    if detail_left_ctx > pos:
        detail_left_ctx = pos
    attrs = ','.join(['word'] + addattrs)
    cr = manatee.CorpRegion(corp, attrs, structs)
    region_left = tokens2strclass (cr.region (pos - detail_left_ctx, pos))
    region_kwic = tokens2strclass (cr.region (pos, pos + hitlen))
    region_right = tokens2strclass (cr.region(pos + hitlen,
                                              pos + hitlen + detail_right_ctx))
    for seg in region_left + region_kwic + region_right:
        seg['str'] = seg['str'].replace('===NONE===', '')
        if 'conc' in seg['class']:
            c = [x for x in seg['class'].split() if x.startswith('conc')][0]
            seg['color'] = c[4:]
            seg['class'] = seg['class'].replace(c, '').strip()
        elif '#' in seg['class']:
            c = [x for x in segment['class'].split() if x.startswith('#')][0]
            seg['color'] = c
            seg['class'] = seg['class'].replace(c, '').strip()
    for seg in region_kwic:
        if not seg['class']: seg['class'] = 'coll'
    data['content'] = region_left + region_kwic + region_right
    refbase = 'pos=%i;' % pos
    if hitlen != 1: refbase += 'hitlen=%i;' % hitlen
    data['leftlink'] = refbase + ('detail_left_ctx=%i;detail_right_ctx=%i'
                                  % (detail_left_ctx + detail_ctx_incr,
                                     detail_right_ctx))
    data['rightlink'] = refbase + ('detail_left_ctx=%i;detail_right_ctx=%i'
                                   % (detail_left_ctx,
                                      detail_right_ctx + detail_ctx_incr))
    if corp.get_conf('RIGHTTOLEFT') == '1': data['righttoleft'] = True
    data['pos'] = pos
    data['maxcontext'] = maxdetail
    return data


def fcs_search(corp, fcs_query, max_rec, start):
    """Search for the FCS operation searchRetrieve.

    The query is a term, a quoted phrase, 'attr=term', 'attr="phrase"' or
    'attr exact term'. Without an attribute, lemma is used if the corpus
    has it, else word. Each word of the term matches one token whose
    attribute value contains the word or, with 'exact', equals it. The
    records are taken from the first page of KWIC lines (kwicpage with its
    default page size).

    Args:
        corp: the corpus.
        fcs_query: the query; '+' is read as a space.
        max_rec: maximum number of records.
        start: index of the first record, counted from 0.

    Returns:
        List of (left context, KWIC, right context, references) tuples,
        each context being the text of its first segment.

    Raises:
        Exception(code, details, message) with an SRU diagnostic code:
        7 missing query, 10 query syntax error, 16 unsupported attribute,
        61 start beyond the records.
    """
    if not fcs_query:
        raise Exception(7, 'fcs_query', 'Mandatory parameter not supplied')
    query = fcs_query.replace('+', ' ') # convert URL spaces
    exact_match = False # attr=".*value.*"
    if 'exact' in query.lower() and not '=' in query: # lemma EXACT "dog"
        pos = query.lower().index('exact') # first occurence of EXACT
        query = query[:pos] + '=' + query[pos+5:] # 1st exact > =
        exact_match = True
    rq = '' # query for manatee
    try: # parse query
        if '=' in query: # lemma=word | lemma="word" | lemma="w1 w2" | word=""
            attr, term = query.split('=')
            attr = attr.strip()
            term = term.strip()
        else: # "w1 w2" | "word" | word
            if 'lemma' in corp.get_conf('ATTRLIST').split(','):
                attr = 'lemma'
            else:
                attr = 'word'
            term = query.strip()
        if '"' in attr:
            raise Exception
        if '"' in term: # "word" | "word1 word2" | "" | "it is \"good\""
            if term[0] != '"' or term[-1] != '"': # check q. marks
                raise Exception
            term = term[1:-1].strip() # remove quotation marks
            if ' ' in term: # multi-word term
                if exact_match:
                    rq = ' '.join(['[%s="%s"]' % (attr, t)
                            for t in term.split()])
                else:
                    rq = ' '.join(['[%s=".*%s.*"]' % (attr, t)
                            for t in term.split()])
            elif term.strip() == '': # ""
                raise Exception # empty term
            else: # one-word term
                if exact_match:
                    rq = '[%s="%s"]' % (attr, term)
                else:
                    rq = '[%s=".*%s.*"]' % (attr, term)
        else: # must be single-word term
            if ' ' in term:
                raise Exception
            if exact_match: # build query
                rq = '[%s="%s"]' % (attr, term)
            else:
                rq = '[%s=".*%s.*"]' % (attr, term)
    except: # there was a problem when parsing
        raise Exception(10, query, 'Query syntax error')
    if not attr in corp.get_conf('ATTRLIST'):
        raise Exception(16, attr, 'Unsupported index')
    try: # try to get concordance
        conc = get_conc(corp, q=['q' + rq])
    except Exception as e:
        raise Exception(10, repr(e), 'Query syntax error')
    page = kwicpage(conc) # convert concordance
    if len(page['Lines']) < start:
        raise Exception(61, 'startRecord', 'First record position out of range')

    return [(kwicline['Left'][0]['str'], kwicline['Kwic'][0]['str'],
            kwicline['Right'][0]['str'], kwicline['Refs'])
            for kwicline in page['Lines']][start:][:max_rec]


def fcs_scan(corpname, scan_query, max_ter, start):
    """List attribute values for the FCS operation scan.

    The query is 'attr=value', 'attr="value"' or 'attr exact value'. The
    value is used as a regular expression that must occur in the attribute
    value or, with 'exact', match all of it. Of the matching values, the
    100 most frequent ones with a frequency of at least 5 are listed.

    Args:
        corpname: corpus name.
        scan_query: the query; '+' is read as a space.
        max_ter: maximum number of values returned.
        start: index of the first value returned, counted from 0.

    Returns:
        List of [value, frequency] (strings).

    Raises:
        Exception(code, details, message) with an SRU diagnostic code:
        7 missing query, 10 query syntax error, 16 unsupported attribute.
    """
    if not scan_query:
        raise Exception(7, 'scan_query', 'Mandatory parameter not supplied')
    query = scan_query.replace('+', ' ') # convert URL spaces
    exact_match = False
    if 'exact' in query.lower() and not '=' in query: # lemma ExacT "dog"
        pos = query.lower().index('exact') # first occurence of EXACT
        query = query[:pos] + '=' + query[pos+5:] # 1st exact > =
        exact_match = True
    corp = manatee.Corpus(corpname)
    attrs = corp.get_conf('ATTRLIST').split(',') # list of available attrs
    try:
        if '=' in query:
            attr, value = query.split('=')
            attr = attr.strip()
            value = value.strip()
        else: # must be in format attr = value
            raise Exception
        if '"' in attr:
            raise Exception
        if '"' in value:
            if value[0] == '"' and value[-1] == '"':
                value = value[1:-1].strip()
            else:
                raise Exception
    except Exception as e:
        raise Exception(10, scan_query, 'Query syntax error')
    if not attr in attrs:
         raise Exception(16, attr, 'Unsupported index')
    import corplib
    if exact_match:
        wlpattern = '^' + value + '$'
    else:
        wlpattern = '.*' + value + '.*'

    wl = corp.get_attr(attr)
    sortfreq = wl.get_stat('frq')
    addfreqs = []
    nwre = None
    wlwords = []
    blacklist = []
    wlminfreq = 5
    wlmaxfreq = 0
    wlmaxitems = 100

    result_list, _, _ = corplib.manatee.wordlist (wl, wlpattern, addfreqs,
                              sortfreq, wlwords, blacklist, wlminfreq,
                              wlmaxfreq, wlmaxitems, nwre)
    return [d.split('\v') for d in result_list][start:][:max_ter]
