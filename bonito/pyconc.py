# Copyright (c) 2003-2024  Pavel Rychly, Vojtech Kovar, Milos Jakubicek
#                          Milos Husak, Vit Baisa

"""The concordance class of the API.

PyConc extends manatee.Concordance. It creates a concordance from the first
operation of a query chain (or loads a saved one), implements the further
operations as command_<code> methods, which conclib.get_conc calls in
turn, and computes frequency distributions (xfreq_dist) and collocations
(collocs) in the dict format of the API.
"""

import manatee, os, re
from butils import escape
from cql_checker import is_full_cql

class PyConc (manatee.Concordance):
    """A concordance of a corpus, with the operations of query chains.

    Operations (the code is the first character of a chain element, the
    rest its argument): s sort, S reverse the sort, d delete lines, D
    delete hits contained in other hits, F keep the first hit per
    structure, f shuffle, r random sample, x swap KWIC and collocation,
    p/n positive/negative filter, P/N the same with the KWIC excluded.

    Attributes:
        corpname: path of the corpus configuration file.
        pycorp: the corpus object it was created from (with the Python
            attributes added by CorpusManager); also keeps it alive.
        orig_corp: the corpus given as orig_corp, else pycorp.
        port: port of the ConcServer the concordance came from, or 0.
    """

    def __init__ (self, corp, action, params, sample_size=0, full_size=-1,
                  orig_corp=None):
        """Create or load a concordance.

        Args:
            corp: corpus or subcorpus.
            action: 'q' to evaluate the CQL query `params`; 'a' to
                evaluate a query given as '<attr>,<CQL>' with <attr> as
                the corpus default attribute (this changes the default
                attribute of `corp`); 'l' to load a saved concordance from
                `params`, a file name or file descriptor.
            params: see `action`.
            sample_size: maximum number of hits (0: no limit).
            full_size: -1 (default): the first sample_size hits are kept
                and the size of the whole result is counted; a positive
                value: the known size of the whole result, from which
                sample_size hits are drawn at random.
            orig_corp: stored as orig_corp.

        Raises:
            RuntimeError: unknown action.
        """
        self.corpname = corp.get_conffile()
        self.pycorp = corp
        self.port = 0
        if action == 'q':
            # query
            manatee.Concordance.__init__ (self, corp, params, sample_size, full_size)
        elif action == 'a':
            # query with a default attribute
            default_attr, query = params.split (',', 1)
            corp.set_default_attr (default_attr)
            manatee.Concordance.__init__ (self, corp, query, sample_size, full_size)
        elif action == 'l':
            # load from a file
            manatee.Concordance.__init__ (self, corp, params)
        else:
            raise RuntimeError('Unknown action')
        self.orig_corp = orig_corp or corp

    def command_s (self, options):
        """Sort by the criterion `options`, e.g. 'word/i 1>0~3>0'."""
        self.sort(options)

    def command_S (self, options):
        """Reverse the current sort order; `options` is ignored."""
        self.reverse ()

    def command_d (self, options):
        """Delete lines; calls delete_lines, which the bindings lack."""
        self.delete_lines (options)

    def command_D (self, options):
        """Delete hits that lie within other hits; `options` is ignored."""
        self.delete_subparts()

    def command_F (self, options):
        """Keep only the first hit in each structure named by `options`."""
        self.delete_struct_repeats (options)

    def command_f (self, options):
        """Shuffle the lines randomly; `options` is ignored."""
        self.shuffle()
        
    def command_r (self, options):
        """Keep a random sample of `options` lines, or 'N%' percent."""
        self.reduce_lines (options)
        
    def command_x (self, options):
        """Swap the KWIC with collocation number `options`."""
        self.swap_kwic_coll (int(options))

    def command_n (self, options):
        """Negative filter; see pn_filter."""
        self.pn_filter (options, 0)

    def command_p (self, options):
        """Positive filter; see pn_filter."""
        self.pn_filter (options, 1)

    def command_N (self, options):
        """Negative filter ignoring matches overlapping the KWIC."""
        self.pn_filter (options, 0, True)

    def command_P (self, options):
        """Positive filter ignoring matches overlapping the KWIC."""
        self.pn_filter (options, 1, True)

    def pn_filter (self, options, ispositive, excludekwic = False):
        """Keep the lines with (or without) a match of a query nearby.

        The query is evaluated in a window around each hit and recorded as
        a new collocation; then the lines are deleted for which it is
        missing (positive filter) or present (negative filter).

        Args:
            options: '<from> <to> <rank> <CQL>'. from and to are positions
                relative to the hit, e.g. '-5' and '5', or '0<0' and '0>0'
                for its first and last token; a bare positive from is read
                as relative to the end of the hit. rank selects the match:
                n > 0 the n-th from the left, n < 0 the n-th from the
                right, 0 one spanning exactly the window.
            ispositive: 1 for a positive, 0 for a negative filter.
            excludekwic: ignore matches that overlap the hit.

        Raises:
            Exception: the query is not full CQL (see
                cql_checker.is_full_cql).
        """

        lctx, rctx, rank, query = options.split (None, 3)
        if lctx.isdigit() and int(lctx) > 0: lctx = lctx + '>0'
        if rctx.isdigit() and int(rctx) < 0: rctx = rctx + '<0'
        collnum = self.numofcolls() +1

        if not is_full_cql(query):
            # filter does not support default_attr query (reason: cache not storing default_attr)
            raise Exception(f'Filter: {query} error. Only full CQL queries are supported in filtering.')

        self.pycorp.set_default_attr(self.pycorp.get_conf('DEFAULTATTR'))
        self.set_collocation (collnum, query +';', lctx, rctx, int(rank),
                              excludekwic)
        self.delete_pnfilter (collnum, ispositive)

    def xfreq_dist (self, crit, limit=1, sortkey='f', ml='', ftt_include_empty='', wlmaxfreq=0):
        """Compute the frequency distribution of the hits by a criterion.

        Args:
            crit: frequency criterion, pairs of attribute (with optional
                '/flags') and position, e.g. 'word/i 0~0>0' or
                'doc.file 0'.
            limit: minimum frequency of an item.
            sortkey: a column number (sort by that value, ascending), or
                'frq' or 'rel' (descending); anything else means 'frq'.
            ml: if true, rel and reltt are not computed.
            ftt_include_empty: with limit 0 and a structure attribute as
                first criterion, add its values that do not occur, with
                frequency 0.
            wlmaxfreq: maximum frequency of an item (0: no limit).

        Returns:
            {} if there are no items; else {'Head': column descriptions,
            'Items': list of {'Word': [{'n': value}] per criterion level,
            'frq', 'norm', 'rel', 'reltt'}, 'total': number of items,
            'totalfrq': sum of all frequencies}. norm is the size of the
            text type in tokens; rel compares the item's share of the hits
            with its text type's share of the corpus (100 = as expected);
            reltt is the frequency per million tokens of the text type.
            rel and reltt are 0 without norms. Multi-token values are
            joined by two spaces.
        """
        words = manatee.StrVector()
        freqs = manatee.NumVector()
        norms = manatee.NumVector()
        self.pycorp.freq_dist (self.RS(), crit, limit, words, freqs, norms)
        if not len (freqs):
            return {}
        
        sumf = sum(freqs)
        sumn = self.pycorp.search_size()
        maxf = max(freqs)
        has_norms = sum(norms) > 0

        attrs = crit.split()
        def label (attr):
            if '/' in attr:
                attr = attr [:attr.index('/')]
            return self.pycorp.get_conf (attr + '.LABEL') or attr
        head = [{'n': label (attrs[x]), 's': x/2, 'id': attrs[x]}
                for x in range(0, len(attrs), 2)]
        head.append ({'n': 'Frequency', 's': 'frq'})

        wlmaxfreq = wlmaxfreq or maxf
        if (has_norms and not(ml)):
            for index, nf in enumerate(norms):
                if nf == 0:
                    norms[index] = 100000

            head.append ({'n': ('Rel [%]'), 's': 'rel'})
            lines = []
            for w,f,nf in zip (words, freqs, norms):
                if f <= wlmaxfreq:
                    line = {'Word':[{'n': '  '.join(n.split('\v'))} for n in w.split('\t')],
                            'frq': f,
                            'norm': nf}
                    # f - word frequency according to query
                    # sumf - word frequency from whole corpus
                    # nf - norm frequency - number of tokens in textype
                    # sumn - number of tokens in whole corpus
                    line['rel'] = round((float(f)/float(sumf))/(float(nf)/float(sumn))*100, 5)
                    line['reltt'] = float(f)/float(nf) * 1000000
                    lines.append(line)
        else:
            lines = [{'Word':[{'n': '  '.join(n.split('\v'))} for n in w.split('\t')],
                      'frq': f, 'rel': 0, 'reltt': 0, 'norm': nf}
                     for w,f,nf in zip (words, freqs, norms) if f <= wlmaxfreq]

        if ftt_include_empty and limit == 0 and '.' in attrs[0]:
            attr = self.pycorp.get_attr(attrs[0])
            all_vals = [attr.id2str(i) for i in range(attr.id_range())]
            used_vals = [line['Word'][0]['n'] for line in lines]
            for v in all_vals:
                if v in used_vals: continue
                line = {'Word': [{'n': v}],
                        'frq': 0, 'rel': 0, 
                        'reltt': 0, 'norm': 0
                        }
                lines.append(line)

        if (sortkey.isdigit()) and (int(sortkey)<len(lines[0]['Word'])):
            sortkey = int (sortkey)
            lines = [(x['Word'][sortkey]['n'], x) for x in lines]
            lines.sort()
        else:
            if sortkey not in ('frq', 'rel'):
                sortkey = 'frq'
            lines = [(x[sortkey], x) for x in lines]
            lines.sort(key=lambda x: x[0])
            lines.reverse()

        return {'Head': head, 'total': len(lines), 'totalfrq': sum(freqs),
                'Items': [x[1] for x in lines]}


    def xdistribution (self, xrange, yrange):
        """Return the distribution of the hits over the corpus.

        Args:
            xrange: number of equal parts the corpus is divided into.
            yrange: the counts are scaled to 0 .. yrange-1.

        Returns:
            List of (scaled number of hits, index of the first line in the
            part) per part.
        """
        begs = manatee.IntVector (xrange)
        vals = manatee.IntVector (xrange)
        self.distribution (vals, begs, yrange)
        return list(zip(vals, begs))

    def collocs (self, cattr='-', csortfn='m', cbgrfns='mt',
                 cfromw=1, ctow=1, cminfreq=5, cminbgr=3, cmaxitems=30):
        """Compute the collocation candidates of the hits.

        Args:
            cattr: positional attribute of the collocates ('-': the
                default attribute).
            csortfn: code of the statistic to sort by.
            cbgrfns: codes of the statistics to compute: t T-score, m MI,
                3 MI3, l log likelihood, s minimum sensitivity, p MI.log_f,
                r relative frequency, f absolute frequency, d logDice.
            cfromw, ctow: window relative to the hit, e.g. -5 and 5.
            cminfreq: minimum frequency of a collocate in the corpus.
            cminbgr: minimum co-occurrence count.
            cmaxitems: maximum number of collocates.

        Returns:
            {'Head': column descriptions, 'Items': list of {'str':
            collocate, 'freq': co-occurrence count, 'coll_freq': frequency
            of the collocate, 'Stats': [{'s': value as '%.5f', 'n': code}],
            'pfilter', 'nfilter': P and N filter operations (without the
            KWIC) for lines with and without the collocate}}.
        """
        statdesc = {'t': 'T-score',
                    'm': 'MI',
                    '3': 'MI3',
                    'l': 'log likelihood',
                    's': 'min. sensitivity',
                    'p': 'MI.log_f',
                    'r': 'relative freq.',
                    'f': 'absolute freq.',
                    'd': 'logDice',
                    }

        items=[]
        colls = manatee.CollocItems (self, cattr, csortfn, cminfreq, cminbgr,
                                     cfromw, ctow, cmaxitems)
        qfilter = '%%s%i %i 1 [%s="%%s"]' % (cfromw, ctow, cattr)
        while not colls.eos():
            items.append ({'str': colls.get_item(), 'freq': colls.get_cnt(),
                           'coll_freq' : colls.get_freq(),
                           'Stats': [{'s': '%.5f' % colls.get_bgr(s), 'n': s}
                                     for s in  cbgrfns],
                           'pfilter': qfilter % ('P',escape(colls.get_item())),
                           'nfilter': qfilter % ('N',escape(colls.get_item()))
                           })
            colls.next()
        head = [{'n': ''},
                {'n': 'Cooccurrence count', 's': 'f',
                 'style': ' style="word-wrap: break-word; width: 5em;"'},
                {'n': 'Candidate count', 's': 'F',
                 'style': ' style="word-wrap: break-word; width: 5em;"'}] \
               + [{'n': statdesc.get(s,s), 's': s} for s in cbgrfns]
        return {'Head': head, 'Items': items}
