# effects

Algebraic effects and handlers — kaikai's first-class mechanism for
IO, cancellation, non-determinism, actor messages, and every other
"something other than a pure function from values to values".

## Description

Every function that performs an effect declares it in its row type.
A handler is the only thing that can interpret an effect op; without
one lexically in scope, the call is a type error
(`effect not handled: E`).

kaikai follows Effekt's capability-passing discipline: the effect
name IS the capability (`Stdout.print("hi")`). The handler installs
the capability for its body's lexical scope.

Effects are INFERRED in local bodies and in private top-level fns that
omit the row (`fn helper() = print("x")` is inferred as `/ Stdout`).
Public signatures MUST annotate
the row — that is Tier 1 #1 "safe at compile time". Rows are sets,
not ordered lists: `Stdout + File` ≡ `File + Stdout`. Duplicates are
idempotent. Rows unify by equality, with one exception: a function
argument may perform fewer effects than its parameter's row allows,
when that row ends in a flexible variable and the argument's ends in a
rigid one (`e` declared on the enclosing fn).

Resume is ONE-SHOT and EXPLICIT: a clause receives `resume` as a
callable; calling it continues the body with a value and evaluates to
the handle's result. Not calling it abandons the continuation (e.g. an
op returning `Nothing`). Calling it twice on one path is a compile
error; a second call the compiler cannot see traps at run time.
A clause may also keep `resume` as a value (see *Keeping the
continuation* below).

Abandoning the continuation skips the `return` clauses of the handlers
it jumps over — those do not run, and neither does the abandoning
handler's own `return`: the clause's value is the handle's value as is,
so it has the handle's type. What DOES run on every such path is
a handler's `finally { }` clause (see *Cleanup* below), which is how a
scope releases a non-memory resource it holds. Perceus frees memory
regardless.

## Declaring

```kaikai
effect Logger {
  log(s: String) : Unit
}

effect Failure {
  fail(msg: String) : Nothing                  # Nothing = empty type
}                                              # → no resume possible

effect Counter {
  get() : Int
  set(v: Int) : Unit
}

fn main() : Int = 0
```

## Calling and handling

```kaikai
effect Greeter {
  greet(s: String) : Unit
}

fn say_hi(name: String) : Unit / Greeter = Greeter.greet(name)

fn main() : Int / Stdout = {
  let result = handle {
    say_hi("world")
    Greeter.greet("kaikai")
    42
  } with Greeter {
    greet(s, resume) -> { Stdout.print("hello #{s}"); resume(()) }
    return(x)        -> x
  }
  result
}
```

- `return(x) -> ...` is optional. Default is identity. It runs only when
  the body completes.
- `op(args) = value` is the short form of a clause that only resumes
  (see *Answer clauses*).
- Every op clause evaluates to the handle's type — what `return` yields,
  or the body's type when there is no `return`.
- Calling `resume(v)` continues the body with `v`; its value is the
  handle's result, so code after it runs once the body is done.
- Outside the `with { ... }`, `Greeter` is no longer in the row.

## Answer clauses — `op(args) = value`

A clause written with `=` resumes the body once with the value, in tail
position: `op(args) = v` means exactly `op(args, resume) -> resume(v)`.
It takes the op's parameters only, and the value may be a block. Use
`->` with an explicit `resume` when the clause controls the
continuation: not resuming, doing work after the body, keeping `resume`,
or writing new handler state. Both forms mix in one handler.

```kaikai
effect Config {
  port() : Int
  note(msg: String) : Unit
  abort() : Nothing
}

fn serve() : Int / Config = {
  Config.note("starting")
  Config.port()
}

fn main() : Unit / Stdout = {
  let p = handle { serve() } with Config {
    port()    = 8080
    note(msg) = {
      Stdout.print(msg)
    }
    abort(_resume) -> 0
  }
  Stdout.print("#{p}")
}
```

In a stateful handler an answer clause leaves the state as it is
(`get() = state`), as `resume(v)` does; a clause that changes it writes
`resume(v, next)`. Answer clauses work in a `default { }` block too.
`return` has no `=` form, and an op returning `Nothing` has no value to
answer with.

## Chaining handlers

`handle { body } with A { ... } with B { ... }` is the nested form
`handle { handle { body } with A { ... } } with B { ... }`: the first
`with` is the innermost handler. So `A`'s clauses may perform `B`'s
operations, not the other way round. Each level keeps its own `[T]`,
`(init)`, `as name`, `var` / `let` prelude, `initially` / `finally` and
`return`; the `return` clauses apply inside out. An `as` name is visible
in the body and in the clauses of the handlers inside its own.

```kaikai
effect Ask { ask() : Int }
effect Log { say(s: String) : Unit }

fn main() : Unit / Stdout = {
  let r = handle {
    Ask.ask() + 1
  } with Ask {
    ask() = {
      Log.say("asked")                    # handled by the next `with`
      41
    }
    return(n) -> "got #{n}"
  } with Log {
    say(s) = Stdout.print(s)
  }
  Stdout.print(r)                         # asked, got 42
}
```

## Cleanup — `initially` / `finally`

A handler may carry an `initially { }` and a `finally { }` clause. The
pair is the acquire/release bracket: `initially` runs once when the
handler is installed and its value becomes the handler state, readable
as `state`; `finally` runs when the scope exits, however it exits.

```kaikai
effect Guard {
  step() : Unit
}

fn risky() : Int / Guard = { Guard.step(); 1 }

fn main() : Int / File + Stdout = {
  let r = handle {
    risky()
  } with Guard {
    # acquire — once, at installation; its value becomes `state`
    initially { File.open_read("data.txt") }
    # release — on every exit path
    finally   { match state { Ok(h) -> File.close_file(h) Err(_) -> () } }
    step(resume) -> resume(())
    return(x)    -> x
  }
  Stdout.print("r=#{int_to_string(r)}")
  0
}
```

`finally` runs on every path that UNWINDS the scope:

- normal exit off the end of the body,
- a handler clause that abandons `resume` (including one installed
  further out, whose jump skips this scope's frame entirely),
- cooperative cancellation delivered to the fiber.

It does NOT run on `panic`, which aborts the process rather than
unwinding it — the OS reclaims fds and memory at exit.

Two rules make the pair usable:

- **`finally` runs in its INSTALL-time evidence context.** An effect it
  performs dispatches to the handlers that were live when the handler
  was installed, not to those at the jump site — which the unwind has
  already torn down. So `finally` cannot perform the very effect its own
  handler discharges; that is a compile-time "effect not handled".
- **`initially` and the `(init)` form are the same slot**, so a handler
  writes one or the other, never both. `with State[Int](0)` is the terse
  spelling; `initially { 0 }` is the block form that may bind and perform.

`finally` takes no parameters and its value is discarded — it runs for
its effect. To transform the handle's result, use `return(x) -> ...`.

This is what lets a producer release a resource without interpreting the
consumer's effect: interpreting it would shadow the consumer's policy,
whereas `finally` only brackets the scope.

## Default handlers

An effect declaration can carry an optional `default { }` block with
fallback clauses the compiler auto-installs at `main` when the
program performs `Eff.op(...)` without an enclosing
`handle ... with Eff`. The block sits next to the op declarations
and uses the same clause shape as `handle`:

```kaikai
effect MyConsole {
  shout(msg: String) : Unit
  default {
    shout(msg, resume) -> $extern_handler("kai_default_stdout_print")
  }
}

fn main() : Unit / MyConsole = {
  MyConsole.shout("hello from a user effect default\n")
}
```

`main` here is the entry point, the root module's: an imported
module's `main` gets no default installed and takes each effect from
its caller, like any function.

A default clause body is `$extern_handler("c_symbol")`, which bridges
the clause to a runtime C entry, or ordinary kaikai code typed once in
the effect's module. A clause resumes or aborts as in a `handle`, and
the block may carry `return(x) -> ...`.

Coverage rules (typer):

0. **Every op needs a clause** — a `handle ... with Eff` lists every
   op of `Eff` that the `default { }` block gives no clause for.
   Otherwise: `handler for Eff does not cover every op: missing ...`.
1. **Inside a `handle ... with Eff { clauses }`** — the listed
   clauses discharge the op; an op the handle omits is inherited from
   the default, and so is the default `return` when the handle writes
   none.
2. **At the entry (`main`, `test`, `bench`, `check`), no enclosing
   `handle`** — the default is installed at the root and fires.
3. **A kaikai default runs outside the handle that inherits it** — the
   effects it performs belong to the row of the inheriting function or
   entry, and it does not cross a `spawn`: write
   `handle { ... } with Eff {}` in the spawned body.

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

The stdlib effects carry their defaults the same way, as
`$extern_handler` clauses on the declaration: Stdout, Stderr, Stdin,
Env, File, Clock, Random, SecureRandom, NetTcp, NetUdp, NetUnix,
NetDns, Signal, Process, Log, Mutable, Cancel, Link, Monitor and
Spawn. `Log`'s default writes each call to stderr with an ISO-8601
timestamp. The full catalog lives in `docs/effects-stdlib.md`; the
runtime implementation rationale lives in `docs/effects.md`.

## Targets — effects a browser `main` cannot perform

`kai build --target=wasm32-browser` builds for a page. A page has no
processes, sockets, signals, files or stdin, so a `main` whose
final row holds `Signal`, `NetTcp`, `NetUdp`, `NetUnix`,
`NetDns`, `File` or `Stdin`
is refused at compile time:

```text
error: `main` performs effect `Signal`, which the `wasm32-browser` target cannot run
```

Handle the effect inside `main` with a handler of your own, or remove it
from the row. An effect with some operation the page can run is allowed,
and its other operations stop at run time: every `Process` operation except
`exit`. `Clock.sleep` parks on the page's event loop (a sleep of zero waits for
the next frame), so the page stays responsive. Host builds pass no target and are
unaffected.

## Targets — effects a WASI `main` cannot perform

`kai build --target=wasm32-wasi` builds a module for a WASI runtime (`kai info
wasm`). `File`, `Env`, `Stdin`, `Clock`, `Random` and `Process.exit` run on
WASI calls, and fibers (`Spawn`, `Cancel`, `Link`, `Monitor`, `Actor`) run on
the stack-switching proposal. A `main` whose final row holds `Signal`,
`NetTcp`, `NetUdp`, `NetUnix`, `NetDns` or `Js` is refused at compile time:

```text
error: `main` performs effect `NetTcp`, which the `wasm32-wasi` target cannot run
  = help: handle `NetTcp` in `main` with a handler of your own, or remove it from `main`'s row
```

## Handler state — `state` and `log`

A stateful handler (`with State[t](init)`, `with Writer[w]([])`, any
`with Eff(init)`) binds its state slot in every clause under two
spellings: `state` and `log`. They name the same slot — `state` reads
naturally for `State[t]`, `log` for accumulator-shaped handlers. The
`return` clause sees them too.

```kaikai
effect Res { acquire() : Int }

fn main() : Int / Stdout = {
  let r = handle {
    Res.acquire()
  } with Res(6) {
    acquire(resume) -> resume(state)
    return(x)       -> x + log            # same slot as `state`
  }
  Stdout.print(int_to_string(r))
  0
}
```

An enclosing binding of either name **wins over the alias**: a clause
under `let log = ...` reads that `log`, and the compiler warns that the
handler state is not reachable under that name there. Rename the
enclosing binding if the clause needs the state. Between nested stateful
handlers the innermost wins. A `var` is unaffected:
it reaches its cell without going through either name.

## Rebinding the capability name

When two handlers of the same effect nest, use `as`. The rebinding
introduces a local capability under the chosen name, and the body
performs the op through that name: inside the handle body the bare
effect name does not reach this handler (`Logger.log(...)` there is
`effect not handled: Logger` unless another `Logger` handler encloses
it, and then the bare op reaches that enclosing handler, never the
rebound one).

```kaikai
effect Logger {
  log(s: String) : Unit
}

fn main() : Int / Stdout = {
  handle {
    log.log("first")                           # via the rebound name
    log.log("second")
    0
  } with Logger as log {
    log(s, resume) -> { Stdout.print(s); resume(()) }
  }
}
```

## Named instances — a capability as a first-class value

`with Eff as a` binds `a` as a value whose type IS the effect
(`Cell`, `State[Int]`) — no `Handler[e]` wrapper. So a capability
appears in two positions, one uniform rule:

- in a row (`fn f() : t / Cell`) — *demanded*, satisfied by a handle;
- as a parameter (`fn f(c: Cell)`) — *provided* by the caller, NOT in
  the row.

This lets several instances of one effect be addressed independently
by passing them *down* into a function:

```kaikai
effect Cell { get() : Int  set(n: Int) : Unit }

fn add(c1: Cell, c2: Cell, dst: Cell) : Unit =
  dst.set(c1.get() + c2.get())            # each performs against its own instance

fn main() : Int = 0
```

A capability is **second-class**: it may appear only as a call
argument or an op receiver. It cannot be returned from its `handle`,
stored in a value, or captured by a closure that outlives the block
(a lambda that references a capability carries its effect in its own
row, so it only runs where that effect is handled) —
a value that must outlive its scope is a `Ref[t]` under `Mutable`
(within one fiber — a `Ref` does not cross a spawn, see
`kai info fibers`), a dynamic population of stateful entities is
actors/`Spawn`. Instances
are monomorphic (`f(c: State[Int])`, not `f(c: State[t])`); `mask` is
not provided — name the outer instance instead.

## Two instances of one effect in a row

A row may carry one parametric effect at two types (`Box[Int] +
Box[String]`, `Actor[Request] + Actor[Reply]`). Each op reaches the
handler of the instance it is typed at, wherever that handler sits on
the stack. When nothing pins which instance an op means — its result
and arguments fit both — the call is rejected as an `ambiguous effect
instance`, never resolved by handler order.

```kaikai
effect Box[t] {
  peek() : t
}

fn pair() : String / Box[Int] + Box[String] = {
  let n: Int = Box.peek()                  # pinned by its type: Box[Int]
  let s: String = Box.peek()               # Box[String]
  "#{s}#{n}"
}

fn main() : Int = 0
```

Two instances live inside one fiber (nested `with_mailbox`). An `Actor`
instance never crosses a spawn: a spawned body must handle every instance it
performs, `send` included, and the spawn is rejected otherwise. `spawn_actor`
handles the one instance its `Pid` is typed at, so its body's row carries
that instance only. A child that only sends needs no instance in its row:
`send` goes through the child's own mailbox.

## Keeping the continuation — `Cont[t, s, e]`

A clause may store `resume`, return it, or call it from a lambda or a
loop. It is then a value of type `Cont[t, s, e]`: `t` is what the op
returns, `s` the handle's type, `e` what the body performs besides the
handled effect, and `k(v) : s / e` resumes the body. `Cont[t, s]` is
the continuation of a pure body (`e` empty). Such a handle runs its
body on a stack segment; `kai build --explain` notes each one and why.
A dropped continuation discontinues its body: every `finally` on it
runs.

```kaikai
effect Yield { yield(x: Int) : Unit }

type Gen = Done | Next(Int, Cont[Unit, Gen])

fn upto(n: Int, lim: Int) : Unit / Yield =
  if n > lim { () } else { Yield.yield(n); upto(n + 1, lim) }

fn generate(lim: Int) : Gen =
  handle { upto(1, lim); Done } with Yield { yield(x, resume) -> Next(x, resume) }

fn sum_all(g: Gen, acc: Int) : Int = match g {
  Done       -> acc
  Next(x, k) -> sum_all(k(()), acc + x)
}

fn main() : Unit / Stdout = Stdout.print("#{sum_all(generate(10), 0)}")   # 55
```

The body's other effects reach the handlers around wherever `k(v)` is
called, not those around the first run, so `k(v)` needs `e` handled.
Dropping the continuation runs its `finally` blocks where it is dropped,
so a drop needs `e` handled too.

```kaikai
effect Yield { yield(x: Int) : Unit }
effect Log { log(s: String) : Unit }

type Gen[e] = Done | Next(Int, Cont[Unit, Gen[e], e])

fn counted(n: Int) : Unit / Yield + Log =
  if n == 0 { () } else { Log.log("at #{n}"); Yield.yield(n); counted(n - 1) }

fn generate() : Gen[Log] / Log =
  handle { counted(2); Done } with Yield { yield(x, resume) -> Next(x, resume) }

fn sum_all(g: Gen[Log], acc: Int) : Int / Log = match g {
  Done       -> acc
  Next(x, k) -> sum_all(k(()), acc + x)
}

fn main() : Unit / Stdout =
  handle { Stdout.print("#{sum_all(generate(), 0)}") }   # at 2, at 1, 3
  with Log { log(s, resume) -> { Stdout.print(s); resume(()) } }
```

- A continuation stays on the fiber that created it: a thunk handed to
  `spawn`, a fiber's result, or an actor message cannot hold one.
- A handle cannot return a value holding a continuation that performs
  the effect the handle discharges. A continuation that leaves its
  handlers some other way stops the program if resumed or dropped there.

A stateful handle (`with Eff(init)`) keeps its continuation too. It is
then a `Cont[(t, h), s, e]`, with `h` the state type, and `k(v, s)`
resumes the body with `v` and the next state `s`, as `resume(v, s)`
does. Inside the clause, `resume(v)` still means `resume(v, state)`.

```kaikai
effect Yield { yield(x: Int) : Unit }

type Sums = Total(Int) | Next(Int, Cont[(Unit, Int), Sums])

fn upto(n: Int, lim: Int) : Unit / Yield =
  if n > lim { () } else { Yield.yield(n); upto(n + 1, lim) }

fn sums(lim: Int) : Sums =
  handle { upto(1, lim) } with Yield(0) {
    yield(x, resume) -> Next(state + x, resume)    # the running sum so far
    return(_u)       -> Total(state)
  }

fn drive(g: Sums) : Unit / Stdout = match g {
  Total(t)   -> Stdout.print("total #{t}")         # total 10
  Next(s, k) -> { Stdout.print("sum #{s}"); drive(k((), s)) }
}

fn main() : Unit / Stdout = drive(sums(4))
```

## Build your own generator

A generator is three things the program declares itself: an effect the
producer performs, a type that holds the next element and the
continuation, and a handler that keeps `resume`. Nothing more is needed.

The handler in `stream` turns each `Emit.emit(v)` into `Next(v, resume)`.
The producer then waits on its own stack segment until a consumer calls
`k(())`, which runs it to its next `emit`. Because the producer is
suspended rather than run to the end, it may be infinite, like
`fibonacci` here.

Each stage is itself a generator that steps its source from inside its
own producer. `map` re-emits every element through `f`. `zip_with` steps
two sources in lockstep, and `take_until` stops after the first element
that satisfies `p`. A stage's functions run inside the producer, so they
are pure.

The pipeline below compares the squares of 1..99 with the fibonacci
sequence and prints each index and difference, up to the first negative
one: 13 lines, ending in `13 -64`. When `take_until` stops, the rest of
the pipeline goes unreferenced. Dropping a continuation discontinues
its producer, so the endless `fibonacci` never runs again and its
segment is released.

```kaikai
effect Emit { emit(v: Int) : Unit }

type Stream = Done | Next(Int, Cont[Unit, Stream])

fn stream(body: () -> Unit / Emit) : Stream =
  handle { body(); Done } with Emit { emit(v, resume) -> Next(v, resume) }

fn naturals(from: Int, to: Int) : Unit / Emit =
  if from >= to { () } else { Emit.emit(from); naturals(from + 1, to) }

fn fibonacci(a: Int, b: Int) : Unit / Emit = {
  Emit.emit(a)
  fibonacci(b, a + b)
}

fn emit_mapped(s: Stream, f: (Int) -> Int) : Unit / Emit = match s {
  Done       -> ()
  Next(v, k) -> { Emit.emit(f(v)); emit_mapped(k(()), f) }
}

fn map(s: Stream, f: (Int) -> Int) : Stream = stream { emit_mapped(s, f) }

fn emit_zipped(a: Stream, b: Stream, f: (Int, Int) -> Int) : Unit / Emit = match a {
  Done        -> ()
  Next(x, ka) -> match b {
    Done        -> ()
    Next(y, kb) -> { Emit.emit(f(x, y)); emit_zipped(ka(()), kb(()), f) }
  }
}

fn zip_with(a: Stream, b: Stream, f: (Int, Int) -> Int) : Stream =
  stream { emit_zipped(a, b, f) }

fn emit_until(s: Stream, p: (Int) -> Bool) : Unit / Emit = match s {
  Done       -> ()
  Next(v, k) -> {
    Emit.emit(v)
    if p(v) { () } else { emit_until(k(()), p) }
  }
}

fn take_until(s: Stream, p: (Int) -> Bool) : Stream = stream { emit_until(s, p) }

fn each_from(s: Stream, i: Int, f: (Int, Int) -> Unit / Stdout) : Unit / Stdout = match s {
  Done       -> ()
  Next(v, k) -> { f(i, v); each_from(k(()), i + 1, f) }
}

fn each_indexed(s: Stream, f: (Int, Int) -> Unit / Stdout) : Unit / Stdout = each_from(s, 0, f)

fn main() : Unit / Stdout = {
  let squares = map(stream { naturals(1, 100) }, (x) => x * x)
  let fibos = stream { fibonacci(1, 1) }
  let diffs = take_until(zip_with(squares, fibos, (s, f) => s - f), (d) => d < 0)
  each_indexed(diffs, (i, d) => Stdout.print("#{i + 1} #{d}"))
}
```

The stdlib ships the same shape as `gen` (`kai doc gen`): `Yield[t]`,
`Gen[t, e]`, `generate`, and stages that ride the pipes. There the
producer may perform other effects too: they are the `e` of `Gen[t, e]`.

## Stdlib effects

Stdin, Stdout, Stderr, File, Env, Clock (`import time`), Random,
SecureRandom, NetTcp, NetUdp, NetUnix, NetDns (`kai info net`),
Process, Spawn, Cancel, Actor[msg], Signal, Mutable, State, Reader,
Writer, Log, Link, Monitor, Ffi. Two row aliases name common sums:
`Console` is `Stdout + Stderr + Stdin`, and `Io` is
`Console + Env + File`.

Full catalog: `docs/effects-stdlib.md`. `main` installs the default
handler of every stdlib effect its row names (see *Default handlers*
above).

An effect you declare or import with a stdlib effect's name shadows it
for bare uses in that file; the stdlib one stays reachable qualified:

```kaikai
effect Log { note(n: Int) : Unit }

fn report() : Unit / Log + effects.Log = {
  Log.note(1)                  # this file's Log
  effects.Log.info("done")     # the stdlib Log
}

fn main() : Unit / Stdout = {
  handle {
    handle { report() } with Log {
      note(n, resume) -> { println("note #{n}"); resume(()) }
    }
  } with effects.Log {
    info(m, resume) -> { println(m); resume(()) }
  }
}
```

## NOT IN KAIKAI

- `do { ... }` notation (Haskell). Effect-using code is just a
  block; the row type carries the discipline.
- Multi-shot resume. One-shot only.
- Effect polymorphism via type classes. kaikai uses row variables.
- Throwing/catching exceptions. Use `Result[a, e]` with postfix `!`,
  or declare an effect whose op returns `Nothing`.

## See also

`kai info fibers`, `kai info actors`, `kai info syntax`
