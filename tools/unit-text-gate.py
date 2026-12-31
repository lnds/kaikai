#!/usr/bin/env python3
"""A module's emitted C does not change when modules it never mentions are added,
renamed or reordered, when another module takes its functions as values or
drops the continuations of its effect, or when a module it calls rewrites the
body of a function too large to be pasted at the call.

A small package is emitted unit by unit (`--emit=c-modular`) as it is and next
to noise: modules that declare the same type, constructor, effect and function
names, handle and perform the same effects, rebuild their own values in place
and implement the same protocols. Every unit both programs hold must have the
same text, the root apart: it is the module that changed, and it carries the
program unit. So must a module whose own source is not the one edited.

What the compiler reports about a module, place included, does not change
either when a module it calls rewrites its bodies.

Usage: unit-text-gate.py <kaic2> [<kaic2 flag>...]
"""
import difflib
import os
import subprocess
import sys
import tempfile

SHAPES = """
#[derive(Show, Eq, Ord)]
pub type Color = Red | Green | Blue

#[derive(Show, Eq, Ord)]
pub type Point = { x: Int, y: Int, c: Color }

pub type Shape = Circle(Int) | Square(Int, Color) | Empty

pub type Tree = Leaf | Node(Color, Tree, Int, Tree)

pub effect Log { note(m: String) : Unit }

pub fn area(s: Shape) : Int = match s {
  Circle(r) -> 3 * r * r
  Square(n, Red) -> n * n
  Square(n, _) -> n * n + 1
  Empty -> 0
}

fn paint(t: Tree) : Tree = match t {
  Node(Red, l, k, r) -> Node(dark(k), l, k, r)
  Node(c, l, k, r) -> Node(c, paint(l), k, r)
  Leaf -> Leaf
}

fn dark(k: Int) : Color = if k > 3 { Green } else { Blue }

pub fn grow(n: Int) : Tree = if n == 0 { Leaf } else { paint(Node(Red, grow(n - 1), n, Leaf)) }

pub fn halvings(n: Int, seen: Int) : Int = if n < 2 { seen } else { halvings(n / 2, (seen * 31 + n * 7 - n / 3 + seen / 5 - n * n + seen * n) % 1009 + n % 3 + 1) }

pub fn above(xs: [Int], floor: Int) : [Int] = filter(xs, x => x > floor)

pub fn total(xs: [Int]) : Int {
  var sum := 0
  each(xs, x => { sum := sum + x })
  sum
}

pub fn logged(n: Int) : Int / Log {
  Log.note("n is #{n}")
  n + 1
}

pub fn tagged(s: String) : String / Log {
  let t = "#{s}!"
  Log.note(s)
  t
}

pub fn inverse(n: Int) : Int requires n > 0 = 1000 / n

pub fn checked(n: Int) : Result[Int, String] = if n > 3 { Ok(n) } else { Err("small") }

pub fn quiet(n: Int) : Int =
  handle { logged(n) + string_length(tagged("q")) } with Log { note(_m, resume) -> resume(()) }
"""

USER = """
import shapes

pub fn describe(s: shapes.Shape) : String = match s {
  Circle(r) -> "circle #{r}"
  Square(n, c) -> "square #{n} #{shade(c)}"
  Empty -> "nothing"
}

pub fn describe_color(c: shapes.Color) : String = shade(c)

fn shade(c: shapes.Color) : String = match c {
  Red -> "red"
  _ -> "other"
}

pub fn corner(n: Int) : shapes.Point = shapes.Point { x: n, y: 0 - n, c: Green }

pub fn sorted(ps: [shapes.Point]) : [shapes.Point] = sort(ps)

pub fn planted(n: Int) : shapes.Tree {
  let floor = shapes.total([n, shapes.halvings(n, 0)])
  shapes.grow(if floor > n { n } else { floor })
}
"""

# Bodies that lend, take, trap, capture and rebuild otherwise, behind the same
# signatures.
REWRITTEN = [
    ("  each(xs, x => { sum := sum + x })\n  sum\n", "  sum := foldl(xs, 1, (a, b) => a + b)\n  sum + list_length(xs)\n"),
    ("halvings(n / 2, (seen * 31", "halvings(n / 3, (seen * 37"),
    ("  Node(Red, l, k, r) -> Node(dark(k), l, k, r)", "  Node(Red, _, k, r) -> Node(dark(k / 2), r, k, Leaf)"),
    ("if n == 0 { Leaf } else { paint(Node(Red, grow(n - 1), n, Leaf)) }",
     "if above([n], 0) == [] { Leaf } else { paint(paint(Node(dark(n), Leaf, n, grow(n - 1)))) }"),
    ("= 1000 / n", "= if n > 9 { n } else { halvings(n, 1) }"),
    ("if n > 3 { Ok(n) } else { Err(\"small\") }", "Ok(total([n, area(Circle(n))]))"),
]

# One fault a program, so that no stage hides what a later one reports.
FAULTS = {
    "an argument of another type": 'pub fn run(_n: Int) : Int = shapes.total("abc")',
    "a result of another type": "pub fn run(n: Int) : String = shapes.halvings(n, 0)",
    "an effect it does not declare": "pub fn run(n: Int) : Int = shapes.logged(n)",
    "a constructor it does not match": "pub fn run(_n: Int) : Int = match shapes.Red {\n  Red -> 1\n}",
    "a contract it breaks": "pub fn run(_n: Int) : Int = shapes.inverse(0)",
    "a function its owner keeps": "pub fn run(n: Int) : shapes.Color = shapes.dark(n)",
    "a function its owner lacks": "pub fn run(n: Int) : Int = shapes.nothing(n)",
    "a protocol its type lacks": 'pub fn run(n: Int) : String = "#{shapes.grow(n)}"',
    "a result it discards": "pub fn run(n: Int) : Int {\n  shapes.checked(n)\n  n\n}",
}

FAULTY_MAIN = """
import faulty

fn main() : Unit / Stdout {
  let _r = faulty.run(1)
  print("done")
}
"""

NOISE = """
#[derive(Show, Eq, Ord)]
pub type Color = Blue | Red | Violet(Int)

#[derive(Show, Eq, Ord)]
pub type Point = { c: Color, x: Int }

pub type Shape = Empty | Square(Int) | Circle(Color)

pub type Tree = Node(Tree, Tree) | Leaf

pub effect Log {
  flush() : Unit
  note(n: Int) : Unit
}

pub fn flip(t: Tree) : Tree = match t {
  Node(l, r) -> Node(flip(r), flip(l))
  Leaf -> Leaf
}

fn bump() : Unit / State[Int] = State.set(State.get() + 1)

pub fn counted(n: Int) : Int =
  handle {
    bump()
    bump()
    State.get()
  } with State[Int](n) {
    get(resume) -> resume(state)
    set(v, resume) -> resume((), v)
  }

fn loud(n: Int) : Int / Stdout =
  handle {
    Log.note(n)
    Log.flush()
    Stdout.print("never")
    n
  } with Log {
    note(_n, resume) -> resume(())
    flush(resume) -> resume(())
  }

pub fn muted(n: Int) : Int =
  handle { loud(n) } with Stdout { print(_s, resume) -> resume(()) }

pub fn run(n: Int) : String {
  let _t = flip(Node(Leaf, Node(Leaf, Leaf)))
  let p = Point { c: Violet(n), x: n }
  "#{p} #{counted(n) + muted(n)}"
}
"""

DROPPER = """
import shapes

fn waits() : Unit / Spawn = ()

pub fn run(n: Int) : String =
  handle { shapes.tagged("#{n}") } with shapes.Log { note(m, _resume) -> m }
"""

TAKER = """
  let area = shapes.area
  let named = user.describe_color
  print("#{area(shapes.Empty)} #{named(shapes.Red)}")
"""

MAIN = """
%s

fn main() : Unit / Stdout {
  print(user.describe(shapes.Circle(shapes.quiet(2))))
  print("#{shapes.total(shapes.above([1, 2, 3], 1))} #{shapes.area(shapes.Empty)}")
  print("#{user.sorted([user.corner(2), user.corner(1)])}")
  let _t = shapes.grow(3)
  print(user.describe_color(shapes.Red))
  let _p = user.planted(2)
%s
}
"""

# The same noise reaches the core functions it needs in every program, so a
# core unit holds the same functions in all of them.
PROGRAMS = {
    "plain": (["zz_a", "shapes", "user"], ["zz_a"], ""),
    "unrelated modules are added": (["zz_a", "shapes", "user", "zz_b"], ["zz_a", "zz_b"], ""),
    "unrelated modules are reordered": (["aa_c", "zz_b", "user", "zz_a", "shapes"], ["zz_a", "zz_b", "aa_c"], ""),
    "its functions are taken as values": (["zz_a", "shapes", "user"], ["zz_a"], TAKER),
    "a module it calls rewrites its bodies": (["zz_a", "shapes", "user"], ["zz_a"], ""),
    "a module drops its effect's continuation": (["zz_a", "shapes", "user", "dropper"], ["zz_a", "dropper"], ""),
}
SUBJECT = ["shapes", "user"]
EDITED = "a module it calls rewrites its bodies"


def shapes_of(program):
    if program != EDITED:
        return SHAPES
    text = SHAPES
    for old, new in REWRITTEN:
        if old not in text:
            sys.exit(f"unit-text: `shapes` has no body to rewrite: {old}")
        text = text.replace(old, new)
    return text


def units(kaic2, src):
    r = subprocess.run([*kaic2, "--emit=c-modular", src], capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit(f"unit-text: the compiler failed on {src}:\n{r.stderr[:2000]}")
    out, name = {}, None
    for line in r.stdout.split("\n"):
        if line.startswith("//KAIFILE:"):
            name = line.rsplit("::", 1)[1]
            out[name] = []
        elif name:
            out[name].append(line)
    return out


def write_package(pkg, files):
    os.makedirs(pkg)
    for f, text in files.items():
        with open(os.path.join(pkg, f + ".kai"), "w") as h:
            h.write(text)
    return os.path.join(pkg, "main.kai")


def report(kaic2, d, pkg, fault, program):
    pkg = os.path.join(d, pkg)
    files = {"shapes": shapes_of(program), "faulty": f"import shapes\n\n{fault}\n", "main": FAULTY_MAIN}
    r = subprocess.run([*kaic2, "--check", write_package(pkg, files)], capture_output=True, text=True)
    return (r.stdout + r.stderr + f"exit {r.returncode}\n").replace(pkg, "")


def check_reports(kaic2, d):
    """How many of FAULTS are reported otherwise when `shapes` is rewritten."""
    bad = 0
    for i, (name, fault) in enumerate(FAULTS.items()):
        plain = report(kaic2, d, f"fault{i}_plain", fault, "plain")
        other = report(kaic2, d, f"fault{i}_edited", fault, EDITED)
        if "  --> " not in plain:
            sys.exit(f"unit-text: {name} is not reported:\n{plain}")
        if plain != other:
            bad += 1
            print(f"unit-text: the report of {name} changes when {EDITED}:")
            print("".join(difflib.unified_diff(plain.splitlines(True), other.splitlines(True), "plain", EDITED, n=0)))
    return bad


def main():
    kaic2 = [os.path.abspath(sys.argv[1]), *sys.argv[2:]]
    got = {}
    with tempfile.TemporaryDirectory() as d:
        for name, (imports, noise, extra) in PROGRAMS.items():
            pkg = os.path.join(d, name.replace(" ", "_"))
            files = {"shapes": shapes_of(name), "user": USER, **{n: DROPPER if n == "dropper" else NOISE for n in noise}}
            calls = "\n".join([*(f"  print({n}.run(1))" for n in noise), extra])
            files["main"] = MAIN % ("\n".join(f"import {i}" for i in imports), calls)
            got[name] = units(kaic2, write_package(pkg, files))
        bad = check_reports(kaic2, d)
    plain = got.pop("plain")
    mine = {f"{s}.c" for s in SUBJECT}
    if not mine <= plain.keys():
        sys.exit(f"unit-text: the program has no unit of its own for {sorted(mine - plain.keys())}")
    compared = 0
    for name, other in got.items():
        for f in sorted(plain.keys() & other.keys()):
            if "__program__" in f or "main" in f or (name == EDITED and "shapes" in f):
                continue
            compared += 1
            if plain[f] != other[f]:
                bad += 1
                print(f"unit-text: {f} changes when {name}:")
                for line in list(difflib.unified_diff(plain[f], other[f], "plain", name, lineterm="", n=0))[2:14]:
                    print("  " + line[:200])
    if bad:
        sys.exit(1)
    print(f"unit-text OK: {compared} units keep their text, {len(FAULTS)} faults their report")


main()
