#!/usr/bin/env python3
"""After any edit, a build that keeps its units is the build that keeps none.

A package of generated modules takes a series of random edits. After each one
the program is compiled over the store the edits share and over an empty one:
the units, the messages and the exit code must be the same, and a second
compile over the shared store must make no unit again and read the sources
once.

  tools/unit-edit-gate.py [--edits N] [--seed N] [--modules N] <kaic2> [flag...]
"""
import argparse
import os
import random
import re
import shutil
import subprocess
import sys
import tempfile

# `lazy` needs the module of `Seq`, and a use of its import keeps the module
# free of warnings, so that it is not read whole in every build.
HEAD = """import m{prev}
import seq as sq

pub type Shape{i} = Dot{i} | Box{i}(Int, Int)

pub type Pt{i} = {{ x: Int, y: Int }}

pub fn ones{i}() : [Int] = sq.to_list(sq.take(sq.from(1), 2))

"""


class Module:
    """One module as its parts, each with the forms an edit picks from."""

    def __init__(self, i):
        self.i = i
        self.pick = {k: 0 for k in PARTS}

    def text(self):
        i, p = self.i, self.i - 1
        head = HEAD.format(i=i, prev=p) if p >= 0 else HEAD.format(i=i, prev=p).split("\n", 1)[1]
        body = "".join(PARTS[k][self.pick[k]] for k in PARTS)
        call = f"m{p}.total{p}(n)" if p >= 0 else "n"
        return head + re.sub(r"@(\w)", lambda m: {"i": str(i), "p": call, "q": str(max(p, 0))}[m.group(1)], body)


# A module with one function, which only a function nothing calls names: a build
# over a compiled caller reads none of it, and must still link its unit.
UNREACHED = """pub fn refuse(why: String) : Result[Int, Int] / Stderr {
  Stderr.eprint("no: #{why}")
  Err(2)
}
"""
# The caller warns of nothing, so it is not read whole in every build.
CALLER = """import gen

pub fn none() : Result[Int, Int] / Stderr = gen.refuse("no")
pub fn one() : Int = 1
"""

PARTS = {
    "space": ["", "\n", "# a line\n\n"],
    "const": ["pub const STEP@i : Int = 3\n", "pub const STEP@i : Int = 4\n", "pub const STEP@i : Int = 2 + 5\n"],
    "leaf": ["pub fn leaf@i(n: Int) : Int = n + STEP@i\n", "pub fn leaf@i(n: Int) : Int = n * 2 + STEP@i\n",
             "pub fn leaf@i(n: Int) : Int = {\n  let a = n + 1\n  a * a\n}\n"],
    "generic": ["pub fn pick@i[t](xs: [t], d: t) : t = match xs {\n  [] -> d\n  [x, ..._] -> x\n}\n",
                "pub fn pick@i[t](xs: [t], d: t) : t = match list_reverse(xs) {\n  [] -> d\n  [x, ..._] -> x\n}\n"],
    "taker": ["pub fn twice@i(f: (Int) -> Int, n: Int) : Int = f(f(n))\n",
              "pub fn twice@i(f: (Int) -> Int, n: Int) : Int = f(n) + f(n)\n",
              "pub fn twice@i(f: (Int) -> Int, n: Int) : Int = f(n)\n"],
    "private": ["fn hidden@i(n: Int) : Int = n - 1\n", "fn hidden@i(n: Int) : Int = if n <= 0 { 0 } else { hidden@i(n - 1) + 1 }\n"],
    "impl": ["", "impl Show for Shape@i {\n  fn show(s: Shape@i) : String = match s {\n    Dot@i -> \"dot\"\n    Box@i(a, b) -> \"box #{a} #{b}\"\n  }\n}\n",
             "impl Show for Shape@i {\n  fn show(s: Shape@i) : String = \"shape\"\n}\n"],
    "eq": ["", "impl Eq for Pt@i {\n  fn eq(a: Pt@i, b: Pt@i) : Bool = a.x == b.x\n}\n"],
    "same": ["pub fn same@i(a: Pt@i, b: Pt@i) : Bool = a == b\n"],
    "clash": ["", "pub fn helper(n: Int) : Int = n + @i\n", "fn list_reverse(n: Int) : Int = n\n",
              "fn foldr(n: Int) : Int = n + 1\n"],
    # Forms whose calls the compiler writes: no text names what they reach.
    "forms": ["", "pub fn lazy@i(n: Int) : Int = match lazy [n..] {\n  [a, ..._] -> a\n  [] -> 0\n}\n",
              "pub fn even@i(n: Int) : Bool = n % 2 == 0\n\npub fn held@i(n: Int) : Int = {\n  var x: Int where even@i(self) := n * 2\n  x\n}\n"],
    "warn": ["", "fn unused@i(n: Int) : Int = n\n"],
    # Types and constants a build over a clean module may leave out.
    "idle": ["", "pub type Idle@i = Rest@i | Wake@i(Int)\n", "pub type Idle@i = { at@i: Int }\n",
             "pub const IDLE@i : Int = @i + 1\n", "#[derive(Eq, Show)]\npub type Idle@i = Rest@i | Wake@i(Int)\n"],
    "inner": ["", "pub type In@i = In@i(Int) | Out@i\n\npub fn peek@i(n: Int) : Int = match In@i(n) {\n  In@i(a) -> a\n  Out@i -> 0\n}\n",
              "pub type Cell@i = { v@i: Int }\n\npub fn peek@i(n: Int) : Int = {\n  let c = Cell@i { v@i: n }\n  c.v@i\n}\n"],
    "union": ["", "pub type Lw@i = Lo@i | Hi@i\npub type Rw@i = Ri@i | Le@i\npub type Sum@i = Lw@i | Rw@i\n",
              "pub type Lw@i = Lo@i | Hi@i(Int)\npub type Rw@i = Ri@i | Ku@i\npub type Sum@i = Lw@i | Rw@i\n\npub fn made@i(n: Int) : Sum@i = Hi@i(n)\n"],
    # Names whose reach depends on what a file sees: a homonym of every module
    # that may not be imported, a module spelled as a qualifier, and a pipe.
    "homonym": ["", "pub type Same = Same(Int) | Alone\n\npub fn shared(n: Int) : Int = n + @i\n",
                "pub fn shared(n: Int) : Int = n * 2\n\npub fn near@i(n: Int) : Int = shared(n)\n"],
    "qualified": ["", "pub fn qual@i(n: Int) : Int = m0.leaf0(n)\n", "pub fn qual@i(n: Int) : Int = m0.STEP0 + n\n"],
    "piped": ["", "pub fn piped@i() : [Int] = ones@i() | (k) => k + STEP@i\n"],
    "total": ["pub fn total@i(n: Int) : Int = @p + leaf@i(n) + twice@i((k) => k + hidden@i(n), n) + pick@i([n, 2], 0)\n",
              "pub fn total@i(n: Int) : Int = {\n  let up = @p\n  if same@i(Pt@i { x: n, y: 1 }, Pt@i { x: n, y: 2 }) { up + 1 } else { up + twice@i(leaf@i, n) }\n}\n",
              "pub fn total@i(n: Int) : Int = @p + pick@i(map([n, 3], leaf@i), hidden@i(n))\n"],
    # Local functions: a loop, one read as a value and one in a generic.
    "local": ["", "pub fn loc@i(n: Int) : Int = {\n  fn go(k: Int) : Int = if k <= 0 { n } else { go(k - 1) }\n  go(3)\n}\n",
              "pub fn loc@i(n: Int) : Int = {\n  fn add(k: Int) : Int = k + n\n  list.length(map([n, 2], add))\n}\n",
              "pub fn loc@i[t](xs: [t], d: t) : t = {\n  fn go(r: [t]) : t = match r {\n    [] -> d\n    [_, ...tl] -> go(tl)\n  }\n  go(xs)\n}\n\npub fn use@i() : Int = loc@i([1], 2)\n"],
    "fault": ["", "pub fn wrong@i() : Int = \"text\"\n", "pub fn lost@i() : Int = nowher@i(1)\n",
              "pub fn far@i() : Int = STEP0\n", "pub fn far@i(n: Int) : Int = shared(n)\n"],
}


def main_text(last, others):
    imports = "".join(f"import m{i}\n" for i in sorted({last, *others}))
    lines = "".join(f'  print("#{{m{i}.total{i}({i + 2})}}")\n' for i in sorted({last, *others}))
    return f'import caller\n{imports}\nfn main() : Unit / Console = {{\n  print("#{{caller.one()}}")\n{lines}}}\n'


class Package:
    def __init__(self, root, count, rng):
        self.root, self.rng = root, rng
        self.mods = [Module(i) for i in range(count)]
        self.others = [0]
        self.write()

    def write(self):
        put(os.path.join(self.root, "gen.kai"), UNREACHED)
        put(os.path.join(self.root, "caller.kai"), CALLER)
        for m in self.mods:
            put(os.path.join(self.root, f"m{m.i}.kai"), m.text())
        put(os.path.join(self.root, "main.kai"), main_text(len(self.mods) - 1, self.others))

    def edit(self):
        """Changes one part, mends a fault first, and says what it did."""
        broken = [m for m in self.mods if m.pick["fault"]]
        if broken:
            broken[0].pick["fault"] = 0
            said = f"m{broken[0].i}: mended"
        elif self.rng.random() < 0.1:
            self.others = self.rng.sample(range(len(self.mods)), 2)
            said = f"main: calls {self.others}"
        else:
            m = self.rng.choice(self.mods)
            keys = [k for k in PARTS if len(PARTS[k]) > 1 and k != "fault"]
            # Most programs must compile.
            k = "fault" if self.rng.random() < 0.15 else self.rng.choice(keys)
            m.pick[k] = self.rng.choice([n for n in range(len(PARTS[k])) if n != m.pick[k]])
            said = f"m{m.i}: {k} {m.pick[k]}"
        self.write()
        return said


def put(path, text):
    if not os.path.exists(path) or open(path).read() != text:
        with open(path, "w") as f:
            f.write(text)


def compile_in(kaic2, store, root, env=None):
    os.makedirs(store, exist_ok=True)
    cmd = [*kaic2, "--emit=c-units", "--native-obj-dir", store, "--core-cache-dir", store, "--toolchain-id", "gate",
           os.path.join(root, "main.kai")]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=300, env=env)
    units = [os.path.basename(u) for u in r.stdout.split()]
    texts = {u: open(os.path.join(store, u)).read() for u in units}
    lines = r.stderr.splitlines(keepends=True)
    reads = sum(line.startswith("pass-clock open ") for line in lines)
    said = "".join(line for line in lines if not line.startswith("pass-clock "))
    return r.returncode, units, texts, said, reads


def differs(kept, clean):
    if kept[0] != clean[0]:
        return f"it exits {kept[0]} and not {clean[0]}\n{kept[3]}\n--- clean\n{clean[3]}"
    if kept[1] != clean[1]:
        return f"its units are {kept[1]} and not {clean[1]}"
    changed = [u for u in kept[1] if kept[2][u] != clean[2][u]]
    if changed:
        return f"the text of {changed} is not the one of a clean build"
    if kept[3] != clean[3]:
        return f"it says\n{kept[3]}\n--- and a clean build\n{clean[3]}"
    return ""


def main():
    a = argparse.ArgumentParser(usage=__doc__)
    a.add_argument("--edits", type=int, default=40)
    a.add_argument("--seed", type=int, default=1)
    a.add_argument("--modules", type=int, default=6)
    a.add_argument("kaic2")
    a.add_argument("flags", nargs=argparse.REMAINDER)
    o = a.parse_args()
    kaic2 = [os.path.abspath(o.kaic2), *o.flags]
    rng = random.Random(o.seed)
    built = 0
    with tempfile.TemporaryDirectory() as d:
        root = os.path.join(d, "pkg")
        os.makedirs(root)
        pkg = Package(root, o.modules, rng)
        said = "nothing"
        store = os.path.join(d, "store")
        for n in range(o.edits + 1):
            kept = compile_in(kaic2, store, root)
            clean_store = os.path.join(d, "clean")
            shutil.rmtree(clean_store, ignore_errors=True)
            clean = compile_in(kaic2, clean_store, root)
            why = differs(kept, clean)
            if not why and kept[0] == 0:
                built += 1
                before = set(os.listdir(store))
                again = compile_in(kaic2, store, root, {**os.environ, "KAI_PASS_CLOCK": "1"})
                why = differs(again, clean)
                if not why and again[4] != 1:
                    why = f"a compile that follows one of the same program reads its sources {again[4]} times"
                made = {f for f in set(os.listdir(store)) - before if f.endswith(".c")}
                if made:
                    why = f"a compile that follows one of the same program makes {sorted(made)}"
            if why:
                sys.exit(f"unit-edit FAIL (seed {o.seed}, edit {n}, {said}): {why}")
            said = pkg.edit()
    if built < o.edits // 2:
        sys.exit(f"unit-edit FAIL: only {built} of {o.edits} programs compiled")
    print(f"unit-edit OK: {o.edits} edits (seed {o.seed}), {built} programs compiled as from an empty store")


if __name__ == "__main__":
    main()
