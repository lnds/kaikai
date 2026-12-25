#!/usr/bin/env python3
"""Guard against a status that is read after `set -e` already ended the shell.

Under `set -e`, `cmd; rc=$?` never reaches the assignment when `cmd` fails: the
diagnostic and the clean-up that follow are dead code. The form that works is
`rc=0; cmd || rc=$?`. Two places are read:

  - every Makefile recipe that sets `-e`: any `name=$$?` not behind `||`;
  - every shell script that sets `-e`: a `name=$?` right after an assignment
    from a command substitution, `out="$(cmd)"`, not behind `||`.

Usage: audit-lost-status.py [<root>]
"""
import os
import re
import subprocess
import sys

MAKEFILE_READ = re.compile(r"(?:^|[;\s])\w+=\$\$\?")
GUARDED = re.compile(r"\|\|\s*(?:\{\s*)?\w+=\$?\$\?")
SCRIPT_READ = re.compile(r"(?:^|;)\s*\w+=\$\?")
CAPTURE = re.compile(r'^\s*\w+="?\$\(.*\)"?\s*;?\s*$')


def recipes(lines):
    """(first line number, lines) of each recipe command, continuations joined."""
    i = 0
    while i < len(lines):
        if not lines[i].startswith("\t"):
            i += 1
            continue
        j = i
        while lines[j].endswith("\\") and j + 1 < len(lines):
            j += 1
        yield i + 1, lines[i:j + 1]
        i = j + 1


def makefile_hits(lines):
    for start, body in recipes(lines):
        if "set -e" not in "\n".join(body):
            continue
        for k, line in enumerate(body):
            if MAKEFILE_READ.search(line) and not GUARDED.search(line):
                yield start + k


def script_hits(lines):
    errexit = False
    prev = ""
    for n, line in enumerate(lines, 1):
        if re.match(r"\s*set \+\w*e", line):
            errexit = False
        elif re.match(r"\s*set -\w*e", line):
            errexit = True
        m = SCRIPT_READ.search(line)
        if errexit and m and not line.lstrip().startswith("#"):
            before = line[:m.start()] or prev
            if CAPTURE.match(before) and not GUARDED.search(line):
                yield n
        prev = line


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    listed = subprocess.check_output(["git", "-C", root, "ls-files", "--cached", "--others", "--exclude-standard"], text=True)
    bad = 0
    for f in sorted(listed.split("\n")):
        find = makefile_hits if os.path.basename(f) == "Makefile" else script_hits if f.endswith(".sh") else None
        path = os.path.join(root, f)
        if find is None or not os.path.isfile(path):
            continue
        with open(path, errors="replace") as src:
            for n in find(src.read().split("\n")):
                print(f"audit-lost-status FAIL: {f}:{n}: under `set -e` this status is never read; write `rc=0; cmd || rc=$?`")
                bad += 1
    if bad:
        sys.exit(1)
    print("audit-lost-status OK")


if __name__ == "__main__":
    main()
