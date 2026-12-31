#!/usr/bin/env python3
"""Random edits over a generated package: an incremental build equals a clean one.

Each seed makes a small package and applies a run of edits to it: a body, a signature, a type,
an alias, an impl, a declaration added, removed or moved, a renamed import, a blank line. After
every edit the package is built with the cache the previous builds left and without any, and the
two must agree on exit code, diagnostics and emitted C. The incremental build may store the modules
the edit wrote and nothing else.

  tools/random-edits.py [--first N] [--count N] [--steps N] [--budget SECONDS] [--jobs N]
  tools/random-edits.py --seed N [--steps N] [-v]    one seed, one line per step
  tools/random-edits.py --cases    the fixed cases of tests/random_edits/

A failure prints its seed, the edits up to it and the command that repeats it, and exits 1. The
package before and after the last edit is left in `before/` and `after/`: cut it down and keep it
as `tests/random_edits/<name>/` with the fix, where a new generator cannot change it. An
exhausted budget stops the run and says how many edits it compared.
"""
import argparse
import concurrent.futures as cf
import os
import random
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KAIC2 = os.environ.get("KAIC2", os.path.join(ROOT, "stage2", "kaic2"))
CASES = os.path.join(ROOT, "tests", "random_edits")


class Mod:
    """A module: the switches its text is written from. `order` is the declarations in place."""

    def __init__(self, i, rng, fns=(2, 4)):
        self.i = i
        self.deps = sorted(rng.sample(range(i), min(i, rng.randint(1, 2)))) if i else []
        self.alias = {d: None for d in self.deps}
        self.field = 0       # extra record fields
        self.ctor = 0        # extra constructors
        self.num = "Int"     # what the type alias stands for
        self.row = 0         # what the effect alias holds
        self.label = 0       # the impl's body
        self.impl = True
        self.show = True
        self.bound = 0       # the refinement's bound
        self.fns = {}
        self.order = ["rec", "sum", "alias", "row", "proto", "impl", "eff", "refine", "union",
                      "mk", "total", "say", "hush", "even", "odd", "ask", "pick", "narrow", "test"]
        self.next = 0
        self.gaps = {}
        for _ in range(rng.randint(*fns)):
            self.add(rng)

    def add(self, rng, at=None):
        name = f"f{self.i}_{self.next}"
        self.next += 1
        self.fns[name] = {"shape": rng.randrange(SHAPES), "k": rng.randint(1, 9), "extra": 0,
                          "dep": rng.choice(self.deps) if self.deps else None}
        self.order.insert(len(self.order) if at is None else at, name)
        return name


SHAPES = 11


def fn_text(p, m, name):
    i, f = m.i, m.fns[name]
    k, d = f["k"], f["dep"]
    params = "n: Int" + "".join(f", x{j}: Int" for j in range(f["extra"]))
    more = "".join(f" + x{j}" for j in range(f["extra"]))
    q = None
    if d is not None and d in m.deps:
        q = m.alias[d] or f"m{d}"
    far = "n"
    if q is not None:
        target = next(iter(p[d].fns), None)
        if target:
            far = f"{q}.{target}(" + ", ".join(["n"] + ["1"] * p[d].fns[target]["extra"]) + ")"
    rec = f"mk{i}(n)"
    body = [
        f"n * {k} + {far}",
        f"{rec}.a + {k}",
        f"foldl(map([1, 2, {k}], x => x + n), 0, (a, b) => a + b)",
        f"{{\n  match A{i}(n) {{\n    A{i}(v) -> v + {k}\n    _ -> {far}\n  }}\n}}",
        f'string_length("#{{n}}-#{{{rec}}}-{k}")',
        f"{{\n  let xs = [n, {k}] | (x => x * 2)\n  list.sum(xs |? (x => x > {k}))\n}}",
        f"{{\n  var t := n\n  t := t + {k}\n  t\n}}",
        f"hush{i}(n) + {k}",
        f"string_length(lab{i}({rec})) + {k}",
        (f"{q}.total{d}({q}.mk{d}(n)) + {k}" if q else f"total{i}({rec}) + {k}"),
        f"(if n > {k} {{ Some(n) }} else {{ None }}) ?? {far}",
    ][f["shape"]]
    return f"pub fn {name}({params}) : Num{i} =\n  {body}{more if '{' != body[0] else ''}".replace(
        f": Num{i}", ": Int")


def decl_text(p, m, d):
    i = m.i
    if d in m.fns:
        return fn_text(p, m, d)
    show = "#[derive(Show, Eq)]\n" if m.show else "#[derive(Show)]\n"
    if d == "rec":
        return f"{show}pub type Rec{i} = {{ a: Int, b: String" + "".join(
            f", e{j}: Int" for j in range(m.field)) + " }"
    if d == "sum":
        return f"pub type Sum{i} = A{i}(Int) | B{i}(String)" + "".join(
            f" | X{i}_{j}" for j in range(m.ctor))
    if d == "alias":
        return f"pub type Num{i} = {m.num}"
    if d == "row":
        return f"pub type Row{i} = " + ["Stdout", "Stdout + Stderr", "Console"][m.row]
    if d == "proto":
        return f"pub protocol Lab{i} {{ lab{i}(self: Self) : String }}"
    if d == "impl":
        if not m.impl:
            return ""
        return (f"impl Lab{i} for Rec{i} {{\n"
                f"  fn lab{i}(self: Rec{i}) : String = \"{m.label}#{{self.b}}\"\n}}")
    if d == "eff":
        return f"pub effect Ask{i} {{ ask{i}() : Int }}"
    if d == "refine":
        return f"pub type Pos{i} = Int where self > {m.bound}"
    if d == "union":
        return f"pub type Either{i} = Rec{i} | Sum{i}"
    if d == "mk":
        extra = "".join(f", e{j}: n" for j in range(m.field))
        return f"pub fn mk{i}(n: Int) : Rec{i} = Rec{i} {{ a: n, b: \"r\"{extra} }}"
    if d == "total":
        return f"pub fn total{i}(r: Rec{i}) : Num{i} = r.a"
    if d == "say":
        return f"pub fn say{i}(n: Int) : Unit / Row{i} = Stdout.print(\"#{{n + {m.label}}}\")"
    if d == "hush":
        return f"fn hush{i}(n: Int) : Int = {{\n  loud{i}(n)\n  n\n}}\nfn loud{i}(n: Int) = Stdout.print(\"loud\")" \
            if m.label % 2 else f"fn hush{i}(n: Int) : Int = n + {m.label}\n"
    if d == "even":
        return f"fn even{i}(n: Int) = if n == 0 {{ note{i}(n) }} else {{ odd{i}(n - 1) }}"
    if d == "odd":
        return (f"fn odd{i}(n: Int) = if n == 0 {{ () }} else {{ even{i}(n - 1) }}\n"
                f"fn note{i}(n: Int) = " + ("Stdout.print(\"z\")" if m.row else "()"))
    if d == "ask":
        return (f"fn asks{i}() : Int / Ask{i} = Ask{i}.ask{i}() + {m.label}\n"
                f"pub fn asked{i}(n: Int) : Int =\n"
                f"  handle {{ asks{i}() }} with Ask{i} {{ ask{i}(resume) -> resume(n) }}")
    if d == "pick":
        return (f"pub fn pick{i}(e: Either{i}) : Int = match e {{\n"
                f"  r : Rec{i} -> r.a\n  s : Sum{i} -> {m.label}\n}}")
    if d == "narrow":
        return f"pub fn narrow{i}(n: Int) : Int = match n {{\n  p : Pos{i} -> p\n  _ -> 0\n}}"
    if d == "test":
        return f"test \"m{i}\" {{ assert total{i}(mk{i}(1)) == 1 }}"
    raise KeyError(d)


def mod_text(p, m):
    head = [f"import m{d}" + (f" as {m.alias[d]}" if m.alias[d] else "") for d in m.deps]
    body = []
    for d in m.order:
        body.extend([""] * m.gaps.get(d, 0))
        body.append(decl_text(p, m, d))
    return "\n".join(head + body) + "\n"


def main_text(p):
    lines = [f"import m{m.i}" for m in p] + ["fn main() : Unit / Console = {"]
    for m in p:
        for f in m.fns:
            args = ", ".join(["2"] + ["1"] * m.fns[f]["extra"])
            lines.append(f"  Stdout.print(int_to_string(m{m.i}.{f}({args})))")
        lines.append(f"  m{m.i}.say{m.i}(m{m.i}.asked{m.i}(1) + m{m.i}.narrow{m.i}(3))")
        lines.append(f"  Stdout.print(int_to_string(m{m.i}.pick{m.i}(m{m.i}.mk{m.i}(4))))")
    return "\n".join(lines + ["}", ""])


# ---- edits: each changes the package and says what it did -------------------

def e_body(p, rng):
    m = rng.choice([m for m in p if m.fns] or p)
    if not m.fns:
        return None
    n = rng.choice(sorted(m.fns))
    m.fns[n]["k"] += 10
    return ("body", f"m{m.i}", n)


def e_shape(p, rng):
    m = rng.choice(p)
    if not m.fns:
        return None
    n = rng.choice(sorted(m.fns))
    m.fns[n]["shape"] = (m.fns[n]["shape"] + rng.randrange(1, SHAPES)) % SHAPES
    return ("body", f"m{m.i}", n)


def e_signature(p, rng):
    m = rng.choice(p)
    if not m.fns:
        return None
    n = rng.choice(sorted(m.fns))
    m.fns[n]["extra"] = (m.fns[n]["extra"] + 1) % 3
    return ("signature", f"m{m.i}", n)


def e_add(p, rng):
    m = rng.choice(p)
    return ("add", f"m{m.i}", m.add(rng, rng.randint(0, len(m.order))))


def e_drop(p, rng):
    m = rng.choice(p)
    if len(m.fns) < 2:
        return None
    n = rng.choice(sorted(m.fns))
    del m.fns[n]
    m.order.remove(n)
    return ("drop", f"m{m.i}", n)


def e_break(p, rng):
    """Takes away a declaration other modules read, or puts it back."""
    m = rng.choice(p)
    if "total" in m.order:
        m.order.remove("total")
        return ("break", f"m{m.i}", "total")
    m.order.append("total")
    return ("mend", f"m{m.i}", "total")


def e_move(p, rng):
    m = rng.choice(p)
    d = m.order.pop(rng.randrange(len(m.order)))
    m.order.insert(rng.randint(0, len(m.order)), d)
    return ("move", f"m{m.i}", d)


def e_gap(p, rng):
    m = rng.choice(p)
    d = rng.choice(m.order)
    m.gaps[d] = (m.gaps.get(d, 0) + 1) % 4
    return ("gap", f"m{m.i}", d)


def e_import(p, rng):
    m = rng.choice([m for m in p if m.deps])
    d = rng.choice(m.deps)
    m.alias[d] = None if m.alias[d] else f"q{d}"
    return ("import", f"m{m.i}", f"m{d}")


def switch(kind, field, values):
    def go(p, rng):
        m = rng.choice(p)
        old = getattr(m, field)
        setattr(m, field, rng.choice([v for v in values if v != old]))
        return (kind, f"m{m.i}", field)
    return go


EDITS = [e_body] * 5 + [e_shape] * 3 + [e_signature] * 2 + [e_add] * 2 + [e_drop, e_break, e_move] \
    + [e_gap] * 2 + [e_import] + [
        switch("type", "field", range(3)), switch("type", "ctor", range(3)),
        switch("type", "bound", range(3)), switch("alias", "num", ["Int", "String", "Real"]),
        switch("alias", "row", range(3)), switch("impl", "label", range(5)),
        switch("impl", "impl", [True, False]), switch("impl", "show", [True, False])]


# ---- builds -----------------------------------------------------------------

def edition():
    with open(os.path.join(ROOT, "EDITION")) as f:
        return f.read().strip()


def build(src, flags, threads):
    cmd = [KAIC2, "--edition", edition(), "--path", src, "--path", os.path.join(ROOT, "stdlib"),
           "--package-root", src, *flags, os.path.join(src, "main.kai")]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=300,
                       env=dict(os.environ, KAI_THREADS=str(threads)))
    return r.returncode, r.stderr, r.stdout


def write(src, p):
    texts = {f"m{m.i}.kai": mod_text(p, m) for m in p}
    texts["main.kai"] = main_text(p)
    for name, text in texts.items():
        with open(os.path.join(src, name), "w") as f:
            f.write(text)


# Packages wide enough for the typer to share their bodies among threads.
WIDE = False
# The threads of an incremental build; a clean one has a single thread.
THREADS = 8
# Builds by units, whose objects are compared instead of the C.
OBJECTS = False


def blobs(work):
    """The parsed modules in the cache of `work`, each with the time it was written."""
    cache = os.path.join(work, "cache")
    return {(n, os.stat(os.path.join(cache, n)).st_mtime_ns) for n in os.listdir(cache) if n.endswith(".kab")}


def sources(d):
    texts = {}
    for n in os.listdir(d) if os.path.isdir(d) else []:
        with open(os.path.join(d, n)) as f:
            texts[n] = f.read()
    return texts


def compare(src, before, work, flags):
    """Build `src` clean and over the cache in `work`; say what differs, or what was stored again."""
    held = blobs(work)
    base = ["--core-cache-dir", os.path.join(work, "core"), "--toolchain-id", "random-edits"]
    clean = build(src, flags + base, 1)
    inc = build(src, flags + base + ["--user-cache", "--user-cache-dir",
                                     os.path.join(work, "cache")], THREADS)
    for i, what in enumerate(("exit code", "diagnostics", "emitted C")):
        if clean[i] != inc[i]:
            for name, got in (("clean.out", clean[i]), ("incremental.out", inc[i])):
                with open(os.path.join(work, name), "w") as f:
                    f.write(str(got))
            return f"{what} differ", clean
    was = sources(before)
    wrote = [n for n, text in sources(src).items() if was.get(n) != text]
    stored = blobs(work) - held
    if len(stored) > len(wrote):
        return f"{len(stored)} modules stored, {len(wrote)} written ({', '.join(sorted(wrote))})", clean
    return None, clean


def linked(out):
    """The objects a build by units printed, by name."""
    objs = {}
    for path in out.split():
        with open(path, "rb") as f:
            objs[os.path.basename(path)] = f.read()
    return objs


def compare_objects(src, before, work, flags):
    """Build `src` by units over the store in `work` and over an empty one; say what differs."""
    store, empty = os.path.join(work, "units"), os.path.join(work, "empty")
    shutil.rmtree(empty, ignore_errors=True)
    os.makedirs(empty)
    os.makedirs(store, exist_ok=True)
    base = [*flags, "--emit=native", "--toolchain-id", "random-edits", "--native-obj-dir"]
    clean = build(src, base + [empty], 1)
    inc = build(src, base + [store], 1)
    for i, what in enumerate(("exit code", "diagnostics")):
        if clean[i] != inc[i]:
            return f"{what} differ: {clean[i]!r} clean, {inc[i]!r} from the store", clean
    if clean[0]:
        return None, clean
    want, got = linked(clean[2]), linked(inc[2])
    if want != got:
        same = [n for n in want if want[n] == got.get(n)]
        return f"{len(want) - len(same)} of {len(want)} objects differ", clean
    return None, clean


def workdir(tag):
    work = tempfile.mkdtemp(prefix=f"random-edits-{tag}.")
    for d in ("cache", "core"):
        os.makedirs(os.path.join(work, d))
    return work


def run_case(name):
    """A package before and after one edit, both built in one place over one cache."""
    case, work = os.path.join(CASES, name), workdir(name)
    src = os.path.join(work, "src")
    for step, was in (("before", "none"), ("after", "before")):
        shutil.rmtree(src, ignore_errors=True)
        shutil.copytree(os.path.join(case, step), src)
        why, clean = (compare_objects if OBJECTS else compare)(src, os.path.join(case, was), work, [])
        why = why or (clean[0] and "does not build:\n" + clean[1])
        if why:
            return name, f"{step}: {why}", [], work, 0
    shutil.rmtree(work, ignore_errors=True)
    return name, None, [], None, 1


def run_seed(seed, steps, verbose=False, deadline=None):
    rng = random.Random(seed)
    work = workdir(seed)
    src, before = os.path.join(work, "after"), os.path.join(work, "before")
    os.makedirs(src)
    log, done = [], 0
    try:
        if WIDE:
            p = [Mod(i, rng, (6, 10)) for i in range(rng.randint(12, 18))]
        else:
            p = [Mod(i, rng) for i in range(rng.randint(3, 5))]
        mode = ["--test"] if seed % 4 == 3 else []
        for step in range(steps + 1):
            if deadline and time.monotonic() > deadline:
                break
            edit = None
            while step and edit is None:
                edit = rng.choice(EDITS)(p, rng)
            log.append(" ".join(edit) if edit else "start")
            shutil.rmtree(before, ignore_errors=True)
            shutil.copytree(src, before)
            write(src, p)
            why, clean = (compare_objects if OBJECTS else compare)(src, before, work, mode)
            if verbose:
                state = "ok" if clean[0] == 0 else "rejected: " + clean[1].splitlines()[0]
                print(f"{step:3} {log[-1]:28} {state}")
            if why:
                return seed, why, log, work, step
            done = step
        shutil.rmtree(work, ignore_errors=True)
        return seed, None, log, None, done
    except subprocess.TimeoutExpired:
        return seed, "a build timed out", log, work, done


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--first", type=int, default=1)
    ap.add_argument("--count", type=int, default=8)
    ap.add_argument("--steps", type=int, default=12)
    ap.add_argument("--budget", type=float)
    ap.add_argument("--jobs", type=int, default=min(4, os.cpu_count() or 1))
    ap.add_argument("--seed", type=int)
    ap.add_argument("--cases", action="store_true")
    ap.add_argument("--wide", action="store_true", help="packages whose bodies are typed on several threads")
    ap.add_argument("--objects", action="store_true", help="compare the objects of builds by units; needs a native kaic2")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    global WIDE, OBJECTS
    WIDE, OBJECTS = a.wide, a.objects
    seeds = range(a.first, a.first + a.count) if a.seed is None else [a.seed]
    deadline = time.monotonic() + a.budget if a.budget else None
    todo = [(run_seed, s, a.steps, a.v, deadline) for s in seeds]
    if a.cases:
        names = sorted(d for d in os.listdir(CASES) if os.path.isdir(os.path.join(CASES, d)))
        todo = [(run_case, n) for n in names]
    failed = edits = 0
    with cf.ThreadPoolExecutor(a.jobs) as pool:
        for r in cf.as_completed([pool.submit(*t) for t in todo]):
            who, why, log, work, done = r.result()
            edits += done
            if why:
                failed += 1
                print(f"random-edits: FAIL {who}: {why}")
                for n, line in enumerate(log):
                    print(f"  {n:3} {line}")
                print(f"  kept in {work}")
                if log:
                    print(f"  repeat: tools/random-edits.py{' --wide' if WIDE else ''}{' --objects' if OBJECTS else ''} --seed {who} --steps {len(log) - 1} -v")
    print(f"random-edits: {len(todo)} runs, {edits} edits compared, {failed} failed")
    return 1 if failed or not edits else 0


if __name__ == "__main__":
    sys.exit(main())
