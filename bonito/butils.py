# Copyright (c) 2003-2024  Milos Jakubicek, Jan Busta, Vojtech Kovar, Vit Baisa

"""Small helpers shared by the Bonito modules.

- File locks: flck_sh_lock, flck_ex_lock, flck_unlock (fcntl.lockf on
  Unix, msvcrt on Windows, no-ops if neither is available).
- Escaping of attribute values for CQL: escape, escape_nonwild.
- set_proctitle: sets the process title if the prctl module is installed.
- Reading the last corpus check of a compilation log: reverse_readline,
  get_last_corpcheck.

Several modules import it with 'from butils import *', which also gives
them the module re.
"""

import re

try:
    import fcntl
except ImportError:
    try:
        import msvcrt
    except ImportError:
        # no locking available, dummy defs
        def flck_no_op (file):
            """Do nothing (no file locking available)."""
            pass
        flck_sh_lock = flck_ex_lock = flck_unlock = flck_no_op
    else:
        # XXX substitute with win32file
        # see e.g. http://code.activestate.com/recipes/65203/
        # Windows: msvcrt.locking
        def flck_sh_lock (file):
            """Lock the first byte of `file`, waiting for it (Windows)."""
            file.seek (0)
            msvcrt.locking (file.fileno(), msvcrt.LK_LOCK, 1)
        flck_ex_lock = flck_sh_lock
        def flck_unlock (file):
            """Unlock the first byte of `file` (Windows)."""
            file.seek (0)
            msvcrt.locking (file.fileno(), msvcrt.LK_UNLCK, 1)
else:
    # UNIX: fcntl.lockf
    def flck_sh_lock (file):
        """Take a shared lock on the whole of `file`, waiting for it."""
        fcntl.lockf (file, fcntl.LOCK_SH, 0, 0, 0)
    def flck_ex_lock (file):
        """Take an exclusive lock on the whole of `file`, waiting for it."""
        fcntl.lockf (file, fcntl.LOCK_EX, 0, 0, 0)
    def flck_unlock (file):
        """Release the lock on `file`."""
        fcntl.lockf (file, fcntl.LOCK_UN, 0, 0, 0)


escape_regexp = re.compile(r'[][.*+{}?()|\\"$^]')
def escape (s):
    """ Escape CQL attribute value to protect it against RE evaluation """
    return escape_regexp.sub(r'\\\g<0>', s)

escape_nonwild_regexp = re.compile(r'[][+{}?()|"$^]')
def escape_nonwild (s):
    """ Escape CQL attribute value except . and * """
    return escape_nonwild_regexp.sub(r'\\\g<0>', s)

try:
    from prctl import set_proctitle
except ImportError:
    # Without prctl, setting the process title does nothing.
    def set_proctitle(x): pass

# borrowed from stackoverflow, question #2301789
def reverse_readline(filename, buf_size=8192, maxlines=1000):
    """a generator that returns the lines of a file in reverse order

    The lines are yielded without newline, the last line first; reading
    stops once about `maxlines` lines have been yielded.

    Args:
        filename: path of a text file.
        buf_size: size of the blocks read from the end of the file.
        maxlines: approximate maximum number of lines.
    """
    from os import SEEK_END, SEEK_SET
    with open(filename) as fh:
        segment = None
        offset = 0
        total_size = remaining_size = fh.seek(0, SEEK_END)
        counter = 0
        while remaining_size > 0 and counter < maxlines:
            offset = min(total_size, offset + buf_size)
            fh.seek(total_size - offset, SEEK_SET)
            buffer = fh.read(min(remaining_size, buf_size))
            remaining_size -= buf_size
            lines = buffer.split('\n')
            if segment is not None:
                if buffer[-1] != '\n':
                    lines[-1] += segment
                else:
                    yield segment
                counter += 1
            segment = lines[0]
            for index in range(len(lines) - 1, 0, -1):
                counter += 1
                yield lines[index]
        if counter < maxlines:
            yield segment

def get_last_corpcheck(logfile):
    """extracts corpcheck log from manatee log file

    Reads the log of a corpus compilation backwards (at most about 1000
    lines) up to the last line starting with 'Checking corpus'.

    Returns:
        List of (level, message) for the lines 'Warning: ...', 'Error:
        ...' and 'Fatal error: ...' after that line, last first;
        [('N/A', line)] if the check was disabled; False if no such line
        was found.
    """
    check_re = re.compile('(Warning|Error|Fatal error): (.*)')
    lines = []
    header_found = False
    for line in reverse_readline(logfile):
        if line.startswith('Checking corpus sanity disabled'):
            return [('N/A', line.strip())]
        if line.startswith('Checking corpus'):
            header_found = True
            break
        s = check_re.match(line)
        if s:
            lines.append((s.group(1), s.group(2)))
    if not header_found:
        return False
    return lines
