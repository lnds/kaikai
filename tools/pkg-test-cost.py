#!/usr/bin/env python3
"""What `kai test` costs in a large package, held to what was asked of it.

Generates a package of 700 modules and 400 test files, 20 modules to a
directory, and holds two things:

  file   `kai test <file>` costs what the file reaches: its time here against
         its time in a package that holds its directory alone.
  only   `kai test --only` of a few blocks costs a small part of a whole run,
         each from an empty cache.

Every run is `--json --coverage`, whose listing spans the package, and its
records are counted: a run that reports other blocks than it was asked for fails.

  tools/pkg-test-cost.py [--dirs N] [--tests N] [--max-file X] [--max-only X] <tree>

A tree is a directory whose `bin/kai` runs on its own. The limits are ratios of
the CPU time of two runs on one machine, which other load on it hardly moves and
work that grows with the package does; the elapsed time is only printed.
"""
import argparse
import os
import resource
import shutil
import subprocess
import sys
import tempfile
import time

PER_DIR = 20
BASE = 5


def write(path, text):
    with open(path, "w") as f:
        f.write(text)


def base_module(i):
    below = f"import base.b{i - 1}\n\n" if i else ""
    prev = f"b{i - 1}.scale(n)" if i else "n"
    return (
        f"{below}#[derive(Eq, Show)]\npub type B{i} = {{ id: Int, name: String }}\n\n"
        f"pub fn mk(n: Int) : B{i} = B{i} {{ id: n, name: int_to_string(n) }}\n\n"
        f"pub fn scale(n: Int) : Int = {prev} + {i}\n"
    )


def module(d, m):
    n, b = f"d{d:02d}m{m:02d}", m % BASE
    below = f"d{d:02d}m{m // 2:02d}"
    imports = f"import base.b{b}\n" + (f"import d{d:02d}.{below}\n" if m else "")
    prev = f"{below}.total(xs)" if m else "0"
    return f"""{imports}
#[derive(Eq, Show)]
pub type R{n} = {{ a: Int, b: Int, c: String, of: B{b} }}

#[derive(Eq, Show)]
pub type S{n} = Leaf{n}(Int) | Node{n}(S{n}, S{n}) | Named{n}(String)

pub fn mk(n: Int) : R{n} = R{n} {{ a: n, b: n * 2, c: int_to_string(n), of: b{b}.mk(n) }}

fn depth(s: S{n}) : Int = match s {{
  Leaf{n}(_) -> 1
  Named{n}(_) -> 1
  Node{n}(l, r) -> {{
    let a = depth(l)
    let b = depth(r)
    if a > b {{ a + 1 }} else {{ b + 1 }}
  }}
}}

pub fn grow(n: Int) : S{n} =
  if n <= 0 {{ Leaf{n}(n) }} else {{ Node{n}(grow(n - 1), Named{n}("n#{{n}}")) }}

pub fn total(xs: [Int]) : Int {{
  let mine = xs | (x => mk(x).b + depth(grow(x % 4))) |> list.foldl(0, (acc, x) => acc + x)
  mine + b{b}.scale({prev})
}}
"""


def test_file(d, m):
    n = f"d{d:02d}m{m:02d}"
    return f"""import d{d:02d}.{n}

test "total grows" {{
  assert {n}.total([1, 2, 3]) > {n}.total([])
}}

test "round trip" {{
  assert {n}.mk({m}) == {n}.mk({m})
}}
"""


def generate(root, dirs, tests):
    os.makedirs(f"{root}/base")
    write(f"{root}/kai.toml", 'name = "synth"\nversion = "0.1.0"\n')
    for i in range(BASE):
        write(f"{root}/base/b{i}.kai", base_module(i))
    for d in range(dirs):
        os.makedirs(f"{root}/d{d:02d}")
        for m in range(PER_DIR):
            write(f"{root}/d{d:02d}/d{d:02d}m{m:02d}.kai", module(d, m))
        for m in range(tests * (d + 1) // dirs - tests * d // dirs):
            write(f"{root}/d{d:02d}/d{d:02d}m{m:02d}_test.kai", test_file(d, m))


def children_cpu():
    u = resource.getrusage(resource.RUSAGE_CHILDREN)
    return u.ru_utime + u.ru_stime


def run(kai, pkg, cache, want, *args):
    """The CPU and elapsed seconds of one `kai test`, which must report `want` passing blocks."""
    env = dict(os.environ, XDG_CACHE_HOME=cache)
    t, c = time.perf_counter(), children_cpu()
    r = subprocess.run(
        [kai, "test", "--json", "--coverage", *args],
        cwd=pkg,
        env=env,
        capture_output=True,
        text=True,
    )
    spent = (children_cpu() - c, time.perf_counter() - t)
    ran = sum(l.startswith('{"type":"test"') for l in r.stdout.splitlines())
    if r.returncode != 0 or ran != want:
        sys.exit(
            f"pkg-test-cost: kai test {' '.join(args)}: exit {r.returncode}, "
            f"{ran} blocks, want {want}\n{r.stderr[-2000:]}"
        )
    return spent


def one_file(kai, pkg, cache):
    """The cheapest of three files not built before, once the caches every build shares are warm."""
    run(kai, pkg, cache, 2, "d00/d00m04_test.kai")
    return min(run(kai, pkg, cache, 2, f"d00/d00m{m:02d}_test.kai") for m in (5, 6, 7))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dirs", type=int, default=35)
    ap.add_argument("--tests", type=int, default=400)
    ap.add_argument("--max-file", type=float, default=2.0)
    ap.add_argument("--max-only", type=float, default=0.25)
    ap.add_argument("tree")
    a = ap.parse_args()
    if a.dirs < 2 or not 8 * a.dirs <= a.tests <= PER_DIR * a.dirs:
        sys.exit("pkg-test-cost: needs 2 directories, each with 8 to 20 test files")
    kai = os.path.abspath(f"{a.tree}/bin/kai")
    if not os.access(kai, os.X_OK):
        sys.exit(f"pkg-test-cost: not executable: {kai}")

    work = tempfile.mkdtemp(prefix="pkg-test-cost.")
    try:
        big, small = f"{work}/big", f"{work}/small"
        generate(big, a.dirs, a.tests)
        generate(small, 1, a.tests // a.dirs)
        file_small = one_file(kai, small, f"{work}/c-small")
        file_big = one_file(kai, big, f"{work}/c-big")
        ids = [f"d{d:02d}/d{d:02d}m{m:02d}_test.kai:round trip" for d, m in ((0, 5), (0, 6), (1, 5))]
        only = run(kai, big, f"{work}/c-only", 3, *[x for i in ids for x in ("--only", i)], ".")
        whole = run(kai, big, f"{work}/c-whole", 2 * a.tests, ".")
        print(f"package: {a.dirs * PER_DIR + BASE} modules, {a.tests} test files")
        rows = [
            ("file", file_big, file_small, a.max_file, "in its directory alone"),
            ("only", only, whole, a.max_only, "for the whole run"),
        ]
        over = False
        for name, part, all_, limit, text in rows:
            ratio = part[0] / all_[0]
            over |= ratio > limit
            print(
                f"  {'FAIL' if ratio > limit else 'ok  '} {name}: {ratio:.2f} (limit {limit}): "
                f"{part[0]:.2f} s CPU, {all_[0]:.2f} s {text} (elapsed {part[1]:.2f} s, {all_[1]:.2f} s)"
            )
        return 1 if over else 0
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
