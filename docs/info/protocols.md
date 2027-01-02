# protocols

Single-dispatch protocols, Go/Clojure/Elixir-style.

## Description

kaikai has SINGLE-DISPATCH PROTOCOLS only. Lookup is `O(1)` over an
impl table — no constraint propagation, no HKT, no type families,
which keeps compilation fast.

The dispatching parameter has type `Self` (capitalized). It is
conventionally named `x` (matching `stdlib/protocols.kai`), though
`self` or any other identifier is legal — there is no implicit
receiver. Op declarations inside `protocol { ... }` omit `fn`;
`impl` bodies use the full `fn name(...): R = ...` form.

## Stdlib protocols

Show, Eq, Ord, Hash, Serialize, BinSerialize, Layout, Json, Default,
Numeric (`math.numeric`), and the arithmetic family Add[a] / Sub[a] /
Mul[a] / Div[a] / Rem[a] / Neg.

An operator on a non-primitive type calls the matching impl: `a + b` is
`Add.add`, and unary `-x` is `Neg.neg`. A type with no impl is a compile
error at the operator.

`Show` covers the primitives (a `Byte` shows as its decimal value), lists,
`Array`, `Vec`, tuples, `Option`, `Result`, maps, sets, the numeric
carriers (`BigInt`, `Rational`, `Decimal`, `DecimalBig`), `Date`, and
`Complex`, which shows as `a + bi` or `a - bi` with each part written as
its `Real` shows (`1 - 2i`).

`Queue` and `Stack` show as `[a, b]`, front or top first; `HashMap` and
`HashSet` show like `Map` and `Set`. A `Duration` shows as decimal seconds
(`1.5s`), an `Instant` and a `WallTime` as `Instant(1.5s)` and
`WallTime(1.5s)`, and a `Period` as an ISO 8601 duration (`P1Y2M3D`).

Most user code never declares a new protocol. Implementing the
stdlib ones for your types is the common case.

## Bounds

A type parameter states the protocols the body needs of it, `+` between
several: `fn largest[t: Ord + Show](xs: [t])`. A `pub` or `pub(pkg)`
function and an `impl` must state them all, for `==` (`Eq`), `<` (`Ord`)
and `+` (`Add`) too; a private function infers them, and hands what it
needs to whoever calls it. A missing one is an error that shows the bound,
and `kai migrate --write` adds it.

An operation's own type parameter takes bounds as well, and an impl may
not need more than they say:

```kaikai
pub protocol Sink {
  put[a: Show](sink: Self, x: a): String
}

type Log = { name: String }

impl Sink for Log {
  fn put[a](sink: Log, x: a): String = "#{sink.name}: #{x}"
}

pub fn put_twice[s: Sink, a: Show](sink: s, x: a): String =
  put(sink, x) ++ put(sink, x)

fn main(): Unit / Stdout = Stdout.print(put(Log { name: "log" }, 1))
```

## Generic functions and their copies

A generic function is compiled once, over any type: it is handed the
operations it needs of its type parameters. It is also copied for the types
and the functions it is used with, which makes a loop over `Int` as fast as
one written for `Int`. Each function pays for the copies it runs with a
budget of its own size — more under `--release`, less in a debug build (the default) — and
a call it cannot pay for runs the shared code, with the same result.
A debug build does not paste a lambda into a copy of a generic of another module:
its body would sit in that module's file, and a stack trace would name the wrong
lines. The generic is still copied for its types and for named functions.

`kai build --explain` notes each call left on the shared copy, the size of
the copy it did not get and the budget there was. `#[specialize]` before the
`fn` makes every copy of it, whatever the budget:

```kaikai
#[specialize]
fn largest[t: Ord](xs: [t], best: t): t = match xs {
  [] -> best
  [x, ...rest] -> largest(rest, if best < x { x } else { best })
}

fn main(): Unit / Stdout = Stdout.print("#{largest([3, 9, 4], 0)}")
```

A recursion that calls itself at an ever larger type (`f[t]` calling
`f[[t]]`) is copied for its first steps and ends in the shared copy.

## Orphan rule

An `impl P[a] for T` must live in the module that declares `P`, the
head of `T`, or the head of a protocol argument `a`. Anywhere else it
is a compile error: write the impl beside the type. Builtins (`Int`,
`[a]`, `Option[a]`, ...) belong to no module, so implement a CORE
protocol for one by wrapping it in a type of your own.

## Example

```kaikai
type Color = Red | Green | Blue

impl Show for Color {
  fn show(c: Color): String = match c {
    Red   -> "red"
    Green -> "green"
    Blue  -> "blue"
  }
}

impl Eq for Color {
  fn eq(a: Color, b: Color): Bool = match (a, b) {
    (Red, Red)     -> true
    (Green, Green) -> true
    (Blue, Blue)   -> true
    _              -> false
  }
}

fn main(): Unit / Stdout {
  Stdout.print(show(Red))
  Stdout.print(show(Blue))
  Stdout.print(if eq(Red, Red) { "eq" } else { "neq" })
}
```

## Unions

`impl P for U` on a union of types (`type U = A | B`) is a compile
error: implement `P` for each component. A call on a `U`-typed value
runs the impl of the component it carries, so every component needs
an impl and the receiver must be the only `Self`-typed parameter.

## Equality and order without an impl

A record or sum type is `Eq` when every field is, with no `impl` or
`#[derive(Eq)]`: `fn same[t: Eq](a: t, b: t)` accepts it, and `==` and
`!=` compare it field by field. A hand-written `impl Eq` overrides that
for its type. A function is never `Eq`, so neither is a type that holds
one: `f == f` and `same(rec_with_fn, rec_with_fn)` are compile errors
unless the type has its own `impl Eq`.

Pairs, triples and quads are ordered lexicographically when each
element is `Ord`: `(1, "x") < (1, "y")`, and `sort` orders them. A
record has no automatic order: `<` on one is a compile error unless it
has an `impl Ord`.

## Derive

Some protocols can be derived. The annotation is `#[derive(...)]`
(square brackets — the bare `#derive(...)` form is rejected).

```kaikai
#[derive(Show, Eq)]
type Point = { x: Int, y: Int }

fn main(): Unit / Stdout {
  let p = Point { x: 3, y: 4 }
  Stdout.print(show(p))
}
```

Derivable: Show, Eq, Ord, Hash, BinSerialize (partial — see
`docs/binserialize-collections-design.md`), Layout (records of
`U<N><be|le>` fields — `kai info kinds`), Json.

A derived `Show` writes a record as `Point { x: 3, y: 4 }` and a variant
as `Name(1, 2)`; a variant with named payloads shows their names,
`Rect(w: 3, h: 4)`.

A derive of Show, Eq or Hash needs the protocol on every type a field
reaches, including through a list, an Option or a tuple:
`[(Int, String)]` needs it on `List`, `Pair`, `Int` and `String`. A
missing one is reported at the declaration, naming the field and the
path to the type that lacks it.

A derived protocol may be module-qualified — `#[derive(pa.Show)]` —
which selects that module's protocol when two imports export the same
name; a bare name exported by two imports is an error naming both.

A protocol of your own derives through what it declares, never through
its name: one that declares exactly the operations of Show, Eq, Ord or
Hash — same labels, same arities — is derived the way that protocol is.
Its derived impl calls the operation bare, so a field answers through
any protocol that declares it. Any other protocol has no generator, and
deriving it is an error.

`#[derive(Json)]` binds a record to the JSON DOM: it generates
`to_json(self): JsonValue` and a `<lower(T)>_of_json(v, path) :
Result[t, JsonError]` entry point. The DOM and the readers the derived
code calls live in `encoding.json_bind`, which the deriving file imports.

```kaikai
import encoding.json.{json_decode, json_encode}
import encoding.json_bind

#[derive(Json)]
type Person = { name: String, age: Int, nick: Option[String] }

fn main(): Unit / Stdout {
  let p = Person { name: "ana", age: 30, nick: None }
  Stdout.print(json_encode(to_json(p)))
  match json_decode("{\"name\":\"bo\",\"age\":7}") {
    None -> Stdout.print("bad json")
    Some(v) -> match person_of_json(v, "") {
      Ok(q)  -> Stdout.print(q.name)
      Err(e) -> Stdout.print(json_error_show(e))
    }
  }
}
```

Field names go to the wire verbatim — no case conversion. An
`Option[t]` field accepts an explicit `null` and a missing key alike,
both decoding to `None`; every other field is required. Keys the record
does not declare are ignored. A failure carries the JSON path to the
offending node (`address.boxes[2].zip: expected String, got Number`).
A sum type encodes as `{"tag": "<Variant>", "value": ...}`: `null` for a
nullary variant, the payload itself for one, an array for several. See
`docs/json-derive-design.md`.

## NOT IN KAIKAI

- Type classes (Haskell). No constraint propagation, no HKT.
- Functional dependencies, type families, GADTs.
- Multi-parameter type classes.
- Multi-method / multiple dispatch (Clojure multimethods).
- Interface satisfaction by structural typing (Go duck typing on
  method sets). kaikai requires an explicit `impl`.
- Inheritance. Protocols compose by writing more impls.

## See also

`kai info syntax`, `kai info pipes` (pipe dispatch is by-convention,
NOT through protocols), `docs/protocols.md`
