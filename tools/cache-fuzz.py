#!/usr/bin/env python3
"""Damage the compiler's cache records and require every compile to survive.

A truncated or bit-flipped record is a miss: the compile succeeds and emits the
same program. A record whose checksums were recomputed after the damage reaches
the decoder; there the compile may fail, but never by a signal.

usage: cache-fuzz.py <kaic2> <stdlib> <workdir>
"""

import os
import random
import shutil
import subprocess
import sys

HEADER = 92
SUM_AT = 76

LIB = """pub type Shape = Dot | Box(Int, Int) | Named(String, [Shape])

pub fn area(s: Shape): Int = match s {
  Dot -> 0
  Box(w, h) -> w * h
  Named(_, inner) -> total(inner)
}

pub fn total(ss: [Shape]): Int = match ss {
  [] -> 0
  [s, ...rest] -> area(s) + total(rest)
}

pub fn label(n: Int): String = "shape #{n}"
"""

MAIN = """import lib

fn main(): Unit / Stdout =
  Stdout.print(lib.label(lib.total([lib.Box(2, 3), lib.Named("n", [lib.Dot])])))
"""

class Project:
    """The program compiled over and over, with its two cache directories."""

    def __init__(self, kaic2, stdlib, work):
        self.kaic2, self.stdlib, self.work = kaic2, stdlib, work
        for name, text in (("lib.kai", LIB), ("main.kai", MAIN)):
            with open(os.path.join(work, name), "w") as f:
                f.write(text)
        self.core_dir = os.path.join(work, "core")
        self.user_dir = os.path.join(work, "user")
        os.makedirs(self.core_dir)
        os.makedirs(self.user_dir)

    def compile(self, compiler=None):
        argv = [compiler or self.kaic2, "--path", self.stdlib,
                "--core-cache-dir", self.core_dir, "--user-cache",
                "--user-cache-dir", self.user_dir, "main.kai"]
        r = subprocess.run(argv, cwd=self.work, capture_output=True, timeout=600)
        return r.returncode, r.stdout, r.stderr


def blobs(root):
    found = []
    for at, _, names in os.walk(root):
        found += [os.path.join(at, n) for n in names if n.endswith(".kab")]
    return sorted(found)


def contents(path):
    with open(path, "rb") as f:
        return f.read()


def fnv_hex(data):
    # the basis is the runtime's, not the published FNV one
    h = 1469598103934665603
    for b in data:
        h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    if h >= 1 << 63:
        h -= 1 << 64
    digits = ""
    for _ in range(16):
        digits = "0123456789abcdef"[h % 16] + digits
        # the compiler divides toward zero
        h = h // 16 if h >= 0 else -(-h // 16)
    return digits.encode()


def bodies_sum_at(blob):
    """Where an interface record keeps the checksum of its bodies."""
    for at in range(len(blob) - 16, HEADER, -1):
        field = blob[at:at + 16]
        if all(c in b"0123456789abcdef" for c in field) and fnv_hex(blob[at + 16:]) == field:
            return at
    return None


def reseal(blob, bodies_at):
    out = bytearray(blob)
    if bodies_at is not None and bodies_at + 16 <= len(out):
        out[bodies_at:bodies_at + 16] = fnv_hex(out[bodies_at + 16:])
    if len(out) >= HEADER + 4:
        front = int.from_bytes(out[HEADER:HEADER + 4], "little") + 4
        out[SUM_AT:HEADER] = fnv_hex(out[HEADER:HEADER + front])
    return bytes(out)


def truncated(blob, rng):
    return blob[:rng.randrange(len(blob))]


def flipped(blob, rng, lo=0):
    out = bytearray(blob)
    for _ in range(rng.choice((1, 1, 2, 8))):
        out[rng.randrange(lo, len(out))] ^= 1 << rng.randrange(8)
    return bytes(out)


def fail(message, stderr=b""):
    print("cache-fuzz FAIL: " + message)
    sys.stdout.write(stderr.decode("utf-8", "replace")[-2000:])
    sys.exit(1)


def cold_compile(project):
    rc, reference, err = project.compile()
    if rc != 0:
        fail("the cold compile failed", err)
    core, user = blobs(project.core_dir), blobs(project.user_dir)
    if not core or not user:
        fail("no records were written (core %d, user %d)" % (len(core), len(user)))
    return reference, core, user


def foreign_build_misses(project, reference):
    """Another build of the compiler shares the directory and reads none of it."""
    before = [len(blobs(d)) for d in (project.core_dir, project.user_dir)]
    other = os.path.join(project.work, "kaic2-other")
    shutil.copy(project.kaic2, other)
    rc, out, err = project.compile(other)
    if rc != 0 or out != reference:
        fail("a second compiler build failed over a shared cache", err)
    after = [len(blobs(d)) for d in (project.core_dir, project.user_dir)]
    if after != [2 * n for n in before]:
        fail("a second compiler build read the records of the first")


class Trials:
    def __init__(self, project, reference):
        self.project, self.reference = project, reference
        self.runs = 0

    def run(self, path, original, damaged, what, decoded):
        """Compile over `damaged` at `path`; `decoded` allows it to fail."""
        self.runs += 1
        with open(path, "wb") as f:
            f.write(damaged)
        rc, out, err = self.project.compile()
        with open(path, "wb") as f:
            f.write(original)
        name = os.path.basename(path)
        if rc < 0 or rc >= 128:
            fail("%s of %s killed the compiler (status %d)" % (what, name, rc), err)
        if not decoded and (rc != 0 or out != self.reference):
            fail("%s of %s was not a miss (status %d)" % (what, name, rc), err)


def damaged_records(trials, rng, path):
    original = contents(path)
    for at in (0, 1, HEADER - 1, HEADER, len(original) - 1):
        trials.run(path, original, original[:at], "truncation to %d" % at, False)
    for _ in range(5):
        trials.run(path, original, truncated(original, rng), "truncation", False)
        trials.run(path, original, flipped(original, rng), "bit flip", False)


def resealed_record(trials, rng, path):
    original = contents(path)
    bodies_at = bodies_sum_at(original)
    if bodies_at is None or reseal(original, bodies_at) != original:
        fail("the checksums of %s do not reproduce" % os.path.basename(path))
    for _ in range(12):
        cut = original[:rng.randrange(HEADER + 4, len(original))]
        trials.run(path, original, reseal(cut, bodies_at), "re-sealed truncation", True)
        trials.run(path, original, reseal(flipped(original, rng, HEADER), bodies_at),
                   "re-sealed bit flip", True)


def main():
    project = Project(*(os.path.abspath(a) for a in sys.argv[1:4]))
    reference, core, user = cold_compile(project)
    foreign_build_misses(project, reference)
    rng = random.Random(1)
    trials = Trials(project, reference)
    for path in (user[0], core[0]):
        damaged_records(trials, rng, path)
    # The records of the program's own files are small enough to re-seal here.
    small = [p for p in user if os.path.getsize(p) < 100000]
    if not small:
        fail("no record was small enough to re-seal")
    for path in small:
        resealed_record(trials, rng, path)
    print("cache-fuzz OK (%d damaged records, %d re-sealed)" % (trials.runs, len(small)))


main()
