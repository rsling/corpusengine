# Copyright (c) 2004-2024  Pavel Rychly, Vojtech Kovar, Milos Jakubicek
#                          Vit Baisa

"""Users, user options and background jobs of the API.

UserCGI extends CGIPublisher with what depends on the user of a request:

- identification of the user from the X-Username header or REMOTE_USER
  (Bonito does no authentication itself), superuser rights, and per-user
  result limits from further X-... headers (_setup_user);
- user options, stored per user in a file of name-value lines in
  _options_dir, with options of a corpus prefixed by '<corpus>:' (the
  endpoints get_user_options, set_user_options, reset_user_options);
- background jobs (frequency statistics, n-grams, trends, FSA indexes),
  run by the job server of jobrunner.py and reached through a JobClient
  (endpoints jobs, all_jobs, jobproxy);
- the session endpoint, which describes the user.

Module functions: load_opt_file reads an options file, set_inner_value
changes a value inside a nested option.
"""

import CGIPublisher
import os, json, tempfile
from jobrunner import JobClient

def load_opt_file(filepath):
    """Read a user options file.

    Each line is 'name<TAB>value', where the value is JSON or, if it does
    not parse, a plain string. Lines starting with '#' and lines without a
    tab are skipped.

    Returns:
        Dict of option name to value; empty if the file does not exist.
    """
    options = {}
    if not os.path.isfile (filepath):
        return options
    for line in open(filepath):
        if line[0] == '#':
            continue
        try:
            k, v = line.rstrip('\n').split('\t', 1)
        except ValueError:
            continue
        k = k.strip()
        try:
            options[k] = json.loads(v)
        except ValueError:
            options[k] = v
    return options

def set_inner_value(options, path, new_value):
    """Set a value inside a nested option addressed by a path.

    The path is an option name followed by '|key' for a dict key and '[n]'
    for a list index, e.g. 'susanne:opt|key[0]|name'. Missing dict keys are
    created as empty dicts, and an empty value indexed as a list becomes
    [{}]. The last element may be '__delete', which deletes the addressed
    item (directly after the option name: sets the option to ''), or
    '__append', which appends `new_value` to the addressed list (an empty
    dict there is replaced by a list).

    Only the top-level value is copied, so nested containers in `options`
    are changed in place.

    Args:
        options: dict of all options of the user.
        path: the path, see above.
        new_value: value to set or append.

    Returns:
        Tuple (option name, new value of the whole option).

    Raises:
        IndexError, KeyError, TypeError: the path does not fit the value.
    """
    # throws IndexError, KeyError, TypeError
    import copy
    path_list = path.split('|')
    path0_list = path_list[0].split('[')
    option = path0_list[0]
    whole_value = copy.copy(options.get(option, {}))
    curr_value = whole_value
    curr_key = None
    for it in path0_list[1:] + path_list[1:]: # find the object to set
        for item in it.split('['):
            if curr_key is None: next_value = curr_value
            else: next_value = curr_value[curr_key]
            if item == '__delete':
                if curr_key is None: whole_value = ''
                else: del curr_value[curr_key]
            elif item == '__append':
                if curr_key is None:
                    if whole_value == {}: whole_value = []
                    whole_value.append(new_value)
                else:
                    if curr_value[curr_key] == {}: curr_value[curr_key] = []
                    curr_value[curr_key].append(new_value)
            elif item.endswith(']'): # number
                num = int(item[:-1])
                if not next_value:
                    if curr_key is None:
                        next_value = whole_value = [{}]
                    else:
                        curr_value[curr_key] = [{}]
                curr_value = next_value
                curr_key = num
            else: # key
                if not item in next_value:
                    next_value[item] = {}
                curr_value = next_value
                curr_key = item
    if type(0)==type(curr_key) and type({})==type(curr_value):
        raise IndexError('int in dict not allowed here')
    if item not in ('__delete', '__append'):
        curr_value[curr_key] = new_value
    return option, whole_value


class UserCGI (CGIPublisher.CGIPublisher):
    """API part that depends on the user: options, jobs, session.

    The user name comes from the constructor, the X-Username header or
    REMOTE_USER, in that order; without one the request is anonymous and
    runs as the user _default_user. Bonito does not authenticate; it trusts
    these names, and the X-Superuser header as well.

    Attributes:
        _options_dir: directory of the user options files, one per user.
        _email: e-mail address of the user, passed to the job server.
        _default_user: user name of anonymous requests; its options cannot
            be changed.
        _superuser: whether the user may list all jobs.
        _superusers: user names that are superusers.
        _admin_email: e-mail address of the job server administrator
            (default: SERVER_ADMIN or root@localhost).
        _job_server, _job_port: address of the job server.
        _job_dir: job directory (default: 'jobs' next to _cache_dir).
        _job_autostart: whether the job client starts the job server if
            it does not answer.
        _job_smtp_servers: SMTP servers for job notifications.
        _job_prefix: prefix of job IDs.
        _job: the JobClient.
        _user: user name of the request.
        _anonymous: whether the request has no user name.
        api_key: value reported by session.
    """
    _options_dir = ''
    _email = ''
    _default_user = 'defaults'
    _superuser = False
    _admin_email = ''
    _job_server = 'localhost'
    _job_port = 8333
    _job_dir = ''
    _job_autostart = True
    _job_smtp_servers = 'localhost'
    _data_dir = ''
    _job_prefix = 'localhost'
    _lexonomy_url = 'https://www.lexonomy.eu'
    # list of usernames granted access to job management
    _superusers = []
    attrs2save = []

    def __init__ (self, user=None):
        """Set up the job client; create the job directory if missing.

        Args:
            user: user name; if None, _setup_user takes it from the
                request.
        """
        CGIPublisher.CGIPublisher.__init__ (self)
        self._user = user
        if not self._admin_email:
            self._admin_email = os.environ.get("SERVER_ADMIN", "root@localhost")
        if not self._job_dir:
            self._job_dir = os.path.dirname (os.path.abspath(self._cache_dir))\
                                             + "/jobs"
        if not os.path.isdir(self._job_dir):
            os.makedirs(self._job_dir)
        self._job = JobClient (self._job_server, self._job_port, self._job_dir,\
                               self._admin_email, self._job_prefix,
                               self._email, self._user, self._superuser, self._job_autostart, self._job_smtp_servers)

    def _user_defaults (self, user):
        """Apply per-user settings; a hook, empty here.

        Called at the end of _setup_user. BonitoCGI (run.cgi) adds the
        user's subcorpus directory.
        """
        pass

    api_key = ''
    user_options = {}

    def _setup_user (self):
        """Identify the user and read the per-request settings headers.

        Sets _user (see the class docstring) and _anonymous, makes the user
        a superuser if listed in _superusers or if the header X-Superuser
        is 'true', and takes the result limits _wordlist_max_size,
        _keyword_max_size and _trends_max_size from the headers
        X-Wordlist-Max-Size, X-Keyword-Max-Size and X-Trends-Max-Size.
        Then calls _user_defaults.
        """
        if not self._user:
            self._user = os.getenv('HTTP_X_USERNAME')
        if not self._user:
            self._user = os.getenv('REMOTE_USER')
        if not self._user:
            self._user = self._default_user
            self._anonymous = True
        else:
            self._anonymous = False
        self._job.user = self._user
        if self._user in self._superusers or os.getenv('HTTP_X_SUPERUSER') == 'true':
            self._job.superuser = self._superuser = True
        user = self._user
        if os.getenv('HTTP_X_WORDLIST_MAX_SIZE'):
            self._wordlist_max_size = int(os.getenv(
                                          'HTTP_X_WORDLIST_MAX_SIZE'))
        if os.getenv('HTTP_X_KEYWORD_MAX_SIZE'):
            self._keyword_max_size = int(os.getenv(
                                          'HTTP_X_KEYWORD_MAX_SIZE'))
        if os.getenv('HTTP_X_TRENDS_MAX_SIZE'):
            self._trends_max_size = int(os.getenv(
                                          'HTTP_X_TRENDS_MAX_SIZE'))
        self._user_defaults (user)

    def reset_user_options(self, corpus=''):
        """Delete the user's options. API endpoint.

        Args:
            corpus: if given, delete only the options of this corpus;
                otherwise all options.

        Returns:
            {'status': 'OK'}, or {'error': ...} for the anonymous user.
        """
        if self._user == self._default_user:
            return {'error': 'it is not allowed to rewrite defaults'}
        opt_filepath = os.path.join(self._options_dir, self._user)
        if not os.path.exists(opt_filepath):
            return {'status': 'OK'}
        if not corpus: # delete everything
            open(opt_filepath, 'w').close()
            return {'status': 'OK'}
        filt = corpus + ':'
        target = tempfile.NamedTemporaryFile(mode="w", dir=self._options_dir, prefix=self._user + ".tmp.", delete=False)
        source = open(opt_filepath)
        for line in source:
            if not line.startswith(filt):
                target.write(line)
        source.close()
        target.close()
        os.rename(target.name, opt_filepath)
        return {'status': 'OK'}

    def get_user_options(self, options=[], corpus=''):
        """Return some of the user's options. API endpoint.

        Args:
            options: names of the options to return.
            corpus: if given, the options are those of this corpus.

        Returns:
            {'user': {name: value}} with the options that are set.
        """
        opt_filepath = os.path.join(self._options_dir, self._user)
        full_options = load_opt_file(opt_filepath)
        user_opts = {}
        for opt in options:
            if corpus:
                fullopt = '%s:%s' % (corpus, opt)
            else:
                fullopt = opt
            if fullopt in full_options:
                user_opts[opt] = full_options[fullopt]
        return {'user': user_opts}

    def set_user_options(self, options={}, corpus=''):
        """Set options of the user. API endpoint.

        The options file is rewritten through a temporary file.

        Args:
            options: dict of option name to value; pass it in the json
                parameter. A name containing '|' or '[' is a path into a
                nested option (see set_inner_value). Names are processed
                in descending natural order.
            corpus: if given, the options are those of this corpus.

        Returns:
            {'status': 'OK'}; {'error': ...} for the anonymous user;
            {'error': name} if a path does not fit the stored value.
        """
        import re
        def natural_key(x):
            return [ int(s) if s.isdigit() else s
                     for s in re.split(r'(\d+)', x[0]) ]
        if self._user == self._default_user:
            return {'error': 'it is not allowed to rewrite defaults'}
        opt_filepath = os.path.join (self._options_dir, self._user)
        result_options = load_opt_file(opt_filepath)
        for k, v in sorted(list(options.items()), key=natural_key, reverse=True):
            if corpus:
                k = corpus + ':' + k
            if '|' in k or '[' in k: # parse json path
                try:
                    k, v = set_inner_value(result_options, k, v)
                except (IndexError, KeyError, TypeError):
                    return {'error': k}
            result_options[k] = v
        lines = []
        for k, v in sorted(result_options.items()):
            v = json.dumps(v)
            lines.append(str(k) + '\t' + str(v))

        if not os.path.isdir(self._options_dir):
            os.makedirs(self._options_dir)
        target = tempfile.NamedTemporaryFile(mode="w", dir=self._options_dir, prefix=self._user + ".tmp.", delete=False)
        target.write('\n'.join(lines))
        target.close()
        os.rename(target.name, opt_filepath)

        return {'status': 'OK'}

    def jobs (self, finished=False):
        """List the background jobs of the user. API endpoint.

        Args:
            finished: 'true' to include finished jobs.

        Returns:
            {'jobs': list of job info dicts from the job server,
            'view_type': 'user', 'no_corpus_show': 1}.
        """
        jobs = self._job.request ("list_user_jobs",
                                  {"user" : self._user, "finished" : finished})
        jobs = json.loads(jobs[0])
        out = {'jobs': jobs, 'view_type' : 'user', 'no_corpus_show': 1}
        return out

    def all_jobs (self, finished=False):
        """List the background jobs of all users. API endpoint.

        Only for superusers; raises Exception otherwise.

        Args:
            finished: 'true' to include finished jobs.

        Returns:
            Like jobs, with 'view_type': 'all'.
        """
        if not self._superuser:
            raise Exception('access denied: User "%s" is not a superuser' \
                             % self._user)
        jobs = self._job.request ("list_all_jobs",
                                  {"user" : self._user, "finished" : finished})
        jobs = json.loads(jobs[0])
        out = {'jobs': jobs, 'view_type' : 'all', 'no_corpus_show': 1}
        return out

    def jobproxy (self, task=""):
        """Forward a request to the job server. API endpoint.

        Passes the query string of the request, without the task
        parameter, to the job server command `task` (e.g. job_progress or
        signal_job; new_job, list_all_jobs and list_user_jobs are
        refused). The job client adds user, user_email and superuser. May
        be called with sse (see CGIPublisher).

        Args:
            task: name of the job server command.

        Returns:
            {'signal': response body of the job server, 'code': its HTTP
            status}.
        """
        qs = self.__dict__["environ"]["QUERY_STRING"]
        disallowed_tasks = ["new_job", "list_all_jobs", "list_user_jobs"]
        if task in disallowed_tasks:
            raise Exception('access denied: task not allowed for proxy')
        import re, json
        qs = re.sub ("task=[^;&]+[&;]?", "", qs)
        jr = self._job.request(task, qs)
        return {'signal': jr[0], 'code': jr[1]}

    def get_url(self):
        """Return the URL given to background jobs as the job's result URL.

        That is the request parameter results_url if present, else the URL
        of the current request.
        """
        return getattr(self, 'results_url', '') or self.get_own_url()

    def get_own_url(self):
        """Return the URL of the current request from the CGI environment.

        Built from REQUEST_SCHEME (or HTTPS), SERVER_NAME and REQUEST_URI.
        """
        scheme = self.environ.get ("REQUEST_SCHEME")
        if not scheme:
            scheme = self.environ.get ("HTTPS") and "https" or "http"
        return "%s://%s%s" % (scheme, self.environ["SERVER_NAME"],
                                      self.environ["REQUEST_URI"])

    def session(self):
        """Describe the user of the request. API endpoint.

        Returns:
            {'data': {...}} with user_type ('ANONYMOUS' or 'FULL_ACCOUNT'),
            superuser and has_ske_licence; for a named user also 'user',
            a dict with username, email and api_key and placeholder values
            for the other account fields.
        """
        dic = {
            'user_type': 'ANONYMOUS',
            'superuser': self._superuser,
            'has_ske_licence': False,
        }
        if not self._anonymous:
            dic['user_type'] = 'FULL_ACCOUNT'
            dic['has_ske_licence'] = True
            dic['user'] = {
                'id': 0,
                'username': self._user,
                'active': True,
                'email': self._email,
                'full_name': '',
                'first_name': '',
                'last_name': '',
                'space_used': 0,
                'space_total': 0,
                'email_verified': True,
                'academic': True,
                'elexis': False,
                'elexis_agreed': True,
                'privacy_consent': True,
                'licence_type': '',
                'administered_site_licences': [],
                'tbl_templates': [],
                'organisation': '',
                'country': '',
                'invoice_address': '',
                'vat_number': '',
                'api_key': self.api_key,
                'date_joined': None
            }
        return {'data': dic}
