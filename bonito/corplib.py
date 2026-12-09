#!/usr/bin/python3
# Copyright (c) 2003-2019  Pavel Rychly, Vojtech Kovar, Milos Jakubicek
#                          Milos Husak, Vit Baisa

"""Corpora, subcorpora and corpus statistics for the API.

CorpusManager opens corpora and subcorpora by name and lists and finds
subcorpus files. A subcorpus of corpus <corp> is a file <dir>/<corp>/<f>.subc
in one of the user subcorpus directories of the request (subcpath), or
<f>.subc in the SUBCBASE directory of the corpus, where <f> is the
subcorpus name quoted with quote_plus. Next to it, <f>.subcdef holds its
definition (see manatee/doc/subcdef.txt), from which it can be rebuilt,
<f>.used marks its last use, and the frequency files of the subcorpus are
named <f>.<attr>.<type>.

The module functions read the corpus configuration (corpconf_pairs,
get_corp_info, texttype_values), suggest attribute values (attr_vals),
read and write subcorpus definitions (save_subcdef, parse_subcdef), read
precomputed trends (get_trends), and check for statistics and FSA files
that are missing. Missing files are computed by background jobs on the
job server, started with run_bgjob: mkstats (frequency statistics),
mktokencov (structure norms), genngr (n-grams), mktrends (trends),
lex2fsa and ngr2fsa (FSA indexes).
"""

import manatee
import os, sys, glob
import time
from manatee import regexp_pattern

try:
    from hashlib import md5
except ImportError:
    from md5 import new as md5
from butils import *

DEFAULTMAXLISTSIZE = 150

class CorpusManager:
    """Opens corpora and subcorpora for one request.

    get_Corpus records problems with the requested subcorpus in the
    attributes missing_subc_error, obsolete_subcorp, obsolete_has_subcdef
    and subcdef, which the caller (ConcCGI._corp) checks afterwards.
    Corpus objects it returns carry the extra Python attributes corpname
    and cm (this manager); subcorpus objects also corp, spath, subcname,
    subcdef and subchash.
    """
    def __init__ (self, corplist=['susanne'], subcpath=[],
                  jobclient=None, abs_corpname=None):
        """Create the manager.

        Args:
            corplist: names of the corpora offered by the API.
            subcpath: list of user subcorpus directories to search; the
                last one is that of the current user.
            jobclient: JobClient for background jobs (see run_bgjob).
            abs_corpname: function that checks a corpus name and returns
                the name or path to open (required by get_Corpus).
        """
        self.corplist = corplist
        self.subcpath = subcpath
        self.missing_subc_error = ''
        self.jobclient = jobclient
        self.obsolete_subcorp = ''
        self.obsolete_has_subcdef = False
        self.abs_corpname = abs_corpname

    def default_subcpath(self, corp):
        """Return the directory of the subcorpora that come with a corpus.

        That is SUBCBASE of the corpus configuration (by default the
        directory subcorp in the corpus data directory).

        Args:
            corp: corpus object or corpus name.
        """
        if type(corp) in (type(''), type('')): corp = self.get_Corpus (corp)
        if corp.get_conf('SUBCBASE'): return corp.get_conf('SUBCBASE')
        cpath = corp.get_conf('PATH')
        return os.path.join(cpath, 'subcorp')

    def get_Corpus (self, corpname, subcname='', complement=False):
        """Open a corpus or one of its subcorpora.

        Also sets the encoding of the manatee module to the corpus
        ENCODING. The subcorpus is looked for in the user subcorpus
        directories, then in the SUBCBASE directory of the corpus:

        - If its .subc file exists, a manatee.SubCorpus is returned and
          its .used file is created or emptied. If the file lies in the
          current user's directory and is older than the lexicon of the
          corpus's DEFAULTATTR, obsolete_subcorp is set, and
          obsolete_has_subcdef if it has a definition file.
        - If only its definition file exists, obsolete_subcorp,
          obsolete_has_subcdef and subcdef are set and the whole corpus is
          returned (the caller rebuilds the subcorpus).
        - Otherwise missing_subc_error is set and the whole corpus is
          returned.

        Args:
            corpname: corpus name, or 'corpus:subcorpus'.
            subcname: subcorpus name, unless `corpname` contains one.
            complement: open the rest of the corpus instead of the
                subcorpus.

        Returns:
            A manatee.Corpus or manatee.SubCorpus with the extra attributes
            listed in the class docstring. subcdef is (name, structure,
            query) from the definition file; subchash is the MD5 digest of
            the .subc file and the complement flag, a key of the
            concordance cache.
        """
        if ':' in corpname:
            corpname, subcname = corpname.split(':',1)
        corp = manatee.Corpus (self.abs_corpname(corpname))
        manatee.setEncoding(corp.get_conf('ENCODING'))
        corp.corpname = str(corpname) # never unicode (paths)
        corp.cm = self
        dsubcpath = self.default_subcpath (corp)
        if subcname:
            import urllib.request, urllib.parse, urllib.error
            user_subcpath = self.subcpath[-1]
            qsubcname = urllib.parse.quote_plus(subcname)
            for sp in self.subcpath + [dsubcpath]:
                if sp == dsubcpath:
                    spath = os.path.join (sp, qsubcname + '.subc')
                else:
                    spath = os.path.join (sp, corpname, qsubcname + '.subc')
                if os.path.isfile (spath):
                    sctime = time.gmtime(os.stat(spath).st_mtime)
                    dafile = os.path.join(corp.get_conf('PATH'),
                            corp.get_conf('DEFAULTATTR') + '.lex')
                    if user_subcpath in spath and sctime < time.gmtime(os.stat(dafile).st_mtime):
                        self.obsolete_subcorp = subcname
                        if os.path.exists(spath + 'def'):
                            self.obsolete_has_subcdef = True
                    subc = manatee.SubCorpus (corp, spath, complement)
                    subc.corp = corp
                    subc.spath = spath
                    try: open(spath[:-4] + 'used', 'w')
                    except: pass
                    subc.corpname = str(corpname) # never unicode (paths)
                    subc.subcname = subcname
                    subc.cm = self
                    if os.path.exists(spath + 'def'):
                        subc.subcdef = parse_subcdef(qsubcname, spath + 'def')
                    else:
                        subc.subcdef = [qsubcname, "", ""]
                    compl = complement and b'1' or b''
                    subc.subchash = md5(open(spath, 'rb').read()+compl).digest()
                    return subc
                elif os.path.exists(spath + 'def'):
                    self.obsolete_subcorp = subcname
                    self.obsolete_has_subcdef = True
                    self.subcdef = parse_subcdef(qsubcname, spath + 'def')
                    break
            if not self.obsolete_subcorp or not self.obsolete_has_subcdef:
                self.missing_subc_error = 'Subcorpus "%s" not found' % subcname
            return corp
        else:
            return corp

    def corplist_with_names (self, conf_options=[]):
        """Return id, name and chosen configuration values of all corpora.

        Args:
            conf_options: corpus configuration options to include, e.g.
                ['LANGUAGE']; their keys are lowercased.

        Returns:
            List of {'id': corpus name, 'name': NAME of the corpus, option:
            value ...}, sorted by id; for a corpus that cannot be opened
            only id and name (both the corpus name).
        """
        cl = []
        for c in self.corplist:
            try:
                mc = manatee.Corpus(self.abs_corpname(c))
                cinf = {'id': c,
                        'name': mc.get_conf('NAME') or c}
                cinf.update([(o.lower(), mc.get_conf(o)) for o in conf_options])
            except:
                cinf = {'id': c, 'name': c}
            cl.append (cinf)
        return sorted(cl, key=lambda d: d['id']) 

    def subcorpora (self, corpname):
        """Return the subcorpus files of a corpus.

        Returns:
            List of (path, kind): kind 1 for a .subc file in a user
            subcorpus directory, 2 for a .subcdef file there without a
            .subc file, 0 for a .subc file in the SUBCBASE directory of the
            corpus.
        """
        # we must encode for glob.glob otherwise it fails for non-ascii files
        subc = []
        for sp in self.subcpath:
            subc += [(x, 1) for x in\
                    glob.glob(os.path.join(sp, corpname, '*.subc'))]
            subc += [(x, 2) for x in\
                    glob.glob(os.path.join(sp, corpname, '*.subcdef'))\
                    if not os.path.exists(x[:-3])]
        subc += [(x, 0) for x in glob.glob(os.path.join(\
                self.default_subcpath(corpname), '*.subc'))]
        return subc

    def subcorp_names (self, corpname, subcorp_id2name={}):
        """List the subcorpora of a corpus, without instant subcorpora.

        Args:
            corpname: corpus name.
            subcorp_id2name: display names by subcorpus ID (stored as a
                user option).

        Returns:
            List of {'n': ID (the unquoted file name), 'name': display name
            or ID, 'user': kind as in subcorpora}, sorted by ID. Names
            starting or ending with '###' are left out.
        """
        from urllib.parse import unquote_plus
        out = []
        for s in self.subcorpora(corpname):
            subc_id = unquote_plus(os.path.splitext(os.path.basename(s[0]))[0])
            name = subcorp_id2name.get(subc_id, subc_id)
            if not subc_id.startswith("###") and not subc_id.endswith("###"):
                out.append({'n': subc_id, 'name': name, 'user': s[1]})
        return sorted(out, key=lambda x:x['n'])

    def find_same_subcorp_file (self, corpname, scpath, user="**", attr=None, frqtype=None, subcfilter="*"):
        """Find another subcorpus file with the same content as `scpath`.

        Searches <base>/<user>/<corpname>/<subcfilter>.subc, where <base>
        is the parent of the current user's subcorpus directory, so by
        default the subcorpora of all users.

        Args:
            corpname: corpus name.
            scpath: path of the .subc file to compare.
            user: glob pattern for the user directory.
            attr, frqtype: if given, only a subcorpus for which the
                frequency file <f>.<attr>.<frqtype> exists counts (the
                part of frqtype after ':' is dropped).
            subcfilter: glob pattern for the file name.

        Returns:
            Path of the first match, or None.
        """
        basedir = os.path.dirname (self.subcpath[-1].rstrip('/'))
        scsize = os.path.getsize (scpath)
        scdata = open(scpath, "rb").read()
        if frqtype:
            frqtype = frqtype.split(":")[0]

        for f in glob.glob (basedir + '/%s/%s/%s.subc' % (user, corpname, subcfilter), recursive=True):
            if f == scpath: continue
            if os.path.getsize(f) != scsize: continue
            if frqtype:
                filename = f[:-4] + attr + '.' + frqtype
            else:
                filename = f
            if not os.path.isfile(filename):
                continue
            # now, f has same size and the required freq file exists
            if open(f, "rb").read() == scdata:
                return f
        return None

def corpconf_pairs (corp, label):
    """Split a corpus configuration value into pairs.

    The value is a list whose first character is the separator, e.g. the
    WPOSLIST value ',noun,N.*,verb,V.*' gives [['noun', 'N.*'], ['verb',
    'V.*']]. A value of up to two characters gives [].
    """
    val = corp.get_conf(label)
    if len(val) > 2:
        val = val[1:].split(val[0])
    else:
        val = ''
    return [val[i:i+2] for i in range (0, len(val), 2)]

def attr_vals (corpname, avattr, avpattern, avmaxitems, avfrom, icase=1):
    """Return values of an attribute that match a pattern (suggestions).

    Args:
        corpname: corpus name or path for manatee.Corpus.
        avattr: positional attribute or structure attribute
            ('struct.attr').
        avpattern: regular expression the whole value must match.
        avmaxitems: maximum number of values.
        avfrom: number of matching values to skip.
        icase: match case-insensitively.

    Returns:
        {'query': avpattern, 'suggestions': list of values,
        'no_more_values': whether all matches have been returned}.
    """
    c = manatee.Corpus (corpname)
    attr = c.get_attr (avattr, True)
    gen = attr.regexp2ids (avpattern.strip(), icase)
    items = []
    while not gen.end() and avmaxitems > 0:
        if avfrom > 0:
            gen.next()
            avfrom -= 1
            continue
        items.append (attr.id2str(gen.next()))
        avmaxitems -= 1
    return {'query': avpattern,
            'suggestions': items,
            'no_more_values': gen.end()}

def texttype_values (corp, subcorpattrs, list_all=False, hidenone=True):
    """Describe the text types (structure attributes) of a corpus.

    Uses the corpus configuration options of each attribute: LABEL,
    ATTRDOC (an HTML file whose content is returned, or a text),
    ATTRDOCLABEL, MAXLISTSIZE, TEXTBOXLENGTH, HIERARCHICAL, MULTIVALUE,
    MULTISEP and NUMERIC, and DIACHRONIC of the corpus.

    Args:
        corp: the corpus.
        subcorpattrs: structure attributes in SUBCORPATTRS syntax: lines
            separated by ',', attributes within a line by '|'; an
            attribute prefixed with '*' gets 'slurp' and its predecessor
            'continue'. '#' alone gives [].
        list_all: list the values even of attributes with many values.
        hidenone: leave out the values '' and '===NONE==='.

    Returns:
        List of {'Line': [attribute dicts]}. An attribute dict has name,
        label, attr_doc, attr_doc_label and either textboxlength (the
        attribute has TEXTBOXLENGTH or more values than MAXLISTSIZE,
        default 150, and is neither hierarchical, diachronic nor
        requested with list_all) or Values: a list of {'v': value}
        sorted by value (for NUMERIC attributes by the first number in
        the value, given as 'sort'), or for HIERARCHICAL attributes a
        tree from get_attr_hierarchy plus 'hierarchical' with the
        separator. Values containing MULTISEP are left out.
    """
    if subcorpattrs == '#': return []
    attrlines = []
    for subcorpline in subcorpattrs.split(','):
        attrvals = []
        for n in subcorpline.split('|'):
            if n in ('', '#'):
                continue
            slurp = 0
            if n.startswith('*'):
                n = n[1:]
                slurp = 1
            attr = corp.get_attr (n)

            attr_doc = corp.get_conf(n+'.ATTRDOC')
            if attr_doc and os.path.exists(attr_doc):
                with open(attr_doc, 'r') as attr_html:
                    attr_doc = attr_html.read()

            attrval = { 'name': n,
                        'label': corp.get_conf (n+'.LABEL') or n,
                        'attr_doc': attr_doc,
                        'attr_doc_label': corp.get_conf (n+'.ATTRDOCLABEL'),
                      }
            if slurp:
                attrval['slurp'] = 1
                if attrvals: attrvals[-1]['continue'] = 1
            try:
                maxlistsize = int(corp.get_conf (n+'.MAXLISTSIZE'))
            except ValueError:
                maxlistsize = DEFAULTMAXLISTSIZE
            hsep = corp.get_conf(n+'.HIERARCHICAL')
            multisep = ''
            if corp.get_conf(n+'.MULTIVALUE').startswith(('y', 'Y', '1')):
                multisep = corp.get_conf(n+'.MULTISEP')
            diachronic = n in corp.get_conf('DIACHRONIC').split(',')
            if not hsep and not list_all and not diachronic \
                                and (corp.get_conf (n+'.TEXTBOXLENGTH')
                                      or attr.id_range() > maxlistsize):
                attrval ['textboxlength'] = (corp.get_conf (n+'.TEXTBOXLENGTH')
                                             or 24)
            else: # list of values
                if corp.get_conf(n+'.NUMERIC'):
                    vals = []
                    for i in range(attr.id_range()):
                        import re
                        val = attr.id2str(i)
                        numstr = re.match('\\D*(\\d*)', val).group(1)
                        num = 999999999999
                        if numstr:
                            num = int(numstr)
                        vals.append({'v': val, 'sort': num})
                elif hsep: # hierarchical
                    vals = [{'v': attr.id2str(i)}
                                  for i in range(attr.id_range())
                                  if not multisep in attr.id2str(i)]
                else:
                    vals = [{'v': attr.id2str(i)}
                            for i in range(attr.id_range())
                            if not (multisep and multisep in attr.id2str(i))]
                if hidenone: # hide empty + ===NONE===
                    i = 0
                    while i < len(vals):
                        if vals[i]['v'] in ('', '===NONE==='): del vals[i]
                        else: i += 1
                if hsep: # hierarchical
                    attrval ['hierarchical'] = hsep
                    attrval ['Values'] = get_attr_hierarchy(vals, hsep)
                else:
                    vals.sort(key=lambda x: (x.get('sort', 0), x['v']))
                    attrval ['Values'] = vals
            attrvals.append (attrval)
        attrlines.append ({'Line': attrvals})
    return attrlines

def get_attr_hierarchy(vals, hsep):
    """Build a tree from hierarchical attribute values.

    For example the values 'a', 'a/b', 'a/c' with separator '/' give
    {'a': {'b': {}, 'c': {}}}. A value whose parent is not itself a value
    is stored with the rest of its path as key at the deepest level found.

    Args:
        vals: list of {'v': value}.
        hsep: separator of the hierarchy levels.

    Returns:
        Nested dict; leaves are empty dicts.
    """
    result = {}
    values = set([])
    for v in vals:
        values.add(v['v'])
    for value in sorted(values):
        level = result
        while hsep in value:
            key, value = value.split(hsep, 1)
            try: level = level[key]
            except: value = key + hsep + value; break
        level[value] = {}
    return result

def get_freqpath (c, attrname):
    """Return the path prefix of the frequency files of an attribute.

    That is <f>.<attr> for a subcorpus (SUBCPATH ends with the dot) and
    <PATH><attr> for a corpus; the frequency type is appended to it as
    extension, e.g. '.frq'.
    """
    subcpath = c.get_conf("SUBCPATH")
    if subcpath:
        return subcpath + attrname
    return c.get_conf('PATH') + attrname

def create_mkstats_cmd (corp, attrname, freqtype):
    """Return the mkstats command for a missing frequency file.

    For a subcorpus, the file is copied instead from an identical
    subcorpus of another user that has it (find_same_subcorp_file),
    together with its .frq64 file if there is one.

    Args:
        corp: corpus or subcorpus.
        attrname: attribute name.
        freqtype: frequency type, e.g. 'frq', 'docf', 'arf', 'token:l'.

    Returns:
        'mkstats <configuration file> <attr> <freqtype> [<subc file>]',
        or None if the file exists or has been copied.
    """
    outfilename = get_freqpath (corp, attrname)
    if os.path.isfile (outfilename + "." + freqtype): # XXX this is not enough, the computation can finish anytime after this call and before jobrunner checks for it, needs to be handled in jobrunner
        return
    path = ""
    if hasattr(corp, 'spath'):
        path = "'%s'" % corp.spath
        same = corp.cm.find_same_subcorp_file (corp.corpname, corp.spath, attr=attrname, frqtype=freqtype)
        if same:
            same = same[:-4] + attrname
            from shutil import copyfile
            freqtype = freqtype.split(":")[0] # e.g. star:f
            copyfile (same + "." + freqtype, outfilename + "." + freqtype)
            try: copyfile (same + '.frq64', outfilename + '.frq64')
            except: pass
            return
    return "mkstats %s %s %s %s" % (corp.get_confpath(), attrname, freqtype,
                                    path)

def compute_trends(corp, user, sattr, tattr, method, subcpath, url):
    """Start a background job computing trends (mktrends).

    Args:
        corp: the corpus.
        user: ignored (see run_bgjob).
        sattr: structure attribute giving the time periods.
        tattr: positional attribute whose values get trends.
        method: trend method, e.g. 'mkts_all'.
        subcpath: path of the .subc file, or ''.
        url: result URL for the job.

    Returns:
        Job info dict, see run_bgjob.
    """
    cmd = "mktrends %s %s %s %s 5 0.15 '%s'" % (corp.get_confpath(), sattr, tattr,
            method, subcpath)
    cmd_desc = corp.get_conf('NAME')
    desc = 'Trends (%s)' % cmd_desc
    return run_bgjob(user, corp, cmd, desc, url)

def compute_norms(corp, user, struct, subcpath, url):
    """Start a background job computing the norms of a structure.

    Runs 'mktokencov <conf> <struct> [-s <subc file>]', which counts the
    tokens covered by each value of the structure's attributes; relative
    frequencies of text types are based on these counts.

    Args:
        corp: the corpus.
        user: ignored (see run_bgjob).
        struct: structure name.
        subcpath: path of the .subc file, or ''.
        url: result URL for the job.

    Returns:
        Job info dict, see run_bgjob.
    """
    cmd_desc = corp.get_conf('NAME')
    subcmd = ""
    if subcpath:
        subcmd += "-s '%s'" % subcpath
    cmd = "mktokencov %s %s %s" % (corp.get_confpath(), struct, subcmd)
    desc = "Norms (%s)" % cmd_desc
    return run_bgjob(user, corp, cmd, desc, url)

def compute_ngrams (user, corp, attrname, url):
    """Start a background job computing the n-grams of an attribute.

    Runs genngr, writing <PATH><attr>.ngr*; the minimum frequency is
    max(2, int(log(corpus size, 60))).

    Args:
        user: ignored (see run_bgjob).
        corp: the corpus.
        attrname: positional attribute.
        url: result URL for the job.

    Returns:
        Job info dict, see run_bgjob.
    """
    from math import log
    th = max(2, int(log(corp.size(), 60))) # dynamic threshold
    cmd = " ".join(['genngr', corp.get_confpath(), attrname, str(th),
                    corp.get_conf("PATH") + attrname + ".ngr"])
    desc = "N-grams computation ('%s' attribute)" % attrname
    return run_bgjob (user, corp, cmd, desc, url)

def get_stat_desc (stat):
    """Return a description of a frequency type, e.g. 'frequency' for frq."""
    return {'arf':'average reduced frequency',
            'frq':'frequency',
            'docf':'document frequency',
            'rnk':'score'}.get(stat, stat)

def compute_freqfile (user, corp, attrname, freqtype, url):
    """Start a background job computing a missing frequency file.

    Args:
        user: ignored (see run_bgjob).
        corp: corpus or subcorpus.
        attrname: attribute name.
        freqtype: frequency type, see create_mkstats_cmd.
        url: result URL for the job.

    Returns:
        Job info dict (see run_bgjob), or None if nothing needs to be
        computed.
    """
    freqdesc = get_stat_desc (freqtype)
    cmd = create_mkstats_cmd (corp, attrname, freqtype)
    if not cmd:
        return None
    desc = "(Sub)corpus (%s)" % freqdesc
    return run_bgjob (user, corp, cmd, desc, url)

def run_bgjob (user, corp, cmd, desc, url):
    """Submit a shell command as a background job to the job server.

    Uses the job client of the corpus manager (corp.cm.jobclient), which
    supplies the user. If the job server reports the same job as running
    already, its progress is returned instead.

    Args:
        user: ignored.
        corp: corpus object from CorpusManager.get_Corpus.
        cmd: the command line.
        desc: description of the job.
        url: result URL for the job (see UserCGI.get_url).

    Returns:
        {'progress': percentage as a string, 'jobid', 'notifyme',
        'esttime': estimated time, 'desc'}.
    """
    from urllib.parse import unquote_plus
    job = corp.cm.jobclient.request ("new_job",
            {"cmd" : cmd, "url" : url,
             "corpus" : corp.get_conf("NAME"), "desc" : desc})
    if job[1] == 200: # new process started:
        return {"progress": '0', "jobid": job[0], "notifyme": False,
                "esttime": "N/A", "desc": unquote_plus(desc)}
    else: # already running
        job = corp.cm.jobclient.request ("job_progress", {"jobid" : job[0]})
        import json
        job = json.loads(job[0])
        return {"progress": job[0]["progress"], "jobid": job[0]["jobid"],
                "notifyme": job[0].get("notifyme", False),
                "esttime": job[0]["esttime"], "desc": unquote_plus(desc)}

def parse_sizes(sizes_string):
    """Parse the sizes file of a corpus (Corpus.get_sizes()).

    Returns:
        Tuple (sizes, alsizes): sizes maps names such as tokencount,
        wordcount, doccount to ints (from lines with two fields);
        alsizes lists (field 3, int(field 2), int(field 4)) for lines with
        four fields, the sizes of the alignment with a parallel corpus.
    """
    sizes = {}
    alsizes = []
    for sizesline in sizes_string.split('\n'):
        sls = sizesline.strip().split()
        if len(sls) == 2:
            sizes[sls[0]] = int(sls[1])
        elif len(sls) == 4:
            alsizes.append((sls[2], int(sls[1]), int(sls[3])))
    return sizes, alsizes

def get_corp_info(corp, registry=0, corpcheck=0, struct_attr_stats=0):
    """Collect information about a corpus for the corp_info endpoint.

    Args:
        corp: corpus or subcorpus.
        registry: add the corpus configuration file, as written
            (registry_text) and as parsed by Manatee (registry_dump).
        corpcheck: add the warnings and errors of the last corpus check in
            the newest compilation log (last_corpcheck, see
            butils.get_last_corpcheck).
        struct_attr_stats: add the sizes of structures and the numbers of
            values of structure attributes (only if compiled).

    Returns:
        Dict with values of the corpus configuration (name, lang, info,
        encoding, defaultattr, docstructure, wposlist, lposlist, ...),
        'attributes' (positional attributes with name, label, id_range,
        dynamic, fromattr, toattr), 'structures' (with their attributes;
        both sorted by size, largest first), 'structs' (empty), 'sizes'
        (see parse_sizes), 'compiled' (time of the sizes file, or ''),
        'is_error_corpus' (has the structures err and corr), and the
        optional keys above.
    """
    result = {
            'wposlist': corpconf_pairs(corp, 'WPOSLIST'),
            'lposlist': corpconf_pairs(corp, 'LPOSLIST'),
            'attributes': [],
            'structs': [],
            'name': corp.get_conf('NAME'),
            'lang': corp.get_conf('LANGUAGE'),
            'infohref': corp.get_conf('INFOHREF'),
            'info': corp.get_conf('INFO'),
            'encoding': corp.get_conf('ENCODING'),
            'tagsetdoc': corp.get_conf('TAGSETDOC'),
            'defaultattr': corp.get_conf('DEFAULTATTR'),
            'starattr': corp.get_conf('STARATTR'),
            'unicameral': True if corp.get_conf('NOLETTERCASE') == '1' else False,
            'righttoleft': True if corp.get_conf('RIGHTTOLEFT') == '1' else False,
            'errsetdoc': corp.get_conf('ERRSETDOC'),
            'diachronic': list(filter(bool, corp.get_conf('DIACHRONIC').split(','))) or None,
            'freqttattrs': list(filter(bool, corp.get_conf('FREQTTATTRS').replace('|', ',').replace('*', '').split(','))),
            'subcorpattrs': list(filter(bool, corp.get_conf('SUBCORPATTRS').replace('|', ',').replace('*', '').split(','))),
            'shortref': corp.get_conf('SHORTREF'),
            'docstructure': corp.get_conf('DOCSTRUCTURE'),
            'newversion': corp.get_conf('NEWVERSION'),
            'structures': [],
            'is_error_corpus': False,
            'structctx': corp.get_conf('STRUCTCTX'),
            'deffilterlink': True if corp.get_conf('DEFFILTERLINK') == '1' else False,
            'defaultstructs': list(filter(bool, corp.get_conf('DEFAULTSTRUCTS').split(','))) or [],
            'maxcontext': corp.get_conf('MAXCONTEXT')
    }
    sizes_file = os.path.join(corp.get_conf('PATH'), "sizes")
    if os.path.exists(sizes_file):
        modtime = time.gmtime(os.stat(sizes_file).st_mtime)
        result['compiled'] = time.strftime("%m/%d/%Y %H:%M:%S", modtime)
        compiled = True
    else:
        result['compiled'] = ''
        compiled = False
    structlist = list(filter(bool, corp.get_conf('STRUCTLIST').split(',')))
    structattr_dict = {}
    for structattr in list(filter(bool, corp.get_conf('STRUCTATTRLIST').split(','))):
        struct, attr = structattr.split('.')
        if struct not in structattr_dict:
            structattr_dict[struct] = []
        structattr_dict[struct].append(attr)
    for struct_name in structlist:
        structure = {
            'name': struct_name,
            'label': corp.get_conf('%s.LABEL' % struct_name),
            'attributes': [],
            'size': ''
        }
        if compiled and struct_attr_stats:
            corps_struct = corp.get_struct(struct_name)
            structure['size'] = corps_struct.size()
        if struct_name in structattr_dict:
            for attr_name in structattr_dict[struct_name]:
                attribute = {
                    'name': attr_name,
                    'label': corp.get_conf('%s.%s.LABEL' % (struct_name, attr_name)),
                    'dynamic': corp.get_conf('%s.%s.DYNAMIC' % (struct_name, attr_name)),
                    'fromattr': corp.get_conf('%s.%s.FROMATTR' % (struct_name, attr_name)),
                    'size': ''
                }
                if compiled and struct_attr_stats:
                    attribute['size'] = corps_struct.get_attr(attr_name).id_range()
                structure['attributes'].append(attribute)
        structure['attributes'].sort(key=lambda x: x['size'], reverse=True)
        result['structures'].append(structure)
    result['structures'].sort(key=lambda x: x['size'], reverse=True)

    if 'err' in structlist and 'corr' in structlist:
        result['is_error_corpus'] = True
    attrlist = corp.get_conf('ATTRLIST').split(',')
    for item in attrlist:
        result['attributes'].append({
            'name': item,
            'id_range': compiled and corp.get_attr(item).id_range() or 0,
            'label': corp.get_conf(item + '.LABEL'),
            'dynamic': corp.get_conf(item + '.DYNAMIC'),
            'fromattr': corp.get_conf(item + '.FROMATTR'),
            'toattr': corp.get_conf(item + '.MAPTO')
        })
    result['sizes'], _ = parse_sizes(corp.get_sizes())
    if corpcheck:
        from butils import get_last_corpcheck
        logs = sorted(glob.glob(os.path.join(corp.get_conf('PATH'), 'log/*.log')))
        if logs:
            result['last_corpcheck'] = get_last_corpcheck(logs[-1])
    if registry:
        result['registry_dump'] = manatee.loadCorpInfo(corp.cm.abs_corpname(corp.corpname))\
                .dump().replace('\r', '\n')
        result['registry_text'] = open(corp.get_confpath()).read().replace('\r', '\n')
    return result

def get_trends(corp, sattr, attr, subcpath, trends_re, sort_by,
        filter_nonwords, filter_capitalized, method,
        maxp, minfreq, trends_max_items, filter_by_trend, trends_order,
        wllist):
    """Read and filter precomputed trends of an attribute.

    Reads <prefix><sattr>.<attr>.<method>.trends, where the prefix is the
    corpus PATH or the subcorpus path plus '.': after a 32-byte header,
    records of an attribute value ID (uint32), the angle of the trend line
    in degrees (int8) and the p-value (float32). The matching
    .minigraphs file holds per ID eight 4-bit values of a small graph.

    Args:
        corp: the corpus.
        sattr: structure attribute giving the time periods.
        attr: positional attribute.
        subcpath: subcorpus file path, or ''.
        trends_re: regular expression the value must match ('' for all).
        sort_by: 'w' (value), 't' (absolute trend), 'p' (p-value) or 'f'
            (frequency).
        filter_nonwords: leave out values matching NONWORDRE (with digits,
            non-word characters and '_' counted as non-letters).
        filter_capitalized: leave out values starting with an upper-case
            letter.
        method: trend method, part of the file name.
        maxp: maximum p-value.
        minfreq: minimum frequency of the value.
        trends_max_items: maximum number of items.
        filter_by_trend: > 0 keeps rising, < 0 falling trends only.
        trends_order: 'desc' for descending order.
        wllist: if not empty, only values in this set.

    Returns:
        (None, None) if the trends file does not exist; otherwise (items,
        samples). items are lists [ID, value, trend (tangent of the
        angle), p-value, frequency, trend class -2..2]; samples maps IDs
        to the minigraph values joined by ':'.
    """
    import math, struct
    path = corp.get_conf('PATH')
    corp_locale = corp.get_conf('DEFAULTLOCALE')
    corp_encoding = corp.get_conf('ENCODING')
    if subcpath:
        fpath = subcpath + '.' + '.'.join([sattr, attr, method, 'trends'])
        spath = subcpath + '.' + '.'.join([sattr, attr, method, 'minigraphs'])
    else:
        fpath = os.path.join(path, '.'.join([sattr, attr, method, 'trends']))
        spath = os.path.join(path, '.'.join([sattr, attr, method, 'minigraphs']))
    trends_items, samples = [], {}
    if not os.path.exists(fpath):
        return None, None
    if filter_nonwords:
        nwre = re.compile(corp.get_conf('NONWORDRE').replace('^[:alpha:]', r'\d\W_'), re.UNICODE)
    if trends_re:
        tre = regexp_pattern(trends_re, corp_locale, corp_encoding)

    a = corp.get_attr(attr)
    a_frq = a.get_stat('frq')
    with map_file(fpath) as fmap:
        for _id, angle, p in struct.iter_unpack('<Ibf', fmap[32:]):
            if filter_by_trend:
                if filter_by_trend > 0 and angle <= 0:
                    continue
                if filter_by_trend < 0 and angle >= 0:
                    continue
            f = a_frq.freq(_id)
            if minfreq > f or maxp < p:
                continue
            w = a.id2str(_id)
            if wllist and w not in wllist:
                continue
            if filter_nonwords and nwre.search(w):
                continue
            if filter_capitalized and w[:1].isupper():
                continue
            if trends_re and not tre.match(w):
                continue
            trend = math.tan(angle/180.0*math.pi)
            if trend > 1.0:
                simple_trend = 2
            elif trend > 0.1:
                simple_trend = 1
            elif trend > -0.1:
                simple_trend = 0
            elif trend > -1.0:
                simple_trend = -1
            else:
                simple_trend = -2
            trends_items.append([_id, w, trend, p, f, simple_trend])
        rev = trends_order == 'desc'
        if sort_by == 'w':
            trends_items.sort(key=lambda x:x[1], reverse=rev)
        elif sort_by == 't':
            trends_items.sort(key=lambda x:abs(x[2]), reverse=rev)
        elif sort_by == 'p':
            trends_items.sort(key=lambda x:x[3], reverse=rev)
        elif sort_by == 'f':
            trends_items.sort(key=lambda x:x[4], reverse=rev)
        del trends_items[trends_max_items:]
        if os.path.exists(spath):
            tids = frozenset(x[0] for x in trends_items)
            with map_file(spath) as smap:
                #hexdump -s 32 -v -e '1/4 "%i" 1/1 " %5i" 1/4 " %10f" "\n"'
                for attr_id, encoded_minigraph in struct.iter_unpack('<II', smap[32:]):
                    if attr_id in tids:
                        points = [(encoded_minigraph >> i & 15) for i in range(0, 32, 4)]
                        samples[attr_id] = ':'.join(map(str, points))
    return trends_items, samples

class map_file(object):
    """Context manager that maps a file read-only into memory.

    `with map_file(name) as m:` gives the mmap object m, closed on exit.
    """
    def __init__(self, filename):
        """Map the whole file `filename`."""
        import mmap
        with open(filename, "rb") as f:
            self.mapping = mmap.mmap(f.fileno(), 0, prot=mmap.PROT_READ)
    def __enter__(self):
        """Return the mmap object."""
        return self.mapping
    def __exit__(self, type, value, traceback):
        """Close the mapping."""
        self.mapping.close()

def save_subcdef(path, subcname, structname, subquery):
    """Write the definition file of a subcorpus.

    Writes <path>def in the format of manatee/doc/subcdef.txt: '=name',
    then the structure and the query, each on a line of its own, indented
    by a tab.

    Args:
        path: path of the .subc file.
        subcname: subcorpus name.
        structname: structure (or '--NONE--').
        subquery: structure attribute conditions, or (a Bonito extension)
            'Q:' followed by the operations of a query chain separated by
            vertical tabs.

    Returns:
        Path of the definition file.
    """
    scdf = open(path + 'def', 'w')
    scdf.write('=%s\n\t%s\n\t' % (subcname, structname))
    scdf.write(subquery)
    scdf.write('\n')
    scdf.close()
    return path + 'def'

def parse_subcdef(subcname, path):
    """Read the definition of subcorpus `subcname` from a definition file.

    Returns:
        (name, structure, query) of the first definition of that name
        with a non-empty structure and query; (False, False, False) if
        there is none.
    """
    infile = open(path)
    while 1:
        line = infile.readline()
        if not line:
            break
        if line.startswith('='):
            subcdef_subcname = line[1:].strip()
            struct = infile.readline().strip()
            query = infile.readline().strip()
            if subcdef_subcname == subcname and struct and query:
                return (subcdef_subcname, struct, query)
    return (False, False, False)

def are_subcorp_stats_compiled(c, attr, nums='frq'):
    """Return the frequency statistics of an attribute if they exist.

    Works for corpora and subcorpora.

    Args:
        c: corpus or subcorpus.
        attr: attribute name or attribute object.
        nums: frequency type, e.g. 'frq' or 'token:l'.

    Returns:
        The statistics object from attr.get_stat (true), or False if its
        file is missing.
    """
    # check subcorpus statistics are compiled for the given attribute
    if isinstance(attr, str):
        attr = c.get_attr (attr)
    try:
        return attr.get_stat(nums)
    except manatee.FileAccessError:
        return False

def has_fsa(corpus, sourcename, sourcetype):
    """Check for the FSA index that fast word lists need.

    Args:
        corpus: the corpus.
        sourcename: attribute name; for 'NGRAM' with the suffix '.ngr'.
        sourcetype: 'ATTR' (<PATH><attr>.fsa) or 'NGRAM'
            (<PATH><attr>.ngr.wl.fsa).

    Returns:
        None if the FSA file exists, else (command that builds it,
        description) for run_bgjob: lex2fsa or ngr2fsa.

    Raises:
        RuntimeError: the corpus has no sizes file (is not compiled), or
            `sourcetype` is invalid or 'ATTR' with an unknown attribute.
    """
    sizes_file = os.path.join(corpus.get_conf('PATH'), "sizes")
    if not os.path.exists(sizes_file):
        raise RuntimeError ("Corpus data corrupted.")
    desc = "Building FSA for"
    attrs = ("%s,%s" % (corpus.get_conf("ATTRLIST"),corpus.get_conf("STRUCTATTRLIST"))).split(",")
    if sourcetype == "ATTR" and sourcename in attrs:
        prefix = corpus.get_conf("PATH") + sourcename
        if not os.path.isfile(prefix + ".fsa"):
            return ("lex2fsa " + prefix,
                    desc + " attribute " + sourcename)
    elif sourcetype == "NGRAM":
        if not os.path.isfile(corpus.get_conf("PATH") + sourcename + ".wl.fsa"):
            return ("ngr2fsa %s %s" % (corpus.get_confpath(), sourcename[:-4]),
                    desc + " n-grams on attribute " + sourcename[:-4])
    else:
        raise RuntimeError ("Invalid FSA source " + sourcetype + ":" + sourcename)
