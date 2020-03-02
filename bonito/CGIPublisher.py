# Copyright (c) 2003-2019  Pavel Rychly, Vojtech Kovar, Milos Jakubicek, Vit Baisa

import os, sys, cgi
from types import MethodType, StringType, DictType, ListType, TupleType, UnicodeType
from inspect import isclass
import codecs
import imp
from urllib import urlencode, quote_plus
from urlparse import parse_qs
import json
import time
from exportlib import export

def replace_dot_error_handler (err):
    return u'.', err.end

codecs.register_error ('replacedot', replace_dot_error_handler)

def function_defaults (fun):
    defs = {}
    if isclass (fun):
        fun = fun.__init__
    try:
        dl = fun.func_defaults or ()
    except AttributeError:
        return {}
    nl = fun.func_code.co_varnames
    for a,v in zip (nl [fun.func_code.co_argcount - len(dl):], dl):
        defs [a] = v
    return defs

def correct_types (args, defaults, del_nondef=0, selector=0, safe=1):
    corr_func = {type(0): int, type(0.0): float, ListType: lambda x: [x]}
    for full_k, v in args.items():
        if selector:
            k = full_k.split(':')[-1] # filter out selector
        else:
            k = full_k
        if (safe and k.startswith('_')) \
                                or type (defaults.get (k,None)) is MethodType:
            del args[full_k]
        elif defaults.has_key(k):
            default_type = type (defaults[k])
            if default_type is not ListType and type(v) is ListType:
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
    selector += ':'
    s = len (selector)
    for n,v in [(n[s:],v) for n,v in args.items() if n.startswith (selector)]:
        args [n] = v


class CGIPublisher:
    _headers = {'Content-Type': 'application/json; charset=utf-8'}
    _keep_blank_values = 0
    _tmp_dir = u'/tmp'
    _url_parameters = []
    _request_method = 'GET'
    debug = None
    format = u'json'
    export_formats = ['csv', 'tsv', 'xml', 'tbx', 'tmx', 'xls', 'txt']
    reload = 0
    _anonymous = 0
    _linesep = 'Win' in os.getenv('HTTP_USER_AGENT', '') and '\r\n' or '\n'

    def __init__ (self):
        self.defaults = self.clone_self()
        self._request_method = os.environ['REQUEST_METHOD']

    def preprocess_values(self, form):
        pass

    def _setup_user(self, user=None, corpname=''):
        pass

    def self_encoding(self):
        return 'utf-8'

    def _set_defaults (self):
        pass

    def call_method (self, method, args, named_args):
        na = named_args.copy()
        correct_types (na, function_defaults (method), 1, safe=0)
        return apply (method, args[1:], na)
        
    def call_function (self, func, args, **named_args):
        na = self.clone_self(safe=0)
        na.update (named_args)
        correct_types (na, function_defaults (func), 1, safe=0)
        return apply (func, args, na)

    def clone_self (self, safe=1):
        na = {}
        for a in dir(self) + dir(self.__class__):
            if (not a.startswith('_') or not safe) \
                    and not callable (getattr (self, a)):
                na[a] = getattr (self, a)
        return na

    def parse_parameters (self, selectorname=None,
                          environ=os.environ, post_fp=None):
        self.environ = environ
        named_args = {}
        form = cgi.FieldStorage(keep_blank_values=self._keep_blank_values,
                                environ=self.environ, fp=post_fp)
        self.preprocess_values(form) # values needed before recoding
        self._setup_user(self.corpname)
        if form.has_key ('json'):
            json_data = json.loads(form.getvalue('json'))
            named_args.update(json_data)
        for k in form.keys():
            self._url_parameters.append(k)
            # must remove empty values, this should be achieved by
            # keep_blank_values=0, but it does not work for POST requests
            if len(form.getvalue(k)) > 0 and not self._keep_blank_values:
                named_args[str(k)] = self.recode_input(form.getvalue(k))
            if k == 'attachment':
                named_args[str(k)] = (form[k].filename, form[k].file)
        # all corpnames must be in URL
        url_args = parse_qs(self.environ['QUERY_STRING'])
        for corpname in ("corpname", "bim_corpname", "keywords_ref_corpname", "terms_ref_corpname", "ref_corpname"):
            if corpname in named_args:
                named_args[corpname] = url_args.get(corpname)[0]
        na = named_args.copy()
        correct_types (na, self.clone_self())
        if selectorname:
            choose_selector (self.__dict__, getattr (self, selectorname))
        self.__dict__.update (na)
        if "instantSubCorp" in named_args:
            named_args["create"] = True
            if "ttq" not in named_args:
                named_args["ttq"] = self._texttype_query()
            self.subcname = "###%s###" % str(hash(named_args["ttq"])).replace("-","M")
            named_args["subcname"] = self.subcname
            self.call_method(getattr(self, "subcorp"), (), named_args)
            self.usesubcorp = self.subcname
            named_args["usesubcorp"] = self.subcname
        return named_args

    def default(self):
        return {}

    def run_unprotected (self, path=None, selectorname=None, outf=sys.stdout):
        if path is None:
            path = os.getenv('PATH_INFO','').strip().split('/')[1:]
        if len (path) is 0 or path[0] is '':
            path = ['default']
        else:
            if path[0].startswith ('_'):
                self.output_headers()
                self.output_result(path[0], {'error': 'Access denied'})
                return
        try:
            named_args = self.parse_parameters (selectorname)
        except Exception, e:
            self.output_headers()
            if self.debug:
                import traceback
                msg = traceback.format_exc()
            else:
                msg = str(e)
            self.output_result(path[0],
                    {'error': self.rec_recode(msg, 'utf-8', 1)})
            return
        methodname, result = self.process_method(path[0], path, named_args)
        self.output_headers(methodname=path[0], params=named_args)
        self.output_result(methodname, result, outf, named_args)

    def process_method (self, methodname, pos_args, named_args):
        if not hasattr (self, methodname):
            return (methodname, {'error': 'Unknown method'})
        method = getattr (self, methodname)
        if self.debug:
            return (methodname, self.call_method(method, pos_args, named_args))
        try:
            return (methodname, self.call_method(method, pos_args, named_args))
        except Exception, e:
            return (methodname, {'error': self.rec_recode(str(e), 'utf-8', 1)})

    def recode_input(self, x, decode=1):
        if type(x) is ListType:
            return [self.recode_input(v, decode) for v in x]
        if decode:
            try: x = x.decode('utf-8')
            except UnicodeDecodeError: x = x.decode('latin1')
        return x.strip()

    def rec_recode(self, x, enc='', utf8_out=False):
        if not utf8_out: return x
        if not enc: enc = self.self_encoding()
        if isinstance(x, TupleType) or isinstance(x, ListType):
            return [self.rec_recode(e, enc, utf8_out) for e in x]
        if isinstance(x, DictType):
            d = {}
            for key, value in x.iteritems():
                if key in ['corp_full_name', 'Corplist']: d[key] = value
                else: d[key] = self.rec_recode(value, enc, utf8_out)
            return d
        elif type(x) is StringType:
            return unicode(x, enc, 'replace').encode('utf-8')
        elif type(x) is UnicodeType:
            return x.encode('utf-8')
        return x

    def urlencode (self, key_val_pairs):
        """recode values of key-value pairs and run urlencode from urllib"""
        enc = self.self_encoding()
        if type(key_val_pairs) is UnicodeType: # urllib.quote does not support unicode
            key_val_pairs = key_val_pairs.encode("utf-8")
        if type(key_val_pairs) is StringType:
            # mapping strings
            return quote_plus(key_val_pairs)
        return urlencode ([(k, self.rec_recode(v, enc, utf8_out=True)) 
                                                for (k,v) in key_val_pairs])

    def output_headers(self, outf=sys.stdout, methodname="", params={}):
        self._headers['Content-Type'] = {
            'csv': 'application/csv; charset=utf-8',
            'tsv': 'application/csv; charset=utf-8',
            'tbx': 'application/xml; charset=utf-8',
            'tmx': 'application/xml; charset=utf-8',
            'xls': 'application/vnd.openxmlformats-officedocument.'
                    'spreadsheetml.sheet; charset=utf-8',
            'xml': 'application/xml; charset=utf-8',
            'txt': 'text/plain; charset=utf-8',
            'json': 'application/json; charset=utf-8'}\
            .get(self.format, 'text/plain; charset=utf-8')
        if self.format in self.export_formats and\
                'Content-Disposition' not in self._headers:
            mname = methodname or "method"
            if self.usengrams:
                mname = "ngrams"
            self._headers['Content-Disposition'] =\
                    'attachment; filename="%s_%s_%s.%s"' %\
                    (mname, params.get('corpname', 'corpus'),
                    time.strftime('%Y%m%d%H%M%S'), self.format)
        if outf:
            for k,v in self._headers.items():
                outf.write('%s: %s\n' % (k, v))
            outf.write('\n')
        return self._headers

    def output_result(self, methodname, result, outf=sys.stdout, named_args={}):
        if isinstance(result, unicode):
            outf = codecs.getwriter("utf-8")(outf)
            outf.write(result)
        elif isinstance(result, str):
            outf.write(result)
        else:
            result['api_version'] = self._version
            params = {k:v for k, v in named_args.iteritems()\
                    if not k.startswith('_')}
            export(methodname, result, self.format, outf, self._linesep, params)

