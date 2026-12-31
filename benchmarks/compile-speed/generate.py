#!/usr/bin/env python3
"""generate.py <out dir> <target lines>

Writes the same multi-module program in kaikai, Rust and Go under
<out>/{kaikai,rust,go}. <target lines> counts kaikai lines; 0 is hello world.
All three print the same number."""
import os, random, sys

MOD = 1000003
PER_GROUP = 25


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write(text)


class Module:
    def __init__(self, i, rng):
        self.i = i
        self.group = i // PER_GROUP
        self.deps = []
        if i:
            near = range(max(0, i - 40), i)
            self.deps = rng.sample(near, min(len(near), rng.randint(1, 3)))
            hub = rng.randrange(max(1, i // 20))
            if rng.random() < 0.5 and hub not in self.deps:
                self.deps.append(hub)
            self.deps.sort()
        kinds = ["pipe", "match", "record", "string", "generic", "loop"]
        rng.shuffle(kinds)
        self.units = []
        for n, kind in enumerate(kinds + rng.sample(kinds, 4)):
            self.units.append((kind, n, self.consts(rng)))
        for n, d in enumerate(self.deps):
            self.units.append(("cross", len(kinds) + 4 + n, self.consts(rng) + (d,)))

    @staticmethod
    def consts(rng):
        return (rng.randint(3, 97), rng.randint(2, 11), rng.randint(5, 24))


# ---------------------------------------------------------------- kaikai

def kai_base():
    return '''pub type Box[a] = { value: a, count: Int }

pub fn mix(a: Int, b: Int) : Int = (a * 31 + b) %% %d

pub fn banner() : String = {
  let name = "edit-0"
  name
}

pub fn range_to(lo: Int, hi: Int) : [Int] = range_down(lo, hi - 1, [])

fn range_down(lo: Int, x: Int, acc: [Int]) : [Int] =
  if x < lo { acc } else { range_down(lo, x - 1, [x, ...acc]) }

pub fn boxed[a](v: a, n: Int) : Box[a] = Box { value: v, count: n }

pub fn pick[a](xs: [a], n: Int, fallback: a) : a = match xs {
  [] -> fallback
  [x, ...rest] -> if n <= 0 { x } else { pick(rest, n - 1, fallback) }
}

pub fn apply_n[a](x: a, n: Int, f: (a) -> a) : a =
  if n <= 0 { x } else { apply_n(f(x), n - 1, f) }
''' % MOD


def kai_unit(m, kind, n, c):
    i, f = m.i, "%s_%d_%d" % (kind, m.i, n)
    a, b, k = c[0], c[1], c[2]
    if kind == "pipe":
        return f'''fn {f}(seed: Int) : Int = {{
  let shift = seed % {a}
  let xs = range_to(0, {k})
  let ys = map(xs, (x) => (x * {a} + shift) % {MOD})
  let zs = filter(ys, (y) => y % {b} != 0)
  foldl(zs, shift, (acc, z) => mix(acc, z))
}}
'''
    if kind == "match":
        return f'''fn {f}(seed: Int) : Int = {{
  let rows = make_{i}(seed % {a}, {k})
  let last = foldl(rows, Idle{i}, (s, r) => step_{i}(s, r))
  match last {{
    Idle{i} -> {a}
    Busy{i}(load) -> mix(load, {b})
    Done{i}(why, at) -> mix(at, string_length(why))
  }}
}}
'''
    if kind == "record":
        return f'''fn {f}(seed: Int) : Int = {{
  let rows = make_{i}(seed % {a}, {k})
  let bumped = map(rows, (r) => Rec{i} {{ ...r, score: (r.score * {b} + r.key) % {MOD} }})
  let high = filter(bumped, (r) => r.score % {b} != 1)
  mix(total_{i}(high), total_{i}(rows))
}}
'''
    if kind == "string":
        return f'''fn {f}(seed: Int) : Int = {{
  let words = map(range_to(0, {k}), (x) => "w#{{x * {a} + seed}}")
  let line = join(words, ",")
  let parts = split(line, ",")
  let joined = join(parts, "{'-' * b}")
  let size = foldl(parts, 0, (acc, p) => acc + string_length(p))
  mix(size, string_length(joined))
}}
'''
    if kind == "generic":
        return f'''fn {f}(seed: Int) : Int = {{
  let nums = keep_{i}(range_to(0, {k}), (x) => x % {b} == 0)
  let names = keep_{i}(map(nums, (x) => "n#{{x + seed % {a}}}"), (s) => string_length(s) > 1)
  let one = boxed(pick(nums, {b}, {a}), list_length(nums))
  let two = boxed(pick(names, 1, "none"), list_length(names))
  let grown = apply_n(seed % {a}, {k}, (x) => (x * {b} + one.value) % {MOD})
  mix(mix(grown, one.count), string_length(two.value) + two.count)
}}
'''
    if kind == "loop":
        return f'''fn {f}_go(n: Int, acc: Int) : Int = {{
  if n <= 0 {{
    acc
  }} else if n % {b} == 0 {{
    {f}_go(n - 1, (acc + n * {a}) % {MOD})
  }} else if acc % 2 == 0 {{
    {f}_go(n - 1, (acc / 2 + {k}) % {MOD})
  }} else {{
    {f}_go(n - 1, (acc * 3 + 1) % {MOD})
  }}
}}

fn {f}(seed: Int) : Int = {f}_go({k * 4}, seed % {MOD})
'''
    d = c[3]
    return f'''fn {f}(seed: Int) : Int = {{
  let rows = make_{d}(seed % {a}, {b})
  let codes = map(rows, (r) => code_{d}(step_{d}(Idle{d}, r)))
  let sum = foldl(codes, total_{d}(rows), (acc, x) => mix(acc, x))
  match rows {{
    [] -> sum
    [first, ...] -> mix(sum, first.score + string_length(first.label))
  }}
}}
'''


def kai_module(m):
    i = m.i
    out = ["import base.{Box, mix, banner, range_to, boxed, pick, apply_n}",
           "import core.string.{join, split}"]
    out += ["import g%d.m%d" % (d // PER_GROUP, d) for d in m.deps]
    out.append(f'''
pub type Rec{i} = {{ key: Int, label: String, score: Int }}

pub type State{i} = Idle{i} | Busy{i}(Int) | Done{i}(String, Int)

fn tag_{i}() : String = {{
  let name = "edit-0"
  name
}}

pub fn make_{i}(seed: Int, n: Int) : [Rec{i}] = build_{i}(seed, n - 1, [])

fn build_{i}(seed: Int, x: Int, acc: [Rec{i}]) : [Rec{i}] = {{
  if x < 0 {{
    acc
  }} else {{
    let row = Rec{i} {{ key: x, label: "item-#{{seed + x}}", score: (seed * 7 + x * {i % 89 + 3}) % {MOD} }}
    build_{i}(seed, x - 1, [row, ...acc])
  }}
}}

pub fn total_{i}(rows: [Rec{i}]) : Int =
  foldl(rows, 0, (acc, r) => mix(acc, r.score + r.key))

pub fn step_{i}(s: State{i}, r: Rec{i}) : State{i} = match s {{
  Idle{i} -> Busy{i}(r.score)
  Busy{i}(load) ->
    if load % 3 == 0 {{ Done{i}(r.label, load) }} else {{ Busy{i}(mix(load, r.score)) }}
  Done{i}(why, at) ->
    if r.key % 5 == 0 {{ Idle{i} }} else {{ Done{i}(why, mix(at, r.key)) }}
}}

pub fn code_{i}(s: State{i}) : Int = match s {{
  Idle{i} -> 1
  Busy{i}(load) -> load
  Done{i}(why, at) -> mix(at, string_length(why))
}}

fn keep_{i}[a](xs: [a], p: (a) -> Bool) : [a] = match xs {{
  [] -> []
  [x, ...rest] ->
    if p(x) {{ [x, ...keep_{i}(rest, p)] }} else {{ keep_{i}(rest, p) }}
}}
''')
    for kind, n, c in m.units:
        out.append(kai_unit(m, kind, n, c))
    calls = ["  let v0 = mix(seed, string_length(tag_%d()) + string_length(banner()))" % i]
    for x, (kind, n, c) in enumerate(m.units):
        calls.append("  let v%d = mix(v%d, %s_%d_%d(v%d))" % (x + 1, x, kind, i, n, x))
    out.append("pub fn run_%d(seed: Int) : Int = {\n%s\n  v%d\n}\n"
               % (i, "\n".join(calls), len(m.units)))
    return "\n".join(out)


def kai_main(mods):
    out = ["import base.{mix}"]
    out += ["import g%d.m%d" % (m.group, m.i) for m in mods]
    blocks = []
    for b, chunk in enumerate(chunks(mods, 20)):
        lines = ["  let v0 = acc"]
        lines += ["  let v%d = mix(v%d, run_%d(%d))" % (x + 1, x, m.i, m.i + 1)
                  for x, m in enumerate(chunk)]
        out.append("fn block_%d(acc: Int) : Int = {\n%s\n  v%d\n}\n"
                   % (b, "\n".join(lines), len(chunk)))
        blocks.append(b)
    body = ["  let v0 = 0"] + ["  let v%d = block_%d(v%d)" % (b + 1, b, b) for b in blocks]
    out.append('fn main() : Unit / Stdout = {\n%s\n  Stdout.print("#{v%d}")\n}\n'
               % ("\n".join(body), len(blocks)))
    return "\n".join(out)


def chunks(xs, n):
    return [xs[x:x + n] for x in range(0, len(xs), n)]


# ---------------------------------------------------------------- Rust

def rust_base():
    return '''pub struct Boxed<T> {
    pub value: T,
    pub count: i64,
}

pub fn mix(a: i64, b: i64) -> i64 {
    (a * 31 + b) %% %d
}

pub fn banner() -> String {
    let name = "edit-0";
    name.to_string()
}

pub fn range_to(lo: i64, hi: i64) -> Vec<i64> {
    (lo..hi).collect()
}

pub fn boxed<T>(value: T, count: i64) -> Boxed<T> {
    Boxed { value, count }
}

pub fn pick<T: Clone>(xs: &[T], n: i64, fallback: T) -> T {
    xs.get(n.max(0) as usize).cloned().unwrap_or(fallback)
}

pub fn apply_n<T>(x: T, n: i64, f: impl Fn(T) -> T) -> T {
    (0..n).fold(x, |v, _| f(v))
}
''' % MOD


def rust_unit(m, kind, n, c):
    i, f = m.i, "%s_%d_%d" % (kind, m.i, n)
    a, b, k = c[0], c[1], c[2]
    if kind == "pipe":
        return f'''fn {f}(seed: i64) -> i64 {{
    let shift = seed % {a};
    range_to(0, {k})
        .into_iter()
        .map(|x| (x * {a} + shift) % {MOD})
        .filter(|y| y % {b} != 0)
        .fold(shift, |acc, z| mix(acc, z))
}}
'''
    if kind == "match":
        return f'''fn {f}(seed: i64) -> i64 {{
    let rows = make_{i}(seed % {a}, {k});
    let last = rows.iter().fold(State{i}::Idle{i}, |s, r| step_{i}(s, r));
    match last {{
        State{i}::Idle{i} => {a},
        State{i}::Busy{i}(load) => mix(load, {b}),
        State{i}::Done{i}(why, at) => mix(at, why.len() as i64),
    }}
}}
'''
    if kind == "record":
        return f'''fn {f}(seed: i64) -> i64 {{
    let rows = make_{i}(seed % {a}, {k});
    let high: Vec<Rec{i}> = rows
        .iter()
        .map(|r| Rec{i} {{ score: (r.score * {b} + r.key) % {MOD}, ..r.clone() }})
        .filter(|r| r.score % {b} != 1)
        .collect();
    mix(total_{i}(&high), total_{i}(&rows))
}}
'''
    if kind == "string":
        return f'''fn {f}(seed: i64) -> i64 {{
    let words: Vec<String> = range_to(0, {k})
        .into_iter()
        .map(|x| format!("w{{}}", x * {a} + seed))
        .collect();
    let line = words.join(",");
    let parts: Vec<&str> = line.split(",").collect();
    let joined = parts.join("{'-' * b}");
    let size = parts.iter().fold(0, |acc, p| acc + p.len() as i64);
    mix(size, joined.len() as i64)
}}
'''
    if kind == "generic":
        return f'''fn {f}(seed: i64) -> i64 {{
    let nums = keep_{i}(&range_to(0, {k}), |x| x % {b} == 0);
    let labels: Vec<String> = nums.iter().map(|x| format!("n{{}}", x + seed % {a})).collect();
    let names = keep_{i}(&labels, |s| s.len() > 1);
    let one = boxed(pick(&nums, {b}, {a}), nums.len() as i64);
    let two = boxed(pick(&names, 1, "none".to_string()), names.len() as i64);
    let grown = apply_n(seed % {a}, {k}, |x| (x * {b} + one.value) % {MOD});
    mix(mix(grown, one.count), two.value.len() as i64 + two.count)
}}
'''
    if kind == "loop":
        return f'''fn {f}_go(mut n: i64, mut acc: i64) -> i64 {{
    while n > 0 {{
        acc = if n % {b} == 0 {{
            (acc + n * {a}) % {MOD}
        }} else if acc % 2 == 0 {{
            (acc / 2 + {k}) % {MOD}
        }} else {{
            (acc * 3 + 1) % {MOD}
        }};
        n -= 1;
    }}
    acc
}}

fn {f}(seed: i64) -> i64 {{
    {f}_go({k * 4}, seed % {MOD})
}}
'''
    d = c[3]
    return f'''fn {f}(seed: i64) -> i64 {{
    let rows = make_{d}(seed % {a}, {b});
    let sum = rows
        .iter()
        .map(|r| code_{d}(&step_{d}(State{d}::Idle{d}, r)))
        .fold(total_{d}(&rows), |acc, x| mix(acc, x));
    match rows.first() {{
        None => sum,
        Some(first) => mix(sum, first.score + first.label.len() as i64),
    }}
}}
'''


def rust_module(m):
    i = m.i
    out = ["use crate::base::{apply_n, banner, boxed, mix, pick, range_to};"]
    out += ["use crate::g%d::m%d::{code_%d, make_%d, step_%d, total_%d, State%d};"
            % (d // PER_GROUP, d, d, d, d, d, d) for d in m.deps]
    out.append(f'''
#[derive(Clone)]
pub struct Rec{i} {{
    pub key: i64,
    pub label: String,
    pub score: i64,
}}

pub enum State{i} {{
    Idle{i},
    Busy{i}(i64),
    Done{i}(String, i64),
}}

fn tag_{i}() -> String {{
    let name = "edit-0";
    name.to_string()
}}

pub fn make_{i}(seed: i64, n: i64) -> Vec<Rec{i}> {{
    (0..n)
        .map(|x| Rec{i} {{
            key: x,
            label: format!("item-{{}}", seed + x),
            score: (seed * 7 + x * {i % 89 + 3}) % {MOD},
        }})
        .collect()
}}

pub fn total_{i}(rows: &[Rec{i}]) -> i64 {{
    rows.iter().fold(0, |acc, r| mix(acc, r.score + r.key))
}}

pub fn step_{i}(s: State{i}, r: &Rec{i}) -> State{i} {{
    match s {{
        State{i}::Idle{i} => State{i}::Busy{i}(r.score),
        State{i}::Busy{i}(load) => {{
            if load % 3 == 0 {{
                State{i}::Done{i}(r.label.clone(), load)
            }} else {{
                State{i}::Busy{i}(mix(load, r.score))
            }}
        }}
        State{i}::Done{i}(why, at) => {{
            if r.key % 5 == 0 {{
                State{i}::Idle{i}
            }} else {{
                State{i}::Done{i}(why, mix(at, r.key))
            }}
        }}
    }}
}}

pub fn code_{i}(s: &State{i}) -> i64 {{
    match s {{
        State{i}::Idle{i} => 1,
        State{i}::Busy{i}(load) => *load,
        State{i}::Done{i}(why, at) => mix(*at, why.len() as i64),
    }}
}}

fn keep_{i}<T: Clone>(xs: &[T], p: impl Fn(&T) -> bool) -> Vec<T> {{
    xs.iter().filter(|x| p(x)).cloned().collect()
}}
''')
    for kind, n, c in m.units:
        out.append(rust_unit(m, kind, n, c))
    calls = ["    let v0 = mix(seed, (tag_%d().len() + banner().len()) as i64);" % i]
    for x, (kind, n, c) in enumerate(m.units):
        calls.append("    let v%d = mix(v%d, %s_%d_%d(v%d));" % (x + 1, x, kind, i, n, x))
    out.append("pub fn run_%d(seed: i64) -> i64 {\n%s\n    v%d\n}\n"
               % (i, "\n".join(calls), len(m.units)))
    return "\n".join(out)


def rust_main(mods):
    out = ["#![allow(dead_code, unused_imports)]", "", "mod base;"]
    out += ["mod g%d;" % g for g in sorted({m.group for m in mods})]
    out += ["", "use base::mix;"]
    out += ["use g%d::m%d::run_%d;" % (m.group, m.i, m.i) for m in mods]
    out.append("")
    blocks = chunks(mods, 20)
    for b, chunk in enumerate(blocks):
        lines = ["    let v0 = acc;"]
        lines += ["    let v%d = mix(v%d, run_%d(%d));" % (x + 1, x, m.i, m.i + 1)
                  for x, m in enumerate(chunk)]
        out.append("fn block_%d(acc: i64) -> i64 {\n%s\n    v%d\n}\n"
                   % (b, "\n".join(lines), len(chunk)))
    body = ["    let v0 = 0;"] + ["    let v%d = block_%d(v%d);" % (b + 1, b, b)
                                for b in range(len(blocks))]
    out.append('fn main() {\n%s\n    println!("{}", v%d);\n}\n' % ("\n".join(body), len(blocks)))
    return "\n".join(out)


# ---------------------------------------------------------------- Go

def go_base():
    return '''package base

type Box[T any] struct {
	Value T
	Count int
}

func Mix(a, b int) int {
	return (a*31 + b) %% %d
}

func Banner() string {
	name := "edit-0"
	return name
}

func RangeTo(lo, hi int) []int {
	out := make([]int, 0, max(hi-lo, 0))
	for x := lo; x < hi; x++ {
		out = append(out, x)
	}
	return out
}

func Boxed[T any](value T, count int) Box[T] {
	return Box[T]{Value: value, Count: count}
}

func Pick[T any](xs []T, n int, fallback T) T {
	n = max(n, 0)
	if n < len(xs) {
		return xs[n]
	}
	return fallback
}

func ApplyN[T any](x T, n int, f func(T) T) T {
	for i := 0; i < n; i++ {
		x = f(x)
	}
	return x
}

func Map[T, U any](xs []T, f func(T) U) []U {
	out := make([]U, 0, len(xs))
	for _, x := range xs {
		out = append(out, f(x))
	}
	return out
}

func Filter[T any](xs []T, p func(T) bool) []T {
	var out []T
	for _, x := range xs {
		if p(x) {
			out = append(out, x)
		}
	}
	return out
}

func Fold[T, U any](xs []T, init U, f func(U, T) U) U {
	for _, x := range xs {
		init = f(init, x)
	}
	return init
}
''' % MOD


def go_unit(m, kind, n, c):
    i, f = m.i, "%s_%d_%d" % (kind, m.i, n)
    a, b, k = c[0], c[1], c[2]
    if kind == "pipe":
        return f'''func {f}(seed int) int {{
	shift := seed % {a}
	xs := base.RangeTo(0, {k})
	ys := base.Map(xs, func(x int) int {{ return (x*{a} + shift) % {MOD} }})
	zs := base.Filter(ys, func(y int) bool {{ return y%{b} != 0 }})
	return base.Fold(zs, shift, func(acc, z int) int {{ return base.Mix(acc, z) }})
}}
'''
    if kind == "match":
        return f'''func {f}(seed int) int {{
	rows := Make{i}(seed%{a}, {k})
	last := base.Fold(rows, State{i}(Idle{i}{{}}), Step{i})
	switch s := last.(type) {{
	case Busy{i}:
		return base.Mix(s.Load, {b})
	case Done{i}:
		return base.Mix(s.At, len(s.Why))
	default:
		return {a}
	}}
}}
'''
    if kind == "record":
        return f'''func {f}(seed int) int {{
	rows := Make{i}(seed%{a}, {k})
	bumped := base.Map(rows, func(r Rec{i}) Rec{i} {{
		r.Score = (r.Score*{b} + r.Key) % {MOD}
		return r
	}})
	high := base.Filter(bumped, func(r Rec{i}) bool {{ return r.Score%{b} != 1 }})
	return base.Mix(Total{i}(high), Total{i}(rows))
}}
'''
    if kind == "string":
        return f'''func {f}(seed int) int {{
	words := base.Map(base.RangeTo(0, {k}), func(x int) string {{ return "w" + strconv.Itoa(x*{a}+seed) }})
	line := strings.Join(words, ",")
	parts := strings.Split(line, ",")
	joined := strings.Join(parts, "{'-' * b}")
	size := base.Fold(parts, 0, func(acc int, p string) int {{ return acc + len(p) }})
	return base.Mix(size, len(joined))
}}
'''
    if kind == "generic":
        return f'''func {f}(seed int) int {{
	nums := keep{i}(base.RangeTo(0, {k}), func(x int) bool {{ return x%{b} == 0 }})
	labels := base.Map(nums, func(x int) string {{ return "n" + strconv.Itoa(x+seed%{a}) }})
	names := keep{i}(labels, func(s string) bool {{ return len(s) > 1 }})
	one := base.Boxed(base.Pick(nums, {b}, {a}), len(nums))
	two := base.Boxed(base.Pick(names, 1, "none"), len(names))
	grown := base.ApplyN(seed%{a}, {k}, func(x int) int {{ return (x*{b} + one.Value) % {MOD} }})
	return base.Mix(base.Mix(grown, one.Count), len(two.Value)+two.Count)
}}
'''
    if kind == "loop":
        return f'''func {f}_go(n, acc int) int {{
	for ; n > 0; n-- {{
		if n%{b} == 0 {{
			acc = (acc + n*{a}) % {MOD}
		}} else if acc%2 == 0 {{
			acc = (acc/2 + {k}) % {MOD}
		}} else {{
			acc = (acc*3 + 1) % {MOD}
		}}
	}}
	return acc
}}

func {f}(seed int) int {{
	return {f}_go({k * 4}, seed%{MOD})
}}
'''
    d = c[3]
    return f'''func {f}(seed int) int {{
	rows := m{d}.Make{d}(seed%{a}, {b})
	codes := base.Map(rows, func(r m{d}.Rec{d}) int {{ return m{d}.Code{d}(m{d}.Step{d}(m{d}.Idle{d}{{}}, r)) }})
	sum := base.Fold(codes, m{d}.Total{d}(rows), func(acc, x int) int {{ return base.Mix(acc, x) }})
	if len(rows) == 0 {{
		return sum
	}}
	return base.Mix(sum, rows[0].Score+len(rows[0].Label))
}}
'''


def go_module(m):
    i = m.i
    out = [f"package m{i}", "", "import (", '\t"strconv"', '\t"strings"', "", '\t"bench/base"']
    out += ['\t"bench/g%d/m%d"' % (d // PER_GROUP, d) for d in m.deps]
    out.append(")")
    out.append(f'''
type Rec{i} struct {{
	Key   int
	Label string
	Score int
}}

type State{i} interface{{ isState{i}() }}

type Idle{i} struct{{}}
type Busy{i} struct{{ Load int }}
type Done{i} struct {{
	Why string
	At  int
}}

func (Idle{i}) isState{i}() {{}}
func (Busy{i}) isState{i}() {{}}
func (Done{i}) isState{i}() {{}}

func tag{i}() string {{
	name := "edit-0"
	return name
}}

func Make{i}(seed, n int) []Rec{i} {{
	out := make([]Rec{i}, 0, n)
	for x := 0; x < n; x++ {{
		out = append(out, Rec{i}{{Key: x, Label: "item-" + strconv.Itoa(seed+x), Score: (seed*7 + x*{i % 89 + 3}) % {MOD}}})
	}}
	return out
}}

func Total{i}(rows []Rec{i}) int {{
	return base.Fold(rows, 0, func(acc int, r Rec{i}) int {{ return base.Mix(acc, r.Score+r.Key) }})
}}

func Step{i}(s State{i}, r Rec{i}) State{i} {{
	switch v := s.(type) {{
	case Busy{i}:
		if v.Load%3 == 0 {{
			return Done{i}{{r.Label, v.Load}}
		}}
		return Busy{i}{{base.Mix(v.Load, r.Score)}}
	case Done{i}:
		if r.Key%5 == 0 {{
			return Idle{i}{{}}
		}}
		return Done{i}{{v.Why, base.Mix(v.At, r.Key)}}
	default:
		return Busy{i}{{r.Score}}
	}}
}}

func Code{i}(s State{i}) int {{
	switch v := s.(type) {{
	case Busy{i}:
		return v.Load
	case Done{i}:
		return base.Mix(v.At, len(v.Why))
	default:
		return 1
	}}
}}

func keep{i}[T any](xs []T, p func(T) bool) []T {{
	return base.Filter(xs, p)
}}

var _ = strings.Join
''')
    for kind, n, c in m.units:
        out.append(go_unit(m, kind, n, c))
    calls = ["\tv0 := base.Mix(seed, len(tag%d())+len(base.Banner()))" % i]
    for x, (kind, n, c) in enumerate(m.units):
        calls.append("\tv%d := base.Mix(v%d, %s_%d_%d(v%d))" % (x + 1, x, kind, i, n, x))
    out.append("func Run%d(seed int) int {\n%s\n\treturn v%d\n}\n"
               % (i, "\n".join(calls), len(m.units)))
    return "\n".join(out)


def go_main(mods):
    out = ["package main", "", "import (", '\t"fmt"', "", '\t"bench/base"']
    out += ['\t"bench/g%d/m%d"' % (m.group, m.i) for m in mods]
    out += [")", ""]
    blocks = chunks(mods, 20)
    for b, chunk in enumerate(blocks):
        lines = ["\tv0 := acc"]
        lines += ["\tv%d := base.Mix(v%d, m%d.Run%d(%d))" % (x + 1, x, m.i, m.i, m.i + 1)
                  for x, m in enumerate(chunk)]
        out.append("func block%d(acc int) int {\n%s\n\treturn v%d\n}\n"
                   % (b, "\n".join(lines), len(chunk)))
    body = ["\tv0 := 0"] + ["\tv%d := block%d(v%d)" % (b + 1, b, b) for b in range(len(blocks))]
    out.append("func main() {\n%s\n\tfmt.Println(v%d)\n}\n" % ("\n".join(body), len(blocks)))
    return "\n".join(out)


# ---------------------------------------------------------------- driver side

def manifests(out):
    write(f"{out}/kaikai/kai.toml", 'name = "bench"\nversion = "0.1.0"\nentry = "main.kai"\n')
    write(f"{out}/rust/Cargo.toml",
          '[package]\nname = "bench"\nversion = "0.1.0"\nedition = "2021"\n\n[dependencies]\n')
    write(f"{out}/go/go.mod", "module bench\n\ngo 1.24\n")


def hello(out):
    manifests(out)
    write(f"{out}/kaikai/main.kai",
          'fn main() : Unit / Stdout = {\n  let name = "edit-0"\n  Stdout.print("hello #{string_length(name)}")\n}\n')
    write(f"{out}/rust/src/main.rs",
          'fn main() {\n    let name = "edit-0";\n    println!("hello {}", name.len());\n}\n')
    write(f"{out}/go/main.go",
          'package main\n\nimport "fmt"\n\nfunc main() {\n\tname := "edit-0"\n\tfmt.Println("hello", len(name))\n}\n')


def program(out, target):
    rng = random.Random(1)
    mods, lines = [], 0
    while lines < target:
        m = Module(len(mods), rng)
        mods.append(m)
        lines += kai_module(m).count("\n")
    manifests(out)
    write(f"{out}/kaikai/base.kai", kai_base())
    write(f"{out}/kaikai/main.kai", kai_main(mods))
    write(f"{out}/rust/src/base.rs", rust_base())
    write(f"{out}/rust/src/main.rs", rust_main(mods))
    write(f"{out}/go/base/base.go", go_base())
    write(f"{out}/go/main.go", go_main(mods))
    for m in mods:
        write(f"{out}/kaikai/g{m.group}/m{m.i}.kai", kai_module(m))
        write(f"{out}/rust/src/g{m.group}/m{m.i}.rs", rust_module(m))
        write(f"{out}/go/g{m.group}/m{m.i}/m{m.i}.go", go_module(m))
    for g in sorted({m.group for m in mods}):
        write(f"{out}/rust/src/g{g}/mod.rs",
              "".join("pub mod m%d;\n" % m.i for m in mods if m.group == g))


if __name__ == "__main__":
    out, target = sys.argv[1], int(sys.argv[2])
    if target:
        program(out, target)
    else:
        hello(out)
