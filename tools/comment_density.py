#!/usr/bin/env python3
"""Report code size and comment density for each upstream tarball.

Used for the audit: shows from which release on upstream stripped comments.

    python3 -I tools/comment_density.py TARBALL_DIR [NAME_PREFIX ...]

Counting is approximate by design. C-family: ``//`` lines and ``/* */``
blocks. Python: ``#`` lines other than the shebang and coding line
(docstrings are not counted). Generated and third-party files are excluded
by name.
"""

import re
import sys
import tarfile
from pathlib import Path

C_SUFFIXES = (".cc", ".hh", ".c", ".h", ".cpp", ".hpp", ".y", ".i", ".g", ".js", ".ts")
PY_SUFFIXES = (".py",)
EXCLUDE = re.compile(
    r"(^|/)(configure|aclocal\.m4|Makefile\.in|config\.(guess|sub)|ltmain\.sh|"
    r"node_modules|simplejson|hat-trie|pcre|antlr|libs?|vendor|dist|.*\.min\.js)(/|$)"
)


def count_c(text):
    code = comment = 0
    in_block = False
    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            continue
        if in_block:
            comment += 1
            if "*/" in line:
                in_block = False
        elif line.startswith("//"):
            comment += 1
        elif line.startswith("/*"):
            comment += 1
            in_block = "*/" not in line
        else:
            code += 1
    return code, comment


def count_py(text):
    code = comment = 0
    for number, raw in enumerate(text.splitlines()):
        line = raw.strip()
        if not line:
            continue
        if line.startswith("#"):
            if number < 2 and (line.startswith("#!") or "coding" in line):
                continue
            comment += 1
        else:
            code += 1
    return code, comment


def version_key(path):
    return [int(part) for part in re.findall(r"\d+", path.name)]


def main():
    tarball_dir = Path(sys.argv[1])
    prefixes = sys.argv[2:]
    print(f"{'tarball':40} {'files':>6} {'code':>8} {'comment':>8} {'ratio':>6}")
    for path in sorted(tarball_dir.glob("*.tar.gz"), key=lambda p: (p.name.split("-")[0], version_key(p))):
        if prefixes and not any(path.name.startswith(prefix) for prefix in prefixes):
            continue
        files = code = comment = 0
        try:
            with tarfile.open(path) as tar:
                for member in tar:
                    if not member.isfile() or EXCLUDE.search(member.name):
                        continue
                    if member.name.endswith(C_SUFFIXES):
                        counter = count_c
                    elif member.name.endswith(PY_SUFFIXES):
                        counter = count_py
                    else:
                        continue
                    text = tar.extractfile(member).read().decode("utf-8", "replace")
                    file_code, file_comment = counter(text)
                    files += 1
                    code += file_code
                    comment += file_comment
        except (tarfile.TarError, EOFError) as error:
            print(f"{path.name:40} unreadable: {error}")
            continue
        ratio = comment / code if code else 0
        print(f"{path.name:40} {files:6} {code:8} {comment:8} {ratio:6.1%}")


if __name__ == "__main__":
    main()
