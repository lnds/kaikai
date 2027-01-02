# idiomatic

How to write kaikai the way kaikai wants to be written — the idioms,
and the false-friend reaches that compile but read wrong.

## Description

You can read `kai info syntax` and still write non-idiomatic kaikai:
code that type-checks but reaches for a shape from Haskell, Python,
JS, or Elixir when kaikai has a cleaner native form. This page pairs
each idiom with the common wrong reach. Every positive block here
compiles and runs against the live compiler; blocks marked
`kaikai-neg` are deliberately wrong and shown only to be recognised.

The rule under all of these: when in doubt, write both versions and
let the compiler decide. It is the cheapest correctness check you
have.

## if as statement vs expression

An `if` whose body is `Unit` is a *statement*: no `else` is needed.
Use it for side effects.

```kaikai
fn main(): Unit / Stdout {
  let n = 7
  if n > 5 {
    Stdout.print("big")
  }
}
```

The redundant `else { () }` still compiles, but it is noise — drop it:

```kaikai
fn main(): Unit / Stdout {
  let n = 7
  if n > 5 {
    Stdout.print("big")
  } else {
    ()
  }
}
```

An `if` used as a *value* is an expression: both branches are
mandatory and must share a type.

```kaikai
fn label(n: Int): String = if n > 0 { "pos" } else { "non-pos" }

fn main(): Unit / Stdout = Stdout.print(label(3))
```

Dropping the `else` from a value-position `if` is a type error — the
missing branch is `Unit`, which does not match the other branch's
type. This does NOT compile:

```kaikai-neg
fn label(n: Int): String = if n > 0 { "pos" }    # missing else
```

## Pipes over nested calls and intermediate lets

The five pipes (`|>` apply, `|` map, `||` flat-map, `|?` filter, `|!`
each — see `kai info pipes`) read top-to-bottom in data-flow order.
Reach for a pipeline before a stack of `let`s or nested calls.

```kaikai
fn even(x: Int): Bool = x % 2 == 0
fn dbl(x: Int): Int = x * 2

fn main(): Unit / Stdout {
  let total = [1..10] |? even | dbl |> sum
  Stdout.print("total=#{total}")
}
```

The same computation spelled with intermediate bindings and nested
calls compiles, but inverts the reading order and names three
throwaway values:

```kaikai
fn even(x: Int): Bool = x % 2 == 0
fn dbl(x: Int): Int = x * 2

fn main(): Unit / Stdout {
  let evens = filter([1..10], even)
  let doubled = map(evens, dbl)
  let total = sum(doubled)
  Stdout.print("total=#{total}")
}
```

Use the intermediate-`let` form only when a step needs a name a
reader benefits from, or the same value is consumed twice.

## `|!` to iterate for effect

When the point of a pass is its effect — printing, sending, writing —
end the pipeline with `|!`. It returns `Unit`, so it closes a `Unit`
body, and it calls the head type's own `each`.

```kaikai
fn is_leap(y: Int): Bool = y % 4 == 0 and (y % 100 != 0 or y % 400 == 0)

fn main(): Unit / Stdout {
  [1900, 1994, 1996, 2000, 2024, 2026] |! println("#{.}: #{is_leap(.)}")
}
```

The stage owns every `.` on its right, those inside `#{...}` included,
so each year prints beside its own verdict. `|!` follows any other
stage: `[1..5] |? (. % 2 == 1) |! println("odd #{.}")`.

The wrong reaches are `xs | f |> ignore`, which builds a list only to
throw it away (and over a lazy `Stream` runs nothing), and
`xs |> each(f)`, which picks `each` by name rather than by the head
type.

## `|> ignore` to drop a value on purpose

A value that is not `Unit` and is not the block's result is a discard,
and `kai lint` flags it (`discard_pure_value`); a discarded `Result` or
`Stream` is the compiler's own warning instead (`#[must_use]`). When the
value is not wanted, say so: close the expression with `|> ignore`, or bind it to
`_`.

```kaikai
fn log(msg: String): Int / Stdout {
  println(msg)
  msg |> length()
}

fn main(): Unit / Stdout {
  log("starting") |> ignore
  let _ = log("again")
}
```

The wrong reach is the bare call `log("starting")` as a statement: the
reader cannot tell a dropped result from a forgotten one. To iterate
for effect, use `|!`, not `| f |> ignore`.

## `lazy [...]` for a sequence read only in part

Pick the carrier by what the sequence is. A list holds every element
and is read whole. When the sequence has no natural end, or only a
prefix will be read, write it with `lazy [...]`: a `Seq` computes a
cell when it is read, and never the ones nobody reads.

```kaikai
import seq as sq

fn is_leap(y: Int): Bool = y % 4 == 0 and (y % 100 != 0 or y % 400 == 0)

fn main(): Unit / Stdout {
  lazy [2025..] |? is_leap(.) |> sq.take(3) |! println("#{.}")
}
```

The wrong reaches are a list with a guessed bound,
`[2025..2100] |? is_leap(.)`, which computes every element to keep
three, and `lazy` on a list that is read whole, which pays a cell per
element for nothing. A `Seq` is pure; when producing an element
performs an effect or owns a resource (a file's lines, a socket), the
carrier is a `Stream` or a `Gen` — see *Lazy carriers* in
`kai info seq`.

## Point-free sections over throwaway lambdas

When a pipe or combinator step is just "reach into the element", drop
the lambda and write the point-free section — a leading `.` followed
by the field or path (see `kai info syntax`). It reads as the
projection itself, with no bound name to invent.

```kaikai
type Person = { name: String, addr: Addr }
type Addr = { city: String }

fn main(): Unit / Stdout {
  let people = [Person { name: "ana", addr: Addr { city: "Hanga Roa" } }]
  let names  = people | .name                    # not c => c.name
  let cities = people | .addr.city               # not c => c.addr.city
  let lens   = names | length(.)                 # a stage owns the `.`
  Stdout.print("ok")
}
```

The explicit lambda is only worth its name when the body does more
than project — a computation, multiple uses of the parameter, or a
positional `_` placeholder (which a point-free section does not take).

## Units of measure over bare Real

When a quantity has a dimension, annotate it. The unit rides as a
phantom type at zero runtime cost, and the typer catches
dimensional mistakes (adding metres to seconds, returning the wrong
unit) before they run. See `kai info units`.

```kaikai
unit m
unit s

fn speed(d: Real<m>, t: Real<s>): Real<m/s> = d / t

fn main(): Unit / Stdout {
  let v = speed(100.0<m>, 9.58<s>)
  Stdout.print("ok")
}
```

Writing the same function over bare `Real` compiles and is correct
arithmetic, but throws away the checking — nothing stops a caller
passing a duration where a distance belongs.

## Effects: infer locally, annotate publicly

A function's effect row is inferred inside local bodies and MUST be
annotated on public signatures. Handle effects lexically with
`handle ... with`; do not reach for escapes. A `pub fn` that performs
a user effect must expose that effect as `pub` too.

```kaikai
pub effect Audit {
  record(s: String): Unit
}

pub fn process(name: String): Unit / Audit = Audit.record("did #{name}")

fn main(): Int / Stdout {
  handle {
    process("alpha")
    0
  } with Audit {
    record(s, resume) -> { Stdout.print(s); resume(()) }
  }
}
```

See `kai info effects`. The discipline is the safety guarantee: the
row type on a public function is a complete, honest list of what it
can do.

## The tuple-ish forms kaikai actually has

Two forms, each with a clear use:

- **Positional n-tuples** — `(a, b)`, `(a, b, c)`, `(a, b, c, d)`.
  They desugar to `Pair` / `Triple` / `Quad` records; fields are
  `.fst`, `.snd`, `.trd`, `.frt`. Use them for a small ad-hoc grouping
  with no good field names (a min/max pair, a key/value). Write the
  positional form: `kai lint` reports a `Pair { ... }` literal or a
  `Pair[a, b]` type (`kai info lint` §tuple_record_literal).
- **Records** — `type Point = { x: Int, y: Int }`. Use a named record
  when the fields deserve names or the shape recurs. The type prefix
  (`Point { ... }`) is required in expression position.

```kaikai
type Point = { x: Int, y: Int }

fn minmax(xs: [Int]): (Int, Int) = (1, 9)

fn main(): Unit / Stdout {
  let mm = minmax([3, 1, 9])
  let p = Point { x: 2, y: 5 }
  Stdout.print("lo=#{mm.fst} hi=#{mm.snd} px=#{p.x}")
}
```

`(e)` is grouping, never a one-tuple; `()` is the unit value. There
are no anonymous record literals — a record is always introduced by
its type name.

## let-pattern binding

`let` takes a pattern on its left, so destructure at the binding site
instead of projecting fields one at a time.

```kaikai
fn bounds(): (Int, Int) = (2, 8)

fn main(): Unit / Stdout {
  let (lo, hi) = bounds()
  Stdout.print("lo=#{lo} hi=#{hi}")
}
```

## match over nested if

When you are discriminating a sum type or several shapes, `match`
states the cases flat. A ladder of nested `if`/`else` over the same
scrutinee is the non-idiomatic reach.

```kaikai
type Light = Red | Yellow | Green

fn act(l: Light): String = match l {
  Red    -> "stop"
  Yellow -> "slow"
  Green  -> "go"
}

fn main(): Unit / Stdout = Stdout.print(act(Green))
```

`match` is also exhaustiveness-checked: a missing variant is a
compile error, whereas a missing `else` branch silently does nothing.
See `kai info match`.

## A function by cases

When the whole point of a function is to dispatch on its parameters,
its body is a `match` over them. Several parameters are matched
together; a computed value is matched the same way.

```kaikai
type Shape = Circle(Int) | Square(Int)

fn area(s: Shape): Int = match s {
  Circle(r) -> 3 * r * r
  Square(w) -> w * w
}

fn parity(n: Int): String = match n % 2 {
  0 -> "even"
  _ -> "odd"
}

fn main(): Unit / Stdout = Stdout.print("#{area(Circle(2))} #{parity(7)}")
```

A signature takes no literal pattern or guard:

```kaikai-neg
fn fib(0): Int = 0                              # no literal-in-signature
fn fib(n: Int): Int = fib(n - 1)                #   multi-clause head
```

## Option over a sentinel

Absence is `Option[t]`, not a magic value like `-1`, an empty string,
or null (kaikai has no null). Return `None`; the caller `match`es or
propagates with postfix `!`.

```kaikai
fn find_pos(xs: [Int], target: Int): Option[Int] = match xs {
  []        -> None
  [h, ...t] -> if h == target { Some(h) } else { find_pos(t, target) }
}

fn main(): Unit / Stdout = match find_pos([3, 7, 9], 7) {
  Some(v) -> Stdout.print("found #{v}")
  None    -> Stdout.print("absent")
}
```

Transform an `Option` or `Result` with the pipes, not `map`:
`opt | f` instead of `opt |> map(f)`, and `r || g` for `and_then`.

A default for an `Option` is the infix `??`: `find_pos(xs, 7) ?? 0`.
The right side runs only on `None`, so `o ?? compute()` is lazy and
`o ?? f()!` propagates from the enclosing function. Prefer it to
`unwrap_or` / `unwrap_or_else`.

## Short body vs block body

Use the `=` short body when a function is a single expression; use a
`{ }` block when it needs intermediate `let`s or statements. A body
that dispatches straight on the parameters is `= match x { … }`. Pick
the one that reads cleaner, not a third invented one.

```kaikai
fn square(x: Int): Int = x * x

fn describe(x: Int): String {
  let s = square(x)
  "#{x}^2 = #{s}"
}

fn main(): Unit / Stdout = Stdout.print(describe(4))
```

## while/until vs recursion vs a pipe

kaikai has mandatory TCO, so tail recursion is a fine loop. But for a
counted side-effecting loop, `while` (from the `loop` package) reads
plainly; and for *transforming* a collection, a map-pipe beats both a
manual loop and hand-rolled recursion. There is no `for x in xs`.

```kaikai
import loop

fn main(): Int / Stdout {
  var i := 0
  while { i < 3 } {
    Stdout.print("tick #{i}")
    i := i + 1
  }
  i
}
```

To map over `xs`, write `xs | (x => ...)`, not a `while` that indexes.

## A doc on every pub symbol

Public API documentation is the `##` run above the declaration (or the
`#[doc("...")]` attribute, which says the same), with a one-sentence
first line. It is required on `pub` symbols and is extracted into
`kai info builtins --json` and typed-hole reports.

```kaikai
#[doc("Returns the smaller of two integers.")]
pub fn imin(a: Int, b: Int): Int = if a < b { a } else { b }

fn main(): Unit / Stdout = Stdout.print("#{imin(3, 8)}")
```

Rust-style `///` / `//!` doc comments do not exist.

## Map over HashMap when the result is compared

Both are associative containers, and the naming maps onto languages
where `Map` IS a hash map — so the default carried in from elsewhere is
usually the wrong one here. The property that decides is not speed:

- **`Map` / `Set` are trees ordered by key.** They iterate in key order and
  compare structurally, so two equal maps behave the same wherever
  they came from. Reach for them when the result is compared,
  printed, hashed, or serialised.
- **`HashMap` / `HashSet` are hash tables.** `O(1)`-average access,
  and they ride `Mutable`. Reach for them when a hot loop needs
  lookups and nothing downstream depends on order.

`h |> convert.to_map` (`import collections.convert`) freezes a
`HashMap` once the fast build is done and the deterministic result is
what escapes.

```kaikai
import collections.map

fn main(): Unit / Stdout {
  let a = %{ "one": 1, "fish": 4, "two": 1 }
  let b = %{ "two": 1, "fish": 4, "one": 1 }
  Stdout.print("#{a == b}")           # true — insertion order does not matter
  Stdout.print("#{map.keys(a)}")      # [fish, one, two] — ascending, always
}
```

Returning an association from a public function: `Map` when the
caller looks values up, sorted `[Pair[k, v]]` when the caller compares
the whole result against an expectation.

## Spread over `++` when prepending an element

Both build the same list, so this is not a correctness rule — it is
that one of them allocates and the other does not:

```kaikai
fn prepend(h: Int, t: [Int]): [Int] =
  [h, ...t]            # prefer: emits the cons directly

fn prepend_concat(h: Int, t: [Int]): [Int] =
  [h] ++ t             # builds a one-element list, then concatenates

fn main(): Unit / Stdout {
  Stdout.print("#{prepend(1, [2, 3]) == prepend_concat(1, [2, 3])}")
}
```

Measured on 3M iterations over an 8-element tail, native backend:
`[h] ++ t` runs at 1.33x the time of `[h, ...t]` (1.4x on the C
backend). The gap is the intermediate list, one allocation per call.

`...` is the list spread in expression position — it takes any number
of spreads, anywhere in the literal (`[...xs, 3, 4]`, `[...a, ...b]`),
and mirrors the `[head, ...tail]` destructuring pattern. Reach for
`++` when genuinely concatenating two lists, which is what it is for.
`kai lint` flags the literal-on-the-left form as
`list_concat_literal_to_spread`.

## Appending and indexing in loops

A list is a chain of cells: `xs ++ [x]` copies `xs`, and `list.nth(xs, i)`
walks it. Written once per turn of a loop, either would be quadratic. The
compiler makes these loops linear, without optimisation flags:

```kaikai
import loop

fn squares(i: Int, n: Int, acc: [Int]): [Int] =
  if i > n { acc } else { squares(i + 1, n, acc ++ [i * i]) }

fn total(xs: [Int], i: Int, acc: Int): Int =
  if i == list.length(xs) { acc } else { total(xs, i + 1, acc + (list.nth(xs, i) ?? 0)) }

fn evens(n: Int): [Int] = {
  var out := []
  var i := 0
  while { i < n } {
    out := out ++ [i * 2]
    i := i + 1
  }
  out
}

fn main(): Unit / Stdout = println("#{total(squares(1, 4, []), 0, 0)} #{evens(3)}")
```

Appends are linear in a function that calls itself in tail position, in a
`foldl` whose function appends to its accumulator, and in a `var` of the
function that is appended to. Positional reads are linear for a list the
loop does not change: a parameter passed on unchanged, or a name bound
outside a `while`, `until`, `repeat` or list stage.

These still copy or walk the whole list on every turn:

- an appended value that reads the list it extends (`acc ++ [list.length(acc)]`);
- a loop that reads the accumulator on every turn (`if list.length(acc) == n`);
- appends through a record field, a `Ref`, an effect's state or a function
  that also calls itself outside tail position, and loops spread over two
  functions;
- a `var` initialised from another variable, or reached by a handler clause
  or a function kept as a value;
- `list.nth` on a record field, a `var` or a list that differs each turn.

`kai lint` reports most of them (`append_in_loop`, `nth_in_loop`).

## False friends — you might write X, in kaikai write Z

These are the reaches an agent makes from another language. Each
LEFT form does NOT exist in kaikai; write the RIGHT form. The
authoritative list is the NOT-IN-KAIKAI section of `kai info syntax`.

- `fn f(0) = ...` / `fn f(n) when c = ...` (Elixir multi-clause head)
  → `fn f(n: Int): T = match n { 0 -> ...; _ -> ... }`
- `\x -> body` (Haskell) / `fn x -> body` (ML) → `x => body`
- `(+ 1)` operator section → `(x => x + 1)`
- `[x * 2 for x in xs]` list comprehension → `xs | (x => x * 2)`
- `do { ... }` (Haskell) → a `{ }` block body; the row type carries
  the effect discipline
- `x where y = ...` (Haskell) → a `let` inside a block
- `Foo<T>` angle generics → `Foo[t]` (angles are reserved for units,
  `Real<m>`)
- `null` / `nil` / `undefined` → `Option[t]`
- `throw` / `try` / `catch` → `Result[a, e]` with postfix `!`, or an
  effect whose op returns `Nothing`
- `async` / `await` → the `Spawn` effect (see `kai info fibers`)
- `for x in xs { ... }` → `xs |! f`; `xs | (x => ...)` when you want the new list
- an endless `range()` / `itertools.count()` → `lazy [0..]` (a `Seq`);
  a function that `yield`s while performing effects → `gen.generate`
  with `Yield.yield`
- a bare call whose result is dropped → `f(x) |> ignore`, or `let _ = f(x)`
- `return expr` → the last expression of a block IS its value
- `self.x` / `this.x` → no implicit receiver; pass the value explicitly
- `xs.reverse()` / `s.trim()` method call → `xs |> list.reverse`,
  `trim(s)`; the pipe is the one way to put the subject first
- two statements on one line → separate them with `;`
  (`{ log(x); f(x) }`); without it the second is a parse error
- a `Mutable` cell shared with a `spawn`ed fiber → keep the state in an
  actor and send it messages (`kai info actors`); a spawned thunk may
  not capture a `Ref` or an `Array`
- `s | (c => ...)` over a `String` → `chars(s) | (c => ...) |> from_chars`;
  a `String` is not a collection the map pipe walks

## See also

`kai info syntax`, `kai info pipes`, `kai info effects`,
`kai info units`, `kai info match`, `kai info holes`, `kai info seq`,
`kai info lint`, `kai info llm`
