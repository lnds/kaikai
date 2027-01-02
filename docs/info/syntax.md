# syntax

One-page reference of the forms kaikai actually has. Every form on
this page is real. Forms NOT on this page do not exist in kaikai —
see the [NOT IN KAIKAI](#not-in-kaikai) section at the bottom.

## Description

kaikai is statically typed with HM extended by effect rows. Day-to-day
syntax stays close to Python/Elixir/JS; advanced surface (effects,
handlers, fibers, holes) is novel by design.

Comments start with `#`. Files have no module header — the path is
the package name (see `kai info packages`). A `##` run directly above a
declaration is its documentation (see [Doc comments](#doc-comments)).

## Newlines and statement termination

A newline TERMINATES a statement when the line is syntactically
complete at that point. A newline is whitespace (the expression
continues) only while the parser still expects more:

- an unclosed `(`, `[`, or `{`;
- the line ends in a binary operator (`+`, `*`, `==`, `and`, `or`,
  `++`, …), an assignment/arrow (`=`, `:=`, `->`, `=>`), or a
  separator (`,`, `:`).

A binary operator also continues from LEADING position on the next
line — the five pipes `|>` `|` `||` `|?` `|!` and every binary operator
that cannot start an expression: `or`, `and`, `==` `!=` `<` `>` `<=`
`>=`, `++`, `??`, `+`, `*`, `/`, `^`. The two that CAN start an expression
are excluded: `-` (unary minus) and `%` (opens `%{ }` / `%[ ]`
literals) — those must stay at the end of the previous line:

```kaikai
fn dbl(x: Int): Int = x * 2
fn main(): Unit / Stdout {
  let a = 1 +                                  # trailing op continues
    2
  let b = 5
    |> dbl                                     # leading pipe continues
  let c = a
    + 2                                        # leading binop continues
  let ok = c > 4
    and b > 0                                  # multi-line predicate
    or false
  Stdout.print("a=#{a} b=#{b} c=#{c} ok=#{ok}")
}
```

A postfix never continues from the next line: a call `(`, an index
`[`, a field `.`, `!` and a trailing-lambda `{` apply only
on the line of the expression they follow. A form that ends in a block
— `if` with or without `else`, `match`, `handle`, `{ }` — is complete
at its `}`, so the next line starts a new statement or match arm:

```kaikai
fn main(): Unit / Stdout {
  if true { Stdout.print("a") }                # complete at `}`
  [3, 4] |! Stdout.print("#{.}")               # a list, not an index
}
```

Inside parens a leading `-` / `%` is rejected with a diagnostic
pointing at the newline that ended the expression:

```kaikai-neg
fn main(): Int {
  let r = (1
    - 2)                                       # error: expression ends at
  r                                            #   this newline
}
```

At statement level, a statement that opens with `-` and is not the last
expression of its block is a compile error: its value would be dropped,
and the line above would not be subtracted from.

```kaikai-neg
fn main(): Unit / Stdout {
  let x = 1
    - 2                                        # error: a line starting with
  Stdout.print("x=#{x}")                       #   `-` does not continue
}
```

To subtract, keep the `-` at the end of the previous line. To discard a
negation on purpose, parenthesise it: `(-x)`. As the value of the block,
a leading `-` is legal. A statement-level line starting with `% ` is a
parse error, since `%` only opens `%{ }` / `%[ ]` there.

```kaikai
fn neg(x: Int): Int {
  let y = x -                                  # trailing `-` continues
    1
  -y                                           # the block's value
}

fn main(): Unit / Stdout = Stdout.print("#{neg(3)}")
```

`;` is always a valid statement terminator; use it only to put several
statements on one line (`{ f(h); each_of(t, f) }`). A second expression
on the same line with no `;` is a parse error pointing at it
(`let v = 1 2`, `{ f(h) g(t) }`). A single-quoted
`"..."` string must close on its own line — an embedded newline is
`unterminated string`; use `"""` (see Literals).

## Declarations

```kaikai
type Color = Red | Green | Blue                # sum type
type Evidence = | SameBytecode                 # sum with ONE member —
                                               #   the leading `|` is
                                               #   required (see below)
type Point = { x: Int, y: Int }                # record type
type Wallet = { owner: String,                 # `priv` hides a field
                priv pin: Int }                #   outside the module
type Shade = Light | Dark                      # another sum
type ColorErr = Color | Shade                  # union of PRE-DECLARED sums
                                               #   (not new ctors; narrow
                                               #   with `n : T ->` arms)
type Web = Stdout + Mutable                    # effect alias (row)
type Ids = List[Int]                           # `List[t]` is `[t]`: one type

effect Logger {                                # effect declaration
  log(s: String): Unit
}
effect Store {                                 # effect ops (and protocol
  get[t](k: String): Option[t]                 #   ops) may take type
}                                              #   params; so may effects

unit m                                         # unit of measure
unit s

fn add(a: Int, b: Int): Int = a + b            # short body
fn add3(a, b, c: Int): Int = a + b + c         # grouped: a, b, c all Int
fn double(n: Int): Int { n * 2 }               # block body
fn greet(name: String): Unit / Logger {        # with effect row
  Logger.log("hi #{name}")
}
pub fn area(w: Int, h: Int): Int = w * h       # exported
fn log_line(s: String) = print(s)              # private, no row: inferred `/ Stdout`
pub fn twice(^f: (Int) -> Int, x: Int): Int    # `^` borrows a param: the
  = f(f(x))                                    #   callee reads it, the caller
                                               #   skips the dup. Per-name
                                               #   (`^a, b` borrows a alone),
                                               #   only in a `fn` param list —
                                               #   not on lambdas, not in fn
                                               #   types. `pub` states it (ABI).

fn fib(n: Int): Int = match n {               # a function by cases is a
  0 -> 0                                       #   `match` body
  1 -> 1
  _ -> fib(n - 1) + fib(n - 2)
}
fn classify(a: Int, b: Int): Int = match a, b {
  0, y          -> y                           # several parameters are
  x, y if x < 0 -> y                           #   matched together
  x, y          -> x + y
}

const MAX: Int = 100                           # module constant

protocol Named {                               # single-dispatch protocol
  name(self: Int): String
}
impl Named for Int {                           # protocol implementation
  fn name(self: Int): String = "int"           #   `fn` REQUIRED on methods
}

axiom unchecked(x: Int): Int                   # body-less audited escape

extern "C" fn cos(x: Real): Real / Ffi         # FFI — Ffi in row REQUIRED

fn main(): Int = fib(10) + classify(0, 5) + MAX
```

A sum with a single member takes a leading `|`:

```kaikai
type Evidence = | SameBytecode    # one member — sum, ctor exists
type Color = Red | Green          # two or more — no leading bar
type Meters = Int                 # no bar, one name — type ALIAS

fn main(): Int = match SameBytecode { SameBytecode -> 0 }
```

The bar is what separates the two readings: without it, `type E = X` is
an alias to a type named `X` and no constructor `X` is created. The bar
is only needed when the lone member takes no payload — `type E = X(Int)`
already reads as a sum on its parentheses, and `kai fmt` drops a bar
written there. A variant with no payload never takes empty parentheses:
write `X`, not `X()`.

A union member may be qualified — `type Both = pa.Cfg | pb.Cfg` — which
is how a union names two homonymous imported types, since a bare `Cfg`
cannot mean either one. A qualified member always reads as a reference
to a declared type, never as a constructor, so it takes no payload.

## Variants by type: `Type.Variant`

Two sums of one module may declare a variant of the same name.
`Type.Variant` names one of them, in expressions and in patterns, and
`module.Type.Variant` names an imported type's. A bare name two types
declare is read from the expected type (an annotation, a parameter, a
return type, a scrutinee); where there is none it is an error that lists
the candidates.

```kaikai
type Severity = Low | Critical
type Priority = Low | Urgent

fn rank(s: Severity): Int = match s {
  Low -> 1                       # the scrutinee says which `Low`
  Severity.Critical -> 2
}

fn main(): Unit / Stdout {
  let p = Priority.Low           # nothing else says which `Low`
  let s : Severity = Low
  Stdout.print("#{rank(s)}")
}
```

A variant spelled like a built-in type (`Int`, `String`, …) is that type,
so two unions of a module cannot both list it. Used in a type position
(`x : Low`), a name two sums declare means the first one's.

`extern "C" fn` with a body (`= expr` or `{ }`) exports a top-level kaikai
function under the C ABI instead of importing one; see *Exporting kaikai
functions to C* in `kai info ffi`.

FFI surface beyond `extern "C" fn` — extern structs (`extern "C" [pub]
type Vec2 = { x: F32, y: F32 }`, usable as a record, spread included; `extern
"C"("struct vec2", "vec2.h") type Vec2 = ...` checks the layout against the C
type at build time, a field naming its C member with `#[c(member = "x")]`), opaque handles (`extern "C" opaque
Conn`, optionally with phantom parameters: `Conn[t]`, and the C destructor the
runtime frees it with: `drop conn_free`), a C-symbol override (`extern "C"("PQconnectdb") fn
connect(...)`), and the fixed-width marshal types (`U8`–`I64`,
`F32`, `USize`, `ISize`) — is covered in `kai info ffi`, together with the
pointer forms (`out name: T` out-parameters, `CPtr[S]` struct pointers,
`Option[...]` for `NULL`, `[U8; N]` fields, a function-typed parameter that
takes an exported function), as is `extern "js"` (a JavaScript
import with its path `"a.b"`, `"a.b="` to write a property, `".m"` for a
member of the first argument, and `extern "js" opaque Node` handles).

`main` is the program entry point. Only the root module's `main` is —
the file the build was given; a `main` in an imported module is an
ordinary function, with no implicit row. When it returns `Int`, that value is
the process exit status (POSIX keeps the low 8 bits), so `Err(_) -> 1`
signals failure to a shell, `set -e`, or a CI gate; any other return
type exits 0. Buffered output is flushed on the way out, as it is by
`os.process.exit(code)`, which then terminates via `_exit(2)`.

The clause-block body (`{ case <pat> when <guard> -> <body> }`) is
deprecated: it compiles with a warning, and `kai migrate --write`
rewrites it to `= match x { ... }`.

### Contracts and refinements

A `fn` signature takes optional `requires` / `ensures` clauses before
either body form (`ensures` binds `result`). A type alias takes a
`where` refinement predicate over `self` — with a unary elision
(`Int where >= 0` means `self >= 0`). `ensure(v) where <pred>`
checks a value at runtime, yielding `Option[t]`. Full treatment:
`kai info contracts`.

```kaikai
type NonNeg = Int where self >= 0

fn bump(n: Int): Int requires n > 0 ensures result > 1 = n + 1

fn main(): Unit / Stdout = match ensure(5) where >= 0 {
  Some(v) -> Stdout.print("v=#{v + bump(1)}")
  None    -> Stdout.print("no")
}
```

### Generic parameters and bounds

Type params ride `[...]` on `fn` / `type` / `impl` / effect ops.
A param may carry protocol bounds (`[t : Show + Eq]`) or a kind
annotation (`[u: Measure]`, see `kai info units` / `kai info kinds`).
A `pub` function and an `impl` must state every protocol their body
needs; a private function infers them (`kai info protocols` §Bounds).
Protocol methods may type the receiver as `Self`.

```kaikai
protocol Tagged {
  tag(self: Self): String
}
impl Tagged for Int {
  fn tag(self: Int): String = "int"
}

fn describe[t : Tagged + Eq](x: t, y: t): String =
  if x == y { "same #{x |> tag()}" } else { "diff" }

fn main(): Unit / Stdout = Stdout.print(describe(1, 1))
```

Kind-side declarations — `theory T = { assoc, ... }`, `kind K :
Theory with <introducer>`, habitant introducers (`currency USD`,
`perm read`, `unit Newton = kg * m / sec^2`), and habitant slots on a
type head (`type Matrix[t]<m: Dim, n: Dim>`) — are covered in
`kai info kinds` and `kai info units`.

Visibility: no keyword keeps a declaration private to its file, `pub`
exports it, and `pub(pkg)` exports it to the modules of its own package
alone (`kai info packages`).

## Imports and effect opening

```kaikai
import loop                                     # whole module
import loop as lp                               # aliased
import loop.{while}                             # selective

effect Clock {
  now(): Int
}
use Clock                                        # open ops for bare names

fn read(): Int / Clock = now()                   # `now`, not `Clock.now`

fn main(): Int = 0
```

`import` brings in a module for the file that writes it: `import loop`
opens its public names bare, `import loop as lp` binds the qualifier
`lp` alone, and `import loop.{while}` brings `while` alone; picking a
name the module does not export is an error. Picking a sum type brings
its constructors too, except those the file picks by name from another
module: after `import a.{T, Busy}` and `import b.{U}`, `Busy` is `a`'s
even when `U` has one. `use E`
opens an effect's operations so they resolve by bare name, at file top
or inside any block. `use` takes an effect
(PascalCase) or a kind (`use kind Fiat`, see `kai info kinds`) —
never a module. `import ?name` is the dependency hole: the build stops
with an error naming the modules that export `name`, searching the
modules the file imports plus a few stdlib ones (`kai info holes`); a
bare `import ?` is rejected.

A bare name reaches the nearest binding of it, in this order: a local
binder (`let`, a parameter, a pattern binder), the file's own
declarations, its selective picks, its imported modules, a protocol
operation (the file's own protocols first, then those of its imports
and the core), a core module function. A name only a module the file
does not import declares is an error naming the import to add, even
when another file of the program imports it. A call checks
its arity on every rung — the piped value counts — and passes over a
binding of another arity, with a warning when that binding is one you
wrote:

```kaikai
fn min(xs: [Int]): Int = 100

fn main(): Unit / Stdout {
  let a = min([1])            # your `min`: 100
  let b = min(1, 2)           # Ord.min: 1 (warns: skips your min/1)
  let c = [1] |> min          # your `min`, called with one argument
  let d = max([3, 9])         # list.max: Some(9)
  let e = max(3, 9)           # Ord.max: 9
  Stdout.print("#{a} #{b} #{c} #{d} #{e}")
}
```

Qualify (`list.max(xs)`) to name the binding explicitly.

When two imports declare the same name, qualify the use — the
qualifier names the module the declaration comes from:

```kaikai
import trace
import protocols

type Box = { n: Int }

impl protocols.Show for Box { fn show(x: Box): String = "boxed" }
#   ^ protocol in an `impl` head

fn emit(): Unit / trace.Trace = trace.Trace.log("hi")
#              ^ effect in a row  ^ effect operation

fn main(): Unit / Stdout =
  handle { emit() } with trace.Trace {
#                          ^ effect in a handler head
    log(msg, resume) -> resume(Stdout.print(msg))
    checkpoint(name, resume) -> resume(())
  }
```

A qualifier is accepted on types, variant constructors (in expression
and pattern position), functions, constants, protocols in an `impl`
head and in `#[derive(...)]`, effects in a `handle … with` head, in an
effect row, and in effect operations. It is only a disambiguator:
`trace.Trace.log` and `Trace.log` name the same operation whenever the
bare name is unambiguous. A bare protocol in an `impl` head or a
`#[derive]`, and a bare type, effect, or constant anywhere in the root
file, that two imports export is an error naming both candidates —
unless a selective `import m.{T}` names it, which picks `m`'s. Each
module keeps its own declaration either way: two imports may each
declare `effect Emit`, and `with ea.Emit` / `ea.Emit.put(...)` reach
only `ea`'s.

## Tests

```kaikai
test "addition" {                               # builtin test block
  assert 1 + 1 == 2                             # run by `kai test`
}

fn main(): Int = 0
```

`test "..." { }`, `bench "..." { }`, and `check "..." with p: T { }`
(property test; `with` binds the generated inputs) are top-level
declarations, not function calls — see `kai info testing`.
`assert cond` checks a condition and takes an optional message
(`assert x == 42, "expected 42"`); it is a statement, legal in any
block, not only in test bodies.

## Attributes

Eight declaration-level `#[...]` meta-instructions exist —
`#[derive(...)]`, `#[unstable]`, `#[doc("...")]`, `#[constructor]`,
`#[must_use]`, `#[deprecated]` or `#[deprecated("use `x`")]` (before a
`fn`, `const`, `type`, `effect` or `protocol`: every use warns, with the
message when there is one; a deprecated type's constructors and a
deprecated protocol's operations warn with it, and a type a file never
writes warns where a value of it arrives), `#[specialize]` (before a generic `fn`, see
`kai info protocols`) and `#[native_stack]` (before an `extern "C" fn`,
see `kai info ffi`) —
plus the field-level `#[json(...)]` family and `#[c(member = "...")]` (a
field of an `extern "C"` struct that names its C type, see `kai info ffi`).
Attributes come BEFORE `pub`. An unrecognised attribute parses and is
silently discarded.

The attributes of one declaration are a set: write them in any order
(`kai fmt` keeps yours, one per line). Each must fit the declaration, and
only `#[must_use]` and unrecognised ones may repeat. The attribute that
opens the run is a module doc if it is a `#[doc]` followed by a blank or
comment line.

```kaikai
#[doc("Adds one to its argument.")]            # item doc, single line
pub fn addone(x: Int): Int = x + 1

#[doc("""
Multi-line doc. The body is CommonMark.
""")]
pub fn double(x: Int): Int = x * 2

#[derive(Eq, Show)]                            # structural impls
pub type Color = Red | Green | Blue

#[unstable]                                    # outside edition stability
pub fn experimental(): Int = 0

pub type Wallet = { owner: String, pin: Int }
#[constructor]                                 # enables Wallet("ana") —
pub fn wallet(owner: String): Wallet           #   call syntax on the
  = Wallet { owner: owner, pin: 0 }            #   TYPE name; importers may
                                               #   qualify it: mod.Wallet("ana")

fn main(): Int = addone(double(20)) + experimental() + Wallet("ana").pin
```

`#[must_use]` / `#[must_use("message")]` goes on a `type` declaration.
The compiler warns (`rule: must_use_discard`, the message in a `= note:` line) when a
statement discards a value of that type; `Result` and `Stream` carry it.
Close the value with `|> ignore` or `let _ =`, bind it, match on it, or
make it the block's result:

```kaikai
#[must_use("the fault is lost unless it is checked")]
type Checked = Checked(Int)

fn tag(n: Int): Checked = Checked(n)

fn main(): Unit / Stdout {
  tag(1) |> ignore
  let _ = tag(2)
  Stdout.print("ok")
}
```

On a record field, `#[json(rename = "wire")]` / `#[json(default =
<expr>)]` / `#[json(skip)]` steer `#[derive(Json)]` — a skipped field
needs a `default` or an `Option` type to decode.

A `#[doc(...)]` at file top, separated from the first declaration by a
blank line, is the **module doc** — at most one per file. One doc per
item; `#[doc(hidden)]` / `alias` / `since` forms do not exist yet
(post-1.0). Doc text is extracted by `kai info builtins --json`,
`kaic2 --doc-json`, and rides typed-hole reports (`--holes-json`).

## Doc comments

Consecutive `##` lines directly above a declaration, its attributes
included, are that declaration's documentation, exactly as
`#[doc("""...""")]` is: CommonMark, the text after `## `, lines joined
with newlines. `kai doc`, editor hover and `--holes-json` read either.

```kaikai
## The module doc: at the top of the file, before any declaration,
## and followed by a blank line.

## Adds one to its argument.
##
## ## Notes
## Indentation after `## ` is kept, and `#{x}` is plain text.
pub fn addone(x: Int): Int = x + 1

fn main(): Int = addone(41)
```

A declaration takes `##` or `#[doc]`, never both:

```kaikai-neg
## Said once.
#[doc("Said twice.")]
fn f(): Int = 1

fn main(): Int = f()
```

A run that no declaration follows (a blank line, a `test`, an `import`,
a line inside a body, or between an attribute and its `fn` / `type`) is
an ordinary comment, and `kai lint` reports it as
`dangling_doc_comment`. `###` opens an ordinary comment.
`kai fmt` rewrites `#[doc]` attributes as `##` runs.

## Reserved words

These words cannot name a function, binding, parameter, field or
effect operation; the parser rejects them with a "reserved word" error.

```text
and as assert axiom bench case check const effect else ensures extern false fn for handle if impl import lazy let match not or priv protocol pub requires test theory true type use var when where with
```

## Bindings

```kaikai
fn main(): Int / Stdout {
  let x = 42                                   # immutable
  let y: Int = 100                             # with annotation

  var counter := 0                             # local mutable cell
                                               # (State[Int] handler)
  counter := counter + 1                       # write needs `:=`
  let result = counter                         # naked read
  Stdout.print("x=#{x} y=#{y} c=#{result}")
  0
}
```

### Naming

Binders are `snake_case`: functions, parameters, fields, `var`/`let` and
every pattern binder; type parameters are lowercase too (`[t, e]`).
Types, variants, protocols, effects, units and kinds are `PascalCase`;
`const` names are `UPPER_SNAKE_CASE`, because a constant can appear in a
pattern, where a lowercase name would read as a binder. Writing a name
in the wrong case is a parse error that names the convention; `let Foo =
1` reads `Foo` as a constructor or constant pattern, and the error says a
binder must be lowercase when none exists.

A `let` pattern must match every value, unless an `else` says what the
block is worth when it does not (`kai info match`):

```kaikai
fn double(text: String): Int {
  let Some(n) = string.to_int(text) else 0      # `n` from here on
  n * 2
}

fn main(): Unit / Stdout = Stdout.print("#{double("4")} #{double("x")}")
```

## Local functions

`fn` in statement position declares a function for the rest of its
block. It sees its own name, so it may recurse, and it reads the
variables in scope where it is declared. Both body forms work.

```kaikai
fn sum_to(n: Int): Int {
  fn go(i: Int, acc: Int): Int =               # recursive, captures n
    if i > n { acc } else { go(i + 1, acc + i) }
  go(1, 0)
}

fn report(prefix: String): Unit / Stdout {
  fn line(k: Int): Unit / Stdout {             # block body
    Stdout.print("#{prefix}#{k}")
  }
  line(1)
  line(2)
}

fn main(): Unit / Stdout = report("sum=#{sum_to(3)} ")
```

- Parameters are annotated. The return type and effect row are
  optional, as for a private function; a row is written after a return
  type (`: Unit / Stdout`). `!` needs the return type.
- A function that captures nothing is a plain function. One that
  captures receives the captures as hidden arguments, and builds a
  closure only where it is used as a value. A self call in tail
  position is a loop.
- The name shadows an outer one as a `let` does, and is not visible
  before its declaration, so two local functions cannot call each
  other.
- A call takes labelled arguments by the parameter names; another name
  bound to the function does not.
- No type parameters (the enclosing function's are in scope), no
  contracts, no attributes, no `^` borrows.
- A function that calls itself cannot reach a handler alias
  (`with Eff as a`) declared outside it. A `var` is fine.
- One with effects that passes itself as a value writes its row.

## Lambdas

```kaikai
fn run_with(f: (Int) -> Int, x: Int): Int = f(x)

fn main(): Int {
  let f1 = x => x + 1                          # unary arrow
  let f2 = (a, b) => a * b                     # multi-arg arrow
  let r1 = run_with(. + 10, 5)                 # placeholder `.`: in a
                                               # call argument or a pipe stage
  let r2 = f1(1) + f2(2, 3) + r1
  r2
}
```

`(a, b) => ...` takes two arguments. To take one tuple apart, use the
block form, `{ (a, b) -> ... }` (§Trailing lambdas):

```kaikai
fn sums(ps: [(Int, Int)]): [Int] = ps | { (a, b) -> a + b }

fn main(): Int = 0
```

## Trailing lambdas

```kaikai
fn each_of[a, e](xs: [a], f: (a) -> Unit / e): Unit / e = match xs {
  []         -> ()
  [h, ...t]  -> { f(h); each_of(t, f) }
}

fn main(): Unit / Stdout {
  each_of([1, 2, 3]) { x ->                    # block lambda
    Stdout.print("got #{x}")
  }
}
```

A block lambda's parameter may be a tuple pattern, destructuring a
`Pair`/tuple argument inline instead of an explicit `let`:

```kaikai
fn main(): Unit / Stdout {
  let rows = ["a", "b", "c"]
  foreach(rows |> enumerate()) { (row, line) ->   # binds row, line from the Pair
    Stdout.print("#{row}: #{line}")
  }
}
```

The pattern binder is irrefutable: `(a, b)` over a `Pair` always
matches. A refutable pattern (e.g. `(Some(n))`) is rejected with a
non-exhaustive-match diagnostic. This destructuring is block-lambda
only — the arrow form `(a, b) => ...` stays a two-parameter lambda.

A call takes up to TWO trailing lambdas (`both { 1 } { 2 }` passes
two thunks), and the parens are optional when the lambda is the only
argument: `f { body }` is `f(() => body)` — the form `region { }` and
`handle { }` ride on.

## Control flow

```kaikai
import loop

fn classify(n: Int): String {
  if n == 0 {
    "zero"
  } else {
    match n {
      k if k > 0  -> "pos"
      _           -> "neg"
    }
  }
}

fn count_to(n: Int): Int / Stdout {
  var i := 0
  while { i < n } {
    Stdout.print("#{i}")
    i := i + 1
  }
  i
}

fn main(): Int / Stdout {
  Stdout.print(classify(0))
  Stdout.print(classify(5))
  let _ = count_to(3)
  0
}
```

`while` and `until` live in the `loop` stdlib package — `import loop`
at the top of the file makes them available.

There is no `for x in xs` loop. To run something for its effect on
every element, use the each-pipe `|!`: it calls the head type's `each`
and returns `Unit`, so it closes a `Unit` body. The map-pipe `|` builds
a new collection instead; dropping that value is a lint warning.

```kaikai
fn shout(xs: [String]): Unit / Stdout =
  xs |! println("#{.}!")

fn main(): Unit / Stdout = shout(["a", "b"])
```

## Pipes

Five pipes, each with one intent. See `kai info pipes` for the full
treatment.

```kaikai
fn double(x: Int): Int = x * 2
fn gt1(x: Int): Bool = x > 1
fn single(x: Int): [Int] = [x, x]
fn sub(a: Int, b: Int): Int = a - b

fn main(): Unit / Stdout {
  let a = 5 |> double                          # |> apply
  let b = [1, 2, 3] | double                   # | map (head-type)
  let c = [1, 2] || single                     # || flat-map
  let d = [1, 2, 3] |? gt1                     # |? filter
  let e = 5 |> sub(7, _)                       # _ placeholder
  Stdout.print("a=#{a} b len=#{b |> length()} c len=#{c |> length()} d len=#{d |> length()} e=#{e}")
  [1, 2, 3] |! println("#{.}")                 # |! each, returns Unit
}
```

`|!` runs its stage for its effect on every element. The stage must
return `Unit` (a `Nothing` stage is fine), the pipe returns `Unit`, and
no pipe may follow it.

A `|`, `||`, `|?` or `|!` stage owns every `.` on its right side: a bare
`.`, a `.` followed by a postfix chain (`.name`, `.a.b`, `.f(v)`), and
a `.` inside a `#{...}` body. They all stand for the same element.

A bare lambda stage ends at the next pipe, but a lambda that starts a
parenthesised group or an argument has a body that runs across the pipes
to the closing `)` or `,`: `xs | (o => o |> unwrap_or(0))` (see
`kai info pipes`).

```kaikai
fn is_leap(y: Int): Bool = y % 4 == 0 and (y % 100 != 0 or y % 400 == 0)
fn add(a: Int, b: Int): Int = a + b

fn main(): Unit / Stdout {
  [1900, 2000, 2024] |! println("#{.}: #{is_leap(.)}")
  let ys = [1, 2, 3] | add(., 10)              # [11, 12, 13]
  let big = [1, 5, 9] |? . > 3                 # [5, 9]
  println("#{ys} #{big}")
}
```

The closest stage owns a `.`. An explicit lambda or a handler is a
barrier: a `.` inside it belongs to a stage inside it, never to one
around it. `|>` is not a stage; it keeps `_`. Two nested stages that
both use `.` are an error — name one element with `x => ...`:

```kaikai-neg
fn main(): Unit / Stdout {
  let _ = [[1, 2], [3]] | (. | . + 1)           # error: both use `.`
}
```

```kaikai
fn main(): Unit / Stdout {
  let _ = [[1, 2], [3]] | (row: [Int]) => (row | . + 1)
}
```

Outside a stage nothing changes: a `.` in a call argument stands for a
lambda over the innermost argument (`run_with(. + 10, 5)`), so
`xs |> each(println(.))` passes `println` the identity function. Write
`xs |! println(.)` instead.

## Point-free sections

A leading `.` in function position is a point-free section: it stands
for a one-argument lambda whose body is the field or field path applied
to the implicit argument. There are no method sections: a call on the
element is a stage that writes the `.` as an argument.

```kaikai
type Addr = { city: String }
type Person = { name: String, addr: Addr }

fn main(): Unit / Stdout {
  let people = [Person { name: "ana", addr: Addr { city: "Hanga Roa" } }]
  let names  = people | .name                    # p => p.name
  let cities = people | .addr.city               # p => p.addr.city
  let lens   = (people | .name) | length(.)      # the stage owns the `.`
  let init   = people | .name |? starts_with(., "a")
  let upper  = Some("hi") | length(.)
  Stdout.print("ok")
}
```

A section is the placeholder `.` with a field chain, so on the right
side of `|`, `||`, `|?` or `|!` it is the stage's element like any other `.`,
a section nested in a call argument there included. Elsewhere it is a
function argument (`xs |> map(.name)`). A point-free section is unary; to
drop a positional argument, use the `|>` placeholder `_` instead — the two
do not mix in one section.

A `.f()` on its own line is a section too, never a call on the line
above. Left as a statement whose value is dropped it is a compile
error:

```kaikai-neg
fn main(): Unit / Stdout {
  let n = 3
  .to_string()                                 # error: a section whose
  Stdout.print("#{n}")                         #   value is discarded
}
```

## Effects

```kaikai
effect Greeter {
  greet(s: String): Unit
}

fn say(name: String): Unit / Greeter = Greeter.greet(name)

fn main(): Int / Stdout {
  let result = handle {
    say("world")
    42
  } with Greeter {
    greet(s, resume) -> { Stdout.print("hello #{s}"); resume(()) }
    return(x)        -> x
  }
  result
}
```

In a function type, the row appears after `/`: `: T / E1 + E2`.
Empty row means pure. A row after an arrow type binds to that arrow:
`fn f(): (Int) -> Int / Log` is pure and returns a closure that
performs `Log`, while `fn f(): ((Int) -> Int) / Log` performs `Log`
and returns a pure closure. A row label takes type args (`/ State[Int] +
Reader[String]`); a lowercase name is a row VARIABLE (`fn each[a, e](
xs: [a], f: (a) -> Unit / e) : Unit / e` — the tail stays open and
unifies with the caller's row); `/ ?e` is a row hole (`kai info
holes`); and a composed row can sit in type-arg position
(`Stream[Int, Stdout + Random]`).

A clause that only resumes is written `op(args) = value`, which means
`op(args, resume) -> resume(value)`; `->` stays for clauses that control
`resume`, and both mix in one handler. A further `with` wraps the handle
before it, so the first is the innermost:

```kaikai
effect Ask { ask(): Int }
effect Log { say(s: String): Unit }

fn main(): Unit / Stdout {
  let n = handle {
    Log.say("asking")
    Ask.ask()
  } with Ask {
    ask() = 41
  } with Log {
    say(s) = Stdout.print(s)
  }
  Stdout.print("#{n}")
}
```

More handler surface (all in `kai info effects`): `with E as name`
rebinds the capability as a first-class value (ops go through the
rebound name — the way to nest two handlers of one effect);
`with State[Int](0)` passes type args and an initial state; clauses
may be preceded by a `var`/`let` prelude; `state` and `log` are two
spellings of the handler-state binder; and an `effect` declaration
may close with `default { }` clauses (the handler of last resort,
where the `$name(...)` compiler-intrinsic call form appears, e.g.
`$extern_handler("sym")`).

A handler may also carry `initially { }` (runs once at installation; its
value becomes the handler state, read as `state`) and `finally { }`
(runs on every path that unwinds the scope — normal exit, an abandoned
`resume`, cancellation; not `panic`). `initially` and the `(init)` form
fill the same slot, so a handler uses one or the other.

```kaikai
effect Guard { step(): Unit }

fn main(): Int / Stdout = handle {
  Guard.step()
  0
} with Guard {
  initially { 7 }
  finally   { Stdout.print("closed #{state}") }
  step(resume) -> resume(())
  return(x)    -> x
}
```

## Literals and operators

```kaikai
type Color = Red | Green | Blue

fn main(): Unit / Stdout {
  let n = 42 + 0xFF + 0b1010                   # numbers (also 0XFF, 0B1010)
  let sep = 1_000_000 + 0xDEAD_BEEF            # `_` digit separator, any base
  let r = 3.14 + 2.5e-2                        # reals
  let w = 42i32 + 7i32                         # fixed-width: i32/u32/
  let big : Int128 = 9223372036854775808i128   #   u64/i128 suffixes
  let hx = 0xFFi32 + 0b1010i32                 # width suffix on any base
  let z = 2.5i                                 # imaginary -> Complex
                                               #   (42i, 1.0e3i also lex)
  let c = 'A'                                  # chars (Unicode scalar
  let acc = 'á'                                #   value; 'á' '▸'
  let emo = '\u{1F389}'                        #   '\u{1F389}' all lex)
  let s = "hello, #{n}"         # interpolation
  let xs = [1, 2, 3]                           # list
  let r1 = [1..10]                             # range
  let r2 = [1, 3..10]                          # stepped range: the
                                               #   step is 3 - 1
  let r3 = ['a'..'e']                          # a range of Chars
  let opt = Some(42)                           # variant
  let combined = [1, 2] ++ [3, 4]              # ++ concat (right-assoc)
  let all = variants[Color]()                  # enumerate ctors of a
                                               #   nullary sum type
  Stdout.print("n=#{n} s=#{s} xs len=#{xs |> length()} r1 len=#{r1 |> length()} r2 len=#{r2 |> length()} r3 len=#{r3 |> length()} combined len=#{combined |> length()} colors=#{all |> length()}")
  match opt {
    Some(v) -> Stdout.print("v=#{v}")
    None    -> Stdout.print("none")
  }
}
```

A trailing comma is allowed in list, tuple, record, map, and set
literals (`[1, 2, 3,]`).

A range walks `Int` or `Char`, and every element it names has that one
type: `['a'..'e']` is `[Char]`, by code point, and `['a', 'c'..'k']`
steps by two. `['a'..5]` is a type error.

`[a..<b]` stops before `b`: it runs from `a` up to `b - 1` and is empty
when `b <= a`. It is written wherever `[a..b]` is, with a step
(`[0, 2..<8]` is 0, 2, 4, 6; `[10, 8..<0]` stops above 0), after
`lazy`, in a slice `v[a..<b]` and as a pattern (`0..<10`). An exclusive
range needs its end.

```kaikai
fn digit(n: Int): Bool = match n {
  0..<10 -> true
  _ -> false
}

fn main(): Unit / Stdout {
  [0..<3] |! println("#{.}: #{digit(.)}")
}
```

A stepped range shows its first two elements: `[first, second..last]`
steps by `second - first` and stops at the last element that does not
pass `last` (`[1, 3..10]` is 1, 3, 5, 7, 9). The sign of the step gives
the direction (`[10, 8..0]` descends). A step of zero is an error: at
compile time when the two elements fix it, at run time otherwise.

`lazy [...]` writes a `Seq`, a lazy sequence whose cells are evaluated
when read and at most once. The bracket is a list or a range, and here
alone a range may have no end; a spread is the rest of the sequence and
comes last. Everything inside is pure. The type lives in the `seq`
module, which the file imports; `kai info seq` has the full treatment.

```kaikai
import seq

fn main(): Unit / Stdout {
  let abc = lazy [1, 2, 3]                     # a Seq of three cells
  let more = lazy [0, ...abc]                  # spread: the rest, last
  let nat = lazy [0..]                         # endless: 0, 1, 2, …
  let odd = lazy [1, 3..]                      # endless, stepped
  let few = lazy [2, 4..10]                    # a range with an end
  let abcs = lazy ['a'..]                      # a range of Chars
  Stdout.print(show(to_list(more)) ++ show(to_list(few)) ++ show(to_list(take(abcs, 2))))
  Stdout.print(show(to_list(take(nat, 3))) ++ show(to_list(take(odd, 3))))
}
```

A range with no end is legal only after `lazy`:

```kaikai-neg
fn main(): Int {
  let nat = [0..]                              # error: a list has an end;
  0                                            #   write `lazy [0..]`
}
```

List-PATTERN destructuring (`[head, ...tail]`) parses where a pattern
is expected — `match` arms and fn clauses. A `let` takes only a
pattern that every value matches, so `let [h, ...t] = xs` is rejected. In EXPRESSION position `...` is the list spread:
`[...xs, 3, 4]` / `[0, ...xs]` build a new list splicing `xs` in
place — multiple spreads, any position. See the
[Patterns section](#patterns-highlights-see-kai-info-match).

`Map` and `Set` have their own literals (`%{ }` / `%[ ]`) — see the
[Collections section](#collections).

### String and char escapes

Both `"..."` and `'c'` accept exactly these, and **nothing else**:

| Escape | Meaning |
| --- | --- |
| `\n` `\t` `\r` | newline, tab, carriage return |
| `\0` | NUL — never consumes following digits, so `"\012"` is NUL, `1`, `2` |
| `\\` `\"` `\'` | backslash, double quote, single quote |
| `\xHH` | **exactly** two hex digits — one raw BYTE |
| `\u{H..H}` | 1–6 hex digits — a codepoint, UTF-8 encoded |

`\xHH` names a byte and `\u{...}` names a codepoint: `"\xE9"` is the
single byte 0xE9 (not valid UTF-8 on its own), while `"\u{E9}"` is the
two bytes 0xC3 0xA9 that encode `é`. In a char literal both name the
scalar directly, so `'\u{2603}'` is U+2603 and `'\x41'` is `'A'`.

Anything else is a compile error, including the C escapes kaikai does
NOT have: octal (`\101`), `\a`, `\b`, `\f`, `\v`, `\?`, and
variable-width `\xH...`. Write the byte as `\xHH` instead — `\a` is
`\x07`, `\b` is `\x08`, `\v` is `\x0B`, `\f` is `\x0C`. An unknown
escape is never silently reduced to the escaped character.

`\u{...}` rejects UTF-16 surrogates (`\u{D800}`–`\u{DFFF}`) and
anything above `\u{10FFFF}` at compile time.

A string carries its length, so an embedded NUL is a byte like any
other: `"a\0b"` has length 3. The operating system ends a name at the
first NUL, so a path, variable name or value, host or process argument
that holds one is refused with the operation's own error, and so is a
name longer than the system takes; neither is ever cut.

A `#{...}` body is an ordinary expression: the names, types and imports
it uses are checked as they are outside the string, and an error points
at the place inside the literal. A type's `where` predicate is the one
position where a string cannot interpolate.

Inside a pipe stage, a `.` in a body is the stage's element:
`people | println("#{.name}: #{.age}")`. Outside any stage it is an
error at its column inside the string. A body is not a barrier, but a
lambda written in one is.

A top-level `:` in a body starts a format spec: `#{n:5}` pads to a width
(right-aligned for every type, strings included; the width counts codepoints, as Go's `fmt` counts runes, not bytes and not display columns, so combining marks and wide CJK count by codepoint; `#{s:<10}` for left), `#{n:05}` zero-pads (`-0042`), `#{s:<10}` / `#{s:>10}` /
`#{s:^10}` align, `#{x:.2}` renders a `Real` with 2 decimals (exact binary value, half-even, as `printf("%.2f")`), and
`#{x:8.2}` combines them. A `Real` with a unit keeps its unit suffix as `#{x}` prints it (`#{v:.2}` is `10.44 m/sec`), and a width pads the whole rendered text. The spec lowers to `format_spec.fixed` (module `text.format_spec`, loaded only
by a file that uses a spec, no import needed) and the codepoint pads `format_spec.pad_*`, so `.N` on a
non-`Real` is a type error located at the spec, and a malformed spec is a
parse error. A `:` inside brackets (`Foo { x: 1 }`, `%{ "k": v }`, a lambda
parameter, a nested string) is not a spec. Hex, binary and thousands
separators are not specs.

### Multi-line strings (`"""`)

`"""..."""` is a string literal that spans lines and interpolates
`#{...}` like `"..."` does. It works in any expression position (not
only inside `#[doc]`). Embedded `"` and `""` need no escaping.

```kaikai
fn help_text(version: Int): String = """usage: mark v#{version}

  mark <file.md>"""

fn main(): Unit / Stdout = Stdout.print(help_text(2))
```

The literal is byte-exact: the newline after the opening `"""` is
KEPT and nothing is dedented, so `"""` + newline + `AB"""` is
`"\nAB"` (length 3). Start the text right after the opening
delimiter to avoid a leading blank line, and column-0-align the body
unless the indentation is wanted.

### Regex literals (`~r/.../`)

`~r/pattern/` compiles a regex at the use site (desugars to
`regexp.compile_or_panic("pattern")`; `import regexp` required). A
first-class expression in any position. `#` cannot appear in the
body. Matching is by codepoint with leftmost-first (Perl/RE2)
captures, and match offsets are byte offsets. The supported subset
and its size limits are in the `regexp` module doc.

```kaikai
import regexp

fn main(): Unit / Stdout {
  let re = ~r/^[a-z]+$/
  let lbl = if regexp.matches("abc", re) { "yes" } else { "no" }
  Stdout.print(lbl)
}
```

Operators by precedence (looser at the bottom):

```text
postfix       f(args)  a.b  a[i]  a[i..j]  expr!  trailing-lambda
power         a ^ b                                  (right-assoc)
unary         -x  not x
multiplicative *  /  %
additive      +  -
concat        ++                                     (right-assoc)
default       a ?? b                                 (right-assoc, Option only)
comparison    ==  !=  <  >  <=  >=                   (non-associative)
logical and   and                                    (short-circuit)
logical or    or                                     (short-circuit)
pipes         |>  |  ||  |?  |!                      (left-assoc)
```

`a < b < c` is a syntax error (non-associative). Use `a < b and b < c`.
Boolean operators are the keywords `and`, `or`, `not` — not `&&`,
`||`, `!`. (`||` is the flat-map pipe; `!` is postfix Option/Result
propagation; prefix `&` and `@` are the `Ref` make/deref sigils —
see [Capability sugar](#capability-sugar).) `a[i..j]` slices a `Vec`
by range (`kai info vec`).

### Fixed-width integers

Besides `Int` (64-bit) and `Real`, there are four fixed-width integer
types written with a literal suffix: `42i32` (`Int32`), `42u32`
(`UInt32`), `42u64` (`UInt64`), `42i128` (`Int128`). They are
kind-distinct from `Int` — an `Int32` does not unify with an `Int`, so
mixing them is a type error; convert explicitly with `int_to_int32` /
`int32_to_int` (and `int_to_uint32`, `int_to_uint64`, `int_to_int128`
with their inverses). Arithmetic
(`+ - * / %`) wraps two's-complement in the width; `/`/`%` are signed for
`Int32`, unsigned for `UInt32`/`UInt64`, and trap on a zero divisor.
Comparisons are signed/unsigned per width, and `Show` / `Eq` / `Ord` /
`Hash` work on each. The ranges decide which width a value needs:

| type | range |
| --- | --- |
| `Int32` | −2^31 … 2^31−1 |
| `UInt32` | 0 … 2^32−1 |
| `Int` | −2^63 … 2^63−1 |
| `UInt64` | 0 … 2^64−1 |
| `Int128` | −2^127 … 2^127−1 (~38 digits) |

So a SIGNED literal above 2^63−1 is written `…i128`; an unsigned one up
to 2^64−1 takes `…u64`, which holds it exactly without reaching for
`Int128`. The suffix
attaches to a decimal/hex/bin literal with no intervening space
(`0xFFi32`, `0b1010u8`); `42i` without a width stays a complex
literal, and there is no `i64` suffix (`Int` is already 64-bit — a
stray `42i64` lexes as the complex literal `42i` followed by `64`, a
parse error).

In an `extern "C"` signature these widths marshal honestly: `Int32`
crosses as C `int32_t`, `UInt32` as `uint32_t`, `UInt64` as `uint64_t`.

The `u8` suffix writes a `Byte` (`200u8`); a value outside `0..255` is a
compile-time error. Byte arithmetic (`+ - * / %`) wraps at 8 bits
(`250u8 + 10u8` is `4`), comparisons work, and `/`/`%` trap on a zero
divisor; Byte literals also match as patterns (`match b { 0u8 -> … }`).
The `d` suffix writes a `Decimal` (`19.99d`, `42d`),
folding the exact `{ raw, scale }` from the source digits; past the
`Int128` carrier it errors, pointing at `DecimalBig`. `Decimal` is a
stdlib type, so a file that writes it — by suffix or by name — has
`import decimal` (under any name: `import decimal as dec` works).

### Context-driven minting

A numeric literal with no suffix coins to the type its context demands,
exactly, at compile time. An annotation is the trigger: `let a: Decimal
= 0.2` is born an exact `Decimal` (not a rounded float), `let a:
DecimalBig = 3.14159265358979323846` keeps every digit, `let x: BigInt =
5` builds a `BigInt` with no `n` suffix, and `let w: UInt32 = 40` mints a
`UInt32`. A call argument is a trigger too: `double_byte(5)` with a `Byte`
parameter mints `5` to `Byte`, and `double_byte(256)` is a range error. The lattice is by lexical shape: an integer literal reaches
`Int`/`Int32`/`UInt32`/`UInt64`/`Int128`/`Byte`/`Decimal`/`DecimalBig`/
`BigInt`/`Real`; a point literal (`0.2`) reaches only `Real`/`Decimal`/
`DecimalBig` — `let n: Int = 0.2` (or `3.0`) is an error, never a
truncation.

A negated literal is minted like a plain one, in the same positions: `-1`
under `Int128` is an `Int128`, and under `Byte`, `UInt32` or `UInt64` it is
a compile error.

Minting fires ONLY when the context type is concrete. Passed to a type
variable, an integer defaults to `Int` and a point literal to `Real`,
then unifies as usual: `f(5)` where `fn f[a](x: a)` sends `5` in as
`Int`. There is no "any numeric type" obligation that travels — to reach
another type at such a call, annotate or use a suffix (`f(5u8)`).

The other operand of a binary operator is a context too. With
`x: Int128`, the `1` in `x + 1`, `1 + x` or `x < 0` is an `Int128`, and
a literal that does not fit is a compile error. Two literals keep the
defaults, and a literal beside an `Int` keeps the type its shape gives
it (`n + 0.5` with `n: Int` is a type error). An operator declared over
mixed types still receives the literal at its default type.

```kaikai
import decimal

fn next(x: Int128): Int128 = x + 1

fn main(): Unit / Stdout {
  let d : Decimal = 2.5
  println("#{next(41)} #{next(0) == 1} #{d * 2 == 5}")
}
```

### Arbitrary-precision integers (`BigInt`)

`BigInt` (`stdlib/math/bigint.kai`) is an arbitrary-precision signed
integer — pure kaikai, no external dependency. It is an opt-in stdlib
type, so reach for it with `import math.bigint`; the `n` suffix needs
that import too, under any name. The `n` literal suffix
builds a `BigInt` from the digits directly: `99n` is `99`, and the
suffix folds the digit string exactly, so literals of any magnitude
work — `340282366920938463463374607431768211456n` is the exact value,
not a wrapped one. (A plain `Int` literal past `Int` range is a
compile-time error that points you here.)

```kaikai
import math.bigint

fn main(): Unit / Stdout {
  let a = 1000000007n                          # `n` suffix → BigInt
  let sq = bigint.mul(a, a)                    # exact, even past 2^64
  Stdout.print(show(sq))                       # Show renders decimal
  let big = 340282366920938463463374607431768211456n   # past i64, exact
  Stdout.print(bigint.to_string(bigint.add(big, a)))
}
```

`BigInt` is sign-magnitude with an inline fast path: values in `Int`
range stay unboxed; larger values use a heap limb array. `add`, `sub`,
`mul`, `divmod`, and `compare` are exact; `Show`, `Eq`, `Ord`, and
`Hash` are implemented (`Eq`/`Hash` agree because every integer has one
canonical form). It is distinct from the fixed-width types above — those
wrap at a fixed width; `BigInt` never overflows.

### Arbitrary-precision decimal (`DecimalBig`)

`DecimalBig` (`stdlib/decimal_big.kai`) is fixed-point with a `BigInt`
carrier — `{ raw: BigInt, scale: Int }`, value `raw / 10^scale`. Unlike
`Decimal` (`stdlib/decimal.kai`, an `Int128` carrier that tops out near
38 digits), it has no width or scale ceiling: `add`, `sub`, and `mul`
are total, `div` takes an explicit truncating target scale.

```kaikai
import decimal_big as db

fn main(): Unit / Stdout =
  match db.parse("123456789012345678901234567890.123456789") {
    Some(d) -> Stdout.print(show(db.mul(d, db.from_int(2))))   # exact
    None    -> Stdout.print("parse error")
  }
```

`Show`/`Eq`/`Ord` are scale-independent (`1.5` equals `1.50`).

### Exact rationals (`Rational`)

`Rational` (`stdlib/rational.kai`) is `{ num: BigInt, den: BigInt }`
kept canonical: positive denominator, sign in the numerator, reduced to
lowest terms by `gcd` at every construction. `add`, `sub`, `mul`, `div`,
and `recip` stay exact and reduced.

```kaikai
import rational as rat
import math.bigint

fn main(): Unit / Stdout {
  let half  = rat.make(bigint.from_int(1), bigint.from_int(2))
  let third = rat.make(bigint.from_int(1), bigint.from_int(3))
  Stdout.print(show(rat.add(half, third)))                    # 5/6
}
```

`make` panics on a zero denominator; `recip`/`div` return `Option` when
the divisor is zero. `Show` renders `num/den` (whole numbers drop the
denominator).

## Collections

kaikai builds every collection the same way: a literal that names what
it builds by itself, a runtime constructor `X.from(list)`, and `to_X`
functions to cross between the immutable and mutable siblings. A literal
is **always** an immutable, pure value; the crossing to a mutable
collection is an explicit, local token.

### Literals — immutable, pure

`%{ k: v }` is an immutable `Map`; `%[ e ]` an immutable `Set`. The
delimiter discriminates with no ambiguity, so `%{}` and `%[]` are the
distinct empties. `...` spreads the immutable sibling — a single spread,
first; later entries override (last write wins). `m[k]` reads a `Map`
and returns `Option[v]`.

The literals need no import. Naming the `Map` or `Set` type, or calling
a `map.` or `set.` function, imports `collections.map` or
`collections.set` as usual.

```kaikai
import collections.map
import collections.set
import core.io

fn main(): Unit / Stdout {
  let m = %{ "a": 1, "b": 2 }                  # Map  (immutable, pure)
  let s = %[ 1, 2, 3 ]                          # Set  (immutable, pure)
  let em : Map[String, Int] = %{}              # empty Map
  let es : Set[Int] = %[]                       # empty Set
  let n = %{ ...m, "c": 3, "a": 9 }            # spread first; "a" -> 9
  let t = %[ ...s, 4, 5 ]                       # spread then add
  let hit = match m["a"] { Some(v) -> v  None -> 0 }   # m[k] : Option[v]
  println("#{hit} #{map.size(n)} #{set.size(t)} #{map.size(em)} #{set.size(es)}")
}
```

A `Map` literal is immutable, so an indexed write `m[k] := v` is a
compile error — use `map.put(m, k, v)` and rebind. To mutate in place,
cross to a `HashMap` first (see *Immutable and mutable* below).

### Building from a runtime list

One verb `from` per module turns a list into a collection. `array.from`
needs no caller sentinel — the element type is inferred from the input,
and an empty list still yields a length-0 array of the right type.

```kaikai
import collections.map
import collections.set
import core.io

fn main(): Unit / Stdout + Mutable {
  let m = map.from([Pair { fst: "a", snd: 1 }, Pair { fst: "b", snd: 2 }])
  let s = set.from([10, 20, 30])
  let a = array.from([1, 2, 3])                 # element slot inferred
  println("#{map.size(m)} #{set.size(s)} #{array_length(a)}")
}
```

### Immutable and mutable

`Map`/`Set` (literal, persistent, pure) and `HashMap`/`HashSet`
(hash-backed, `Mutable`) are separate types. The four `to_X` functions
(`collections.convert`) are the only crossing, and each makes the
mutability decision visible at the call site — never driven by a remote
annotation.

```kaikai
import collections.map
import collections.set
import collections.hashmap
import collections.hashset
import collections.convert
import core.io

fn main(): Unit / Stdout + Mutable {
  let m = %{ "a": 1, "b": 2 }
  let h = m |> to_hashmap()                        # Map -> HashMap (mutable)
  hashmap.put(h, "c", 3)                        # mutate the open handle
  let frozen = h |> to_map()                       # HashMap -> Map (freeze)
  let s = %[ 1, 2, 3 ]
  let hs = s |> to_hashset()                       # Set -> HashSet
  hashset.add(hs, 4)
  let fs = hs |> to_set()                          # HashSet -> Set
  println("#{map.size(m)} #{map.size(frozen)} #{set.size(s)} #{set.size(fs)}")
}
```

The source `m` and `s` are untouched: `map.size(m)` stays `2`,
`set.size(s)` stays `3`. The `Mutable` effect rides only the functions
that open a mutable handle.

### Why the `%` sigil and the `:` separator

Bare `{ }` and `[ ]` are already taken — a record/block and a list — so
a map or set literal carries a `%` prefix to stay unambiguous in one
token of lookahead. The `%` opens a literal only in primary position;
infix `a % b` is still modulo. The map separator is `:` (not `=>`,
which is the lambda arrow), matching the `k: v` shape records and type
annotations already use.

## Records

```kaikai
type Point = { x: Int, y: Int }

fn make_point(x: Int, y: Int): Point = Point { x, y }        # punning

fn area_at_origin(p: Point): Int = match p {
  { x: 0, y: 0 } -> 0                                        # match values
  { x, y }       -> x * y                                    # pattern punning
}

fn main(): Int / Stdout {
  let p = Point { x: 3, y: 4 }                               # type prefix REQUIRED
                                                             # in expression position
  let q = Point { 3, 4 }                                     # positional: fields in
                                                             #   declaration order
  let r = Point { ...p, x: 10 }                              # spread: one, first;
                                                             #   named overrides win
  let s = { ...p, y: 7 }                                     # update: `p` says the type
  Stdout.print("p.x=#{p.x} q.y=#{q.y} r.x=#{r.x} s.y=#{s.y}")
  area_at_origin(p)
}
```

A braced literal is positional when its first entry is not a bare name
(`Point { a + 1, b }`). In a positional literal, a bare name spelled like
a field of another slot is an error, because it reads as a pun but is not
one: `Point { y + 0, x }` is rejected; write `Point { x: ..., y: ... }`.

`{ ...p, x: v }` is a copy of `p` with the named fields replaced. An
override may name a field of a field, to any depth, and paths may share
a prefix; `T { ...p, a.b: v }` takes paths too. `{ ...p, x: }` is
`{ ...p, x: x }`, the pun of a labelled argument.

```kaikai
type Address = { city: String, zip: Int }
type User = { name: String, address: Address }

fn move_to(u: User, city: String, zip: Int): User =
  { ...u, address.city: city, address.zip: zip }

fn main(): Unit / Stdout {
  let u = User { name: "ann", address: Address { city: "Paris", zip: 1 } }
  Stdout.print(move_to(u, "Lima", 2).address.city)
}
```

The record is the type of the spread value, so that type has to be known
there. Where braces open a block (a function body without `=`, an `if`
branch) they stay a block: write `fn f(p: P): P = { ...p, x: 1 }`.

A record literal may qualify the type through a module alias
(`geo.Point { x: 1, y: 2 }`), and a record pattern may carry the
type prefix too (`Point { x: 0, y } ->`).

A record is also built with parentheses, by position or by label:

```kaikai
type Point = { x: Int, y: Int }

fn main(): Int {
  let x = 1
  let y = 2
  let a = Point(1, 2)                    # fields in declaration order
  let b = Point(y: 2, x: 1)              # by name, in any order
  let c = Point(x:, y:)                  # pun: `x:` is `x: x`
  let Point(x: ax, ..) = a               # pattern by label, `..` drops the rest
  let Point(_, by) = b                   # pattern by position: every field
  ax + by + c.x
}
```

A bare `Point(x, y)` is positional, never a pun. When the type has a
`#[constructor]`, `T(args)` calls it instead of filling the fields.

## Labelled arguments

A call to a declared function (a local `fn` included), record, variant,
effect operation or protocol operation may name its arguments after the parameter or field
names. Labels go in any order; positional arguments come first, then
labelled ones; a trailing block takes the free parameter. A pipe passes
its left side as the first argument. There are no default values, so
every parameter is still given once.

```kaikai
type Shape = Circle(r: Int) | Rect(w: Int, h: Int)    # named payloads

fn area(s: Shape, scale: Int): Int = match s {
  Circle(r:) -> 3 * r * r * scale        # pun in a pattern
  Rect(w: w, ..) -> w * scale            # without `..`, name every payload
}

fn main(): Int =
  area(scale: 2, s: Rect(h: 3, w: 4)) + (Circle(1) |> area(scale: 1))
```

A variant names all of its payloads or none; one that names none takes no
labels. Names do not add field access: read a payload with a pattern. A
function *value* (a local `fn` bound to another name included) takes no
labels. Arguments are evaluated in the order written.

When several functions of one name order the labels differently, the value
each takes first picks the one, as the first argument of a positional call
does; when that leaves none or more than one, qualify the call.

`x |> T(..)` builds a record, or calls a `#[constructor]` or a variant,
with `x` first: `1 |> Point(2)` is `Point(1, 2)`.

A variant (or function) whose single argument is `Unit` may be called
with none: `Ok()` is `Ok(())`, as an expression and as a pattern.

## N-tuples

`(a, b)`, `(a, b, c)`, `(a, b, c, d)` desugar to `Pair`, `Triple`,
`Quad` records, and the type prints as `(a, b)`. `.0`, `.1`, `.2` and
`.3` read the elements in order; `.fst`, `.snd`, `.trd` and `.frt` name
the same four. `t.0.1` is two projections, and `| .0` is a point-free
section.

```kaikai
fn make_pair(): (Int, Int) = (10, 20)
fn make_triple(): (Int, Int, Int) = (1, 2, 3)

fn main(): Unit / Stdout {
  let pr = make_pair()
  let tr = make_triple()
  Stdout.print("pair=#{pr.fst},#{pr.snd}")
  Stdout.print("triple=#{tr.0},#{tr.1},#{tr.2}")
}
```

`(e)` is grouping; never a 1-tuple. `()` is the unit value. Arity
stops at 4 — a 5-tuple is an error; reach for a record.

## Patterns (highlights — see `kai info match`)

```kaikai
type Point = { x: Int, y: Int }

fn first(xs: [Int]): Option[Int] = match xs {
  []             -> None                        # empty list
  [x, ..._]      -> Some(x)                     # head + ignored rest
}

fn sign(n: Int): String = match n {
  0  -> "zero"                                  # int literal
  -1 -> "minus-one"                             # negative literal
  k if k > 0 -> "pos"                           # `if` guard (plain match)
  _  -> "neg"
}

fn origin(p: Point): Bool = match p {
  { x: 0, y: 0 } -> true                        # record pattern w/ values
  _              -> false
}

fn swap(pr: (Int, Int)): (Int, Int) = match pr {
  (a, b) -> (b, a)                              # tuple pattern
}

fn list_info(xs: [Int]): String = match xs {
  whole as [_, ...]  -> "non-empty len=#{whole |> length()}"
                                                # `as` binds the entire
                                                # scrutinee; bare `...`
                                                # ignores the tail without
                                                # naming it
  []                 -> "empty"
}

fn size_class(n: Int): String = match n {
  1..9    -> "small"                            # range pattern (Int or
  -9..0   -> "neg"                              #   Char literals, incl.
  _       -> "big"                              #   negative bounds)
}

fn addboth(a: Int, b: Int): Int = match a, b { # multi-scrutinee match:
  0, y          -> y                            #   up to 4 scrutinees, one
  x, y if x < 0 -> y                            #   pattern list per arm
  x, y          -> x + y                        #   (plain-match `if` guard)
}

fn main(): Unit / Stdout {
  match first([1, 2, 3]) {
    Some(n) -> Stdout.print("first=#{n}")
    None    -> Stdout.print("empty")
  }
  Stdout.print(sign(-1))
  Stdout.print(list_info([1, 2]))
  Stdout.print(size_class(4))
  let pr = (5, 7)
  let { fst, snd } = pr                         # anonymous record pattern
                                                #   on a let LHS
  let _ = origin(Point { x: 0, y: 0 })
  let _ = swap((1, 2))
  Stdout.print("sum=#{addboth(fst, snd)}")
}
```

Alternatives, the `..` rest of a record, and the `is` test:

```kaikai
type Point = { x: Int, y: Int }

type Color = Red | Blue | Green

fn warm(c: Color): Bool = match c {
  Red          -> true
  Blue | Green -> false                         # or-pattern, any depth
}

fn on_axis(p: Point): Bool = p is { x: 0, .. } | { y: 0, .. }

fn main(): Unit / Stdout {
  Stdout.print("#{warm(Red)} #{on_axis(Point { x: 0, y: 3 })}")
}
```

Literal patterns (`0`, `-1`, `"hi"`, `'c'`, `true`, and fixed-width
forms like `0u8` / `42i32`), record patterns (`{ x: 0, y }`), and
tuple patterns (`(a, b)`) all appear in `match` arms, `let` LHS, and
fn parameters. A variant pattern may be module-qualified
(`geo.Ctor(x)`). The guard keyword of a `match` arm is `if`.

Over a union type (`type QueryErr = IdentityError | AuthError`) an
arm may NARROW by type — `ie : IdentityError -> ...` binds `ie` at
the narrowed component; an inline refinement also fits (`n : Int
where > 0 ->`). Holes (`?` / `?name`) are legal in pattern position
too (`kai info holes`, `kai info match`).

## Postfix `!` — Option/Result propagation

```kaikai
fn lookup_a(): Option[Int] = Some(3)
fn lookup_b(): Option[Int] = Some(4)

fn add_them(): Option[Int] {
  let a = lookup_a()!                          # unwrap or early-return None
  let b = lookup_b()!
  Some(a + b)
}

fn main(): Unit / Stdout = match add_them() {
  Some(n) -> Stdout.print("sum=#{n}")
  None    -> Stdout.print("none")
}
```

The dispatch (Option vs Result) is by the type the typer assigns to
the expression; the enclosing function's return type must match.

## `??` — default for an Option

`o ?? d` is `o` when it is `Some`, else `d`. The left side must be an
`Option[a]` and the right side is checked against `a`; the result is
`a`. A `Result` is converted first with `ok(r) ?? d`, so the place an
error is dropped stays visible.

The right side is a branch, not a thunk: it runs only on `None`, its
effects join the enclosing row, and `o ?? f()!` propagates from the
enclosing function.

```kaikai
fn parse(s: String): Option[Int] = string.to_int(s)

fn main(): Unit / Stdout {
  let none: Option[Int] = None
  Stdout.print(show(parse("12") ?? 0))         # 12
  Stdout.print(show(none ?? 7))                # 7
  Stdout.print(show(none ?? none ?? 9))        # right-assoc: none ?? (none ?? 9)
  Stdout.print(show(none ?? 1 + 2))            # 3: none ?? (1 + 2)
  Stdout.print(show(none ?? 0 == 0))           # true: (none ?? 0) == 0
  Stdout.print(show([Some(1), None] | . ?? 0)) # [1, 0]: a map stage
}
```

`??` binds tighter than comparison and looser than `++`, so the right
side takes everything tighter: `n ?? 0 + 1` is `n ?? (0 + 1)` and
`s ?? "" ++ "!"` is `s ?? ("" ++ "!")`. `a ?? false or c` is
`(a ?? false) or c`. A `??` at the start of the next line continues the
expression. In a lambda, `x => x ?? 0` keeps `??` in the body.

Errors with their own message: a `Result` or other non-Option on the
left, a right side that is not the inner type, `o! ?? d` (the `!` has
already unwrapped), and `x |> f() ?? d`, where `??` would become the
`|>` stage: write `(x |> f()) ?? d`.

## Units of measure

```kaikai
unit m
unit s

fn area(w: Real<m>, h: Real<m>): Real<m^2> = w * h
fn area_of[u: Measure](w: Real<u>, h: Real<u>): Real<u^2> = w * h

fn main(): Unit / Stdout {
  let g = 9.81<m/s^2>                          # literal with unit
  let t = 2.0<s>
  let v = g * t                                # inferred Real<m/s>
  let a1 = area(3.0<m>, 4.0<m>)
  let a2 = area_of(3.0<s>, 4.0<s>)
  Stdout.print("ok")
}
```

`^` is the power operator. The exponent MUST be `Int` (literal or
non-literal); the base may be `Int`, `Real`, or `Real<u>`. The result
keeps the base type, with the unit lifted to `u^n` when the base is
dimensioned (in that case `n` must be an `Int` literal — there are no
dependent units). For `Int` base, negative exponents truncate to `0`;
for `Real` base, negative exponents compute `1.0 / base^|e|`. There
is no `Real ^ Real` operator; for non-integer exponents use a stdlib
helper (e.g. `Numeric.pow_int` for the `Int`-exponent case in
`stdlib/math/numeric.kai`).

Currencies are units of the `Currency` kind (`Module` theory:
additive-only — no habitant products or powers, so `USD^2` cannot be
formed). `currency USD` declares a habitant; `import money` brings the
ISO starter set and the carrier-generic `Money[t]<c>`
(`Money[Decimal]<USD>`). See `kai info units` §Module kinds.

Permissions are units of the `Perm` kind (`Semilattice` theory:
idempotent join, no inverse). `perm read` declares a habitant; sets
join with `+` inside `<>` (`FileHandle<read + write>`) and unify by
subsumption — more capabilities flow where fewer are required. The
file API carries them: `open_read` mints `FileHandle<read>`,
`open_write` mints `FileHandle<read + write>`, `write_chunk` requires
`<write>`. See `kai info kinds` §Perm.

Inside `<...>` (unit expressions) `^` also denotes power, but the
exponent there is a unit-level integer literal — see `kai info units`.

## Capability sugar

Capability read / write — naked read and `cap := v`:

```kaikai
fn main(): Int / Stdout {
  var tally := 0
  tally := tally + 1                           # `:=` writes
  tally := tally + 1                           # `tally` reads naked
  let v = tally
  Stdout.print("tally=#{v}")
  v
}
```

`:=` is the single mark of mutability: `var x := init` declares the
cell, `x := v` writes it, and a bare `x` reads it. On a `var` holding a
`Vec`, `v[i] := x` is `v := vec.set(v, i, x)`, and the base may be a path
(`m[i][j] := x`, `s.cells[i] := x`; see `kai info vec`). A naked cell read
flows through string interpolation (`"#{tally}"`) like any other name.

Array indexing — `a[i]` reads, `a[i] := v` writes:

```kaikai
fn main(): Unit / Stdout {
  let arr = array_make(3, 0)                   # local array
  arr[0] := 42                                 # array index write
  let n = arr[0]                               # array index read
  Stdout.print("arr[0]=#{n}")
}
```

An `Array` index write goes into the array itself, so every name for that
array sees it, whether the array is held by a `let` or a `var`. It does not
rebind the `var`, unlike the write on a `Vec`.

`==` on two arrays compares their contents, like every other container; `array.same(a, b)` tests identity.

`Ref[t]` cells — prefix `&` makes one, prefix `@` dereferences
(`@x.f.g` walks a field path), `r := v` writes, and a record field
holding a `Ref` writes through `rec.field := v`. Observable `Ref`
traffic rides the `Mutable` effect:

```kaikai
type Cfg = { counter: Ref[Int] }

fn main(): Unit / Stdout + Mutable {
  let r = &10                                  # make a Ref[Int]
  r := @r + 32                                 # deref-and-write
  let cfg = Cfg { counter: &0 }
  cfg.counter := 5                             # write through a field
  Stdout.print("r=#{@r} c=#{@cfg.counter}")
}
```

## Typed holes

```kaikai
fn maybe(s: String): Int {
  let n = ?                                    # anonymous hole
  let m = ?fallback                            # named hole
  n + m
}

fn later(x: Int): Int = todo!("write me")      # compiles at any type;
                                               #   panics if reached.
                                               #   Plain string only —
                                               #   no interpolation

fn main(): Int = 0
```

The checker reports each hole with expected type and bindings in
scope under `kai build --holes file.kai`. JSON via `--holes-json`.
Holes also stand in pattern position (`match x { ?name -> ... }`),
in an effect row (`/ ?e`), and as an import (`import ?name`) — see
`kai info holes`.

## Regions

`region { ... }` is an expression-block. List/record/variant
constructors written **lexically inside** the block are bump-allocated
in a per-region arena that frees in one shot at the closing brace,
skipping reference counting entirely. Opt-in — you write `region`; the
compiler never infers it. A named form `region { r -> ... }` binds the
region itself for APIs that take one.

```kaikai
fn sum_list(xs: [Int]): Int = match xs {
  []        -> 0
  [h, ...t] -> h + sum_list(t)
}

fn main(): Unit / Stdout {
  let total = region {                          # bump-arena scope
    let a = [1, 2, 3, 4, 5]                      # built in the arena
    let b = [10, 20, 30]                         # built in the arena
    sum_list(a) + sum_list(b)                    # scalar result
  }                                              # whole arena freed here
  Stdout.print("#{total}")
}
```

The block's value is wrapped in a deep-copy-out: a **scalar passes
through free** (nothing crosses the arena boundary), but a **pointer
that escapes** the brace is deep-copied onto the RC heap before the
arena dies. That copy is the cost — so regions pay off only when the
result is a scalar (or nothing escapes).

Two limits to know:

- **Escaping data is a net loss.** If the block returns a list/record
  that outlives it, the deep-copy-out makes `region` *slower* than the
  plain RC heap. The niche is escape-free scratch.
- **Only lexically-inside constructors are arena-routed.** A
  `region { build(...) }` where `build` is a helper allocates nothing in
  the arena — the helper's constructors run under the normal heap. To
  benefit, write the throwaway allocation inline in the block.

The sweet spot: a hot loop that builds throwaway aggregates inline and
folds them to a scalar. See `examples/perceus/region_scratch.kai` and
the benchmark in `docs/benchmarks/region-120-2026-05-31.md`.

## NOT IN KAIKAI

These look plausible but DO NOT EXIST. Do not write them.

```kaikai-neg
effect Ask { ask(): Int }

fn main(): Int =
  handle { Ask.ask() } with Ask {
    ask() = resume(1)            # a `=` clause has no `resume`: write `ask() = 1`
  }
```

```kaikai-neg
fn pad(s: String, n: Int = 2): String = s      # no default arguments
```

```kaikai-neg
fn sub(a: Int, b: Int): Int = a - b
fn main(): Int = sub(a: 1, 2)                  # no positional after a label
```

```kaikai-neg
fn sub(a: Int, b: Int): Int = a - b
fn main(): Int = sub(a = 1, b = 2)             # a label is `a: 1`
```

```kaikai-neg
fn main(): Int = (\x -> x + 1)(5)             # Haskell lambda
```

```kaikai-neg
type P = { x: Int }
fn f(p: P): P = { p with x: 1 }                # write { ...p, x: 1 }
```

```kaikai-neg
type S = Red | Green
fn f(): S = S::Red                             # write S.Red
```

```kaikai-neg
fn main(): [Int] = [1..10..2]                 # no trailing step: [1, 3..10]
```

```kaikai-neg
fn main(): [Int] = [1..<]                     # an exclusive range has an end
```

```kaikai-neg
fn main(): Int = (1, 2, 3, 4, 5).4            # tuples stop at four: .0 to .3
```

```kaikai-neg
import collections.vec

fn main(): Unit {
  let v = vec.make(1, 0)
  v[0] := 1                                   # `v` is not a `var`
}
```

```kaikai-neg
fn main(): String = "\101"                    # no octal escapes
```

```kaikai-neg
fn main(): String = "\a\b\f\v\?"              # no \a \b \f \v \?
                                              # (write \x07 \x08 …)
```

```kaikai-neg
fn main(): String = "\x4"                     # \x is EXACTLY 2 digits
```

```kaikai-neg
fn main(): String = "\u1b"                    # \u needs braces: \u{1b}
```

```kaikai-neg
fn main(): Int = (fn x -> x + 1)(5)           # ML lambda
```

```kaikai-neg
fn main(): Int {
  fn id[a](x: a): a = x                        # no generic local function
  id(1)
}
```

```kaikai-neg
fn main(): Bool {
  fn even(n: Int): Bool = n == 0 or odd(n - 1)    # no mutual recursion
  fn odd(n: Int): Bool = n != 0 and even(n - 1)   #   between local functions
  even(4)
}
```

```kaikai-neg
fn main(): [Int] = [1, 2, 3] | (+ 1)          # operator section
```

```kaikai-neg
fn main(): [Int] = [x * 2 for x in [1, 2, 3]]   # Python list comp
```

```kaikai-neg
fn main(): Int = [1, 2, 3].length()           # no methods: `xs |> length()`
```

```kaikai-neg
fn main(): Int = do { let x = 1; let y = 2; x + y }   # Haskell do
```

```kaikai-neg
fn main(): Int = x + y where { let x = 1; let y = 2 }   # Haskell where
```

```kaikai-neg
type Foo<T> = T                                # angle generics
                                               # (use [t] / Foo[t])
```

```kaikai-neg
/// Rust-style doc comment                     # no /// or //! docs
pub fn documented(): Int = 1                   # (use `##` lines)
```

```kaikai-neg
fn fib(0): Int = 0                            # no literal-in-signature
fn fib(n: Int): Int = fib(n - 1)              #   multi-clause; use a
                                               #   `match` body
```

```kaikai-neg
fn classify(n: Int) when n > 0 : String = "p"  # no `when` guard in the
                                               #   signature; guard lives
                                               #   in a `match` arm
```

```kaikai-neg
type Evidence = SameBytecode()                 # no empty payload parens
                                               # (one-member sum is
                                               #  `= | SameBytecode`)
```

```kaikai-neg
fn pick(): Int = null                          # no null
```

```kaikai-neg
fn risky(): Int = throw "boom"                 # no throw
```

```kaikai-neg
fn main(): Int {
  for x in [1, 2, 3] { print(x) }              # no for-in
  0
}
```

```kaikai-neg
fn main(): Int {
  return 42                                    # no return statement
}
```

```kaikai-neg
fn main(): Int {
  if let Some(n) = Some(1) { n } else { 0 }    # no if-let
}
```

Use instead:

- `fn f(0) = ...` / `fn f(n) when ... = ...` (Elixir multi-clause head) → `fn f(n: Int): T = match n { 0 -> ...; _ -> ... }`
- `n when cond ->` (match guard) → `n if cond ->`
- `whole @ pattern` → `whole as pattern`
- `\x -> body` / `fn x -> body` → `x => body`
- `(+ 1)` → `(x => x + 1)`
- `[x*2 for x in xs]` → `xs | (x => x * 2)`
- `do { ... }` → block body
- `where x = ...` → `let` inside block
- angle generics `Foo<T>` → bracket generics `Foo[t]` (angles are reserved for `Real<m>`)
- `/// doc` / `//! doc` / `#: doc` → `#[doc("...")]` above the declaration
- `null` / `undefined` / `nil` → `Option[t]`
- `throw` / `try-catch` → `Result[a, e]` (with `expr!`) or an effect op returning `Nothing`
- `async` / `await` → `Spawn` effect (see `kai info fibers`)
- `interface I { ... }` → `protocol P { ... }`
- `for x in xs { ... }` → `xs | (x => ...)`, or `xs |! f(.)` for effects
- `return expr` → the last expression of a block IS the value; to leave early when a pattern fails, `let PATTERN = value else other`
- `if let PATTERN = value` → `match`, `let ... else`, or `value is PATTERN` when nothing is bound
- `self.x` / `this.x` → no implicit receiver; methods take explicit params

## See also

`kai info effects`, `kai info fibers`, `kai info match`,
`kai info pipes`, `kai info protocols`, `kai info units`,
`kai info kinds`, `kai info contracts`, `kai info ffi`,
`kai info vec`, `kai info packages`, `kai info testing`,
`kai info holes`
