# match

Pattern matching with exhaustiveness checking.

## Description

`match` is an expression. Every arm must have the same type. The
checker requires exhaustiveness over the scrutinee's type — a non-
exhaustive match is a compile error, not a runtime panic.

```text
match expr {
  Pattern1            -> arm
  Pattern2 if guard   -> arm
  _                   -> arm
}
```

A `let` pattern has no second arm, so it must match every value of the
bound type: names, `_`, tuples, records, and constructors of a
single-variant type, nested in any way. A pattern some value would miss
is a compile error naming that case; use `match` instead.

```kaikai-neg
fn main(): Unit / Stdout {
  let Some(n) = [1] |> head                  # error: missing None
  Stdout.print("#{n}")
}
```

To go on with the rest of the block only when the pattern matches, give
the `let` an `else` (below).

## Patterns

```text
_                                         # wildcard
x                                         # bind
x: Int                                    # bind + union-variant narrow

42  3.14  "hello"  'c'  true  false       # literals

1..9      'a'..'z'                        # inclusive range (Int/Char,
                                          # literal bounds — no step,
                                          # no expressions)

Some(x)   None                            # Option
Ok(v)     Err(e)                          # Result
Red       Green       Blue                # nullary variants
Color.Red                                 # a variant named by its type
MAX       m.MAX       Some(m.MAX)         # constants: equal to the
                                          # value; a qualifier picks
                                          # the module's constant

[]                                        # empty list
[x]                                       # one element
[x, y, z]                                 # exactly three
[head, ...tail]                           # head + rest
[a, b, ...rest]                           # two + rest

{ x: 1, y: y }                            # match x == 1, bind y
{ x, y }                                  # punning: bind both
                                          # (no type prefix in pattern)

{ x: 0, .. }                              # `..` says the other fields
                                          # are ignored; it comes last

Point(a, _)                               # a record by position: every field
Point(x: 1, y:)                           # a record or a variant with named
Rect(w: w, ..)                            # payloads, by label: `x:` binds
                                          # `x`, `..` drops the rest
Ok()                                      # the `Unit` payload: `Ok(())`

name as pattern                           # as-pattern: bind whole
                                          # to `name`, also destructure

A | B | C                                 # or-pattern: any of them
Some(1 | 2)                               # nested at any depth
```

A record LITERAL in expression position needs the type prefix
(`Point { x: 3, y: 4 }`). Only patterns and `let`-destructure allow
the prefix-less form.

A string pattern interpolates like any other string: `"id-#{n}"` matches
the value the interpolation builds, and may read a binder of its own
pattern (`Pair(k, "v#{k}")`).

## Examples

```kaikai
fn classify(n: Int): String = match n {
  0                -> "zero"
  k if k < 0       -> "negative"
  k if k % 2 == 0  -> "even positive"
  _                -> "odd positive"
}

fn first(xs: [Int]): Option[Int] = match xs {
  []             -> None
  [x, ..._]      -> Some(x)
}

type Point = { x: Int, y: Int }

fn area_at_origin(p: Point): Int = match p {
  { x: 0, y: 0 } -> 0
  { x, y }       -> x * y
}

fn list_info(xs: [Int]): String = match xs {
  whole as [_, ..._] -> "non-empty len=#{whole |> length()}"
  []                -> "empty"
}

fn main(): Unit / Stdout {
  Stdout.print(classify(0))
  Stdout.print(classify(0 - 7))
  Stdout.print(classify(8))
  Stdout.print(classify(9))
  match first([1, 2, 3]) {
    Some(n) -> Stdout.print("first=#{n}")
    None    -> Stdout.print("empty")
  }
  Stdout.print(show(area_at_origin(Point { x: 3, y: 4 })))
  Stdout.print(list_info([1, 2, 3]))
}
```

## Or-patterns

`A | B -> body` takes the arm when any alternative matches. It may sit at
any depth (`Rect(Red | Blue, w)`) and wherever a refutable pattern goes:
`match` arms, `case` arms, multi-scrutinee arms, `let ... else` and `is`.
A guard applies to the whole alternation. A line may break after `|` or
before it; `kai fmt` joins the alternatives with a trailing `|`.

Every alternative binds the same names at the same types. Exhaustiveness
and redundancy read each alternative as an arm of its own. Each one tests
and binds for itself, and they all run one compiled copy of the body.

```kaikai
type Card = Ace | Jack | Queen | King | Num(Int)

type Token = Word(String) | Digits(String) | Space

fn value(c: Card): Int = match c {
  Ace                 -> 11
  Jack | Queen | King -> 10
  Num(n)              -> n
}

fn text(t: Token): String = match t {
  Word(s) | Digits(s) -> s
  Space               -> " "
}

fn main(): Unit / Stdout = Stdout.print("#{value(Queen)} #{text(Word("a"))}")
```

```kaikai-neg
type S = A(Int) | B(Int)

fn f(s: S): Int = match s {
  A(x) | B(_) -> x                           # error: `x` is not bound by B
}

fn main(): Unit / Stdout = Stdout.print("#{f(A(1))}")
```

## `let ... else`

`let PATTERN = value else other` binds the pattern's names for the rest of
the block. When the value does not match, the block's value is `other`, an
expression of the block's type or one that does not return (`panic`).
It means exactly:

```text
match value {
  PATTERN -> <rest of the block>
  _       -> other
}
```

```kaikai
fn total(a: String, b: String): Result[Int, String] {
  let Some(x) = string.to_int(a) else Err("not a number: #{a}")
  let Some(y) = string.to_int(b) else Err("not a number: #{b}")
  Ok(x + y)
}

fn main(): Unit / Stdout = match total("1", "2") {
  Ok(n)  -> Stdout.print("#{n}")
  Err(e) -> Stdout.print(e)
}
```

An `else` that follows an `if` belongs to the `if`. A pattern that cannot
fail takes no `else` (compile error), and `var` takes none.

## `is`

`value is PATTERN` is a `Bool`: true when the value matches. It binds
tighter than `and` / `or` and looser than arithmetic, like a comparison.
The pattern binds no names; write `_` for the parts that do not matter.
Negate it with `not (x is P)`. `is` is not a reserved word: it is read as
the test only after an expression, on the same line.

```kaikai
type Shape = Circle(Int) | Square(Int) | Dot

fn main(): Unit / Stdout {
  let s = Circle(2)
  if s is Circle(_) {
    Stdout.print("round")
  }
  if not (s is Square(_) | Dot) {
    Stdout.print("has no corners")
  }
}
```

In a condition, `{` after a bare constructor opens the block (`if c is Red
{ ... }`). To test a record variant's fields there, parenthesise the
test: `if (m is Put { .. }) { ... }`.

## Range patterns

`lo..hi` matches when the scrutinee falls in the inclusive interval.
Both bounds are Int or Char literals — no expressions, no step. A range
arm is exactly a `when lo <= x <= hi` guard, so a catch-all is still
required (an interval never covers all of `Int`). A range may sit at any
depth of a pattern (`Some(1..9)`, `(0..1, y)`, `{ x: 0..2, y }`); its
check runs before the arm's own guard.

```kaikai
fn classify(n: Int): String = match n {
  0      -> "zero"
  1..9   -> "small"
  10..99 -> "medium"
  _      -> "large"
}

fn grade(c: Char): String = match c {
  'a'..'z' -> "lower"
  '0'..'9' -> "digit"
  _        -> "other"
}

fn main(): Unit / Stdout {
  Stdout.print(classify(5))
  Stdout.print(grade('k'))
}
```

Both bounds must be literals — a variable bound is rejected:

```kaikai-neg
fn f(n: Int, hi: Int): String = match n {
  1..hi -> "in"
  _     -> "out"
}

fn main(): Unit / Stdout = Stdout.print(f(5, 9))
```

The scrutinee must be numeric — a range over a String is a type error:

```kaikai-neg
fn f(s: String): String = match s {
  1..9 -> "in"
  _    -> "out"
}

fn main(): Unit / Stdout = Stdout.print(f("hi"))
```

## Exhaustiveness

Missing arms surface as `non-exhaustive match: missing <variant>`, or
`non-exhaustive match: no arm covers <pattern>` when the gap sits inside
a pattern. The checker reports a specific witness pattern, not a generic
error. Use `_` only when you genuinely want a catch-all; do not use it to
silence the checker.

Coverage looks through nested patterns: `Some(0)` covers only part of
`Some`, and `(Red, _)` only part of a pair. A guarded arm covers nothing
on its own, so `Some(x) if x > 0` still needs a `Some(_)` arm after it.
A union type is covered by the constructors of every component, whether an
arm names them or narrows with `x: T`, in each column of a multi-column
match and at any depth of a pattern. Only `true` and `false` exhaust a literal type: a match over `Int`,
`Char`, `String` or `Real` literals needs a catch-all.

A match over several scrutinees, and clauses over several parameters, are
held to the same rules row by row: the witness names one value per column
(``no arm covers `None, _` ``), and a row that repeats an earlier one, or
follows a row of catch-alls, is rejected.

```kaikai
fn sign(o: Option[Int]): Int = match o {
  Some(x) if x > 0 -> 1
  Some(_)          -> 0
  None             -> 0 - 1
}

fn main(): Unit / Stdout = Stdout.print("#{sign(Some(4))}")
```

## A function by cases

A function that dispatches on its parameters is a `match` body; several
parameters are matched together.

```kaikai
fn classify(n: Int): String = match n {
  0 -> "zero"
  n if n < 0 -> "neg"
  _ -> "pos"
}

fn longer(xs: [Int], ys: [Int]): Bool = match xs, ys {
  [], _ -> false
  _, [] -> true
  [_, ...a], [_, ...b] -> longer(a, b)
}

fn main(): Unit / Stdout = Stdout.print(classify(-3))
```

The clause-block body `{ case <pat> when <guard> -> <body> }` is
deprecated and warns; `kai migrate --write` rewrites it to the form above.

## NOT IN KAIKAI

- `case x of pat -> ...` (Haskell/Erlang). Use `match x { ... }`.
- `name @ pattern` (Haskell/Rust). Deprecated: write `name as pattern`.
- `switch / case` (C/JS). Use `match`.
- `if let PATTERN = value` (Rust/Swift). Use `match`, `let ... else`, or
  `value is PATTERN` when nothing needs binding.
- `x is not P`. Write `not (x is P)`.
- View patterns. Use a guard.
- Fall-through between arms. Arms are independent.

## See also

`kai info syntax`, `kai info effects` (for patterns in handlers),
`docs/grammar.md` §match
