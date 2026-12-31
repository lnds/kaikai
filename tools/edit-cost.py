#!/usr/bin/env python3
"""What the incremental cache costs or saves on a build, held to never costing.

Generates packages of several sizes and builds each with `kai build` as it comes and with
`KAI_CACHE=0`, alternating, every side with its own caches: once from nothing, then after a new edit
to one function body each round, then unchanged. Prints the times and what each side left on disk.

  tools/edit-cost.py [--sizes small,medium,large] [--rounds N] [--backend B] [--fail-above PCT]
                     [--package DIR --edit FILE] <tree>...

A tree is a directory whose `bin/kai` runs on its own; with two, their sides alternate in the same
rounds. `--package` measures a copy of a real package instead: FILE, relative to it, gets a new
private function each round. Exit 1 when, after an edit, a tree's default build is slower than its
`KAI_CACHE=0` one by more than PCT percent both on the median and on the fastest round: load on the
machine lifts a median, but it cannot lower a minimum. The two sides differ most in how much of the
work is parallel, which the CPU time does not show, so the limit is on the elapsed time.
"""
import argparse
import os
import shutil
import statistics
import subprocess
import sys
import tempfile
import time

# Modules, and functions in each.
SIZES = {"small": (8, 12), "medium": (40, 40), "large": (100, 158)}


def function(i, k):
    """Six lines of body in one of four shapes; each calls the one before it."""
    prev = f"f{i}_{k - 1}(n - 1)" if k else (f"m{i - 1}.f{i - 1}_0(n - 1)" if i else "n")
    body = [
        f"  let xs = [n, {k}, {i}] | (x => x * 2 + {k})\n"
        f"  let kept = xs |? (x => x > {k})\n"
        f"  let total = list.foldl(kept, 0, (acc, x) => acc + x)",
        f"  let r = mk{i}(n)\n  let name = \"#{{r.name}}-{k}\"\n"
        f"  let total = r.id + string_length(name)",
        f"  let s = if n > {k} {{ Leaf{i}(n) }} else {{ Named{i}(\"x{k}\") }}\n"
        f"  let d = depth{i}(s)\n  let total = d * {k} + n",
        f"  let o = if n > {k} {{ Some(n) }} else {{ None }}\n"
        f"  let v = o ?? {k}\n  let total = v + {k}",
    ][k % 4]
    return f"pub fn f{i}_{k}(n: Int) : Int {{\n{body}\n  if n <= 0 {{ total }} else {{ total + {prev} }}\n}}\n"


def module(i, functions):
    head = f"import m{i - 1}\n\n" if i else ""
    return (
        f"{head}#[derive(Eq, Show)]\npub type R{i} = {{ id: Int, name: String }}\n\n"
        f"pub type S{i} = Leaf{i}(Int) | Named{i}(String)\n\n"
        f"pub fn mk{i}(n: Int) : R{i} = R{i} {{ id: n, name: int_to_string(n) }}\n\n"
        f"fn depth{i}(s: S{i}) : Int = match s {{\n  Leaf{i}(n) -> n\n"
        f"  Named{i}(t) -> string_length(t)\n}}\n\n"
        + "\n".join(function(i, k) for k in range(functions))
    )


def generate(root, modules, functions):
    os.makedirs(root)
    with open(f"{root}/kai.toml", "w") as f:
        f.write('name = "edits"\nversion = "0.1.0"\n')
    for i in range(modules):
        with open(f"{root}/m{i}.kai", "w") as f:
            f.write(module(i, functions))
    last = modules - 1
    with open(f"{root}/main.kai", "w") as f:
        f.write(f"import m{last}\n\nfn main() : Unit / Stdout = "
                f"Stdout.print(int_to_string(m{last}.f{last}_{functions - 1}(3)))\n")
    return f"m{modules // 2}.kai"


def lines(root):
    n = 0
    for d, _, fs in os.walk(root):
        n += sum(sum(1 for _ in open(f"{d}/{x}", errors="replace")) for x in fs if x.endswith(".kai"))
    return n


class Side:
    def __init__(self, work, tree, cached, backend):
        self.name = f"{os.path.basename(os.path.abspath(tree))[:12]} {'default' if cached else 'KAI_CACHE=0'}"
        self.kai = os.path.abspath(f"{tree}/bin/kai")
        if not os.access(self.kai, os.X_OK):
            sys.exit(f"edit-cost: not executable: {self.kai}")
        self.dir = tempfile.mkdtemp(prefix="side.", dir=work)
        self.pkg = f"{self.dir}/pkg"
        self.env = {k: v for k, v in os.environ.items() if k not in ("KAI_CACHE", "KAI_CACHE_MAX")}
        self.env.update(XDG_CACHE_HOME=f"{self.dir}/cache", KAI_BACKEND=backend,
                        KAI_PROFILE="optimized")
        if not cached:
            self.env["KAI_CACHE"] = "0"
        self.times = {"cold": [], "edit": [], "unchanged": []}

    def build(self, phase):
        t = time.perf_counter()
        r = subprocess.run([self.kai, "build", ".", "-o", "../out"], cwd=self.pkg, env=self.env,
                           capture_output=True, text=True)
        self.times[phase].append(time.perf_counter() - t)
        if r.returncode != 0:
            sys.exit(f"edit-cost: {self.name}: the build failed:\n{r.stderr[-2000:]}")

    def edit(self, target, n):
        with open(f"{self.pkg}/{target}", "a") as f:
            f.write(f"\nfn edit_cost_{n}(n: Int) : Int = n * {n} + 1\n")

    def edit_body(self, target, n):
        path = f"{self.pkg}/{target}"
        text = open(path).read()
        old = f"let total = v + {3 if n == 0 else 1000 + n - 1}\n"
        if old not in text:
            sys.exit(f"edit-cost: no body to edit in {target}")
        with open(path, "w") as f:
            f.write(text.replace(old, f"let total = v + {1000 + n}\n", 1))

    def disk(self):
        """Bytes of the shared cache."""
        return sum(os.lstat(f"{d}/{x}").st_size
                   for d, _, fs in os.walk(f"{self.dir}/cache/kai") for x in fs)


def measure(label, a, work, make):
    sides = [Side(work, t, c, a.backend) for t in a.trees for c in (True, False)]
    target = [make(s) for s in sides][0]
    edit = Side.edit if a.package else Side.edit_body
    print(f"{label}: {lines(sides[0].pkg)} lines")
    for s in sides:
        s.build("cold")
    for r in range(a.rounds):
        for s in sides if r % 2 == 0 else sides[::-1]:
            edit(s, target, r)
            s.build("edit")
    for r in range(3):
        for s in sides:
            s.build("unchanged")
    print(f"  {'side':<26}{'cold':>9}{'edit med':>10}{'edit min':>10}{'unchanged':>11}{'disk MB':>9}")
    for s in sides:
        e = s.times["edit"]
        print(f"  {s.name:<26}{s.times['cold'][0]:>8.2f}s{statistics.median(e):>9.2f}s{min(e):>9.2f}s"
              f"{min(s.times['unchanged']):>10.3f}s{s.disk() / 1e6:>9.1f}")
    over = []
    for on, off in zip(sides[::2], sides[1::2]):
        x, y = on.times["edit"], off.times["edit"]
        med = 100 * (statistics.median(x) / statistics.median(y) - 1)
        low = 100 * (min(x) / min(y) - 1)
        print(f"  {on.name}: after an edit {med:+.1f}% on the median, {low:+.1f}% on the fastest")
        if a.fail_above is not None and min(med, low) > a.fail_above:
            over.append(f"{label}: {on.name}: over the {a.fail_above}% limit")
    return over


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sizes", default="small,medium")
    ap.add_argument("--rounds", type=int, default=5)
    ap.add_argument("--backend", default="native")
    ap.add_argument("--fail-above", type=float)
    ap.add_argument("--package")
    ap.add_argument("--edit")
    ap.add_argument("trees", nargs="+")
    a = ap.parse_args()
    if bool(a.package) != bool(a.edit):
        ap.error("--package and --edit go together")
    work = tempfile.mkdtemp(prefix="edit-cost.")
    over = []
    try:
        if a.package:
            def copy(s):
                shutil.copytree(a.package, s.pkg, ignore=shutil.ignore_patterns("build", ".git", ".kai-cache"))
                return a.edit
            over += measure(os.path.basename(os.path.abspath(a.package)), a, work, copy)
        else:
            for size in a.sizes.split(","):
                sub = tempfile.mkdtemp(prefix=f"{size}.", dir=work)
                over += measure(size, a, sub, lambda s: generate(s.pkg, *SIZES[size]))
                shutil.rmtree(sub)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    for line in over:
        print(f"edit-cost: {line}", file=sys.stderr)
    return 1 if over else 0


if __name__ == "__main__":
    sys.exit(main())
