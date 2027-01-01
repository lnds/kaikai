#!/usr/bin/env python3
"""A program behaves the same however many copies of its generic functions are made.

Every runnable fixture under examples/ is built with `--copies none`, `default`
and `all`, on the C backend, and the three must print the same and exit alike.
Where two builds emit the same C, one run stands for both. A fixture the
compiler rejects, or that a harness of its own must build, is left out.

  tools/copy-policies.py [options] <kaic2>

Options:
  --slice I/N   Only the fixtures whose place in the sorted list is I modulo N,
                besides those of examples/copies and examples/mono_growth.
  --jobs N      Fixtures at once (default: one per CPU).
"""
import argparse
import concurrent.futures
import hashlib
import os
import re
import subprocess
import sys
import tempfile
import threading

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
POLICIES = ("none", "default", "all")
ALWAYS = ("examples/copies/", "examples/mono_growth/")
SPECIAL_MARKS = ("# fixture: target", "# fixture: no-stdlib")
CC = os.environ.get("CC", "cc").split()
FLAGS = ["-O0", "-w", "-DKAI_SEPARATE_COMPILATION=1",
         "-I", os.path.join(ROOT, "stage2"), "-I", os.path.join(ROOT, "stage0")]
LOCK = threading.Lock()
OBJECTS = {}
EDITION = open(os.path.join(ROOT, "EDITION")).read().strip()


def runnable():
    """The programs some harness runs: those with a golden beside them, which is not read here."""
    for at, _, files in os.walk(os.path.join(ROOT, "examples")):
        for f in files:
            if f.endswith(".out.expected"):
                yield os.path.join(at, f[: -len(".out.expected")] + ".kai")


def fixtures(index, count):
    found = []
    for i, source in enumerate(sorted(runnable())):
        name = os.path.relpath(source, ROOT)
        if not os.path.exists(source) or os.path.exists(source[:-4] + ".env"):
            continue
        with open(source, errors="replace") as f:
            text = f.read()
        if any(mark in text for mark in SPECIAL_MARKS):
            continue
        if i % count == index or name.startswith(ALWAYS):
            found.append((name, "# fixture: test" in text))
    return found


def compiled(text):
    """The object of a unit's C text, made once: programs share the units they have in common."""
    with LOCK:
        done = OBJECTS.setdefault(text, threading.Lock())
    with done:
        obj = text[:-2] + ".o"
        if not os.path.exists(obj):
            subprocess.run([*CC, *FLAGS, "-c", text, "-o", obj], capture_output=True, timeout=300)
        return obj if os.path.exists(obj) else None


def outcome(kaic2, owner, work, name, is_test, policy):
    """The names of the units of one build, which tell its C, and its binary; None where it does not build."""
    source = os.path.join(ROOT, name)
    stem = os.path.join(work, hashlib.sha1(f"{name}:{policy}".encode()).hexdigest())
    cmd = [kaic2, "--copies", policy, "--emit=c-units", "--native-obj-dir", work, "--edition", EDITION,
           "--path", os.path.dirname(source), "--path", f"{ROOT}/stdlib"]
    built = subprocess.run(cmd + (["--test"] if is_test else []) + [source],
                           capture_output=True, text=True, timeout=300)
    if built.returncode:
        return None
    units = built.stdout.split()
    objects = [compiled(u) for u in units]
    if None in objects:
        return None
    linked = subprocess.run([*CC, *objects, owner, "-o", stem, "-lm", "-lpthread"],
                            capture_output=True, timeout=300)
    return None if linked.returncode else (tuple(units), stem)


# A benchmark prints how long it took, which no two runs repeat.
ELAPSED = re.compile(rb"elapsed: [0-9.]+s")


def behaviour(binary):
    try:
        ran = subprocess.run([binary], capture_output=True, timeout=120, stdin=subprocess.DEVNULL,
                             cwd=f"{ROOT}/stage2", env={**os.environ, "KAI_THREADS": "1"})
    except subprocess.TimeoutExpired:
        return "timeout", b""
    return ran.returncode, ELAPSED.sub(b"elapsed: <t>", ran.stdout)


def check(kaic2, owner, work, name, is_test):
    builds = {p: outcome(kaic2, owner, work, name, is_test, p) for p in POLICIES}
    if builds["default"] is None:
        broken = [p for p in POLICIES if builds[p] is not None]
        return f"{name}: builds with --copies {broken[0]} and not by default" if broken else ""
    seen = {}
    for p in POLICIES:
        if builds[p] is None:
            return f"{name}: builds by default and not with --copies {p}"
        code, binary = builds[p]
        if code not in seen:
            seen[code] = (p, behaviour(binary))
        os.remove(binary)
    (first, expected), *others = seen.values()
    for p, got in others:
        if got != expected:
            return f"{name}: --copies {p} gives {got}, --copies {first} gives {expected}"[:2000]
    return None


def main():
    args = argparse.ArgumentParser(usage=__doc__)
    args.add_argument("--slice", default="0/1")
    args.add_argument("--jobs", type=int, default=os.cpu_count())
    args.add_argument("kaic2")
    o = args.parse_args()
    index, count = map(int, o.slice.split("/"))
    todo = fixtures(index, count)
    with tempfile.TemporaryDirectory() as work:
        owner = os.path.join(work, "owner.o")
        subprocess.run([*CC, *FLAGS, "-DKAI_RUNTIME_OWNER=1", "-c", f"{ROOT}/stage0/runtime_llvm.c",
                        "-o", owner], check=True)
        with concurrent.futures.ThreadPoolExecutor(o.jobs) as pool:
            results = list(pool.map(lambda f: check(os.path.abspath(o.kaic2), owner, work, *f), todo))
    failures = [r for r in results if r]
    ran = sum(r is None for r in results) + len(failures)
    for f in failures:
        print(f"copy-policies FAIL {f}")
    if ran == 0:
        sys.exit("copy-policies FAIL no fixture ran")
    print(f"copy-policies: {ran} programs under {len(POLICIES)} policies, {len(failures)} differ")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
