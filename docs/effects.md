# effects in kaikai

Algebraic effects are kaikai's first-class mechanism for IO,
cancellation, non-determinism, actor messages, and every other
"something other than a pure function from values to values". The
goal is that **every effect a function can cause appears in its
type**, and the call site cannot invoke it without a handler being
lexically in scope.

This document pins two things: the **representation of effect
rows** (the math) and the **surface syntax** (effect
declarations, function types with effects, `handle` / `resume`,
and the call-site dispatch convention). The stdlib effect catalog
lives in `docs/effects-stdlib.md`; the implementation strategy (op
dispatch, runtime, interaction with monomorphisation) lives in
`docs/effects-impl.md`.

## Context

kaikai commits to Effekt-style algebraic effects with inference
(`docs/design.md` "Decisions"). Koka and Effekt are the two
production-quality prior art:

- **Koka** — row-polymorphic effects in HM-extended types.
  Function types carry a row of effect labels (Koka writes
  `int -> <io|exn> int`). Unification is Rémy-style. One-shot
  continuations are the default.
- **Effekt** — also row-polymorphic, but treats effect
  operations as **capability passing**: a handler binds a
  capability value that methods dispatch through. Effects are
  lexically scoped by construction.

kaikai picks Effekt's capability discipline (makes handlers feel
like ordinary values and composes with structured concurrency —
see `docs/structured-concurrency.md`) over Koka's syntax (which
hides the capability). Underneath, both are row-polymorphic HM
with the same unification.

## Effect rows

### Representation

An **effect row** is a finite set of effect labels, optionally
with a tail variable for polymorphism.

```
ρ ::= ∅                # empty row (pure)
    | { L | ρ }        # extend: label L on top of row ρ
    | α                # row variable (only in polymorphic types)
```

At runtime the row has no representation: it is a compile-time
type-level object. Two rows are equivalent up to **reordering and
removal of duplicates** — `{Io, Fail}` ≡ `{Fail, Io}` ≡
`{Io, Fail, Io}`. Labels are a set, not an ordered list, and
insertion is idempotent.

*Why a set, not a multiset?* A second `Io` in the row never
changes what the program can do: the handler for `Io` already
catches every `Io.print`. Multiset rows add machinery for effect
shadowing that kaikai does not need — lexical nesting of `handle`
blocks gives the same expressive power.

*Why a tail variable?* For functions that are *transparent* to
effects — `map`, `filter`, `await` — the row must be polymorphic
in whatever the argument contributes.

### Unification

Row unification is standard Rémy-style. To solve
`{L₁, …, Lₙ | ρ} ≡ {M₁, …, Mₘ | σ}`:

1. Partition the labels into *both*, *only-left*, *only-right*.
2. If both tail variables are concrete (rigid): require the
   partition's difference sets to be empty; otherwise fail with a
   "row mismatch" diagnostic.
3. Otherwise, introduce a fresh row variable `τ` and bind:
   - `ρ := { only-right | τ }`
   - `σ := { only-left  | τ }`

   Each bind runs an occurs check — a row variable cannot appear
   as the tail of the row it is being bound to — same discipline
   as ordinary type-variable binding in HM.
4. Recursively unify any label payloads (if labels carry type
   arguments — rare, see `State[t]` below).

The algorithm is decidable, linear in the row size, and runs
inside the existing HM inference loop. No fancy lattice, no
subtyping.

#### Worked example

Unify `{Io, Fail | ρ}` with `{Io, State | σ}`, both tails free:

1. Partition: `both = {Io}`, `only_left = {Fail}`,
   `only_right = {State}`.
2. Both tails are free row variables, so skip the rigid case.
3. Fresh `τ`; bind `ρ := {State | τ}` and `σ := {Fail | τ}`.
4. No payloads.

After substitution both sides read `{Io, Fail, State | τ}` (up to
reordering) — unification succeeds.

### Pure, open, closed

Three important row shapes, all spellable by the user:

- **Pure** (`∅`): no effects. A function with a pure row can be
  called from any context; it adds nothing to the caller's row.
- **Closed** (no tail variable): the row is exactly these
  effects, no more. Typical for public signatures that promise
  nothing beyond their declared effects: `Int / Io`.
- **Open** (has a tail variable): the row contains these
  effects *at least*. Typical for higher-order functions that
  are agnostic to their callback's effects: `[B] / Io + e`.

The compiler infers the most *specific* row possible for private
bodies: closed whenever it can, open only when a row variable
remains free (i.e., a generic argument's row escapes). Public
signatures must be written by the user — the compiler checks the
inferred row is a subset of the declared closed row, or unifies
with its tail variable if open.

### Subsumption: none

A function of type `Int / Io` cannot be passed where a pure
`Int` is expected. Adding an effect is *not* an implicit
operation: calling an `Io` function from a pure context is a type
error. The only way to "remove" an effect is to `handle` it,
which is a syntactic operation.

Rationale: subsumption interacts badly with row inference (you
need either row-constraint propagation or explicit coercions),
and the resulting errors are hard to explain. Keep the model
concrete-per-call: if you want polymorphism, use a row variable.

**One scoped exception.** A function *argument* whose row is `L + e`, with
`e` a row variable declared on the enclosing function (rigid), is accepted
for a parameter whose row is `M + r` with `r` flexible when every label of
`L` is in `M`: the argument performs fewer effects than the parameter
allows. `r` takes `e` as its tail. Without it a handler helper that shares
one row between a callback and a body cannot be called with a callback that
merely forwards a row-polymorphic parameter. The rule only moves toward
*fewer* effects; a rigid variable never gains a label and a closed or rigid
expected row keeps plain equality, so no constraint is propagated and
inference stays decidable and principal.

> **Note — pure named callbacks.** A function declared
> without a `/` row clause is treated as row-polymorphic at the call
> site: its scheme gains an implicit row variable so callers can pass
> it where any row is expected. The mechanism is generalisation, not
> subsumption — the body itself is still verified to be pure, and the
> asymmetry above is preserved (a `/ Stdout` callee still cannot flow
> into a slot demanding purity). This removes the `[e] / e`
> boilerplate from named pure callbacks in higher-order combinators.

> **Note — functions named as values.** A declared function read as a
> value (not called) types like its eta-expansion: its closed row opens with
> a fresh tail on instantiation, so `shout : (String) -> Unit / Stdout`
> passes where `(String) -> Unit / Stdout + Stderr` or `... + Stderr + e` is
> expected, exactly as `(s) => shout(s)` does. This is ordinary row
> unification: the row gains no label the function does not perform, and an
> effectful function still cannot flow into a slot demanding fewer effects.

## Syntax

### Function types with effects

```
T                        # pure (no effect suffix)
T / Io                   # single effect (singleton row)
T / Io + Fail            # two-element closed row
T / e                    # row variable
T / Io + e               # row extension: Io plus whatever e is
T / Io + Fail + e        # more of the same
```

`+` is the row-extension operator and associates left. It is
syntactic; the compiler normalises to a canonical form (labels
sorted alphabetically, tail variable last). `e + Io` and
`Io + e` both print as `Io + e` in diagnostics.

**Capitalisation disambiguates labels from variables.** Effect
names are declared with a TitleCase identifier (like types).
Lowercase identifiers in the row position are row variables
bound by the enclosing generic scope.

```kaikai
effect Fail {
  fail(msg: String) : Nothing
}

# Concrete row
fn parse(s: String) : Int / Stdout + Fail = match string_to_int(s) {
  Some(n) -> n
  None    -> { Stdout.print("bad input: #{s}"); Fail.fail(s) }
}

# Polymorphic row
fn apply_all[a, b, e](xs: [a], f: (a) -> b / e) : [b] / e = xs | f

fn main() : Int = 0
```

Absence of `/` means pure:

```kaikai
fn add(a: Int, b: Int) : Int = a + b

fn main() : Int = add(1, 2)
```

Not `Int / {}`. Kaikai has one form; redundant braces do not
compile.

### Omitting the return type

The return type is **inferred** when the function body's natural
type is unambiguous. The most common case is `Unit`:

```kaikai
fn greet(name: String) / Stdout = print(name)
fn greet2(name: String) : Unit / Stdout = print(name)   # equivalent

fn main() : Unit / Stdout = { greet("a"); greet2("b") }
```

The first form is preferred when the function returns `Unit` —
it removes the noise from one-line procedures. The typer infers
`Unit` from the body and only complains if the inferred type
disagrees with the row.

The **effect row is NOT inferred** at the public-signature level.
A `pub` function that uses any effect must declare the row explicitly:

```kaikai-neg
pub fn greet(name: String) = print(name)        # ERROR: missing / Stdout

fn main() : Unit / Stdout = greet("a")
```

A **private** top-level function may leave the row out: it is inferred
from the body, and a call to an inferred function carries its row to the
caller. The inferred row is generalised like the type: it may carry
effects with type arguments (`Box[Int]`) and stay open on a row variable
of the signature, so a helper that calls its callback parameter takes the
callback's row. A handler in such a function discharges its effect from the
callback's row, so callers may pass callbacks that perform it. The members of
a recursive group are typed against one another's rows until the rows settle.

```kaikai
fn greet(name: String) = print(name)            # private: row inferred as Stdout

fn main() : Unit / Stdout = greet("a")
```

A row a signature cannot spell still needs to be declared: a body that
performs an effect on a named instance that escapes it, one tied to two
row variables of its signature.

```kaikai
fn greet(name: String) / Stdout = print(name)   # OK

fn main() : Unit / Stdout = greet("a")
```

Tier 1 #1 (effects visible in row types) requires every public
function to expose its effects in the signature; a private function's
row never leaves its module, so it is inferred. Letting the row
disappear by inference would defeat the principle. The return
type, on the other hand, is a transparent local inference — the
body determines it, the row stays explicit.

This applies uniformly:

| Form                                         | Inference                |
|----------------------------------------------|--------------------------|
| `fn f(x: Int) = body`                        | return inferred, no row (private: row inferred) |
| `fn f(x: Int) : t = body`                    | return explicit, no row (private: row inferred) |
| `fn f(x: Int) / E = body`                    | return inferred, row explicit |
| `fn f(x: Int) : t / e = body`                | both explicit            |

`Unit`-returning functions written as `fn f(x) / E = body` are
the canonical short form for procedural helpers in stdlib and
demos.

### Declaring an effect

```kaikai
effect Io {
  print(s: String) : Unit
  read_line() : String
}

effect Fail {
  fail(msg: String) : Nothing
}

effect State[t] {
  get() : t
  set(v: t) : Unit
}

fn main() : Int = 0
```

Operations are declared without the `fn` keyword and without a
body — just the signature. "Paying the effect" is implicit at
the call site.

`Nothing` is kaikai's empty type (uninhabited; no value can be
constructed). An operation returning `Nothing` cannot resume —
this is how `Fail` encodes abort at the type level.

Effects can be parameterised (`State[t]`). The parameter is
monomorphic per handler instance: one `handle ... with State[Int]`
installs an `Int`-valued state cell.

### Calling an operation

Inside a scope where the effect capability is available, call the
operation as a **method on the effect type**:

```kaikai
fn greet(name: String) : Unit / Stdout {
  Stdout.print("hello, #{name}")
}

fn main() : Unit / Stdout = greet("kaikai")
```

`Stdout.print(...)` desugars to a call through the currently active
`Stdout` capability. If no handler for `Stdout` is in lexical scope,
the checker rejects the program with `effect not handled: Stdout`
(`main` gets the stdlib's default `Stdout` handler).

The effect name **is the capability** by default. This is
different from Koka (operations are first-class symbols,
dispatch is implicit) and lines up with Effekt (capabilities are
values). In kaikai the capability is named after the effect,
which gives you a readable call site without an extra binder.

If you want to name the capability differently — useful when two
nested handlers of the same effect are in scope, or for concision
— use `as`:

```kaikai
effect Io {
  print(s: String) : Unit
}

fn main() : Int / Stdout = handle {
  log.print("start")
  log.print("end")
  0
} with Io as log {
  print(s, resume) -> { Stdout.print(s); resume(()) }
}
```

`log` is an ordinary identifier now; inside the body, `Io` is
**not** in scope. Calling `Io.print(s)` there would be a type
error: the rebind replaces the default capability name, it does
not shadow-and-hide it. When another `Io` handler encloses the
rebinding one, a bare `Io.print(s)` in the body is not an error: it
reaches that enclosing handler, in the same function or in the
caller that supplied the effect, and never the rebound one.

### Handling

```text
handle { body } with Effect {
  initially { expr }                     # optional
  finally   { expr }                     # optional
  op_1(args..., resume) -> expr          # controls the continuation
  op_2(args...)         =  expr          # answers: resumes once with expr
  return(x)             -> expr          # optional
} with OtherEffect { ... }               # optional, wraps the handle before it
```

- `body` is the scope where `Effect` is handled.
- Each op clause receives the operation's arguments and a
  `resume` value, which is a callable that continues `body` with
  a value of the operation's return type (see
  `resume: one-shot, explicit` below).
- A clause written `op(args...) = expr` (an **answer clause**) means
  exactly `op(args..., resume) -> resume(expr)`: it resumes once, in
  tail position, and never needs a continuation of its own. `expr` may
  be a block. It names no `resume`, so the `->` form is the one that
  discards, keeps or delays the continuation, and the one that writes
  new handler state (`resume(v, next)`); in a stateful handler an answer
  clause leaves the state unchanged, as `resume(v)` does. `return` has
  no `=` form.
- `handle { body } with A { ... } with B { ... }` is
  `handle { handle { body } with A { ... } } with B { ... }`: handlers
  chain from the innermost out. Each `with` takes its own type
  arguments, `(init)`, `as name` and clause block.
- `return(x)` is an optional clause that runs on `body`'s normal
  return path. If absent, the return value of `handle` is the
  return value of `body` — identity is the documented default,
  not an oversight (`docs/decisions/handler-return-clause-optional-2026-05-12.md`).
  Handlers that transform the body result (e.g. `State[s]` returning
  `(x, state)`) must write the clause explicitly.
- `initially { }` runs once when the handler is installed, before
  `body`. Its value is the handler state, readable as `state` in the
  clauses. It fills the same slot as the `with Eff(init)` form, so a
  handler writes one or the other, never both.
- `finally { }` runs when the scope exits, on **every** path that
  unwinds it: normal return, a clause that abandons `resume`
  (including one installed further out, whose non-local exit jumps
  over this scope), and cooperative cancellation. It does not run on
  `panic`, which aborts the process rather than unwinding it. The
  clause takes no parameters and its value is discarded — `return(x)`
  is the clause that transforms the result.
  Together with `initially` it is the acquire/release bracket: the
  acquisition lives inside the construct that guarantees the release,
  so there is no window where the resource exists un-armed.
- **A cleanup runs in its installation-time evidence context.** Its
  `evidence_top` is restored to its own node's parent, so an effect it
  performs dispatches to the handlers that were live when the handler
  was installed, not to those at the jump site — the unwind has already
  destroyed those frames. A consequence worth stating: `finally` cannot
  perform the effect its own handler discharges; that is a static
  "effect not handled", not a runtime loop.
- Outside the `with` block, `Effect` is no longer in the row.

`handle { body } with Eff { clauses }` is a **control-flow
construct** of the language, in the same family as `if` and
`match`. `handle` and `with` are reserved keywords; the form has
its own dedicated grammar production. The body block is parsed
as an ordinary block expression; the `with` tail introduces the
handler clauses. The shape is *not* a function call and *not* a
trailing-lambda — `handle` is not a value, `with` is not an
argument separator, and `Eff` is a capability identifier rather
than an expression.

Trailing-lambda syntax is a *separate* sugar (`kai info syntax`
§*Trailing lambdas*). It applies to ordinary functions whose last
parameter is a closure, such as `nursery { body }`. It does **not**
apply to `handle`.

Example — supplying a value via an effect:

```kaikai
effect Ask {
  name() : String
}

fn main() : Unit / Stdout {
  let greeting = handle {
    "hello, #{Ask.name()}"
  } with Ask {
    name(resume) -> resume("world")
    return(s)    -> s
  }
  Stdout.print(greeting)
}
```

`Ask.name()` suspends; the handler's `name` clause supplies
`"world"` via `resume`; the body continues and builds the
greeting; `return(s) -> s` is the identity transform, shown here
for completeness (could be omitted with the same semantics).
`Ask` is handled *inside* the `handle` block, so the outer `main`
does not carry it in its row — only `Stdout` from the final `print`.

### `default { }` blocks and per-op coverage

An effect declaration can carry an optional `default { }` block
listing fallback clauses installed by the compiler at the program
root (`main`). The block sits at the same lexical level as the op
declarations and uses the same clause shape as `handle ... with`:

```kaikai
effect MyLog {
  info(msg: String) : Unit
  warn(msg: String) : Unit
  default {
    info(msg, resume) -> $extern_handler("kai_default_log_info")
    warn(msg, resume) -> $extern_handler("kai_default_log_warn")
  }
}

fn main() : Unit / MyLog = {
  MyLog.info("starting")
  MyLog.warn("almost done")
}
```

A default clause body is either `$extern_handler("c_symbol")`, the
compiler intrinsic that bridges the clause to a runtime C entry, or
ordinary kaikai code. A kaikai-bodied clause is typed once, like the
body of a function of the effect's module, so it may read that
module's `priv` fields and call its private functions. A clause
resumes, aborts or resumes in non-tail position exactly as in a
`handle`, and `return(x) -> ...` is allowed. A block may mix both
kinds of clause.

#### Coverage algorithm

A `handle ... with Eff` may omit any op the `default { }` block gives
a clause for, extern or kaikai: the handle inherits the default clause
for it, and inherits the default `return` when it writes none. A
clause the handle writes wins. An op with no default clause must be
listed, even when nothing performs it; otherwise the typer rejects the
handle with `handler for Eff does not cover every op`.

For every directly-performed `Eff.op(...)` inside a function body,
the typer walks the lexical stack of enclosing handles:

1. **Clause discharge** — the first `handle ... with Eff { clauses }`
   that lists `op`, or inherits it from the default, absorbs the
   obligation.
2. **Root install** — no enclosing `handle ... with Eff`, the
   function is the program entry (`main`, `test`, `bench`, `check`),
   and the `default { }` block declares `op` → the default is
   installed at the root and discharges it.
3. **Reject** — otherwise the typer emits `effect not handled:
   Eff.op` with a diagnostic note describing the default-block status.

A kaikai default is a handler like any other. It runs outside the
handle that inherits it: an op the clause performs reaches the
handlers around that handle, never the handle itself, and the effects
the clause performs are part of the row of the function that inherits
it, or of the entry that installs it, so a declared row must list
them. The answer type is fixed once by the default: a clause that
returns a `String` makes every handle that inherits it, and every
entry, answer a `String`.

```kaikai
effect Step {
  step(n: Int) : Int
  default {
    step(n, resume) -> {
      let r = resume(n + 1)
      Stdout.print("after #{int_to_string(r)}")
      r
    }
  }
}

fn work() : Int / Step = Step.step(1) + Step.step(10)

fn main() : Int / Stdout = {
  let r = handle { work() } with Step {}
  Stdout.print("got #{int_to_string(r)}")
  0
}
```

The empty handle inherits `step`; `resume` returns after the body, so
the two `after` lines print before `got`. The fixtures
`examples/effects/default_merge_*.kai` and `default_root_*.kai` cover
the shapes: inherited and root, resuming and not, with a `return`,
across modules, with state, aliased and parametric.

A default installed at the program root must be installable there: it
performs only effects that have a default, never its own effect, and
the defaults do not perform one another in a cycle. A fiber does not
inherit the parent's handlers: a kaikai default does not cross a
`spawn`, and the spawned body writes `handle { ... } with Eff {}` to
inherit it.

A default with no clause for some op is installed at the root only where
the entry, or a default body the root installs, calls an op the default
covers directly, in the code that runs it. Any other way the effect enters
the row is rejected, because the row does not say which ops run: an op
inside a lambda, a function value or a callee whose row holds the effect,
an op the default has no clause for, or an op reached through a named
instance (`handle ... with E as t`), which discharges nothing anonymous.
A parametric effect is installed for one instantiation of its type
arguments; an entry that uses another is rejected.

A default whose clauses write a handle that leads back to the effect
itself is not inherited: cloning its clauses into a handle would never end,
so the handle lists a clause for every op.

#### Worked example — handle with a full default block

```kaikai
effect MyLog {
  info(msg: String) : Unit
  default {
    info(msg, resume) -> $extern_handler("kai_default_log_info")
  }
}

fn main() : Unit / Stdout {
  let r = handle {
    MyLog.info("hello")
    7
  } with MyLog {
    info(msg, resume) -> resume(())
  }
  print("result: #{int_to_string(r)}")
}
```

Inside `handle ... with MyLog`, the `info` clause discharges
`MyLog.info` (step 1). The `default { }` block is unused at this
call site — its presence does not change the type-check outcome.
The fixture in `examples/effects/default_block_full_user_handle.kai`
covers this shape.

### `resume`: one-shot, explicit

`resume` is a value of type `(t) -> s / ρ` where:

- `t` is the operation's declared return type.
- `s` is the type of the `handle` expression (the type `body`
  returns, possibly transformed by `return`).
- `ρ` is the effect row of `body` **without** this handler's
  effect (plus whatever the handler's own body causes).

In a parameterised handler (see *State: a handler with its own
state* below), `resume` has the extended signature
`(t, h) -> s / ρ`, where `h` is the handler's state type: the
second argument replaces the current state. The plain `resume(v)`
form is shorthand for `resume(v, state)` — state unchanged.

`resume` is **one-shot by default**: calling it twice, or letting
it escape the op clause and be called after the clause returns,
is an error. The compiler detects it statically when both calls
lie on the same control-flow path; otherwise the runtime catches
it on the second call. This is the zero-cost continuation regime;
kaikai's principle #2 mandates it.

A clause may keep its continuation beyond a call in the clause
itself: call it inside a `handle` nested in the clause, a loop body,
a match guard, a string interpolation or a lambda, read a clause
`var` after it, or store and return it. `resume` is then a value of
type `Cont[t, s, e]` — `t` the op's result, `s` the handle's type, `e`
the body's row without the handled effect — and `k(v) : s / e` resumes
the body. `Cont[t, s]` is `Cont[t, s, e]` with `e` empty: the
continuation of a pure body. The handle runs its body on a stack
segment.

What the body performs besides the handled effect reaches the handlers
live where it is resumed, not those live when it suspended: a body
suspended under one `Log` handler and resumed under another logs to
the second. A handler's clause reached that way runs in its handler's
context, outside the body's own handlers.

Dropping an unresumed continuation discontinues the body: every
`finally` on it runs, in the evidence context of the drop. So a drop
needs `e` handled, as a call does. A handle whose value holds a
continuation performing the effect the handle discharges is a compile
error; a continuation that leaves its handlers another way (captured
in a closure or a `var`) and is resumed or dropped where its effects
are not handled stops the program.

A continuation stays on its fiber: a thunk handed to `spawn`, a
fiber's result, or an actor message holding one is a compile error.

A stateful handle keeps its continuation the same way. The state
travels with it: the continuation is a `Cont[(t, h), s, e]`, with `h`
the handler's state type, and `k(v, s)` resumes the body with `v` and
the next state `s`, as `resume(v, s)` does; in the clause, `resume(v)`
is still `resume(v, state)`. The body's handle holds the state between
resumes, so a `finally` run on a drop sees the last state resumed with.

There is no multi-shot resume: a continuation, kept or not, resumes
at most once. Escaping continuations (generators) use `Cont` as
above; backtracking search that needs to resume one continuation
twice has no in-language form.

### Discarding the continuation

An op clause may simply not call `resume`. When that happens, the
value the clause evaluates to becomes the value of the entire
`handle`; the rest of `body` is abandoned, and the `return`
clause (if any) is bypassed — `return` only runs on `body`'s
normal completion path. The clause's value therefore already has the
handle's type `s`; a clause of any other type is a type error.

This is how `Fail` works:

```kaikai
effect Fail {
  fail(msg: String) : Nothing
}

fn safe_div(a: Int, b: Int) : Int / Fail {
  if b == 0 { Fail.fail("division by zero") }
  else      { a / b }
}

fn with_default(f: () -> Int / Fail) : Int {
  handle { f() } with Fail {
    fail(msg, resume) -> -1
    return(x)         -> x
  }
}

fn main() : Unit / Stdout = Stdout.print("#{with_default(() => safe_div(1, 0))}")   # -1
```

The `fail` clause returns `-1`; `with_default` returns `-1`.
Because the operation's declared return type is `Nothing`, there
is no valid value to pass to `resume` — the type system prevents
accidental resumption. `resume` is in scope in the clause for
uniformity (every clause binds it) but remains uncallable for
`Nothing`-returning ops.

### Desugaring sketch

Not part of the spec (belongs to `docs/effects-impl.md`), but
worth noting so the syntax is not mystery:

- `handle { body } with Eff { ... }` compiles `body` so each
  `Eff.op` call becomes a suspension point, and installs the
  handler record as the effect's evidence node.
- `Eff.op(args)` resolves the handler of the **instance** the typer
  resolved it to (`Eff[args]`; two instances of one effect in a row are
  two evidence keys, and an op both could take is rejected as ambiguous),
  by the effect's **class**
  (`docs/dispatch-honesty-targets.md`): a user / value-transportable
  effect reads the evidence the caller supplied (a frame slot it
  filled, or the capability value of a named instance) — no walk,
  except inside a `handle` of that effect in the same function, where
  the lexically enclosing handler wins over the caller's slot; a
  fiber-local builtin (`Cancel`/`Link`/`Monitor`/`Spawn`/`Actor`)
  resolves through the runtime's per-fiber disposition; a frameless
  perform of a default-bearing builtin (e.g. in `main`) falls to the
  installed default. The op clause runs on the performing stack and
  either resumes (normal path) or returns directly (discard path); a
  non-tail `resume` defers the rest of the clause to the handle's
  exit.
- `with Eff as X { ... }` binds `X` as a first-class **capability
  value** of type `Eff` (§6 named instances). Inside the body
  `X.op(args)` performs against *that* instance; `X` may also be
  passed down as a call argument (`fn f(c: Eff)`), where it remains
  second-class — it cannot be returned, stored, or captured by a
  closure that outlives the `handle`. The type system enforces it: a
  lambda that references a capability bound outside it (an op call,
  returning it, copying it, passing it on) carries that capability's
  effect in its own row, exactly as an alias does. The closure is then
  `(…) -> t / Eff`, so it can only be called where `Eff` is handled,
  and a return type or field that does not declare `Eff` rejects it.
  The scope that owns the parameter does not demand the effect itself.
- A tail `resume` returns into the op site at no cost; a non-tail
  one costs one closure.

Interaction with monomorphisation, fibers, and the module system
is covered in the implementation doc.

## Worked examples

### A pure `map` polymorphic in effects

```kaikai
effect Fail {
  fail(msg: String) : Nothing
}

fn parse_int(s: String) : Int / Fail = match string_to_int(s) {
  Some(n) -> n
  None    -> Fail.fail("not a number: #{s}")
}

fn map[a, b, e](xs: [a], f: (a) -> b / e) : [b] / e {
  match xs {
    []           -> []
    [h, ...rest] -> [f(h), ...map(rest, f)]
  }
}

fn main() : Unit / Stdout = {
  let a = map([1, 2, 3], (x) => x + 1)                      # pure, e = {}
  let b = map(["a", "b"], (s) => { Stdout.print(s); s })    # e = Stdout
  let c = handle { map(["1", "2"], parse_int) } with Fail { # e = Fail
    fail(msg, resume) -> []
  }
  Stdout.print("#{a} #{b} #{c}")
}
```

The body of `map` never calls an effect operation itself, but the
call to `f(h)` pays whatever `f` pays. The effect row `e` flows
out transparently.

### State: a handler with its own state

Not every handler is stateless. `State[t]` threads a value through
the body without exposing mutation to the user. Declaration
repeated here for convenience:

```kaikai
effect State[t] {
  get() : t
  set(v: t) : Unit
}

fn main() : Int = 0
```

A handler for `State[t]` takes an initial value and binds a
`state` identifier inside its clauses. `resume` gains an optional
second argument: `resume(value, new_state)` resumes the body with
`value` *and* updates the handler's state. Plain `resume(value)`
leaves state unchanged.

```kaikai
effect State[t] {
  get() : t
  set(v: t) : Unit
}

fn sum(xs: [Int]) : Int {
  handle {
    each(xs, (x) => State.set(State.get() + x))
    State.get()
  } with State[Int](0) {
    get(resume)    -> resume(state)           # return state, unchanged
    set(v, resume) -> resume((), v)           # return (), new state = v
    return(x)      -> x                        # keep body result, drop state
  }
}

fn main() : Unit / Stdout = Stdout.print("#{sum([1, 2, 3])}")   # 6
```

- `with State[Int](0)` installs the handler with initial state 0.
- `state` in each clause is the handler's current value; it
  refreshes whenever a clause calls `resume(_, new_state)`.
- `return(x) -> x` here discards the final state; swap for
  `return(x) -> (x, state)` to pair the body result with the
  final state.

This is the standard "parameterised handler" shape from the
algebraic-effects literature. It generalises to `Reader[t]`,
`Writer[w]`, exception handlers that collect context, etc. —
covered effect-by-effect in `docs/effects-stdlib.md`.

The same *masking-at-scope-boundary* idea extends from `State[t]`
(masked at the `var x := init` block) to `Mutable` (masked at the
function boundary when the `Array[t]` is constructed locally and
never escapes — see `docs/effects-stdlib.md` §`Mutable`
*Observable-effects discipline*). In both cases the row tracks
what the *caller* observes, not what the function does
internally — this is what the observable-effects school (Koka,
Eff) calls *handler-scope* masking.

### Composed handlers

```kaikai
effect State[t] {
  get() : t
  set(v: t) : Unit
}

effect Fail {
  fail(msg: String) : Nothing
}

fn example() : Unit / Stdout {
  let result = handle {                                     # outer
    handle {                                                # inner
      State.set(10)
      let x = State.get()
      if x > 5 { Fail.fail("too big") } else { x }
    } with State[Int](0) {                                  # inner handler
      get(resume)      -> resume(state)
      set(v, resume)   -> resume((), v)
      return(x)        -> (x, state)
    }
  } with Fail {                                             # outer handler
    fail(msg, resume) -> (-1, 0)
    return(pair)      -> pair
  }
  Stdout.print("final = #{result}")
}

fn main() : Unit / Stdout = example()
```

Handlers are installed in order: inner handler runs first,
catches its effect, and the outer sees the body post-handling.
`State` is no longer in the row past the inner `with`; `Fail` is
no longer in the row past the outer. `Stdout` is only in the
remaining row (paid by the final `print`).

A `handle` whose whole body is another `handle` can be written as a
chain, the inner handler first:

```kaikai
effect Ask {
  ask() : Int
}

effect Log {
  say(s: String) : Unit
}

fn main() : Unit / Stdout = {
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

## Inference

- Operator types are known from `effect` declarations: looking
  up `Eff.op` yields its declared arrow type plus the
  single-element row `{Eff}` added to the caller's row.
- Function bodies: each operation call adds its effect to the
  body's inferred row. `handle ... with E { ... }` **removes**
  `E` from the row of `body`. The final row of the handler
  expression is `(row(body) \ {E}) ∪ row(handler clauses)` — in
  prose, *remove `E` from `body`'s row, then add any effects the
  handler clauses themselves use*.
- At a top-level declaration with a declared signature, the
  inferred row must equal the declared row, up to row-variable
  unification. If the declared row is open (`/ e`), `e` unifies
  with whatever the body produced.
- Row variables in scope are generalised over at declaration
  boundaries, not inside expressions — same rule as ordinary
  type generalisation. Example: `fn map[a, b, e](...)` is
  generalised as `forall a, b, e. ...`, with `e` a row variable.

### Interaction with existing HM

The inferencer runs HM over types with `TyVarT` and a `Subst`. Row
variables are a parallel notion:

- A function type carries its row: `TyFnT(params, ret, row)`, where
  `Row` is a record of sorted, deduplicated `labels` and an optional
  `tail` row-variable id, parallel to `TyVarT`.
- The substitution has a slot for row variables.
- `apply_ty` / `unify` have a row case (`unify_row`).

### Rows inside ordinary types

A row is not itself a type, but a **type constructor may take a row
as a parameter** and store it in a data value. `stdlib/stream.kai`
is built on this:

```kaikai
pub effect Emit[t] { emit(v: t) : Unit }

pub type Stream[t, e] = Stream(() -> Unit / Emit[t] + e)

fn main() : Int = 0
```

The mechanism is a **row carrier**: a row-kind argument slot resolves
to a `TyFnT([], TyUnit, row)` rather than an ordinary type, so the
existing `TyFnT` arm of `unify` routes the slot to `unify_row`. The
carrier is keyed on the same row-variable id as the constructor
field's `/ e`, which is what makes the head's `e` slot and the field's
row one variable. Mangling erases the row, so two `Stream[t, e]`
differing only in `e` share a single monomorphisation.

Verified to work (`examples/effects/row_in_ordinary_type.kai`):
single-constructor variants, multi-constructor sums where only some
arms carry the row, a type nesting another row carrier, and a
recursive type whose row travels through its own occurrence.
Decidability holds — these unify and terminate; a recursive carrier
and a self-applied one both settle without diverging.

**Which slots are row-kind.** A tparam counts as row-kind only when
the declaring type mentions it **after a `/`** in some constructor
field. Passing it on as a type argument alone is not enough:

```kaikai
type Box[t, e] = Box(t, () -> Unit / e)                      # `e` row-kind

type Pair[t, e] = Pair(Box[t, e], Box[t, e])                 # `e` NOT row-kind
type RowPair[t, e] = RowPair(Box[t, e], () -> Unit / e)      # `e` row-kind

fn main() : Int = 0
```

In `Pair`, `e` is an ordinary type parameter: it reaches a row only
through `Box`'s own row-kind slot.

**Records carry a row the same way.** A record whose function-typed
field mentions a tparam after `/` has a row-kind slot, exactly as a
sum constructor does:

```kaikai
type Hook[e] = { run: (Int) -> Unit / e }

fn fire(h: Hook[Stdout], n: Int) : Unit / Stdout = h.run(n)

fn main() : Unit / Stdout = fire(Hook { run: (n) => Stdout.print("#{n}") }, 3)
```

Every use of the record — a literal, a field read, a record pattern,
a spread — instantiates a fresh row variable for the slot, shared by
the head's `e` and the field's `/ e`. Reading `h.run` is pure;
applying it raises `e` into the caller's row, so `fire` must declare
`Stdout`. A spread builds a new literal, so `Hook { ...h, run: g }`
may change the row. A record with no row-kind tparam keeps each
field's row closed on its declared labels
(`examples/effects/record_row_param.kai`).

**Row-kind slots are invariant.** Unifying two carriers unifies their
rows, so `Hook[Stdout]` is not accepted where `Hook[Stdout + Log]` is
expected, nor `Box[Beep]` where `Box[Log]` is — there is no row
subtyping (see *Out of scope*).

## Out of scope

- **Subtyping or row coercion.** Adding an effect is an explicit
  annotation, not an implicit conversion.
- **Higher-rank row polymorphism** (a function value whose type
  quantifies over a row variable in its body). Complicates
  inference without buying much for the use cases at hand.
- **Row polymorphism at the call site of an effect operation.**
  An operation cannot quantify over its own row variable.
  *(Type generics at the call site — an operation with its own
  `forall t. …` — are allowed, see `docs/effects-stdlib.md`
  §`Mutable`; this is the narrowed version of what was
  previously "effect operations with generic type arguments at
  the use site". Row-level per-call polymorphism is what stays
  out of scope.)*
- **Multi-shot `resume`.** A continuation resumes at most once.
- **Ambient effects.** Every effect must be explicitly handled.
  No default handler is baked into the language itself — the
  stdlib effects declare defaults, installed at `main` when its row
  holds them.
- **Exceptions as a separate feature.** `Result[t, e]` with postfix
  `!`, or a user-declared `Nothing`-returning effect, subsumes
  try/catch idioms. There is no `try` keyword.
- **`raise` / `throw` / `catch` keywords.** The only surface
  verb is `handle`; operation calls happen through plain
  method-call syntax (e.g., `Stdout.print(s)`).

Two related capabilities are in the language (§6 named instances):

- **Named handler instances are first-class capability values.**
  `with Eff as a` binds `a` as a value of type `Eff`; `a` may be
  passed *down* into a function (`fn f(c: Eff)`), where each
  instance performs against its own evidence. It stays second-class
  (no return, no storage, no escaping closure — §6.2), so a value
  that must outlive its scope is a `Ref[t]` under `Mutable`, not a
  capability. No `Handler[e]` wrapper, no HKT.
- **Multiple instances of one effect, addressed independently.**
  Three `with Cell as c1/c2/target` instances pass through one
  `add(c1, c2, dst)` call and each performs against its own node,
  so three cells need one effect, not three.

## Open questions

Each question's body explains the dilemma; a leading label marks
whether there is a tentative leaning or the question is genuinely
undecided. Tentatives become decisions in `docs/effects-stdlib.md` or `docs/effects-impl.md` when
they first need to be acted on.

1. **Syntax for calling a rebound capability.** Does `log` (from
   `as log`) need special marking, or is an ordinary method call
   good enough?
   *Decided:* ordinary method call; the checker knows `log` is
   bound to the `Io` capability via `as`, so `log.op(...)` is
   unambiguous.

2. **`return` clause sugar.** If absent, is the return type of
   `handle` the same as `body`?
   *Decided:* yes — identity is the default. `handle { body }
   with E { ops }` without a `return` clause has the same type
   as `body`. See
   `docs/decisions/handler-return-clause-optional-2026-05-12.md`.
   No short form for trivial transformers — `return(x) -> x` is
   already short.

3. **Ordering of `with`-clauses.** Must all ops appear?
   *Decided:* yes — exhaustive, analogue of pattern-match
   exhaustiveness. An op without a clause is a compile error
   (`handler for Eff does not cover every op: missing op2`), whether
   or not anything performs it. The one exception is an op the
   effect's `default { }` block bridges with `$extern_handler`.
   Fixtures: `examples/negative/effects_phase2/partial_handle_*.kai`.

4. **What does `main` look like?** `fn main() : Unit / Io` with
   the runtime installing the Io handler implicitly, or
   `fn main() : Unit` (pure) with the user writing
   `handle { ... } with Io { ... }` at the top? The first is
   ergonomic; the second is principled.
   *Decided:* the first. Ergonomy wins; the stdlib effects
   (`Stdout`, `File`, …) carry default handlers, and the runtime
   installs them for a `main` whose row includes them.

5. **Do we allow effect aliases?** `type Net = Http + Dns`.
   *Decided:* yes, with one restriction — aliases must be
   **closed** (no row variable on the right-hand side). Legal:
   `type Io = Stdout + Stdin + Env`. Illegal: `type WithIo[e] =
   Stdout + e`. The restricted form covers every use case we have
   (grouping stdlib effects, enabling future granulation of
   coarse effects like `Io`) and avoids row-polymorphic aliases,
   which would complicate unification beyond what §*Row
   unification* specifies. Diagnostics keep the alias when a
   row-position unifies successfully, and expand to the full
   label set on mismatch so error messages are precise.
   Resolution is a single lookup pass before inference.

6. **Interaction with modules.** Can a user-declared effect be
   re-exported across modules? Is an operation addable after the
   fact (open extension), or does `effect Foo` close its
   signature?
   *Decided:* closed signature, matching sum types. Re-export
   works via the standard module surface (`import` /
   `pub effect`). Open extension is intentionally out of scope.
   An effect name resolves like any other name
   (`docs/namespaces-design.md` §1): the file's own declaration, then
   its imports, then the core modules. An imported `Stdout` therefore
   shadows the builtin in that file, which stays reachable as
   `effects.Stdout`. Every row label, `handle` head and perform carries
   the declaration it resolved to, so two effects sharing a name never
   discharge, absorb or default for each other.

## Related docs
<!-- coverage: skip --> cross-references

- `docs/effects-stdlib.md` — the concrete stdlib effects (`Stdout`,
  `File`, `State[t]`, `Mutable`, `Cancel`, `Spawn`, …) and their
  default handlers.
- `docs/effects-impl.md` — op dispatch in the stage-2 pipeline,
  handler-stack runtime representation, interaction with
  monomorphisation and fibers.
