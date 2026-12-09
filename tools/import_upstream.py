#!/usr/bin/env python3
"""Import NoSketch Engine release tarballs as commits on the current branch.

Upstream publishes no version-control history, only tarballs. This script
turns a directory of those tarballs into a linear history: one commit and
one tag (``upstream/<name>-<version>``) per tarball, each replacing the
component's directory wholesale.

Usage (run on the ``upstream`` branch)::

    python3 -I tools/import_upstream.py TARBALL_DIR [--dry-run]

The script is idempotent: tarballs whose tag already exists are skipped, so
a new upstream release is imported by dropping its tarball into TARBALL_DIR
and running the script again.

Commit dates are taken from the newest file inside each tarball, because the
dates in upstream's directory listings partly reflect server-side copying.
"""

import argparse
import datetime
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

# Tarball name prefix -> directory in the repository.
# bonito2-open is the old name of bonito-open and shares its directory.
COMPONENTS = {
    "manatee-open": "manatee",
    "bonito2-open": "bonito",
    "bonito-open": "bonito",
    "crystal-open": "crystal",
    "gdex": "gdex",
    "finlib": "finlib",
}

# Tarballs that are deliberately not imported.
#   manatee-bundle-open: aggregates of manatee + finlib that duplicate the
#   separate tarballs of the same version.
SKIPPED_PREFIXES = ("manatee-bundle-open",)

# Unversioned extras: file name -> (directory, tag name).
EXTRAS = {
    "susanne-example-source.tar.bz2": ("sample-corpora/susanne", "susanne-example-source"),
}

AUTHOR = "NoSketch Engine upstream <upstream@noske.invalid>"
NAME_RE = re.compile(r"^(?P<name>[a-z0-9-]+?)-(?P<version>\d+(?:\.\d+)*)\.tar\.gz$")


def git(*args, env=None, capture=False):
    """Run git with `args`, adding `env` to the environment.

    Returns git's standard output if `capture` is set, else None. Raises
    subprocess.CalledProcessError if git fails.
    """
    full_env = dict(os.environ, **(env or {}))
    result = subprocess.run(
        ["git", *args], check=True, env=full_env,
        stdout=subprocess.PIPE if capture else None, text=True,
    )
    return result.stdout if capture else None


def newest_mtime(path):
    """Return the newest regular-file mtime in the tarball (seconds, UTC)."""
    newest = 0
    with tarfile.open(path) as tar:
        for member in tar:
            if member.isfile():
                newest = max(newest, int(member.mtime))
    return newest


def collect(tarball_dir):
    """Return the import list, ordered so that history is chronological and
    each component's versions appear in ascending version order.

    Each release is a dict: path (the tarball), name (component or extra),
    version (tuple of ints, empty for extras), dir (target directory),
    label (commit subject), tag, mtime (newest file in the tarball), date
    (commit date, seconds) and adjusted (whether date differs from mtime).
    Unrecognised and unknown tarballs are reported on stderr and skipped.
    """
    releases = []
    for path in sorted(tarball_dir.iterdir()):
        if path.name in EXTRAS:
            directory, tag = EXTRAS[path.name]
            releases.append({
                "path": path, "name": tag, "version": (), "dir": directory,
                "label": tag, "tag": f"upstream/{tag}",
            })
            continue
        match = NAME_RE.match(path.name)
        if not match:
            print(f"ignoring unrecognised file: {path.name}", file=sys.stderr)
            continue
        name = match["name"]
        if name in SKIPPED_PREFIXES:
            continue
        if name not in COMPONENTS:
            print(f"ignoring unknown component: {path.name}", file=sys.stderr)
            continue
        releases.append({
            "path": path, "name": name,
            "version": tuple(int(part) for part in match["version"].split(".")),
            "dir": COMPONENTS[name],
            "label": f"{name} {match['version']}",
            "tag": f"upstream/{name}-{match['version']}",
        })

    for release in releases:
        release["mtime"] = newest_mtime(release["path"])

    # Within one directory, version order wins over file dates: a date that
    # runs backwards is bumped to its predecessor's date.
    by_dir = {}
    for release in releases:
        by_dir.setdefault(release["dir"], []).append(release)
    for group in by_dir.values():
        group.sort(key=lambda r: r["version"])
        previous = 0
        for release in group:
            release["date"] = max(release["mtime"], previous)
            release["adjusted"] = release["date"] != release["mtime"]
            previous = release["date"]

    releases.sort(key=lambda r: (r["date"], r["dir"], r["version"]))
    return releases


def extract(path, destination):
    """Extract the tarball and return the directory holding its content
    (the single top-level directory if there is one)."""
    with tarfile.open(path) as tar:
        tar.extractall(destination, filter="data")
    entries = list(destination.iterdir())
    if len(entries) == 1 and entries[0].is_dir():
        return entries[0]
    return destination


def import_release(release, repo, tarball_dir):
    """Commit and tag one release (a dict from collect()).

    Replaces the release's directory in the repository `repo` with the
    tarball's content, which is extracted into a temporary directory next
    to `tarball_dir`. For a manatee release that ships finlib, also deletes
    the standalone finlib/ directory. Stages the result (ignoring
    .gitignore), commits it with the upstream author and the release date
    as author and committer date, and tags the commit.
    """
    target = repo / release["dir"]
    with tempfile.TemporaryDirectory(dir=tarball_dir.parent) as tmp:
        content = extract(release["path"], Path(tmp))
        if target.exists():
            shutil.rmtree(target)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(content), str(target))

    paths = [release["dir"]]
    # finlib was a separate library until it was merged into manatee. Once a
    # manatee release carries its own copy, the standalone directory is dead.
    standalone_finlib = repo / "finlib"
    if release["name"] == "manatee-open" and (target / "finlib").is_dir() \
            and standalone_finlib.exists():
        shutil.rmtree(standalone_finlib)
        paths.append("finlib")

    # -f: upstream tarballs may contain files our .gitignore would hide.
    git("add", "-A", "-f", "--", *paths)
    stamp = datetime.datetime.fromtimestamp(
        release["date"], datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%S+0000")
    message = (
        f"{release['label']}\n\n"
        f"Verbatim import of upstream tarball {release['path'].name}.\n"
    )
    if len(paths) > 1:
        message += "Removes standalone finlib/, now shipped inside manatee.\n"
    git("commit", "--quiet", "--allow-empty", "--author", AUTHOR, "-m", message,
        env={"GIT_AUTHOR_DATE": stamp, "GIT_COMMITTER_DATE": stamp})
    git("tag", release["tag"])


def main():
    """Parse the arguments and import, in order, every release whose tag
    does not exist yet, printing one line per release ("have", "import"
    or, with --dry-run, "would")."""
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("tarball_dir", type=Path)
    parser.add_argument("--dry-run", action="store_true",
                        help="print the import order and exit")
    args = parser.parse_args()

    repo = Path(git("rev-parse", "--show-toplevel", capture=True).strip())
    os.chdir(repo)
    tarball_dir = args.tarball_dir.resolve()
    existing = set(git("tag", "--list", "upstream/*", capture=True).split())

    for release in collect(tarball_dir):
        day = datetime.datetime.fromtimestamp(
            release["date"], datetime.timezone.utc).date()
        note = " (date adjusted)" if release["adjusted"] else ""
        if release["tag"] in existing:
            print(f"have  {day}  {release['label']}")
            continue
        print(f"{'would' if args.dry_run else 'import'}  {day}  {release['label']}{note}")
        if not args.dry_run:
            import_release(release, repo, tarball_dir)


if __name__ == "__main__":
    main()
