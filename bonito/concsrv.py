# Copyright (c) 2014-2019  Milos Jakubicek

"""Hand-over of concordances between processes through local HTTP.

While a process computes a concordance (conclib.get_sync_conc,
get_async_conc), it runs a ConcServer on a free localhost port and records
the port in the pid file of the concordance cache (see conccache). Other
processes that need the same concordance connect to that port:
get_server_conc loads the lines computed so far, get_server_conc_sizes asks
for the current sizes.

Requests served (ConcRequestHandler):

- GET /conc_info: three lines with the finished flag, the number of lines
  and the full size of the concordance;
- GET /send_conc?minsize=N: the concordance in Manatee's file format, or
  404 if fewer than N lines are available (N = -1: until it is finished).
"""

import socket, sys, re, manatee, time
from http.server import HTTPServer, BaseHTTPRequestHandler
from urllib.parse import unquote
from http.client import HTTPConnection, HTTPResponse
from pyconc import PyConc

server_host = 'localhost'

class ConcRequestHandler (BaseHTTPRequestHandler):
    """Handles one request to a ConcServer; the concordance is server.conc."""

    def do_GET (self):
        """Call the handler method named by the path.

        The query parameters (separated by ';' or '&') are passed as
        keyword arguments, as strings; an unknown name gives a 404.
        """
        if "?" in self.path:
            command, params = self.path[1:].split("?")
        else:
            command, params = self.path[1:], None
        q = {}
        if params:
            params = re.split ('[;&]', params)
            for p in params:
                p = p.split("=")
                if len(p) > 1:
                    q[p[0]] = unquote(p[1])
                else:
                    q[p[0]] = ""
        if not hasattr (self, command):
            self.send_error (404)
            return
        getattr (self, command) (**q)

    def conc_info (self):
        """Send finished flag, line count and full size, one per line."""
        concsize = finished = fullsize = 0
        if self.server.conc:
            finished = self.server.conc.finished()
            concsize = self.server.conc.size()
            fullsize = self.server.conc.fullsize()
        self.send_response (200)
        self.end_headers()
        self.wfile.write ("%d\n%d\n%d\n" % (finished, concsize, fullsize))

    def send_conc (self, minsize=None):
        """Send the concordance computed so far in Manatee's file format.

        Args:
            minsize: number of lines required, as a string; '-1' requires
                the finished concordance. If not met, the response is a 404
                and the client is expected to retry.
        """
        csize = self.server.conc.size()
        conc = self.server.conc
        if not conc:
            self.send_error (404, "Not yet started")
            return
        minsize = int(minsize)
        if minsize == -1 and not conc.finished():
            self.send_error (404, "Not yet finished")
            return
        if csize < minsize:
            self.send_error (404, "Only %d items available" % csize)
            return
        self.send_response (200, "Sending %d items" % csize)
        self.send_header('Content-type', 'application/octet-stream')
        self.end_headers()
        conc.save (self.wfile.fileno(), False, True) # partial
        
class ConcServer (HTTPServer):
    """HTTP server on a free localhost port that serves one concordance.

    The computing process sets `conc` and calls handle_request() in a loop
    until the concordance is finished. The port is server_port.
    """

    def __init__(self, logfile):
        """Bind to a free port and open the log file.

        Args:
            logfile: path of the log file; it is opened line-buffered and
                sys.stderr is redirected to it.
        """
        HTTPServer.__init__ (self, (server_host, 0), ConcRequestHandler)
        self.conc = None
        self.logfile = open(logfile.encode("utf-8"), "w", 1) # unbuffered => always flush (after every line)
        sys.stderr = self.logfile
        self.logfile.write("Started\n")
    
def get_server_conc_sizes (server_port):
    """Ask the ConcServer on `server_port` for the concordance sizes.

    Returns:
        [finished, number of lines, full size] as ints.

    Raises:
        OSError: no server listens on the port.
    """
    conn = HTTPConnection (server_host, server_port, timeout=60)
    conn.request ("GET", "/conc_info")
    response = conn.getresponse()
    return list(map(int, response.read().split("\n")[:3]))

# Python 3 HTTPResponse always wraps the socket in a buffered file object,
# this ugly hack replaces the file object inside the HTTPResponse with an
# unbuffered one. We're accessing the socket directly, but the buffering
# consumes bytes from it, rendering them inaccessible.
#
# Introduced in https://github.com/python/cpython/commit/7e11b3f52247f0a0fd8be8879873a74d4ec02b38
class myHTTPResponse(HTTPResponse):
    """HTTPResponse that reads the socket unbuffered (see above)."""
    def __init__(self, *args, **kwargs):
        """Replace the buffered file object with an unbuffered one."""
        super().__init__(*args, **kwargs)
        self.fp = args[0].makefile('rb', 0)

def get_server_conc (corp, server_port, minsize):
    """Load a concordance from the ConcServer on `server_port`.

    Requests /send_conc until the server has `minsize` lines (-1: the
    finished concordance), sleeping a little longer after each 404, and
    loads the concordance directly from the response socket.

    Args:
        corp: corpus or subcorpus of the concordance.
        server_port: port of the ConcServer.
        minsize: number of lines required, or -1.

    Returns:
        The PyConc, with `port` set to `server_port`.

    Raises:
        OSError: no server listens on the port.
        Exception: the server answered with a status other than 200 or
            404.
    """
    sleeptime = 1
    conn = HTTPConnection (server_host, server_port, timeout=60.)
    conn.response_class = myHTTPResponse
    while True:
        conn.request ("GET", "/send_conc?minsize=%d" % minsize)
        conn.sock.setblocking(True)
        response = conn.getresponse()
        if response.status == 200:
            fileno = response.fileno()
            conc = PyConc (corp, 'l', fileno)
            conc.port = server_port
            return conc
        elif response.status != 404: # less than minsize
            raise Exception ("Concordance failed")
        response.read() # flush
        time.sleep(sleeptime * 0.1)
        sleeptime += 1

