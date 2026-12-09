# Copyright (c) 2003-2019  Pavel Rychly, Vojtech Kovar, Milos Jakubicek

"""The concordance cache and its index.

Each corpus has a cache directory <_cache_dir>/<corpname>/ (the callers
pass it with a trailing slash) holding:

- 00CONCS.map: a pickled dict mapping (subchash, q) to (cache_id, size).
  subchash identifies the subcorpus (None for a whole corpus), q is a
  tuple of query chain operations (a prefix of a chain, see conclib),
  cache_id the base name of the files below, size the number of
  concordance lines, or -1 while the concordance is being computed. The
  map is read under a shared and written under an exclusive file lock.
- <cache_id>.conc: the concordance, saved by Manatee.
- run/<cache_id>.pid: present while a process computes the concordance.
  Its first line is the port of the ConcServer (concsrv.py) through which
  that process hands out the concordance, the second its process ID; a
  traceback is appended if the computation fails.
- run/<cache_id>.log: the log of that ConcServer.

The whole directory is cleared when the lexicon file of the attribute
word (or DEFAULTATTR) is newer than the map, i.e. after the corpus has
been recompiled.
"""

import pickle, os, manatee
from butils import flck_sh_lock, flck_ex_lock, flck_unlock
from socket import error as socketerror
from http.client import BadStatusLine
from concsrv import ConcServer, get_server_conc_sizes, get_server_conc
from pyconc import PyConc

def load_map (_cache_dir):
    """Return the cache map of a corpus cache directory.

    Returns an empty dict if the map does not exist; a map that cannot be
    read is renamed to 00CONCS-broken-<pid>.map and an empty dict
    returned.
    """
    try:
        f = open (_cache_dir + '00CONCS.map', 'rb')
    except IOError:
        return {}
    try:
        flck_sh_lock (f)
        ret = pickle.load (f)
        flck_unlock (f)
    except:
        os.rename (_cache_dir + '00CONCS.map',
                   _cache_dir + '00CONCS-broken-%d.map' % os.getpid())
        return {}
    return ret

def uniqname (key, used):
    """Make a file name for a cache entry.

    Takes the alphanumeric characters of the operations of `key`, joined
    by '#', drops the first character (usually the code of the first
    operation) and keeps the next 14; 'noalnums' if nothing remains. If
    the name is in `used`, the smallest number that makes it unique is
    appended.

    Args:
        key: tuple of query chain operations.
        used: cache IDs already in use.
    """
    name = '#'.join ([''.join ([c for c in w if c.isalnum()]) for w in key])
    name = name[1:15]
    if not name:
        name = 'noalnums'
    if name in used:
        used = [w[len(name):] for w in used if w.startswith(name)]
        i = 0
        while str(i) in used:
            i += 1
        name += str(i)
    return name

def add_to_map (_cache_dir, pid_dir, subchash, key, size):
    """Register a concordance in the cache map, or update its size.

    If the entry is new, it is added with `size`, and a ConcServer is
    started (bound to a free port) and recorded with this process's ID in
    the pid file: the caller is to compute the concordance. If the entry
    exists, its size is raised to `size` if larger, and the port of the
    process computing it is read from its pid file.

    Args:
        _cache_dir: corpus cache directory, ending with '/'.
        pid_dir: directory of the pid files, ending with '/'.
        subchash: subcorpus hash or None.
        key: tuple of query chain operations.
        size: number of lines, -1 while unfinished.

    Returns:
        Tuple (cache file path, pid file path, server): server is the new
        ConcServer for a new entry, else the port of the computing process
        as int (0 if there is no pid file, e.g. the computation is done).
    """
    kmap = None
    try:
        f = open (_cache_dir + '00CONCS.map', 'r+b')
    except IOError:
        f = open (_cache_dir + '00CONCS.map', 'wb')
        kmap = {}
    flck_ex_lock (f)
    if kmap is None:
        kmap = pickle.load (f)
    ret = uniqname (key, [r for (r,s) in list(kmap.values())])
    if (subchash,key) in kmap:
        ret, storedsize = kmap.get((subchash,key), (0, 0))
        if storedsize < size:
            kmap [subchash,key] = (ret, size)
            f.seek(0)
            pickle.dump (kmap, f)
        try:
            server = int(open(pid_dir + ret + ".pid").readline()[:-1])
        except:
            server = 0
    else:
        kmap [subchash,key] = (ret, size)
        f.seek(0)
        pickle.dump (kmap, f)
        server = ConcServer (pid_dir + ret + ".log")
        pidfile = open((pid_dir + ret + ".pid").encode("utf-8"), "w")
        pidfile.write (str(server.server_port) + "\n")
        pidfile.write (str(os.getpid()) + "\n")
        pidfile.close()
    f.close() # also automatically flck_unlock (f)
    return _cache_dir + ret + ".conc", pid_dir + ret + ".pid", server

def del_from_map (_cache_dir, subchash, key):
    """Remove an entry from the cache map, if the map and entry exist."""
    try:
        f = open (_cache_dir + '00CONCS.map', 'r+b')
    except IOError:
        return
    flck_ex_lock (f)
    kmap = pickle.load (f)
    try:
        del kmap [subchash,key]
        f.seek(0)
        pickle.dump (kmap, f)
    except KeyError:
        pass
    f.close() # also automatically flck_unlock (f)

def get_cached_conc (corp, subchash, q, _cache_dir, pid_dir, minsize):
    """Find the longest prefix of a query chain in the cache.

    Creates the cache and pid directories if needed and clears an outdated
    cache (see the module docstring). A finished entry is loaded from its
    cache file; an unfinished one is fetched from the process computing
    it, once it has `minsize` lines. Entries whose file is missing, or
    whose computing process has gone without finishing, are removed and
    shorter prefixes tried.

    Args:
        corp: corpus or subcorpus.
        subchash: subcorpus hash or None.
        q: the query chain.
        _cache_dir: corpus cache directory, ending with '/'.
        pid_dir: directory of the pid files, ending with '/'.
        minsize: lines needed from an unfinished concordance; -1: wait
            until it is finished.

    Returns:
        Tuple (number of operations of `q` covered, PyConc), or (0, None).
    """
    q = tuple (q)
    try:
        attr = "word"
        if not attr in corp.get_conf("ATTRLIST").split(","):
            attr = corp.get_conf("DEFAULTATTR")
        if not os.path.isdir (pid_dir):
            os.makedirs (pid_dir)
        if not os.path.isdir (_cache_dir):
            os.makedirs (_cache_dir)
        elif (os.stat(_cache_dir + '00CONCS.map').st_mtime
              < os.stat(corp.get_conf('PATH') + attr + '.lex').st_mtime):
            os.remove (_cache_dir + '00CONCS.map')
            for f in os.listdir (_cache_dir):
                os.remove (_cache_dir + f)
    except OSError:
        pass

    saved = load_map (_cache_dir)
    for i in range (len(q), 0, -1):
        cache_val = saved.get ((subchash, q[:i]))
        if cache_val:
            cache_id, size = cache_val[0], cache_val[1]
            cachefile = os.path.join (_cache_dir, cache_id + '.conc')
            pidfile = os.path.realpath ((pid_dir + cache_id + ".pid").encode("utf-8"))
            if size == -1: # not yet finished
                try:
                     server_port = open((pid_dir + cache_id + ".pid").encode("utf-8")).readline()[:-1]
                     return i, get_server_conc (corp, server_port, minsize)
                except (socketerror, BadStatusLine): # did we finish meanwhile?
                    saved = load_map (_cache_dir)
                    cache_val = saved.get ((subchash, q[:i]))
                    cache_id = cache_val[0]
                    cachefile = os.path.join (_cache_dir, cache_id + '.conc')
                    pidfile = os.path.realpath ((pid_dir + cache_id + ".pid").encode("utf-8"))
                    if cache_val and cache_val[1] == -1 \
                                 and os.path.exists (cachefile.encode("utf-8")): # dead item
                        os.remove (cachefile.encode("utf-8"))
            if not os.path.exists (cachefile.encode("utf-8")): # broken cache
                del_from_map (_cache_dir, subchash, q[:i])
                try:
                    os.remove (pidfile)
                except OSError:
                    pass
                continue
            conc = PyConc (corp, 'l', cachefile, orig_corp=corp)
            return i, conc
    return 0, None

def get_cache_conc_sizes (corp, q, _cache_dir):
    """Read the sizes of a cached concordance from its file header.

    Args:
        corp: corpus or subcorpus.
        q: the query chain.
        _cache_dir: root of the concordance cache (without corpus name).

    Returns:
        Tuple (finished, concsize, fullsize); (1, 0, 0) if `q` is not in
        the cache.
    """
    q = tuple(q)
    subchash=getattr(corp, "subchash", None)
    _cache_dir = _cache_dir + '/' + corp.corpname + '/'
    saved = load_map (_cache_dir)
    cache_val = saved.get ((subchash, q))
    if not cache_val:
        return 1, 0, 0
    cachefile = os.path.join (_cache_dir, cache_val[0] + '.conc')
    import struct
    cache = open(cachefile,"rb")
    flck_sh_lock (cache)
    cache.seek(15);
    finished = ord(cache.read(1))
    (fullsize,) = struct.unpack("q",cache.read(8))
    cache.seek(32);
    (concsize,) = struct.unpack("i",cache.read(4))
    flck_unlock (cache)
    return finished, concsize, fullsize

def get_existing_conc (corp, subchash, q, _cache_dir, pid_dir, minsize,
                      server_port):
    """Get a concordance that another process computes or has computed.

    Asks the ConcServer on `server_port`; if it cannot be reached (the
    computation may have finished meanwhile), loads the concordance from
    the cache.

    Returns:
        The PyConc with at least `minsize` lines.

    Raises:
        Exception: the concordance of the whole `q` is not in the cache.
    """
    try:
        conc = get_server_conc (corp, server_port, minsize)
    except (socketerror, BadStatusLine): # we may have finished meanwhile
        i, conc = get_cached_conc (corp, subchash, q, _cache_dir,
                                   pid_dir, minsize)
        if not conc or i != len (q):         
            raise Exception ("Failed to compute concordance")
    return conc

def get_existing_conc_sizes (corp, q, _cache_dir, server_port):
    """Return the sizes of a concordance, from its ConcServer or the cache.

    Args:
        corp: corpus or subcorpus.
        q: the query chain.
        _cache_dir: root of the concordance cache.
        server_port: port of the computing process's ConcServer.

    Returns:
        {'finished', 'concsize', 'fullsize', 'relconcsize'}: relconcsize
        is fullsize per million tokens of the (sub)corpus; a fullsize of 0
        is replaced by concsize.
    """
    try:
        finished, concsize, fullsize = get_server_conc_sizes (server_port)
    except (socketerror, BadStatusLine): # we may have finished meanwhile
        finished, concsize, fullsize = get_cache_conc_sizes (corp, q,_cache_dir)
    if fullsize > 0:
        relconcsize = 1000000.0 * fullsize / corp.search_size()
    else:
        relconcsize = 1000000.0 * concsize / corp.search_size()
        fullsize = concsize
    return {'finished':finished, 'concsize':concsize, 'fullsize': fullsize,
            'relconcsize': relconcsize}

