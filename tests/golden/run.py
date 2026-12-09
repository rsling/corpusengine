#!/usr/bin/env python3
"""Characterisation ("golden") tests for the Bonito HTTP API.

Each case in cases.json is one API request against the Susanne sample
corpus. The JSON response is compared with the stored copy in expected/.
Cases run in the order of cases.json, and a case may change server state
(for example create a subcorpus) for the cases after it.
The stored copies were first recorded from unmodified upstream code and are
updated only for intended changes, so a
difference means that behaviour changed, intended or not.

    python3 tests/golden/run.py [--base-url URL] [--update] [NAME ...]

--update rewrites the stored responses instead of comparing. Review the
resulting diff before committing it.

--base-url is the URL of run.cgi (default: the reference container that
`make test` starts). NAME restricts the run to the named cases. The script
prints one line per case and a diff excerpt for each failure, and exits
with status 1 if a case fails or has no stored response.
"""

import argparse
import difflib
import json
import sys
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
EXPECTED = HERE / "expected"

# Keys whose values depend on the installation or on timing, not on behaviour.
VOLATILE_KEYS = {"api_version", "manatee_version", "compiled"}


def normalise(value):
    """Return a copy of the JSON value `value` without VOLATILE_KEYS in its
    dicts, at any depth."""
    if isinstance(value, dict):
        return {key: normalise(item) for key, item in value.items()
                if key not in VOLATILE_KEYS}
    if isinstance(value, list):
        return [normalise(item) for item in value]
    return value


def fetch(base_url, case):
    """Request the API endpoint of `case` and return the response.

    The request goes to <base_url>/<method> with corpname=susanne,
    format=json and the case's params, and with the case's headers (for
    example X-Username, which makes the request come from a user). The body
    of an HTTP error response is used like any other. Returns the
    normalised JSON value, or {"__not_json__": body} if the body is not
    JSON.
    """
    params = {"corpname": "susanne", "format": "json", **case.get("params", {})}
    url = f"{base_url.rstrip('/')}/{case['method']}?{urllib.parse.urlencode(params)}"
    request = urllib.request.Request(url, headers=case.get("headers", {}))
    try:
        with urllib.request.urlopen(request, timeout=60) as response:
            body = response.read()
    except urllib.error.HTTPError as error:
        body = error.read()
    try:
        return normalise(json.loads(body))
    except ValueError:
        return {"__not_json__": body.decode("utf-8", "replace")}


def dump(value):
    """Return `value` as JSON text in the stored form: sorted keys, indent
    1, non-ASCII characters kept, final newline."""
    return json.dumps(value, indent=1, sort_keys=True, ensure_ascii=False) + "\n"


def main():
    """Run or update the selected cases (see the module docstring)."""
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--base-url", default="http://127.0.0.1:18080/bonito/run.cgi")
    parser.add_argument("--update", action="store_true")
    parser.add_argument("names", nargs="*")
    args = parser.parse_args()

    cases = json.loads((HERE / "cases.json").read_text())
    if args.names:
        unknown = set(args.names) - {case["name"] for case in cases}
        if unknown:
            sys.exit(f"unknown case(s): {', '.join(sorted(unknown))}")
        cases = [case for case in cases if case["name"] in args.names]

    EXPECTED.mkdir(exist_ok=True)
    failed = 0
    for case in cases:
        actual = dump(fetch(args.base_url, case))
        path = EXPECTED / f"{case['name']}.json"
        if args.update:
            path.write_text(actual)
            print(f"wrote  {case['name']}")
            continue
        if not path.exists():
            print(f"MISSING {case['name']} (run with --update)")
            failed += 1
            continue
        expected = path.read_text()
        if actual == expected:
            print(f"ok     {case['name']}")
            continue
        failed += 1
        print(f"FAIL   {case['name']}")
        diff = difflib.unified_diff(
            expected.splitlines(), actual.splitlines(),
            "expected", "actual", lineterm="", n=2)
        for number, line in enumerate(diff):
            if number >= 40:
                print("       ...")
                break
            print("       " + line)

    if not args.update:
        print(f"{len(cases) - failed} passed, {failed} failed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
