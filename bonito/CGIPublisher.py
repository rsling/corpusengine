# Copyright (c) 2003-2019  Pavel Rychly, Vojtech Kovar, Milos Jakubicek, Vit Baisa

"""Request dispatch of Bonito: how an HTTP request becomes a method call.

CGIPublisher is the base class of the API. UserCGI (usercgi.py) and
ConcCGI (conccgi.py) derive from it, and the site-specific BonitoCGI in
run.cgi combines them. Every public method of the final class is an API
endpoint, and every public, non-callable class attribute is a request
parameter whose value is the parameter's default. Each request runs in a
new CGI process with a new instance; run_unprotected does the work:

1. URL to method. The first component of PATH_INFO names the method:
   .../run.cgi/view calls self.view(). Further path components are passed
   as positional arguments. An empty path calls default(); a name that
   starts with an underscore is refused ({"error": "Access denied"}); an
   unknown name gives {"error": "Unknown method"}. An OPTIONS request (CORS
   preflight) gets an empty 200 response.

2. Reading parameters (parse_parameters). The query string and the POST
   body (form-encoded or multipart) are read with cgi.FieldStorage, after
   the user has been identified (_setup_user). A parameter named json
   holds a JSON object whose keys are added as parameters with their JSON
   types (so lists and dicts can be passed); plain parameters of the same
   name override them. Values are stripped of surrounding whitespace, empty
   values are dropped, and a repeated parameter gives a list.

3. Typing and instance attributes. The type of a parameter's default
   decides how its value is converted (correct_types): an int or float
   default converts the string with int() or float(), a list default wraps
   a single value into a list, and for a non-list default a repeated
   parameter keeps its last value. Other default types (str, bool, dict,
   None) leave the value unchanged, and so does a failed conversion. Every
   parameter whose name does not start with an underscore is then set as an
   instance attribute, so any method can read a request parameter as
   self.<name>, with the class attribute as fallback. Names with a leading
   underscore are configuration that a request cannot change.

4. Calling the method (call_method). The method gets, as keyword
   arguments, those request parameters that match one of its keyword
   parameters, converted by the type of that parameter's default; all
   other parameters reach it only as instance attributes. Module-level
   library functions are called through call_function, which passes the
   instance attributes that match their keyword parameters (for example
   conclib.get_conc receives q, fromp, pagesize, _cache_dir).

5. Output. A dict result gets the keys api_version and manatee_version and
   is written by exportlib.export in the format named by the format
   parameter: json (default; the request parameters are echoed under
   "request"), or csv, tsv, xml, tbx, xlsx or txt, which are sent as a
   download with a Content-Disposition file name (get_file_name). A str
   result is written as it is, encoded in UTF-8.

6. Errors. An exception raised by the method or while the parameters are
   read is reported as an ordinary response {"error": message} with HTTP
   status 200. With the request parameter debug=1, method errors are not
   caught but propagate to cgitb, which shows the traceback.

Server-sent events: with the parameter sse, a method listed in
_allowed_sse_methods is answered as text/event-stream. freqdist is a
generator; each result it yields is sent as one event, followed by the
event {"finish": 1}. Other methods (jobproxy) are called again and again,
each result sent as an event, with pauses growing to 15 seconds, until the
client disconnects.

The parameter instantSubCorp makes parse_parameters create a subcorpus
from the text-type selection of the request (ttq or the sca_* parameters)
before the method is called, and select it as usesubcorp.

Module-level helpers: function_defaults, correct_types, choose_selector,
and the codec error handler "replacedot".
"""

import os, sys, cgi
from types import MethodType
from inspect import isclass
import codecs
import version
from urllib.parse import urlencode, quote_plus
from urllib.parse import parse_qs
import json
import time
from exportlib import export
from manatee import version as manatee_version

def replace_dot_error_handler (err):
    """Codec error handler: replace the characters in error by one '.'.

    Registered as the error scheme 'replacedot', e.g.
    s.encode('latin1', 'replacedot').
    """
    return '.', err.end

codecs.register_error ('replacedot', replace_dot_error_handler)

def function_defaults (fun):
    """Return the parameters of `fun` that have default values.

    Args:
        fun: a function or method; for a class its __init__ is used.

    Returns:
        Dict of parameter name to default value. Keyword-only parameters
        are not included; an object without __defaults__ (e.g. a built-in
        function) gives an empty dict.
    """
    defs = {}
    if isclass (fun):
        fun = fun.__init__
    try:
        dl = fun.__defaults__ or ()
    except AttributeError:
        return {}
    nl = fun.__code__.co_varnames
    for a,v in zip (nl [fun.__code__.co_argcount - len(dl):], dl):
        defs [a] = v
    return defs

def correct_types (args, defaults, del_nondef=0, selector=0, safe=1):
    """Convert parameter values in place to the types of their defaults.

    For a key that has a default: if the default is not a list but the
    value is (a repeated parameter), the last value is kept; then, if the
    type still differs, an int or float default converts the value with
    int() or float() and a list default wraps it in a one-element list.
    Other default types, and values that fail to convert, are left as they
    are. Keys whose default is a bound method are deleted.

    Args:
        args: dict of parameter names to values; modified in place.
        defaults: dict of names to default values (from function_defaults
            or CGIPublisher.clone_self).
        del_nondef: if true, delete keys that have no default.
        selector: if true, a key 'prefix:name' is looked up in `defaults`
            as 'name'.
        safe: if true, delete keys that start with an underscore.

    Returns:
        `args`.
    """
    corr_func = {type(0): int, type(0.0): float, list: lambda x: [x]}
    for full_k, v in list(args.items()):
        if selector:
            k = full_k.split(':')[-1] # filter out selector
        else:
            k = full_k
        if (safe and k.startswith('_')) \
                                or type (defaults.get (k,None)) is MethodType:
            del args[full_k]
        elif k in defaults:
            default_type = type (defaults[k])
            if default_type is not list and type(v) is list:
                args[k] = v = v[-1]
            if type(v) is not default_type:
                try:
                    args[full_k] = corr_func[default_type](v)
                except: pass
        else:
            if del_nondef:
                del args[full_k]
    return args

def choose_selector (args, selector):
    """Copy every entry 'selector:name' of the dict `args` to 'name'.

    The prefixed entries stay in `args`. run.cgi uses the corpus name as
    selector (see CGIPublisher.parse_parameters).
    """
    selector += ':'
    s = len (selector)
    for n,v in [(n[s:],v) for n,v in list(args.items()) if n.startswith (selector)]:
        args [n] = v


class CGIPublisher:
    """Base class of the API: dispatches a CGI request to a public method.

    Subclasses define the endpoints as public methods and the request
    parameters as public class attributes (see the module docstring).
    Several methods rely on members that only ConcCGI defines (subcpath,
    subcname, usesubcorp, usengrams, subcorp, _texttype_query). Class-level
    dicts and lists such as _headers and _url_parameters are modified in
    place, which works because every request runs in a new process.

    Attributes:
        _headers: HTTP headers of the response.
        _keep_blank_values: passed to cgi.FieldStorage.
        _url_parameters: names of all parameters of the request.
        _allowed_sse_methods: methods that may be called with sse.
        debug: request parameter; if it equals _debugcode, method errors
            are not caught.
        format: request parameter, the output format.
        export_formats: formats sent as a file download.
        _linesep: line separator of text exports; CRLF if the user agent
            contains 'Win'.
        _safe_corpnames: if true, corpname and ref_corpname must be given
            in the URL query string (see parse_parameters).
        _version: Bonito version, returned as api_version.
        defaults: the public attributes as set up in __init__, i.e. the
            parameter defaults before the request is applied.
    """
    _headers = {'Content-Type': 'application/json; charset=utf-8'}
    _keep_blank_values = 0
    _tmp_dir = '/tmp'
    _url_parameters = []
    _request_method = 'GET'
    _allowed_sse_methods = ["jobproxy", "freqdist"]
    debug = ''
    _debugcode = '1'
    format = 'json'
    export_formats = ['csv', 'tsv', 'xml', 'tbx', 'xlsx', 'txt']
    reload = 0
    _anonymous = 0
    _linesep = 'Win' in os.getenv('HTTP_USER_AGENT', '') and '\r\n' or '\n'
    _safe_corpnames = False
    _version = version.version

    def __init__ (self):
        """Record the parameter defaults and the request method.

        Reads REQUEST_METHOD from the environment (KeyError if unset).
        """
        self.defaults = self.clone_self()
        self._request_method = os.environ['REQUEST_METHOD']

    def _setup_user(self):
        """Do nothing; UserCGI overrides this to identify the user.

        Called by parse_parameters before the parameters are processed.
        """
        pass

    def self_encoding(self):
        """Return the encoding of result strings: 'utf-8'.

        ConcCGI overrides it with the encoding of the current corpus.
        """
        return 'utf-8'

    def _set_defaults (self):
        """Do nothing; a hook for subclasses."""
        pass

    def call_method (self, method, args, named_args):
        """Call an API method with the request parameters it accepts.

        Args:
            method: the bound method.
            args: the URL path components; all but the first (the method
                name) are passed as positional arguments.
            named_args: the request parameters. Only those that are keyword
                parameters of `method` are passed, converted to the types
                of their defaults (correct_types).

        Returns:
            The method's result.
        """
        na = named_args.copy()
        correct_types (na, function_defaults (method), 1, safe=0)
        return method(*args[1:], **na)

    def call_function (self, func, args, **named_args):
        """Call `func` with instance attributes as keyword arguments.

        All non-callable attributes, including those starting with an
        underscore, are matched against the keyword parameters of `func`
        and converted to the types of their defaults; the others are
        dropped. This is how request parameters and settings reach library
        functions such as conclib.get_conc.

        Args:
            func: the function to call.
            args: tuple of positional arguments.
            named_args: keyword arguments that override attributes of the
                same name.

        Returns:
            The function's result.
        """
        na = self.clone_self(safe=0)
        na.update (named_args)
        correct_types (na, function_defaults (func), 1, safe=0)
        return func(*args, **na)

    def clone_self (self, safe=1):
        """Return the non-callable attributes of the instance as a dict.

        Args:
            safe: if true, leave out names that start with an underscore.
        """
        na = {}
        for a in dir(self) + dir(self.__class__):
            if (not a.startswith('_') or not safe) \
                    and not callable (getattr (self, a)):
                na[a] = getattr (self, a)
        return na

    def parse_parameters (self, selectorname=None,
                          environ=os.environ, post_fp=None):
        """Read the request parameters and set them as instance attributes.

        Calls _setup_user, reads the query string and POST body, merges in
        the keys of a json parameter, converts the values by the types of
        the class attributes and sets every parameter that does not start
        with an underscore as an instance attribute (see the module
        docstring). Also records the parameter names in _url_parameters. A
        file upload named attachment is given as (file name, file object).

        With _safe_corpnames set, corpname and ref_corpname must appear in
        the URL query string if given at all, a repeated value must not
        differ, and the instance attributes of these names are removed
        first.

        With instantSubCorp in the request, a subcorpus of the text types
        in ttq (or in the sca_* parameters) is created by the subcorp
        method in the directory ###INSTANT### next to the user's subcorpus
        directory, and set as subcname and usesubcorp. Its name is
        ###<hash of ttq>### (Python's string hash varies between
        processes), or that of an identical subcorpus already there.

        Args:
            selectorname: name of an attribute whose value is passed to
                choose_selector, which is applied to the instance
                attributes before the request parameters are added.
            environ: CGI environment.
            post_fp: file to read the POST body from (default: stdin).

        Returns:
            Dict of the request parameters before type conversion (strings,
            lists of strings, or JSON values); for instantSubCorp with
            create, ttq, subcname and usesubcorp added.

        Raises:
            ValueError: the json parameter is not valid JSON.
            Exception: a corpus name check fails, or the instant subcorpus
                cannot be created.
        """
        self.environ = environ
        named_args = {}
        form = cgi.FieldStorage(keep_blank_values=self._keep_blank_values,
                                environ=self.environ, fp=post_fp)
        self._setup_user()
        if 'json' in form:
            json_data = json.loads(form.getvalue('json'))
            named_args.update(json_data)
        for k in list(form.keys()):
            self._url_parameters.append(k)
            # must remove empty values, this should be achieved by
            # keep_blank_values=0, but it does not work for POST requests
            if len(form.getvalue(k)) > 0 and not self._keep_blank_values:
                named_args[str(k)] = self.recode_input(form.getvalue(k))
            if k == 'attachment':
                named_args[str(k)] = (form[k].filename, form[k].file)
        if self._safe_corpnames:
            url_args = parse_qs(self.environ['QUERY_STRING'])
            for key in ('corpname', 'ref_corpname'):
                if key in self.__dict__:
                    del(self.__dict__[key])
                if key not in named_args:
                    continue
                if key not in url_args:
                    raise Exception(f'{key} missing from URL query')
                if type(named_args[key]) is list and len(set(named_args[key])) > 1:
                    raise Exception(f'{key} value mismatch')
        na = named_args.copy()
        correct_types (na, self.clone_self())
        if selectorname:
            choose_selector (self.__dict__, getattr (self, selectorname))
        self.__dict__.update (na)
        if "instantSubCorp" in named_args:
            named_args["create"] = True
            self.subcpath[-1] = os.path.dirname(self.subcpath[-1].rstrip("/")) + "/###INSTANT###"
            if "ttq" not in named_args:
                named_args["ttq"] = self._texttype_query()
            self.subcname = "###%s###" % str(hash(named_args["ttq"])).replace("-","M")
            named_args["subcname"] = self.subcname
            ret = self.call_method(getattr(self, "subcorp"), (), named_args)
            self.subcname = ret["subcorp"].split(":", 1)[1] # may have changed if it has already existed
            named_args["subcname"] = self.subcname # ^^^
            self.usesubcorp = self.subcname
            named_args["usesubcorp"] = self.subcname
        return named_args

    def default(self):
        """API endpoint for an empty path. Returns an empty dict."""
        return {}

    def run_unprotected (self, path=None, selectorname=None, outf=sys.stdout):
        """Handle the current CGI request and write the response.

        Maps the path to a method, reads the parameters, calls the method
        and writes headers and result (see the module docstring, also for
        server-sent events). Errors of the method are reported as
        {"error": ...} unless debug is set.

        Args:
            path: list of path components; default: PATH_INFO split at '/'.
            selectorname: passed to parse_parameters; run.cgi uses
                'corpname'.
            outf: stream for the result (and the headers of server-sent
                events). Other headers, and the error responses for refused
                paths and parameter errors, go to sys.stdout.

        Raises:
            Exception: an SSE request for a method not in
                _allowed_sse_methods.
        """
        if os.environ['REQUEST_METHOD'] == 'OPTIONS':
            sys.stdout.write('Content-Type: text/plain; charset=utf-8\n')
            sys.stdout.write('Status: 200\n\n')
        else:
            if path is None:
                path = os.getenv('PATH_INFO','').strip().split('/')[1:]
            if len(path) == 0 or path[0] == '':
                path = ['default']
            else:
                if path[0].startswith ('_'):
                    self.output_headers()
                    self.output_result(path[0], {'error': 'Access denied'})
                    return
            try:
                named_args = self.parse_parameters (selectorname)
            except Exception as e:
                self.output_headers()
                if self.debug == self._debugcode:
                    import traceback
                    msg = traceback.format_exc()
                else:
                    msg = str(e)
                self.output_result(path[0],
                        {'error': self.rec_recode(msg, 'utf-8', 1)})
                return
            if "sse" in named_args: # server-side event: keep sending results until stdout is closed
                if path[0] not in self._allowed_sse_methods:
                    raise Exception("Method '%s' not allowed as SSE" % path[0])
                outf.write("Cache-Control: no-cache\n")
                outf.write("Content-Type: text/event-stream\n\n")

                if path[0] in ['freqdist']: # SSE call printing directly to stdout from generator
                    method = getattr (self, path[0])
                    na = named_args.copy()
                    correct_types (na, function_defaults (method), 1, safe=0)

                    for result in method(*path[1:], **na):
                        outf.write("data: ")
                        outf.write(json.dumps(result))
                        outf.write("\n\n")
                        outf.flush()
                    outf.write('data: {"finish": 1}\n\n')
                else:
                    retry = 1
                    while True:
                        methodname, result = self.process_method(path[0], path, named_args)
                        outf.write("data: ")
                        self.output_result(methodname, result, outf, named_args)
                        outf.write("\n\n")
                        time.sleep(retry)
                        if retry < 15:
                            retry += 1
            else:
                methodname, result = self.process_method(path[0], path, named_args)
                self.output_headers(methodname=path[0], params=named_args)
                self.output_result(methodname, result, outf, named_args)

    def process_method (self, methodname, pos_args, named_args):
        """Call the method `methodname` and catch its errors.

        Args:
            methodname: name of the method.
            pos_args: the URL path components (see call_method).
            named_args: the request parameters.

        Returns:
            Tuple (methodname, result). The result is the method's return
            value, {'error': 'Unknown method'} if there is no such
            attribute, or {'error': message} if the method raised an
            exception. If debug equals _debugcode, the exception is
            re-raised after printing two blank lines.
        """
        if not hasattr (self, methodname):
            return (methodname, {'error': 'Unknown method'})
        method = getattr (self, methodname)
        try:
            return (methodname, self.call_method(method, pos_args, named_args))
        except Exception as e:
            if self.debug == self._debugcode:
                print('\n\n')
                raise
            return (methodname, {'error': self.rec_recode(str(e), 'utf-8', 1)})

    def recode_input(self, x, decode=1):
        """Strip whitespace from a parameter value or each value of a list.

        `decode` is ignored.
        """
        if type(x) is list:
            return [self.recode_input(v, decode) for v in x]
        return x.strip()

    def rec_recode(self, x, enc='', utf8_out=False):
        """Return `x`; strings are never changed despite the name.

        Without `utf8_out`, `x` itself is returned. With it, lists, tuples
        and dicts are copied recursively, tuples becoming lists; the values
        of the dict keys 'corp_full_name' and 'Corplist' are not copied.

        Args:
            x: a string or a nested structure of lists, tuples and dicts.
            enc: unused; when empty, self_encoding() is called anyway.
            utf8_out: whether to copy containers.
        """
        if not utf8_out: return x
        if not enc: enc = self.self_encoding()
        if isinstance(x, tuple) or isinstance(x, list):
            return [self.rec_recode(e, enc, utf8_out) for e in x]
        if isinstance(x, dict):
            d = {}
            for key, value in x.items():
                if key in ['corp_full_name', 'Corplist']: d[key] = value
                else: d[key] = self.rec_recode(value, enc, utf8_out)
            return d
        elif type(x) is str:
            return x
        return x

    def urlencode (self, key_val_pairs):
        """URL-encode a string or a list of (name, value) pairs.

        A string is quoted with quote_plus; a list of pairs becomes a query
        string (urllib.parse.urlencode, values passed through rec_recode).
        """
        enc = self.self_encoding()
        if type(key_val_pairs) is str:
            # mapping strings
            return quote_plus(key_val_pairs)
        return urlencode ([(k, self.rec_recode(v, enc, utf8_out=True))
                                                for (k,v) in key_val_pairs])

    def output_headers(self, outf=sys.stdout, methodname="", params={}):
        """Set the content headers from self.format and write all headers.

        Content-Type is set from self.format (for the method fcs the format
        is first set to xml), replacing any Content-Type a method has set.
        For an export format, a Content-Disposition attachment header with
        a file name from get_file_name is added unless one is set.

        Args:
            outf: stream to write the headers and the blank line ending
                them to; if None, nothing is written.
            methodname: name of the called method.
            params: request parameters, for the file name.

        Returns:
            The header dict (_headers).
        """
        if methodname == 'fcs': # Default output format for FCS is XML
            self.format = 'xml'
        self._headers['Content-Type'] = {
            'csv': 'application/csv; charset=utf-8',
            'tsv': 'application/csv; charset=utf-8',
            'tbx': 'application/xml; charset=utf-8',
            'xlsx': 'application/vnd.ms-excel',
            'xml': 'application/xml; charset=utf-8',
            'txt': 'text/plain; charset=utf-8',
            'json': 'application/json; charset=utf-8'}\
            .get(self.format, 'text/plain; charset=utf-8')
        if self.format in self.export_formats and\
                'Content-Disposition' not in self._headers:
            self._headers['Content-Disposition'] =\
                    'attachment; filename="%s"' % self.get_file_name(methodname, params)
        if outf:
            for k,v in list(self._headers.items()):
                outf.write('%s: %s\n' % (k, v))
            outf.write('\n')
            outf.flush()
        return self._headers

    def get_file_name(self, method="sketch_engine", params={}):
        """Return the download file name for an export.

        The name is <kind>_<corpname>_<YYYYmmddHHMMSS>.<format>. kind is
        'frequency' for freqs and freqml, 'collocations' for collx,
        'ngrams' for wordlist and extract_keywords with usengrams,
        'keywords' for other extract_keywords calls, and the method name
        otherwise. Slashes in the corpus name become underscores.

        Args:
            method: name of the called method.
            params: request parameters; corpname is used.
        """
        if method in ["freqs", "freqml"]:
            method = "frequency"
        elif method == "collx":
            method = "collocations"
        elif method in ["wordlist", "extract_keywords"] and self.usengrams:
            method = "ngrams"
        elif method == "extract_keywords":
            method = "keywords"

        return '%s_%s_%s.%s' % \
                (method, params.get('corpname', 'corpus').replace("/", "_"),
                time.strftime('%Y%m%d%H%M%S'), self.format)

    def output_result(self, methodname, result, outf=sys.stdout, named_args={}):
        """Write the result of a method in the requested format.

        A str result is written through a UTF-8 encoding writer. A dict
        result gets the keys api_version and manatee_version and is passed
        to exportlib.export with self.format.

        Args:
            methodname: name of the called method.
            result: the method's result (dict or str); a dict is modified.
            outf: output stream.
            named_args: request parameters; those not starting with an
                underscore are passed to the exporter (the JSON output
                echoes them under "request").
        """
        if isinstance(result, str):
            outf = codecs.getwriter("utf-8")(outf)
            outf.write(result)
        else:
            result['api_version'] = self._version
            result['manatee_version'] = manatee_version()
            params = {k:v for k, v in named_args.items()\
                    if not k.startswith('_')}
            export(self, methodname, result, self.format, outf, self._linesep, params)
