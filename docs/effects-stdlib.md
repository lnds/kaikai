# stdlib effects

Doc A (`docs/effects.md`) pinned *how* effects work in kaikai:
rows, unification, syntax, `handle`/`resume`, inference. This
document (Doc B) pins *which* effects the stdlib ships, what their
operations look like, which helpers live alongside them, how the
current non-effect builtins migrate behind those capabilities, and
what the runtime installs around `main`. Doc C
(`docs/effects-impl.md`) covers op dispatch and the handler-stack
runtime.

The catalog is fixed, with handlers either provided natively by the
runtime or written in kaikai. There are no exception hierarchies, and
a builtin's default handler cannot be swapped at link time (a user
effect declares its own defaults with a `default { }` block). Closed
effect aliases (Doc A §*Open questions* #5) are permitted
and used by the stdlib sparingly.

## Catalog

| Effect          | Purpose                                       | Default handler?      |
|-----------------|-----------------------------------------------|-----------------------|
| `Stdout`        | standard output                               | yes (runtime, if in `main`'s row) |
| `Stderr`        | standard error                                | yes (runtime, if in `main`'s row) |
| `Stdin`         | terminal input                                | yes (runtime, if in `main`'s row) |
| `Env`           | command-line args and process environment     | yes (runtime, if in `main`'s row) |
| `File`          | filesystem read/write                         | yes (runtime, if in `main`'s row) |
| `Clock`         | wall-clock and monotonic time, sleep          | yes (runtime, if in `main`'s row) |
| `Random`        | non-cryptographic randomness                  | yes (runtime, if in `main`'s row) |
| `SecureRandom`  | cryptographically-secure randomness           | yes (runtime, if in `main`'s row) |
| `NetTcp`        | TCP byte-level networking                     | yes (runtime, if in `main`'s row) |
| `NetUdp`        | UDP byte-level networking                     | yes (runtime, if in `main`'s row) |
| `NetDns`        | DNS resolution                                | yes (runtime, if in `main`'s row) |
| `NetUnix`       | Unix-domain stream sockets                    | yes (runtime, if in `main`'s row) |
| `Process`       | OS-level process spawn, wait, exit            | yes (runtime, if in `main`'s row) |
| `Signal`        | trap POSIX signals on the running process     | yes (runtime, if in `main`'s row) — POSIX only |
| `Log`           | leveled diagnostic logging                    | yes (runtime, if in `main`'s row) — writes to stderr |
| `State[t]`      | value-threaded mutable state                  | no (user supplies)    |
| `Reader[t]`     | read-only ambient value                       | no (user supplies)    |
| `Writer[w]`     | accumulating log / output                     | no (user supplies)    |
| `Mutable`       | heap cells and arrays (the `Array` escape)    | yes (runtime-trivial, invisible in user code) |
| `Cancel`        | cooperative cancellation                      | yes (scheduler-wired) |
| `Spawn`         | fibers and nurseries                          | yes (root nursery) — cross-ref `docs/structured-concurrency.md` |
| `Ffi`           | crossings to C via `extern "C"` declarations  | yes (compiler-synthesised) |
| `Js`            | crossings to JavaScript via `extern "js"` declarations | no (refused at `main` on a host build; runs on `wasm32-browser`) |

Mailboxes and message passing (`Actor[msg]`, with `Link` and
`Monitor`) are specified in `docs/actors.md`, because the mailbox
model (bounded vs unbounded, supervision, links/monitors) is its own
design surface; it does not fit inside a single table row.

The stdlib groups the IO effects under two closed aliases
(`stdlib/effects.kai`). They are rows, not effects: a function
names `Stdout`, never `Console`, when it calls an op.

```kaikai-fragment
type Console = Stdout + Stderr + Stdin
type Io = Console + Env + File
```

Functions that only print use `/ Stdout`. Functions that read
user input add `/ Stdin`. Functions that read configuration get
`/ Env + File`. The `Io` alias is the umbrella when a function
does "several of the above" and the precise breakdown is not
worth spelling out. Diagnostics keep the alias when it resolves
cleanly and expand to the label set only on mismatch, per Doc A
§*Open questions* #5.

`Clock`, `Random`, `SecureRandom`, the network effects (`NetTcp`,
`NetUdp`, `NetDns`, `NetUnix`), and `Process` are kept *out* of the
`Io` alias. Networking and process control
have distinct operational costs (latency, peer failure,
fork/exec weight) and a function that "logs and reads config"
should not silently gain capability over the network or over
subprocesses just because both sit under a convenience name.
Each of those effects appears explicitly in signatures.

"Default handler" means: if `main`'s row contains this effect and
no user handler appears, the runtime installs a stdlib-provided
handler. Every other effect must be closed by the user before
`main` returns, or the compiler refuses the build.

The default-handler wiring is uniform: every builtin effect and every
user-declared effect whose `default { }` block bridges its clauses via
the `$extern_handler` intrinsic gets auto-installed at main entry; the
codegen walks the declarations, with no per-builtin table. Practical
consequence: a user effect can mirror a builtin's
ergonomics by adding a `default { }` block whose clauses point at a
runtime C entry (the bridge does not validate the C symbol exists —
that's the FFI contract). A user effect may instead write its default
clauses in kaikai; the program entry installs them around its body and a
handle that omits an op inherits them (`docs/effects.md` §`default { }`
blocks). No stdlib effect uses one.

## Three classes of builtin effect

"Builtin" is not one privileged category — it is three, each with a
distinct reason to exist and a distinct dispatch mechanism. A builtin
exists only when one of these three applies; none is arbitrary.

1. **Value-transportable** (`Stdout`, `Stderr`, `Stdin`, `Env`,
   `File`, `Clock`, `Random`, `SecureRandom`, the network effects,
   `Process`, `Signal`, `Mutable`, and the user-defined `State[t]`,
   `Reader[t]`, `Writer[w]`). Their evidence is a value that travels
   as an injected hidden parameter; the `default { }` property decides
   only which supplier fills the slot. These are uniform with
   user-declared effects — a builtin here has no privilege a user
   effect lacks. `frame_effect_is_carried` draws the line.

2. **Fiber-local** (`Cancel`, `Link`, `Monitor`, `Spawn`, `Actor`).
   The scheduler installs their evidence *per fiber* (cancel pad,
   link set, mailbox, nursery). They cannot ride an injected slot:
   transporting one across a `spawn` would carry a parent's handler
   into a child, where capabilities must not cross. This is a
   soundness constraint, not pending work — they resolve through the
   runtime's per-fiber disposition permanently. `frame_is_fiber_local`
   lists them.

3. **Boundary marker** (`Ffi`, declared `effect Ffi {}` — the only
   zero-op effect). It carries no operations and dispatches nothing.
   Its sole job is to appear in the row: a signature with `/ Ffi`
   documents that the function crosses to C, where the effect system
   loses visibility and cannot verify purity. It uses the row machinery
   as an honesty marker for a trust boundary, not as a dispatch site.
   `Js` (`effect Js {}`) is the same kind of marker for `extern "js"`
   declarations; it has no default handler, so a program whose `main`
   reaches it is refused on a host build and builds for `wasm32-browser`.

### Which effects a browser `main` may perform

A program built with `--target=wasm32-browser` runs on a page, which has no
processes, sockets, signals, files or stdin. The
compiler refuses, at `main`, any of these effects left in `main`'s final row,
with a diagnostic naming the effect and the target. An effect closed by a
`handle` inside `main` never reaches the row, so a program that supplies its
own handler still builds.

| Effect | Browser `main` | Why |
|---|---|---|
| `Stdout`, `Stderr`, `Env`, `Random`, `SecureRandom`, `Log`, `Mutable`, `State`, `Reader`, `Writer` | allowed | the page supplies or the runtime keeps them |
| `Clock` | allowed | `wall_now`, `monotonic_now` and `sleep_ns` run; a sleep parks on the page's event loop (JSPI) and the page stays responsive |
| `Process` | allowed | `exit` runs; every other op stops at run time with `kai: this host has no processes` |
| `Js` | allowed | the page is the JavaScript host (refused on a host build) |
| `Signal` | refused | no signals on a page |
| `NetTcp`, `NetUdp`, `NetUnix`, `NetDns` | refused | no sockets |
| `File`, `Stdin` | refused | no file system or stdin |
| `Spawn`, `Cancel`, `Link`, `Monitor`, `Actor` | allowed | fibers, sleeps and `receive_timeout` suspend through the host (JSPI) |

The rule: an effect is refused when no operation of it runs in the page, and
allowed, with runtime stops for the operations that cannot run (the `Process`
operations other than `exit`), when some do. The check works on
rows, not operations.

### Which effects a WASI `main` may perform

A program built with `--target=wasm32-wasi` runs on a WASI runtime (preview 1)
with no JavaScript host and no fibers. The compiler refuses, at `main`, the
effects below, with a diagnostic naming the effect and the target.

| Effect | WASI `main` | Why |
|---|---|---|
| `Stdout`, `Stderr`, `Stdin`, `Env`, `Random`, `SecureRandom`, `Log`, `Mutable`, `State`, `Reader`, `Writer` | allowed | WASI calls or the runtime |
| `File` | allowed | through the preopened directories |
| `Clock` | allowed | `wall_now`, `monotonic_now`; `sleep_ns` blocks the instance |
| `Process` | allowed | `exit` runs; every other op stops at run time |
| `Spawn`, `Cancel`, `Link`, `Monitor`, `Actor` | refused | fibers are not available on `wasm32-wasi` |
| `Signal` | refused | no signals |
| `NetTcp`, `NetUdp`, `NetUnix`, `NetDns` | refused | preview 1 has no sockets |
| `Js` | refused | no JavaScript host |

### The browser effects

`stdlib/web/` adds four ordinary effects whose handlers are kaikai code over
`extern "js"`; `web.run { … }` installs all of them and carries `Js` in its row,
so a program that uses them builds only for `wasm32-browser`.

| Effect | Module | Operations |
|---|---|---|
| `Dom` | `web.dom` | `query`, `create`, `append`, `remove`, `set_text`, `set_attr`, `set_style`, `listen`, `next_event`, `poll_event`, the 2D canvas and per-pixel image ops |
| `Timer` | `web.timer` | `now_ms`, `sleep_ms`, `animation_frame`, `every` |
| `Fetch` | `web.fetch` | `get` |
| `Storage` | `web.storage` | `get`, `set`, `remove` |

`Dom.next_event` returns an `Event { kind, key, x, y, target }` the page posted
after `listen` (or a `Timer.every` tick); with none queued it parks the fiber
until the host wakes the runtime, so an idle page sleeps.

Sections are self-contained; skim the catalog, then dive where
you care.

## Syntax note: trailing lambdas

Many stdlib helpers take a lambda as their last argument (`nursery`,
`with_reader`, `with_dns`, and the like). Such a call has two
equivalent forms:

```kaikai
fn twice(f: () -> Unit / Stdout) : Unit / Stdout = { f(); f() }

fn main() : Unit / Stdout = {
  # Paren form — always legal.
  twice(() => Stdout.print("paren"))

  # Trailing-lambda form — sugar: the final `() -> t` argument may
  # be written as a block outside the parens.
  twice { Stdout.print("trailing") }
}
```

Trailing lambdas are a separate construct from `handle ... with
... { ... }`. Doc A §*Handling* pins `handle` and `with` as
reserved keywords forming a dedicated control-flow production —
not a function call with a trailing block. Trailing lambdas apply
to ordinary functions; the grammar does not special-case any
helper, only `handle`/`with`.

Rule of thumb: prefer the trailing form when the lambda is the
whole intent of the call, and the paren form when the lambda is one
argument among peers. `kai info syntax` §*Trailing lambdas* is the
reference.

## Syntax note: capability read/write sugar

Two small sugars make `State` and `Reader` capabilities read as
concisely as local variables. `:=` is the single mark of
mutability: it declares and writes a cell, and a bare identifier
reads one.

```text
# Naked read:  counter   ≡   counter.get()    (State)
#              config    ≡   config.ask()     (Reader)
#
# Write with `cap := v`:  counter := v   ≡   counter.set(v)
```

Both are strictly limited — each sugar only applies to one
specific op shape on one specific effect:

1. **A naked read only lowers `State[t].get()` and
   `Reader[t].ask()`.** Other zero-argument operations (like a
   hypothetical `Clock.now()`) still need `Clock.now()` spelled
   out. The bare identifier reads the capability's current value.
2. **`:=` applies only to `State[t].set(v)`.** Any other
   `set`-shaped op on some other effect keeps `.set(v)`.
3. **A capability read must be a simple binding** (`counter`,
   not `config.section.level`).
4. **The naked read and `:=` require an `as`-bound capability
   name.** `State := v` is not legal; only bindings like
   `handle { ... } with State[Int](0) as counter { ... }` can
   use the sugar. Using the default capability name (`State`
   itself) forces the explicit `State.get()` / `State.set(v)`.

`:=` is the single mark of mutability — `var x := init` declares
the cell, `x := v` writes it, and a bare `x` reads it. The read
needs no marker because `:=` already makes the cell visible at
its declaration and at every write, consistent with Doc A
§*Context*'s capability-passing-explicit stance.

```kaikai
fn main() : Unit / Stdout = {
  let r = handle {
    counter := counter + 1
    counter := counter + 1
    counter
  } with State[Int](0) as counter {
    get(resume)    -> resume(state)
    set(v, resume) -> resume((), v)
  }
  let c = handle { config + 1 } with Reader[Int] as config {
    ask(resume) -> resume(41)
  }
  Stdout.print("#{r} #{c}")   # 2 42
}
```

## Syntax note: local mutable cells with `var`

The commonest use of `State[t]` is not a long-lived threaded
state but a local mutable variable — a counter in a loop, an
accumulator in a builder function. Writing a full
`handle { ... } with State[t](init) as name { clauses }`
block for something Koka spells as `var x := 0` is friction Doc
B would rather not ship.

The `var` keyword declares a local mutable cell:

```kaikai
type Event = { cost: Int }

fn sum_costs(events: [Event]) : Int / Stdout {
  var total := 0
  each(events, (e) => {
    total := total + e.cost
    Stdout.print("running: #{total}")
  })
  total
}

fn main() : Unit / Stdout = Stdout.print("#{sum_costs([Event { cost: 2 }, Event { cost: 3 }])}")
```

`var total := 0` desugars to a `handle { rest-of-block } with
State[Int](0) as total { ... }` wrapping everything from the
`var` down to the closing `}` of the enclosing block. The
generated handler uses the canonical clauses — there is no other
useful choice for a local cell:

```text
get(resume)    -> resume(state)
set(v, resume) -> resume((), v)
return(x)      -> x
```

Consequences:

- **The cell does not escape the block's effect row.** Because
  the implicit `handle` closes `State[t]` in the same scope, the
  enclosing function's signature is unchanged. `sum_costs`
  above is `/ Stdout`, not `/ Stdout + State[Int]`.
- **Scope is the innermost block.** The cell is live from its
  `var` line to the next `}`, matching `let`.
- **Nested `var`s nest handlers.** Each `var` is its own
  `handle`, innermost first. One-shot resume stays a tail call,
  so there is no per-update runtime cost beyond the
  state-threading the handler was already doing.
- **Explicit annotation is optional.** `var total := 0` infers
  `Int`; `var total: Int := 0` is the annotated form.
- **Sibling to `let`, not replacement.** `let` is immutable
  binding; `var` is a local `State[t]` cell. Both survive,
  each with its own intent.

A `var` declaration at function-top level is the usual case;
declaring one deeper (inside an `each` callback, say) works but
is rarely what you want — the cell dies at the inner block's
`}` and is not visible to siblings.

### Performance

A naive reading of the desugar suggests every `var` update
allocates and threads a fresh handler invocation. It does not.
`var` is always local and always uses the canonical clauses, so the
compiler specialises it
down to a stack-allocated mutable slot (Koka's "variable
specialization"). End result: `var counter := 0; counter :=
counter + 1` lowers to the same native code as a C mutable
`int`. Full details live in Doc C; for Doc B it is enough to
know the ergonomy is free.

## Syntax note: array indexing
<!-- coverage: skip --> sugar shipping in m7b; coverage by m7b sugar fixtures

`Mutable.array_get` and `Mutable.array_set` get their own
concise spelling, because `a[i]` is universal enough that
writing the op name out would stand out:

- `a[i]`       ≡ `Mutable.array_get(a, i)`  — read
- `a[i] := v`  ≡ `Mutable.array_set(a, i, v)` — write

Both require `a : Array[t]` (held by a `let`, a parameter or a `var`); a write needs `Mutable` in the effect
row when the caller can observe it (§`Mutable` *Observable-effects
discipline*). `Ref[t]` has sigils of its own: prefix `&` makes a
cell, prefix `@` reads it, and `r := v` writes it (`kai info syntax`
§*Capability sugar*).

## `Stdout` and `Stderr`

### Declaration

```kaikai-fragment
effect Stdout {
  print(s: String) : Unit
  is_tty() : Bool
}

effect Stderr {
  eprint(s: String) : Unit
  is_tty() : Bool
}
```

`print` / `eprint` append `\n` to the string before writing.
Neither carries a failure type: under the default handler, the
common recoverable fault (pipe closed on the other side, `EPIPE`)
is absorbed silently, and any remaining fault is catastrophic
enough to panic. Separate effects let a test harness capture
stdout without touching stderr writes.

`is_tty() : Bool` reports whether the stream is a terminal, per
`isatty(3)` on the stream's own fd (`Stdout` asks fd 1, `Stderr`
fd 2; `Stdin` has the same op on fd 0). It is the standard gate
for ANSI colour: emit escapes when `Stdout.is_tty()`, plain text
under a pipe or redirection. `Env.get("NO_COLOR")` covers the
user-override half of that convention.

### Default handler

Runtime-installed around `main` when `Stdout` or `Stderr` is in the row.
Each clause calls `Ffi` (`fputs(s, stdout)` / `fputs(s, stderr)`,
then `fputc('\n', …)`) and resumes with `()`.

Fault handling inside the clause:

- The runtime installs `SIG_IGN` on `SIGPIPE` at startup, so a
  closed downstream pipe returns `EPIPE` from the write instead
  of killing the process. The clause treats `EPIPE` as a no-op —
  nothing is written, the clause resumes, the program keeps
  running. This is what lets `kai run foo.kai | head` terminate
  cleanly.
- Any other `errno` (e.g. `EBADF`, `ENOSPC` on stdout to a file)
  is treated as a panic: the runtime writes a banner to the
  original stderr (via the raw fd it captured at startup) and
  calls `exit(1)`.

### Capture / interception

A test harness that wants to capture stdout writes its own
`handle { body() } with Stdout { print(s, resume) -> {
captured.push(s); resume(()) } ; is_tty(resume) -> resume(false) }`. The default only installs when no user handler covers the
effect in scope.

## `Stdin`

### Declaration

```kaikai-fragment
effect Stdin {
  read_line()        : Option[String]
  read_bytes(n: Int) : String
  is_tty()           : Bool
}
```

Two reading ops. `read_line()` returns `None` on EOF/closed pipe
(routine, not an error). `read_bytes(n)` returns a `String` of at
most `n` raw bytes (newlines included); on EOF the returned string
is shorter than `n` — possibly empty. The LSP framing use case
treats a short read as the protocol's own end-of-stream signal.
See §*Error model* below for the rule.

### Error model

`Option[t]` is the shape for ops where the caller wants to stop on
absence but never to inspect a fault message in detail.
`read_line` fits because "no more input" is structural and every
real fault reduces to "the terminal is broken, bail". `File` uses
`Result` instead for the opposite reason (callers branch on the
motive).

### Default handler

Runtime-installed around `main` when `Stdin` is in the row. The
clause calls `fgets`. Cases:

- Some bytes read ending in `\n`: strip the trailing `\n` and
  resume with `Some(line)`.
- Some bytes read with no trailing `\n` (last line of a file
  with no final newline, or a terminal peer that closed mid-
  line): resume with `Some(line)` as-is.
- Zero bytes and EOF: resume with `None`.
- `ferror`: indistinguishable from EOF at this layer; resumes
  with `None`. A caller that must tell a fault from end-of-input
  reads with `read_bytes` and interprets the short read itself.

The caller cannot distinguish "line ended with `\n`" from "line
ended at EOF without `\n`" — matches Python's `input()`, Rust's
`BufRead::read_line`, Go's `bufio.Scanner.Text()`. When that
distinction matters (e.g. LSP JSON-RPC framing, where the body
length comes from a header and may contain embedded newlines),
use `read_bytes(n)`: the runtime calls `fread` and returns
exactly `n` bytes — or fewer on EOF.

> **v1 status (R3 reactor, 2026-05-15):** `read_line` and
> `read_bytes` park the *fiber* on the reactor's singleton stdin
> slot. Fd 0 is flipped to `O_NONBLOCK` once per process (with an
> `atexit`-restored cleanup so the user's shell does not inherit
> non-blocking stdin), and the handler's `read()` loop parks on
> `EAGAIN`. The scheduler's `poll()` set grows a third slot for
> `STDIN_FILENO` whenever a waiter is registered, and POLLIN /
> POLLHUP / POLLERR all wake the parked fiber. Pre-R3 the handler
> blocked the OS thread inside `fgetc` / `fread` and every other
> fiber starved until input arrived. Multiple concurrent stdin
> readers are a logic bug — a second fiber attempting to park
> while the slot is held panics with `"stdin: multiple fibers
> reading concurrently is undefined; serialize via an actor"`;
> the singleton-fd shape mirrors the discipline already enforced
> for stdout / stderr. Cancel mid-syscall is NOT delivered: the
> cancel pad fires at the next yield-point hook after the wake,
> matching the cooperative-cancellation contract from R1.

## `Env`

### Declaration

```kaikai-fragment
effect Env {
  args()                               : [String]
  get(name: String)                    : Option[String]
  set_var(name: String, value: String) : Result[Unit, String]
  unset_var(name: String)              : Result[Unit, String]
  vars()                               : [Pair[String, String]]
}
```

- `args()` returns the command-line arguments passed to the
  process, excluding the program name.
- `get(name)` returns `Some(value)` if the environment variable
  `name` is set, `None` otherwise. Looking up an unset variable
  is a value, not a failure.
- `set_var` / `unset_var` mutate the process environment and report
  an OS failure as `Err`.
- A name of 1024 bytes or more, or one with an embedded NUL, names no
  variable: `get` returns `None` and the write ops an `Err`. `set_var`
  also refuses a value with an embedded NUL.
- `vars()` returns the whole environment block as name/value pairs.

### Why `Env` and not pure

In kaikai a pure function is deterministic and depends only on
its arguments. Both `args()` and `get(name)` depend on the
surrounding process state — the invoking command line and the
environment block — not on their arguments alone, so they cannot
be pure. Filing them under `Env` preserves the invariant without
a special case in the inferencer.

### Default handler

Runtime-installed around `main` when `Env` is in the row. `args`
reads a pre-captured `argv` slice; `get` calls the libc `getenv`
and lifts the `NULL` result to `None`. Every op resumes.

Not provided: the working directory (`cwd`, `chdir`) and process
identity (`pid`, `hostname`).

## `File`

### Declaration

```kaikai-fragment
effect File {
  read_file(path: String)                         : Result[String, String]
  write_file(path: String, contents: String)      : Result[Unit, String]
  # Chunked / streaming IO over a capability-carrying handle.
  open_read(path: String)                         : Result[FileHandle<read>, String]
  read_chunk(h: FileHandle<read>, max: Int)       : Result[String, String]
  open_write(path: String)                        : Result[FileHandle<read + write>, String]
  write_chunk(h: FileHandle<write>, data: String) : Result[Unit, String]
  close_file(h: FileHandle)                       : Unit
}
```

Separate from `Console`, `Stdin`, and `Env` because its error
shape is different: filesystem faults carry inspectable motives
("no such file", "permission denied", "disk full") that callers
routinely branch on, whereas the other three either cannot fail
or distinguish only "nothing more" from "real fault". Keeping
`File` separate lets a signature like `/ Console + Env` mean
"touches terminal output and process args, does not open disk".

### Error model

Every op but `close_file` returns `Result[_, String]`. See §`Stdin`
*Error model* for the rule that picks `Result` vs `Option`: `File`
lands on the `Result` side because callers branch on the motive. The
payload is a raw `String` message. Callers that want to abort on any
fault propagate with postfix `!`.

### Default handler

Runtime-installed around `main` when `main`'s row contains
`File`. Each clause delegates to `Ffi` (`fopen`/`fread`/`fwrite`/
`fclose`) and resumes with an `Ok` or `Err` value depending on
the C call's return. No clause ever short-circuits — errors flow
as data, not through the row.

> **v1 status (R1 reactor, 2026-05-15):** `read_file` and
> `write_file` park the *fiber* and offload the blocking stdio
> syscall to a 4-worker thread pool. The scheduler's `poll()`
> loop wakes on a self-pipe byte written from the worker once
> the op completes. Pre-R1 the syscalls ran inline on the
> scheduler thread and blocked every other fiber. Linux's
> `epoll` does not surface readiness for regular files, so the
> thread-pool offload is the portable shape — the worker count
> is fixed at 4 for v1; `io_uring` and dynamic pool sizing are
> post-MVP. `read_bytes` / `write_bytes` and the
> `exists`/`delete`/`rename` core builtins are *not* yet on
> the parking path — they still run inline; routing the rest
> through the pool queues for the file-bytes follow-up lane.

Because the default is installed automatically, `main` does not
need to write `handle { ... } with File { ... }` itself.

### Chunked / streaming IO

The bulk `file.read` / `file.write` pair materialises a whole file
as one `String`. For unbounded input (logs, data files) the five
chunked ops keep an OS file descriptor open across calls so a
consumer can pull a large file piece-by-piece without holding it
all in memory:

- `open_read(path) : Result[FileHandle<read>, String]` — open
  read-only.
- `read_chunk(h, max) : Result[String, String]` — requires `<read>`;
  read up to `max` bytes. `Ok("")` is the **EOF sentinel** (never an
  `Err`); a short read (fewer than `max` bytes but more than zero) is
  normal — the caller loops until it sees the empty string.
- `open_write(path) : Result[FileHandle<read + write>, String]` —
  open read-write (`O_RDWR`), creating (mode 0644) and truncating any
  existing file.
- `write_chunk(h, data) : Result[Unit, String]` — requires `<write>`;
  write every byte of `data`, looping over partial writes.
- `close_file(h) : Unit` — takes a bare handle (no capability
  demanded); close the descriptor. Single error channel collapses to
  none: the fd is gone either way.

`FileHandle` is an opaque runtime handle — a record `{ fd: Int }`,
the same shape as the net `Conn` — carrying its capability as a
`Perm` habitant (`kai info kinds` §Perm). The capability is what the
code declared at open time, so writing through a read-only handle is
a compile-time mismatch; the OS's runtime verdict still rides each
op's `Result`. Handler implementations and test doubles mint handles
with `file_handle(fd)`, whose perm the context's expected type
chooses. `FileHandle` is single-owner: sharing one across fibers is
undefined, the same stance as the stdin singleton.

The error register is `Result[_, String]` (Ok first),
mirroring `read_file` — callers branch on the motive (missing /
permission / mid-stream fault). The ergonomic line surface layers on
top of these primitives in `stdlib/stream.kai`: the lazy generator
carrier `Stream[t, e]` over the `Emit[t]` effect with `read_lines` /
`write_lines` and the pipe-canonical combinators.

### `ReadFault`

The recoverable per-element fault for streamed reads, declared in
`stdlib/stream.kai`. It exists because `read_lines` keeps the element
type a clean `String` and routes faults through the row instead, so a
consumer-side `handle` decides the per-element policy:

```kaikai-fragment
effect ReadFault {
  bad_chunk(msg: String) : Unit      # resumable → resume = skip the chunk, continue
  open_fault(msg: String) : Nothing  # Nothing → abort-only (cannot resume)
}
```

`bad_chunk` returns `Unit`, so a handler that resumes drops the failed
chunk and continues (skip policy); a handler that abandons the
continuation aborts. `open_fault` returns `Nothing`: a stream whose
source cannot open has nothing to resume into, so it is abort-only by
construction. This is why `read_lines` carries `File + ReadFault`: a
single `Nothing`-returning op cannot express the skip policy, and the
policy itself is domain knowledge. `ReadFault` is a stdlib
user effect (no runtime default handler): a forcing consumer must
`handle ... with ReadFault` to choose a policy, or the typer reports
`effect not handled: ReadFault`.

The abort path (a `bad_chunk` handler that does not resume) still
releases the producer's handle: `read_lines` and `write_lines` bracket
the file with a handler carrying `initially` / `finally`, so
`close_file` runs on the unwind even though the fault jumps clean over
the read loop. The producer does not interpret `ReadFault` to achieve
this — doing so would shadow the consumer's skip-or-abort policy.
`examples/effects/stream_abort_leak.kai` pins the balance.

> **v1 status (issue #771, 2026-06-09):** the five chunked ops park
> the *fiber* and offload their blocking `open`/`read`/`write`/
> `close` syscall to the same 4-worker R1 thread pool as
> `read_file` — regular files are not `epoll`-pollable, so the pool
> is the portable readiness path. Cancel-safety of an open handle
> (an fd leaks if a fiber is cancelled between `open_*` and
> `close_file`) is a known limitation, same honesty treatment as
> the non-atomic `append`; the cancel-aware bracket is post-MVP.

### Overwrite semantics for `file.write`

`file.write(path, contents)` truncates and rewrites `path` if it
exists, or creates it if it does not. Matches `fopen(path, "w")`
and matches Python/JS expectations. Appending is
`file.append(path, contents)`. "Create only if missing" is
`file.create_new(path, contents, mode)`.

### File modes

`file.create_new(path, contents, mode)` opens with `O_CREAT | O_EXCL`,
so it fails on any existing entry, and leaves the file with exactly the
permission bits `mode`, whatever the umask; at no point does the file
carry a bit `mode` lacks. `file.set_mode(path, mode)` is `chmod(2)`
on a file or directory, following symlinks, and `FileMetadata.mode`
reads the bits back (07777, without the file type). WASI has no file
modes: both calls return `Err` there and `mode` reads 0.

### Paths the system cannot name

A path with an embedded NUL, or longer than the system accepts, is
refused before anything is opened, written or removed: the operation
returns its usual error (`Err`, `false` from `file.exists`, `[]` from
`dir.list_dir` and `dir.walk`), and the message carries the whole path.

### Helpers beside the ops

The `File` row also covers core functions outside the effect
declaration, reached qualified through `fs.file`: `file.exists`,
`file.append`, `file.delete`, `file.rename`, `file.read_bytes` /
`file.write_bytes` (binary IO over `Array[Byte]`); the bare spellings
do not exist. Beside them, the core `dir_list_dir`, `dir_create_dir`,
`dir_remove_dir`, `dir_remove_all`, `dir_walk` (`dir_walk` skips symlinks), `dir_list_entries`
(entry kinds without following links). `fs.file.metadata(path)` reads a
file's metadata following links; `fs.file.symlink_metadata(path)` does not.

## `Clock`

### Declaration

Declared in `stdlib/time.kai` (`import time`):

```kaikai
import time

effect Clock {
  wall_now()        : WallTime
  monotonic_now()   : Instant
  sleep_ns(ns: Int) : Unit
}

fn main() : Int = 0
```

The `time` module wraps the ops as `now()`, `monotonic()` and
`sleep(d: Duration)`.

- `now()` returns the current wall-clock time as a `WallTime`.
  Subject to wall-clock jumps (NTP corrections, manual clock
  changes); use for user-facing timestamps, not for measuring
  intervals.
- `monotonic()` returns a monotonic timestamp as an `Instant` —
  a clock that never goes backwards. Its origin is unspecified;
  only differences are meaningful. Use for measuring elapsed time
  and for deadlines.
- `sleep(d)` suspends the current fiber for at least `d`. The
  scheduler may resume the fiber later than `d` if other work is
  pending — `d` is a lower bound, not a deadline. If the fiber's
  row contains `Cancel`, a cancellation delivered while the fiber
  is asleep wakes it through the standard `Cancel.raise()` path.

`WallTime`, `Instant`, and `Duration` are stdlib types declared
by the `time` module (see `docs/stdlib-layout.md`). The two
timestamp types are deliberately distinct so the type system
prevents mixing wall-clock and monotonic readings in arithmetic
— a common source of bugs (Rust and Go take the same approach).
Subtraction of two `Instant` values yields a `Duration`;
`monotonic() - earlier` is the standard "how long has it been"
idiom. `WallTime` supports comparison and formatting but
intervals between two `WallTime` values are advisory only,
because the wall clock can jump.

### Why `Clock` and not pure

Reading the clock is non-deterministic and depends on process
state (which clock source is selected, how the OS is set). Same
argument as `Env`: a function whose result depends on surrounding
process state cannot be pure.

### Default handler

Runtime-installed around `main` when `Clock` is in the row.

- `wall_now` calls `clock_gettime(CLOCK_REALTIME, ...)`.
- `monotonic_now` calls `clock_gettime(CLOCK_MONOTONIC, ...)`.
- `sleep_ns` registers the fiber as suspended with the scheduler's
  timer wheel, keyed on `monotonic() + d`. The scheduler resumes
  the fiber when the deadline elapses, or earlier if `Cancel` is
  delivered.

  > **v1 status (R1 reactor, 2026-05-15):** `kai_default_clock_sleep_ns`
  > parks the *fiber* on the reactor's sorted timer wheel keyed on
  > `CLOCK_MONOTONIC`. The scheduler's `poll()` loop blocks with
  > the deadline-derived timeout and resumes every fiber whose
  > deadline has fired in a single drain. Pre-R1 the op blocked
  > the OS thread inside `nanosleep`. A `Spawn.cancel` delivered
  > mid-sleep detaches the target from the timer wheel and unparks
  > it directly, so the fiber wakes on the cancel rather than
  > waiting for its deadline (`examples/effects/issue_679_cancel_reaches_parked.kai`).

The handler never short-circuits; clock ops always resume.

### Time scale

`KAI_TIME_SCALE=<n>`, read when the process starts, makes the program's
time run `n` times faster than real time (`n` a decimal in
`[0.001, 10000]`; another value is reported on stderr and ignored):

- the default `monotonic_now` advances `n` times faster from the
  process start;
- `sleep_ns`, `Actor.receive_timeout`, `NetTcp.recv_timeout` /
  `recv_bytes_timeout` and `NetUnix.recv_timeout` /
  `recv_bytes_timeout` wait their budget divided by `n`;
- `wall_now`, the runtime's internal pauses and waits made by C code
  reached through `Ffi` are not scaled.

It speeds time up without simulating it, so event order still depends on
real execution.

### User handlers

A `Clock` handler replaces the ops performed under it in the fiber that
installs it. A spawned fiber uses the default handler
(`docs/structured-concurrency.md` §*The spawn boundary*), and runtime
deadlines are armed on the runtime's clock without performing any
`Clock` op. To change the pace of a whole program, set
`KAI_TIME_SCALE`; to give a child a handler, install it inside the
spawned body.

### Error model

`clock_gettime` is infallible on supported platforms (Linux,
macOS, FreeBSD; the only documented `EINVAL` returns are for
clock IDs the runtime never passes). A failure here is treated
the same as `Stdout`: panic with a banner on stderr.

### Not provided

- Time zones and DST. `Instant` and `Duration` stay opaque and
  timezone-agnostic. Civil calendar types and arithmetic (dates,
  months, leap years) live in `stdlib/date.kai` — pure,
  timezone-naive, with a UTC-interpreting `from_walltime` bridge and
  `today() / Clock`; there are no tzdata/DST-aware conversions.
- Named timers (cancellable via handle). The `sleep`-via-`Cancel`
  pattern covers most needs.

## `Random`

### Declaration

```kaikai-fragment
effect Random {
  int_range(lo: Int, hi: Int) : Int
}
```

`int_range(lo, hi)` returns a uniformly-distributed value in the
closed interval `[lo, hi]`, like ranges and `SecureRandom`;
`lo == hi` returns `lo`. Calling with `lo > hi` stops the
program — there is no meaningful value to return; the inferencer
does not catch this.

`Random` is for non-cryptographic uses: simulations, sampling,
test fixtures. Cryptographic randomness lives in `SecureRandom`
(next section), declared as a separate effect for the safety
reason spelled out there.

### Why `Random` and not pure

Each call returns a different value depending on the PRNG state.
Same justification as `Env` and `Clock`: the result depends on
ambient process state (the PRNG's hidden cursor), not on
arguments alone.

### Default handler

Runtime-installed around `main` when `Random` is in the row. The
handler holds a PCG32 instance per thread, each seeded from the OS
CSPRNG the first time the thread draws, so no two threads replay one
stream. Each op draws from that instance and resumes; the handler
never short-circuits.

The default handler is **not deterministic across runs**. Tests
that need reproducibility install their own `Random` handler with
a fixed seed, in the same shape as the `Stdout` capture pattern.

### Error model

PRNG ops are infallible. `int_range(l, h)` with `l > h` is a
panic (programming error), not a recoverable fault.

### Helpers

The `random` module adds sampling helpers over `int_range`:
`choice(xs)`, `shuffle(xs)`, `sample(xs, k)`. Distributions
(`gaussian`, `exponential`, …) and reseeding are not provided; a
test that needs a reproducible stream installs its own handler.

## `SecureRandom`
<!-- coverage: skip --> effect declared, post-MVP; remove this marker when fixture lands

### Declaration

```kaikai-fragment
effect SecureRandom {
  int_range(min: Int, max: Int) : Int
  bytes(n: Int)                 : [Int]
}
```

A cryptographically-secure RNG. The op set is intentionally
minimal: bytes (as `[Int]`, each in `[0, 256)`) and ints are enough
for crypto primitives that
live above this effect; specialised distributions or stream APIs
are out of scope.

### Why separate from `Random`

`SecureRandom` is kept deliberately separate from `Random` so
that a test handler stubbing `Random` cannot weaken
security-sensitive paths (token generation, key material,
nonces). A signature `/ SecureRandom + Random` is unusual but
legal: it declares both that the function uses non-secure
randomness *and* secure randomness, with no implicit conflation
of the two.

### Default handler

Runtime-installed around `main` when `SecureRandom` is in the row.

- Linux: `getrandom(2)` with `flags = 0` (block until the kernel
  pool has enough entropy on first call; never blocks afterward).
- macOS / *BSD: `arc4random_buf(3)`.

The handler never short-circuits unless the syscall actually
fails, which on these platforms only happens under catastrophic
conditions (kernel pool unrecoverable). Such failures are treated
as panics, the same as `Stdout` and `Clock`.

### Error model

Infallible from the caller's perspective. The handler may
panic if the OS RNG is unavailable, but no `Result`
shape is exposed — code that needs cryptographic randomness
cannot run if the OS cannot provide it.

The `random_secure` module wraps the ops as `int(min, max)` and
`bytes(n)`. There is no typed key wrapper and no streaming API for
very large draws.

## `NetTcp`, `NetUdp`, `NetDns`
<!-- coverage: skip --> NetTcp shipped (examples/effects/net_tcp_localhost.kai), NetDns shipped #352 (examples/effects/net_dns_resolve.kai); NetUdp still post-MVP — remove this marker when the NetUdp fixture lands

### Declaration

Declared in `stdlib/net/tcp.kai`, `udp.kai` and `dns.kai`
(`import net.tcp`, …):

```kaikai
import net.tcp
import net.udp
import net.dns

effect NetTcp {
  connect(host: String, port: Int)                 : Result[Conn, String]
  listen(host: String, port: Int)                  : Result[Listener, String]
  accept(l: Listener)                              : Result[Conn, String]
  send(c: Conn, data: [Int])                       : Result[Int, String]
  recv(c: Conn, max: Int)                          : Result[[Int], String]
  recv_timeout(c: Conn, max: Int, nanos: Int)      : Option[Result[[Int], String]]
  send_bytes(c: Conn, data: Array[Byte])           : Result[Int, String]
  recv_bytes(c: Conn, max: Int)                    : Result[Array[Byte], String]
  recv_bytes_timeout(c: Conn, max: Int, nanos: Int) : Option[Result[Array[Byte], String]]
  close(c: Conn)                                   : Unit
}

effect NetUdp {
  bind(host: String, port: Int)                    : Result[UdpSocket, String]
  send(s: UdpSocket, dst: SocketAddr, data: [Int]) : Result[Int, String]
  recv(s: UdpSocket, max: Int)                     : Result[Pair[SocketAddr, [Int]], String]
  close(s: UdpSocket)                              : Unit
}

effect NetDns {
  resolve(host: String)                            : Result[[IpAddr], String]
}

fn main() : Int = 0
```

The three effects cover the byte-level networking capability,
each focused on one protocol family; bytes travel as `[Int]`, each
in `[0, 256)`. A function that does several names each one in its
row; there is no bundling alias.

Higher-level protocols (HTTP, WebSocket, gRPC) live in stdlib
modules that *use* the relevant effects — they do not introduce
new effects of their own. An HTTP client uses `/ NetTcp + NetDns`;
a UDP-only DNS-over-UDP probe uses `/ NetUdp + NetDns`.

`Conn`, `Listener`, `UdpSocket`, `IpAddr`, and `SocketAddr` are
declared beside their effect in the `net.*` modules (`Conn` /
`Listener` in `net.tcp`, `UdpSocket` / `SocketAddr` in `net.udp`,
`IpAddr` in `net.dns`). The socket handles keep their fd private;
`IpAddr` carries the textual IPv4 form (`{ addr: String }`) so it
round-trips through logging without a second decoder.

### Why three effects

The three families are kept distinct rather than fused into a
single `Net` effect because:

- Capability gating at the protocol boundary is meaningful: a
  component that should only resolve names but never open
  sockets uses `/ NetDns` and is statically prevented from going
  further.
- Each effect has few ops (DNS is a single op), keeping the
  catalog readable and the per-effect handler small.

### Error model

Every op except the `close` variants returns `Result[_,
String]`. Network errors are rich and callers routinely branch
on motive (host not found, connection refused, peer closed,
timeout). The payload is a raw `String`, same as `File`.

`NetTcp.close` and `NetUdp.close` return `Unit` rather than
`Result`: closing a socket can technically fail, but no caller
does anything useful with that information. The handler logs
and swallows.

`NetTcp.recv` returns `Ok([])` when the peer has closed the
connection cleanly. Callers distinguish "no data yet" from "peer
gone" by the empty list, matching the POSIX `recv() == 0`
convention. Asking for `max = 0` is a panic — there is no useful
"read zero bytes" call.

### Default handler

Runtime-installed around `main` for each of `NetTcp`, `NetUdp`,
`NetDns` independently when present in the row. Each op maps to
a POSIX socket call (`socket`, `connect`, `bind`, `listen`,
`accept`, `send`, `recv`, `close`) via `Ffi`. DNS resolution
goes through `getaddrinfo(3)`.

Blocking ops (`NetTcp.connect`, `NetTcp.accept`, `NetTcp.send`,
`NetTcp.recv`, the UDP equivalents, `NetDns.resolve`) suspend
the fiber via the scheduler's reactor (kqueue on macOS / *BSD,
epoll on Linux). The underlying file descriptor is set to
`O_NONBLOCK` and the fiber yields until the readiness event
fires, exactly the same mechanism as `Clock.sleep`. A `Cancel`
raised mid-call unwinds out of the op with no half-written
state visible to user code.

> **v1 status (R2 reactor, 2026-05-16).** The four blocking ops on
> `NetTcp` (`connect`, `accept`, `send`, `recv`) **park the fiber**
> via the scheduler's reactor (`poll()` over self-pipes plus every
> live socket fd, on macOS and Linux). The fd is flipped to
> `O_NONBLOCK` at creation time; on `EAGAIN` the fiber yields and
> the next `poll()` wake promotes it. `send` loops internally on
> partial writes so user code never sees a short write: a connection
> lost part way is an `Err`. A port outside 0..65535 is an `Err` in
> every op that takes one. `connect`
> handles `EINPROGRESS` by parking on write-readiness and then
> reading `SO_ERROR` to surface the handshake result. `Cancel` stays
> cooperative (`docs/structured-concurrency.md` §"Non-goals"): a
> fiber parked in `recv` / `accept` / `connect` is interrupted at
> the park boundary, not mid-syscall. Issue #630 closes the reactor
> for Hanga Roa.
>
> **NetDns (issue #352, 2026-06-06):** `NetDns.resolve` is now
> installed — runtime handler (`kai_default_netdns_resolve`, a
> `getaddrinfo(3)` shim restricted to `AF_INET`), compiler builtin
> (`builtin_netdns_decl` + the `IpAddr` companion type), and the
> `stdlib/net/dns.kai` module (`resolve` / `resolve_first` /
> `with_dns`). Unlike the four `NetTcp` ops above, `resolve` does
> **not** park the fiber on the reactor yet: getaddrinfo is a
> blocking libc call that runs on the OS thread for v1 (same floor
> as `Signal.await`).
>
> **NetUdp (issue #354, 2026-06-06):** `NetUdp` now ships as a
> compiler builtin (`builtin_netudp_decl` + the `UdpSocket` /
> `SocketAddr` companion types), a runtime default handler
> (`kai_default_netudp_*` in `stage0/runtime.h` + `stage2/runtime.h`,
> LLVM forwarders in `runtime_llvm.c`), and the `stdlib/net/udp.kai`
> module. The four ops (`bind` / `send` / `recv` / `close`) map to
> POSIX `SOCK_DGRAM` sockets and are **blocking in v1** — datagram
> sockets do not yet ride the R2 reactor; the m8.x reactor lifts
> NetTcp and NetUdp together. `recv` returns the source address
> paired with the bytes (`Pair[SocketAddr, [Int]]`).

`stdlib/net/dns.kai` (issue #352) ships the `NetDns` surface:
`resolve(host) : Result[[IpAddr], String] / NetDns` (thin pass-
through to the op), `resolve_first(host) : Result[IpAddr, String] /
NetDns` (first address, or `Err` when the host resolves to none),
and `with_dns(resolver, body)` — a handler installer that runs
`body` against a caller-supplied resolver instead of the
getaddrinfo default, so a test or an allow-list resolver can
intercept name resolution without touching the network:

```kaikai
import net.dns

fn main() : Unit / Stdout = {
  let stub = (h) => Ok([IpAddr { addr: "127.0.0.1" }])
  let r = with_dns(stub, () => resolve_first("anything"))
  match r {
    Ok(ip) -> Stdout.print(ip.addr)    # 127.0.0.1
    Err(e) -> Stdout.print(e)
  }
}
```

### Not provided

- TLS: `tls_wrap(c: Conn, cfg: TlsConfig) : Result[Conn,
  String]`. Lands as a separate `Tls` effect, not as new
  `NetTcp` ops, because the configuration surface (cert chains,
  SNI, ALPN) is large enough to warrant its own design.
- Raw / packet sockets: out of scope for stdlib; FFI is the
  right tool for such low-level work.
- HTTP/2 and HTTP/3: the `net.http` stdlib module ships
  HTTP/1.1 in v1; the multiplexed protocols come post-MVP as
  modules over the same `NetTcp` (and `NetUdp` for QUIC) — no
  new effect needed.

The `stdlib/net/http.kai` module is the canonical caller of
`NetTcp` today. Issue #605 added a minimal `#[unstable]` server-side
seam to the same file (`http_parse_request`,
`http_serialize_response`, `http_status_reason`,
`http_read_request`) so the kaikai-book HTTP-server chapter and the
future manutara web framework can build against real stdlib rather
than against an aspirational sketch. The server-side helpers are
pure (parse/serialize) plus a single `NetTcp`-aware convenience
(`http_read_request`); routing, middleware, and graceful shutdown
remain a `manutara` concern. The wire helpers are the only
non-`NetTcp.recv`-shaped surface; everything that reads bytes off a
`Conn` still goes through the v1 blocking default handler, with
the same caveats pinned in the v1-status sidebar above.

## `NetUnix`

### Declaration

```kaikai
import net.unix

effect NetUnix {
  listen(path: String, mode: Int)               : Result[Listener, String]
  connect(path: String)                         : Result[Conn, String]
  accept(l: Listener)                           : Result[Conn, String]
  send(c: Conn, data: [Int])                    : Result[Int, String]
  recv(c: Conn, max: Int)                       : Result[[Int], String]
  recv_timeout(c: Conn, max: Int, nanos: Int)   : Option[Result[[Int], String]]
  send_bytes(c: Conn, data: Array[Byte])        : Result[Int, String]
  recv_bytes(c: Conn, max: Int)                 : Result[Array[Byte], String]
  recv_bytes_timeout(c: Conn, max: Int, nanos: Int) : Option[Result[Array[Byte], String]]
  peer_uid(c: Conn)                             : Result[Int, String]
  close(c: Conn)                                : Unit
  close_listener(l: Listener)                   : Unit
}

fn main() : Int = 0
```

Unix-domain stream sockets, declared with their `Conn` / `Listener`
handles in `stdlib/net/unix.kai` (`import net.unix`). The op set is
`NetTcp`'s with a path in place of host and port, so code written
against one moves to the other almost unchanged. `send_bytes`,
`recv_bytes` and `recv_bytes_timeout` move an `Array[Byte]` instead
of a cons per byte; an empty array from `recv_bytes` is a clean peer
close. It is a capability
of its own: a local daemon carries `/ NetUnix` and is statically
unable to open an IP socket.

### What the family adds over TCP

- **Access control is the filesystem's.** `listen(path, mode)` creates
  the socket file already carrying `mode` (`OWNER_ONLY` is `0600`).
  The socket is bound inside a fresh `0700` directory beside `path`,
  given its mode, and only then `link(2)`ed into place, so no client
  can reach it through a wider mode first. The process umask is not
  involved — it is process-wide and would race the other scheduler
  threads. `connect` needs write permission on the socket file, which
  the kernel checks before a byte is exchanged.
- **Peer identity.** `peer_uid(c)` returns the effective uid of the
  process on the other end as the kernel recorded it at connect time
  (`SO_PEERCRED` on Linux, `LOCAL_PEERCRED` on macOS) — nothing the
  peer sends can forge it. `Process.uid()` is the same reading of the
  server's own process, so `peer_uid(c) == Ok(Process.uid())` is "the
  peer runs as me".
- **The socket is a file.** It outlives the process that created it,
  so the family carries its cleanup: `close_listener` closes the
  listener and unlinks its socket file, and `listen` replaces a socket
  at `path` that nobody listens on (the leftover of a crash). Both
  check the filesystem node first: `close_listener` never removes a
  socket another process has since put at the same path, and `listen`
  never removes a live socket (`Err("Address already in use")`) or a
  file that is not a socket (`Err("File exists")`). Telling a live
  socket from a stale one takes a connect, so the live server sees
  one connection that closes without data.

### Error model

Same as `NetTcp`: every op except `close` / `close_listener` returns
`Result[_, String]` carrying the OS error text. `path` must fit the
platform's `sun_path` (104 bytes on macOS, 108 on Linux), and so must
the private path the socket is bound at first — `path`'s directory
plus 12 bytes. A name shorter than 12 bytes in a directory near the
limit therefore returns `Err` even though `path` itself would fit.

### Default handler

Runtime-installed around `main` when `NetUnix` is in the row.
`accept`, `send`, `recv`, `recv_timeout`, their `_bytes` counterparts
and `close` bridge to the `NetTcp` handlers — past `listen` / `connect` they only see a
non-blocking fd — so they park the fiber on the reactor exactly as
TCP does, and several fibers can accept on one listener. `connect`
parks on a short timer while a full backlog answers `EAGAIN`.
Abstract-namespace (Linux) and datagram Unix sockets are not covered.

## `Process`

### Declaration

```kaikai-fragment
effect Process {
  start(cmd: String, args: [String])  : Result[Child, String]
  wait(c: Child)                      : Result[Exit, String]
  kill(c: Child, sig: Int)            : Result[Unit, String]
  exit(code: Int)                     : Nothing
  start_piped(cmd: String, args: [String], pipe_stdin: Bool,
              pipe_stdout: Bool, pipe_stderr: Bool) : Result[Child, String]
  write_stdin(c: Child, data: String) : Result[Unit, String]
  close_stdin(c: Child)               : Result[Unit, String]
  read_stdout(c: Child)               : Result[String, String]
  read_stderr(c: Child)               : Result[String, String]
  start_group(cmd: String, args: [String], pipe_stdin: Bool,
              pipe_stdout: Bool, pipe_stderr: Bool) : Result[Child, String]
  kill_group(c: Child, sig: Int)      : Result[Unit, String]
  uid()                               : Int
}
```

- `start` launches a child process and returns a handle, or `Err("<cmd>: <reason> (os error N)")` when the child cannot be started.
  Deliberately not named `spawn` to avoid clash with the `Spawn`
  effect (kaikai fibers); see §*Why `Process` and not `Spawn`*.
  Standard fds (stdin/stdout/stderr) inherit from the parent
  unless the child is started via `start_piped`, which attaches a
  pipe to any of the child's stdin, stdout and stderr. No other
  descriptor reaches the child, however it was opened: sockets, files
  and pipes of the program, and any it inherited itself, are closed
  at the exec. Every socket of `NetTcp`, `NetUdp` and `NetUnix` is
  also close-on-exec, so a child started through `Ffi` keeps none;
  without `SOCK_CLOEXEC` (macOS) that second guarantee does not cover
  a fork racing the socket's creation on another thread.
- `start_piped` is the popen-shaped redirection family.
  `write_stdin` writes every byte or reports the OS error — a
  reader that already died surfaces as `Err("Broken pipe")`, never
  a fatal SIGPIPE. `close_stdin` EOFs the child (required before a
  filter that reads stdin to exhaustion can finish). `read_stdout`
  returns one chunk, `Ok("")` at EOF — chunked reads are what let a
  caller drain output larger than the OS pipe capacity (~64 KiB
  Linux, ~16 KiB macOS) without deadlocking the child. `wait` on a
  piped child is pclose-shaped: it closes surviving pipe ends
  before reaping. The `os.process` surface adds `pipe_to` (stdin
  only — the pager shape), `pipe_from` (stdout only — the capture
  shape), `pipe_errs` (stdout and stderr — the supervisor shape, read
  with `read_stdout` and `read_stderr`), and `read_all` (drain stdout
  to EOF); the other starters leave stderr inherited. `read_stdout`
  and `read_stderr` on an empty pipe park the fiber on read-readiness,
  so other fibers and their timers keep running while a child stays
  silent. Draining one pipe to EOF while the child fills the other
  deadlocks; drain each from its own fiber when output is large. `write_stdin`
  on a full pipe parks the fiber until the pipe accepts more, so a child
  that stops reading its stdin blocks only the writing fiber.
- `wait` blocks until the child exits and returns its exit
  status. The fiber suspends via the scheduler's reactor
  (`pidfd_open` on Linux; SIGCHLD-driven on macOS / *BSD).
  > **v1 status (R1 reactor, 2026-05-15):** `kai_default_process_wait`
  > parks the *fiber* on the reactor's pid-waiter map. A POSIX
  > SIGCHLD self-pipe wakes the scheduler, which drains every
  > terminated child via `waitpid(-1, &status, WNOHANG)` and
  > resumes the matching fiber with the captured status. Pre-R1
  > the op blocked the OS thread inside `waitpid(pid, &status, 0)`.
  > `pidfd_open` is post-MVP — POSIX SIGCHLD covers both macOS
  > and Linux uniformly today. Cancel mid-wait still does NOT
  > unwind the op (the child's exit is the only wake source); the
  > cancel-aware redesign queues for R2 in Orongo.
- `kill` delivers a signal to the child, given as a raw POSIX
  signal number (`process.kill(c, 15)` for SIGTERM). The closed `Sig`
  type of `Signal` covers only the subscribable signals, so it is not
  used here. The signal reaches the child only, not the processes the
  child started.
- `start_group` is `start_piped` with the child as leader of a new
  process group (`setpgid`); `kill_group` signals that whole group
  (`kill(-pgid, sig)`), so a chain like `sh -> launcher -> program`
  dies together. `kill_group` on a child started any other way is
  `Err` and never signals the caller's own group. The group is
  opt-in because a child outside the terminal's foreground group
  does not receive Ctrl-C and is stopped (SIGTTIN) when it reads the
  terminal — pagers and editors keep using `start` / `start_piped`.
  The `os.process` surface is `start_in_group` / `kill_group`.
- `exit` terminates the current process with the given code. It
  never resumes; the return type is `Nothing`. The canonical user
  surface for this op is `exit` in `os.process`; calling
  `Process.exit` directly is legal but not idiomatic.
- `uid` returns the effective uid of the current process, with no
  child process involved. It is the uid `NetUnix.peer_uid` reports for
  this process to the other end of a Unix-domain socket, so a server
  that accepts only its own user compares the two. The `os.process`
  surface is `uid()`.

`Child` (`{ pid: Int }`) and `Exit` (`Exited(Int) | Signaled(Int)`)
are declared beside the effect in `stdlib/effects/os.kai`.

### Why `Process` and not `Spawn`

`Spawn` is the kaikai-fibers effect — lightweight in-process
units of execution that share an address space. `Process` is the
OS-level effect — separate processes with their own address
space, lifecycle, and signal handling. The two are unrelated in
implementation and deliberately kept apart; conflating them
would let a function that "only spawns a fiber" silently gain
the right to start a subprocess. The op-level naming reinforces
this: `Process.start` rather than `Process.spawn` so the word
"spawn" is reserved for the fiber primitive.

### Error model

`wait`, `kill` and the piped ops return `Result[_, String]`. Common
faults a caller might branch on: "child already reaped" (wait), "no
such process" (kill). `start` returns `Err` when the child cannot be
started, a binary that is missing or not executable included. The
payload is a raw `String`, same as `File` and the network effects.

`exit` does not have an error model — it does not resume.

### Default handler

Runtime-installed around `main` when `Process` is in the row.

- `start` on POSIX is `posix_spawnp(3)`, which runs no `fork`
  handlers: a spawn never takes the allocator's locks from the threads
  that keep allocating. The child gets an empty signal mask, the
  default SIGPIPE disposition and no descriptor above stderr.
- `start_piped` adds `pipe(2)` ends that the spawn `dup2`s onto the
  child's standard streams. Every end is `FD_CLOEXEC` so another child
  cannot hold a stray write end open and starve a reader of EOF. SIGPIPE on
  `write_stdin` is suppressed per fd where the OS allows
  (`F_SETNOSIGPIPE`) and per `write(2)` call elsewhere (mask + drain,
  never held across a park, since the fiber may resume on another OS
  thread), so a dead reader is an `Err`, not a process kill.
- `wait` parks the fiber on the scheduler's reactor: a SIGCHLD
  self-pipe, drained by the scheduler's `poll()` loop, wakes it on
  macOS and Linux alike. The child's exit is the only wake source, so
  a cancellation is not delivered mid-wait.
- `kill` is `kill(2)`.
- `uid` is `geteuid(2)`.
- `exit` is libc `_exit(code)`. No flushing of stdio buffers: output
  still buffered is dropped, so print everything first, or return an
  exit code from `main` instead.

### Not provided

- Working-directory and environment overrides per start
  (`start_with_env`, `start_in_dir`).
- Session control (`setsid`).
- Async signal handling for the *current* process is a separate
  effect — see `Signal` below.

## `Signal`

### Declaration

```kaikai-fragment
type Sig = SigInt | SigTerm | SigHup | SigUsr1 | SigUsr2 | SigWinch

effect Signal {
  on(sig: Sig)  : Unit
  off(sig: Sig) : Unit
  await()       : Sig
}
```

- `on(sig)` subscribes the program to `sig`. The runtime blocks
  the underlying POSIX signal at the process level so the kernel
  queues delivery instead of taking the default disposition.
  Idempotent — repeat calls are no-ops.
- `off(sig)` unsubscribes and unblocks. A signal that arrived
  while subscribed but has not yet been drained by `await` will
  be delivered with the default disposition as soon as `off`
  returns; for SIGINT/SIGTERM that means the program dies. Call
  `await` to drain the queue first when this matters.
- `await()` parks the calling fiber until any subscribed
  signal arrives, then returns the corresponding `Sig` variant.
  Other fibers in the same nursery (or anywhere in the program)
  keep making progress while this fiber is parked. An empty
  subscription set is treated as `{SigInt}` so a programmer who
  forgot `on()` still wakes on Ctrl-C.
- `SigWinch` is the terminal-resize notification. Its default
  disposition is to ignore, so subscribing changes nothing for a
  program that does not `on(SigWinch)`; a full-screen program
  parks a fiber on `await()` and re-queries the terminal size
  when it returns `SigWinch`.

### Default handler

Runtime-installed around `main` when `Signal` is in the row.
Implementation: an async-signal-safe `sa_handler` writes the
`signo` to a reactor self-pipe; the scheduler's `poll()` loop
reads the byte and promotes the parked waiter on its next round.

> **v1 status (R4 reactor, 2026-05-20).** `Signal.await()` now
> parks the *fiber* on the reactor's signal self-pipe instead of
> the calling OS thread (issue #671). Pre-R4 the handler called
> `sigwait(2)` synchronously, which froze every other fiber until
> the kernel delivered the signal. The R4 path mirrors the R1
> SIGCHLD shape: the `sa_handler` writes one byte (= signo) to
> `kai_reactor_signal_pipe[1]` (which is async-signal-safe per
> POSIX), and `kai_reactor_signal_drain` promotes the singleton
> waiter from `poll()` on its next iteration. Building a
> `KaiValue` variant inside the handler is still not
> async-signal-safe — the variant is constructed on the waiter
> path after resume, exactly the same way R3 stdin's `Some(line)`
> wrapper runs after the fiber wakes. The single-waiter contract
> matches R3: a second concurrent `Signal.await()` panics with a
> clear diagnostic. Coverage:
> `examples/effects/m8x_signal_await_parks.kai` (compute fiber
> interleaves with the await) and `demos/signal_concurrent`
> (Spawn.cancel reaches the parked fiber).

A BEAM-style `on_cancel(sig)` shape (signal arrival fires
`Cancel.raise()` in the calling fiber) is not provided.

### Platform

POSIX only: macOS and Linux both implement the POSIX signal API
used here. A `main` that performs `Signal` is refused on
`wasm32-browser` and `wasm32-wasi` (§*Which effects a browser
`main` may perform*).

### Limitations

- Only one fiber may sit in `Signal.await()` at a time. The
  reactor's signal slot is a singleton (the self-pipe byte
  carries no waiter identity, so two parked fibers would race
  over who picks it up). A second concurrent `Signal.await()`
  panics with a clear diagnostic, same shape as R3 stdin.
  Serialise via an actor or supervisor.
- SIGCHLD is not exposed — `Process.wait` already reaps
  children internally.
- Real-time signals (SIGRTMIN+n) and the `siginfo_t` payload
  (`si_pid`, `si_uid`, `si_value`) are out of scope.

### Typical use

Graceful shutdown of a long-running program:

```kaikai
fn run_server() : Unit / Stdout = Stdout.print("serving")

fn main() : Int / Signal + Spawn + Stdout = {
  let server = Spawn.spawn(() => run_server())
  Signal.on(SigInt)
  Signal.on(SigTerm)
  let _ = Signal.await()
  Stdout.print("shutting down")
  Spawn.cancel(server)
  Signal.off(SigInt)
  Signal.off(SigTerm)
  0
}
```

## `Fail` — retired from the stdlib
<!-- coverage: skip -->

`Fail` was a builtin effect (`fail(msg: String) : Nothing`) with a
runtime default handler that printed a banner and exited 1. It is no
longer part of the stdlib.

The removal ratifies what the stdlib had already converged on: every
fallible API returns `Result` and propagates with postfix `!`. `Fail`
had zero `/ Fail` rows across `stdlib/`, and the only failure-shaped
effect the stdlib does declare is `ReadFault` (§*ReadFault*), placed
where its skip policy is domain knowledge.

What to use instead:

- **Inspectable failure** — `Result[t, e]` with postfix `!`. This is
  what the stdlib does, and what `Fail` could express nothing beyond.
- **A failure whose policy the consumer chooses** — declare a domain
  effect whose op returns `Unit`, so a handler can resume and skip.
  `Fail.fail : Nothing` structurally could not do this.
- **Deep non-local exit** — `Cancel.raise() : Nothing`.
- **Programming errors** — `panic`.

`Fail` remains a good teaching example of a `Nothing`-returning op, and
several fixtures declare it locally for exactly that. A locally declared
`effect Fail` has no default handler, so an unhandled `fail` is a
compile error (`effect not handled: Fail`) rather than a runtime abort.
See `docs/editions.md` for the migration note.

## `State[t]`

### Declaration

```kaikai-fragment
effect State[t] {
  get()      : t
  set(v: t)  : Unit
}
```

Declared in `stdlib/effects/concurrent.kai`. A handler for
`State[t]` takes an initial value via `with State[t](v0)` and threads
`state` through `resume`'s optional second argument. See Doc A
§*State: a handler with its own state* for the worked example.

### Idiomatic usage

The most common pattern is a local mutable cell. With `var` plus
`:=`, this reads like ordinary imperative code — no `handle` in
sight (§*Syntax note: local mutable cells with `var`*).

When the final state is part of the result, install the handler
directly with a `return(x) -> (x, state)` clause; the stdlib ships
no `with_state` or `modify` helper:

```kaikai
fn count_long(words: [String]) : (Int, Int) =
  handle {
    each(words, (w) => if string.length(w) > 3 { State.set(State.get() + 1) })
    list.length(words)
  } with State[Int](0) {
    get(resume)    -> resume(state)
    set(v, resume) -> resume((), v)
    return(x)      -> (x, state)                # (body result, final state)
  }

fn main() : Unit / Stdout = Stdout.print("#{count_long(["a", "long", "words"])}")   # (3, 2)
```

Inside such a body the default `State` capability name is in scope,
so calls look like `State.get()` / `State.set(v)` (the naked read /
`:=` sugar needs an `as`-bound name, per §*Syntax note: capability
read/write sugar* rule 4).

### When to reach for `State[t]` vs `Mutable`

`State[t]` is **value-semantics under the hood**: each `set`
replaces a pure value. Two fibers sharing `State[t]` is not
sharing mutation — each fiber gets its own handler instance. Use
`Mutable` when you need *location* semantics (shared mutable
memory, imperative arrays).

## `Reader[t]` and `Writer[w]`

Two standalone effects for two specialised patterns of `State`-
like state: read-only ambient values (`Reader`) and
write-only accumulation (`Writer`). Each is its own effect
declaration — not sugar over `State[t]` — so diagnostics say
`Reader` / `Writer` by name rather than `State[[w]]` and so
handlers can be specialised independently.

```kaikai-fragment
effect Reader[t] {
  ask() : t
}

effect Writer[w] {
  tell(w: w) : Unit
}
```

The handler-runners `with_reader` (`stdlib/reader.kai`, `import
reader`) and `with_writer` (`stdlib/writer.kai`, `import writer`)
are ordinary kaikai:

```kaikai
fn with_reader[t, s](env: t, body: () -> s / Reader[t]) : s = {
  handle { body() } with Reader[t](env) {
    ask(resume) -> resume(state)
    return(x)   -> x
  }
}

fn with_writer[w](body: () -> Unit / Writer[w]) : [w] = {
  handle { body() } with Writer[w]([]) {
    tell(w, resume) -> resume((), [w, ...log])   # `log` is the handler state
    return(x)       -> list.reverse(log)
  }
}

fn main() : Unit / Stdout = {
  let n = with_reader(41, () => Reader.ask() + 1)
  let ws = with_writer(() => { Writer.tell("a"); Writer.tell("b") })
  Stdout.print("#{n} #{ws}")    # 42 [a, b]
}
```

`with Writer[w]([])` parallels `with State[t](init)` — it
declares that the handler carries its own state, initialised
here to `[]`, threaded through `resume`'s second argument and
referred to as `log` inside the clauses. `with_writer` returns the
log alone; a body that also needs its own result captures it in a
`var` or a closure.

`state` and `log` are two spellings of the same slot, and both are
bound in every clause of a stateful handler — including the `return`
clause. An **enclosing binding of either name wins**: a clause inside a
`handle` that sits under `let log = ...` reads that `log`, not the
handler state, and the compiler warns that the alias is unavailable
there. Rename the enclosing binding to reach the state under its alias.
Between nested stateful handlers the innermost wins: a clause reads
the state of the nearest enclosing handler. A `var` is unaffected: it
reaches its cell without going through either name.

### Telling two effects apart by their type parameter

`Reader[DbConfig]` and `Reader[HttpConfig]` are distinct
effects — the type parameter discriminates them the same way
`State[Int]` and `State[String]` are distinct. A function that
reads both adds both to its row: `/ Reader[DbConfig] +
Reader[HttpConfig]`. No alias is needed to disambiguate the two
in diagnostics; a stdlib or project can still declare
`type Db = Reader[DbConfig]` for readability, but it is never
required to avoid ambiguity.

### Mental model

The three `State`-like effects cover three different shapes of
"non-pure value through a computation":

- **`State[t]`** — the body reads and writes a current value.
  `set` replaces the previous value.
- **`Reader[t]`** — the body only reads, via `ask`; the
  handler decides what value to serve each time. The body has
  no way to change what the next `ask` will return. *Reader is
  not a guarantee that repeated `ask`s return the same value*:
  a handler is free to compute a fresh answer per call (e.g.
  one that serves the current system clock). What Reader rules
  out is the body expressing writes — the write capability is
  simply not in the effect declaration.
- **`Writer[w]`** — the body only writes, via `tell`; the
  handler accumulates in an internal state (typically `[w]`)
  that is harvested at the handler's close via `return`. The
  body cannot read back what it has written mid-stream. If
  reading back matters, reach for `State[[w]]` instead.

The read/write sugar follows the shape:

| Effect      | naked read | `cap := v` (write) |
|-------------|:----------:|:------------------:|
| `State[t]`  | ✓          | ✓                  |
| `Reader[t]` | ✓          | —                  |
| `Writer[w]` | —          | —                  |

A naked read applies where the effect exposes a single read op;
`cap := v` applies where the effect exposes a value-replacing
`set` op (the State pattern, not the Writer accumulation
pattern).

## `Mutable`

The provisional `Array[t]` escape from CLAUDE.md — mutation that
is not visible in the value's type — migrates to sit behind the
`Mutable` effect. Writing a row with `Mutable` is the source of
truth that a function mutates memory; calling `Mutable`'s
operations without a handler in scope is a type error, same as
any other effect.

### Declaration

```kaikai-fragment
effect Mutable {
  array_make[t](n: Int, init: t)               : Array[t]
  array_length[t](a: Array[t])                 : Int
  array_get[t](a: Array[t], i: Int)            : t
  array_set[t](a: Array[t], i: Int, v: t)      : Array[t]
  array_grow[t](a: Array[t], n: Int, init: t)  : Array[t]
  ref_make[t](init: t)                         : Ref[t]
  ref_get[t](r: Ref[t])                        : t
  ref_set[t](r: Ref[t], v: t)                  : Unit
}
```

`Mutable` uses a per-operation type generic: `[t]` in each op
signature quantifies independently at the call site, so a
single handler instance serves `Ref[Int]`, `Ref[String]`, and
every `Array[t]` instantiation in the program. Parameterising
the effect itself (à la `State[t]`) would lock one handler to
one type, which is useless here.

This form — operations with their own `forall t. …` quantifier
— is the amended version of Doc A §*Out of scope* item
3. The type checker treats `Mutable.array_get` as having type
`forall t. (Array[t], Int) -> t / Mutable` and reuses the
existing Hindley–Milner generalisation machinery at each call
site. Row polymorphism at the call site remains out of scope.

### Out-of-bounds behaviour

`array_get`, `array_set`, and `array_grow` panic via the
runtime's audited escape (`kai_core_panic`) when `i < 0` or
`i >= array_length(a)`. None of the ops returns `Option[t]` or
otherwise signals the condition as a value — the contract is
"the caller is responsible for staying in bounds". This is the
same discipline as C / Rust's unchecked indexing, with the
difference that the panic is observable and produces a stack
trace rather than being undefined behaviour. The array-indexing
sugar (`a[i]`, `a[i] := v`; see
`docs/syntax-sugars.md` §4) inherits this behaviour verbatim.

### Default handler

The runtime's default `Mutable` handler is trivial: every clause
performs the native allocation / load / store via `Ffi` and
`resume`s with the result. It is installed by default for `main`
rows containing `Mutable` because the alternative ("every
program that touches an array must write a handler") is
pointless.

An explicit `with Mutable { ... }` block in user code can
intercept the **qualified** form of mutation only:
`Mutable.array_set(...)`, `Mutable.array_grow(...)`,
`Mutable.ref_set(...)`, etc. The handler receives the operation
arguments and decides whether to forward to the default
behaviour (call `resume(...)` with the appropriate return value)
or short-circuit.

> **v1 status (2026-05-13):** bare core `array_set` /
> `array_grow` calls (and the `a[i] := v` desugar that emits
> them) route directly to the runtime `kai_core_array_*`
> helpers; they DO NOT travel through the handler stack. A user-
> installed `with Mutable { ... }` therefore observes only the
> qualified `Mutable.array_*` form. Stdlib-internal `array_*`
> calls (the desugars in `var x := init`, `a[i] := v`, the
> `array_*` bridge module) bypass observers entirely. A future
> lane may rewrite bare-builtin calls through the handler stack
> when a user handler is present; until then, test harnesses that
> need to log every mutation must use the qualified form
> explicitly. Doc C defines the wire format for the handler-
> routed (qualified) path.

### Observable-effects discipline

`Mutable` follows the *observable-effects* school (Koka, Eff):
the row captures what the *caller* observes during the call, not
what the function does internally. For `Array[t]`, this gives
two precise rules:

1. **`array_set` requires `Mutable` IF AND ONLY IF the mutation
   is observable to the caller.** The mutation is observable
   when the caller shares a reference to the mutated Array — the
   Array is a parameter, captured from an enclosing scope, or
   read from a global / record field originating outside the
   function. The mutation is NOT observable when the Array was
   constructed locally inside the function (`array_make`, or a
   chained `array_set` / `array_grow` of an already-local
   binding) and the function never lets it escape (see *Escape
   rule*). Passing it to a `/ Mutable` helper does not make it
   escape. Returning the Array as the function's tail value is
   fine — the caller receives a settled value, not a witnessable
   mutation.

2. **`array_get` and `array_length` NEVER require `Mutable`,
   regardless of the Array's provenance.** Reading is pure from
   the caller's POV; the same is true for `array_make` (a
   constructor, not a write).

3. **The core `Array[Byte]` writers — `bytes_blit`,
   `bytes_put_le`, `bytes_put_string` — mutate only their first
   argument.** Their demand is local iff that destination is
   local. `bytes_blit`'s source Array is read, not written, and
   Bytes are copied by value, so a parameter source does not make
   the demand external. The readers `bytes_get_le` and
   `bytes_get_string` never require `Mutable`.

4. **A value shares the caller's cells wherever a cell sits in its
   type.** `[Array[t]]`, `Option[Array[t]]`, a record or sum storing an
   `Array`/`Ref`, and a closure whose row carries `Mutable` all reach
   the caller's state, so handing one to a `/ Mutable` callee is
   observable exactly like handing it the Array itself.

5. **Calling a closure the function did not write is observable.** A
   closure parameter, a pattern binder, or a closure read from a field
   mutates whatever it captured, and those captures belong to whoever
   built it. A lambda literal, a `let` bound to one, and a top-level
   function stay transparent: the first two are checked with the
   function body, the last captures nothing. A generic parameter never
   hides a cell on its own — a callee can reach a value it only knows
   as `t` only through such a closure.

The typer enforces this by collecting Mutable demand at every
`array_set` / `array_grow` call site, then walking the typed
function body once to classify each demand as local (the target
Array was constructed in this function and never escapes, per the
*Escape rule*) or external (anything else). A function
whose every demand is local has `Mutable` *masked* from its
inferred row — the same way `var x := init` masks `State[t]` at
the surrounding block boundary. A function with even one
external demand keeps `Mutable` and must declare it.

### Worked examples

#### Example 1 — Local construction, NOT observable, NO `Mutable`

```kaikai
import loop

fn build_circle(verts: Int) : Array[Real] {
  let f = array_make(verts * 2, 0.0)   # local
  var i := 0
  repeat(verts) {
    f[i * 2]     := real_cos(int_to_real(i))   # array_set on LOCAL f
    f[i * 2 + 1] := real_sin(int_to_real(i))
    i := i + 1
  }
  f                                     # returned; caller never witnesses the mutation
}

fn main() : Unit / Stdout = Stdout.print("#{array_length(build_circle(4))}")
```

`Array[Real]` (no `/ Mutable`) — the masking pass classifies
every demand as local because `f` originates from `array_make`
and never crosses a function-call boundary inside the body.

#### Example 2 — Parameter mutation, IS observable, REQUIRES `Mutable`

```kaikai
fn set_vertex(f: Array[Real], i: Int, x: Real, y: Real) : Unit / Mutable {
  f[i * 2]     := x   # array_set on PARAMETER f
  f[i * 2 + 1] := y
}

fn main() : Unit / Mutable = set_vertex(array_make(4, 0.0), 0, 1.0, 2.0)
```

`/ Mutable` is required: the caller's `f` has new values after
the call returns. Omitting the row is a type error with the
`array_set`-call site pinpointed in the diagnostic.

#### Example 3 — Read-only, NO `Mutable` regardless of provenance

```kaikai
import loop

fn draw_buffer(buf: Array[Int], max_iter: Int) : Unit / Stdout {
  var i := 0
  repeat(array_length(buf)) {
    let n = buf[i]   # array_get — pure read, never observable
    if n < max_iter {
      Stdout.print("#{n}")
    }
    i := i + 1
  }
}

fn main() : Unit / Stdout = draw_buffer(array_make(3, 1), 5)
```

`/ Stdout` only. No `Mutable`. `array_get` is pure regardless of
`buf`'s provenance.

#### Example 4 — Mutation through a callback, IS observable, REQUIRES `Mutable`

```kaikai
fn apply[t](x: t, f: (t) -> Unit / Mutable) : Unit / Mutable = f(x)

fn poke(a: Array[Int]) : Unit / Mutable = apply(a, (arr) => { arr[0] := 7 })

fn main() : Unit / Mutable = poke(array_make(3, 0))
```

Both rows need `/ Mutable`: `apply` calls a closure it did not write,
and `poke` hands the caller's `a` to a `/ Mutable` callee. Dropping
either row is a type error.

### Escape rule

A `/ Mutable` call is a local demand when every argument that carries
mutation (an `Array`, a `Ref`, or a type that stores one) is a local the
function built and did not let escape. One external demand keeps
`Mutable` on the function's row. A local stops being local when:

- it is a parameter, or is read out of one;
- it is an argument of an effect operation other than `Mutable`'s own,
  because a handler keeps what an operation hands it;
- `array_set` stores into it a carrier the function did not build (a
  parameter, or a call result that may alias one). The container is
  still a valid destination, but whatever is read out of it, or bound
  from it, is not local;
- it is handed to a closure the function did not write (rule 5);
- it is placed in a record or list literal, or passed to a constructor,
  that is not bound to a name (an argument, a field of another literal),
  or in one bound to a local that itself stops being local. A literal or
  constructor call bound with `let` only holds the local.

Passing a local to a `/ Mutable` helper does not break any of these: the
helper may write it, return it, or store it in another local, and the
caller still holds the only reference. `array_set` and the bytes writers
mutate only their first argument, so the value `array_set` stores is not
a mutated carrier.

The walk covers every sub-expression of the body, including the blocks
of `while`, `until` and `repeat`. A lambda literal passed to a call is
walked with the body and its parameters inherit the locality proven at
that call, so a block passed to a loop combinator or to a user-written
higher-order function writes the caller's locals locally and the
caller's parameters externally.

When the rule keeps `Mutable` on a row that does not declare it, the
error points at the first demand whose target has no provable local
provenance, not at the first site that put `Mutable` on the row. When
that target came back from a call that does not prove it local (a
`list.foldl` whose callback is a lambda, say), a note names the call
and shows its line.

### Why this discipline

- **Approachable surface (Tier 2 #5)**: a function returning a
  freshly-built Array reads as pure to the user, the same way
  `let xs = [1, 2, 3]` does. Threading `/ Mutable` through every
  helper that uses a local scratchpad would be needless friction.
- **Effects visible (Tier 1 #1)**: the row still captures every
  observable effect — the caller's mental model is intact.
  Mutation through a parameter / capture / global is observable
  and therefore in the row.
- **`var` precedent**: kaikai already masks `State[t]` for
  `var x := init` because the State doesn't escape the block. The
  same logic applies to `Array[t]` whose lifetime is bounded by
  the function body.

### Idiomatic usage

```kaikai
import loop

fn fill_squares(n: Int) : Array[Int] {
  let xs = array_make(n, 0)
  var i := 0
  repeat(n) {
    xs[i] := i * i   # local Array — Mutable masked
    i := i + 1
  }
  xs
}

fn sum(xs: Array[Int]) : Int {
  var total := 0
  var i := 0
  repeat(array_length(xs)) {
    total := total + xs[i]   # array_get — never raises Mutable
    i := i + 1
  }
  total
}

fn set_first(xs: Array[Int], v: Int) : Unit / Mutable {
  xs[0] := v   # parameter mutation — Mutable required
}

fn main() : Unit / Stdout + Mutable = {
  let xs = fill_squares(4)
  set_first(xs, 10)
  Stdout.print("#{sum(xs)}")   # 24
}
```

`Ref[t]` has the explicit op form and the sigils `&` (make), `@`
(read) and `:=` (write):

```kaikai
fn main() : Unit / Stdout + Mutable = {
  let counter = Mutable.ref_make(0)
  Mutable.ref_set(counter, Mutable.ref_get(counter) + 1)
  let r = &10
  r := @r + 32
  Stdout.print("#{Mutable.ref_get(counter)} #{@r}")   # 1 42
}
```

In practice `Ref[t]` is rare in application code — `var` plus
`State[t]` covers almost every cell-valued use case, and
`Ref[t]` is reserved for cases where the cell has to outlive a
block and be passed across functions without being threaded
through `State[t]`'s handler.

### Bare array builtins

`array_make / array_length / array_get / array_set / array_grow` are
also core builtins: the desugars for array-index sugar (`a[i]` /
`a[i] := v`) and the `var` specialisation emit bare calls, and a
bare `array_set` / `array_grow` raises a `Mutable` demand that the
masking pass classifies like the qualified op's. The explicit
`Mutable.array_*` form routes through the op-call pathway and adds
the same label.

## `Cancel`

### Declaration

```kaikai-fragment
effect Cancel {
  raise() : Nothing
}
```

A single operation: `raise` returns `Nothing` — no value to pass,
so any handler must short-circuit. Unlike an ordinary op, the
*caller* rarely invokes `raise` directly; it is the scheduler
(via `Spawn`) that injects `Cancel.raise()` into a fiber marked
for cancellation at its next effect op.

### Handling for cleanup

A fiber that holds a resource and wants to release it on
cancellation wraps the resource-using body in a `Cancel`
handler. The handler runs for its side effects and does not
`resume`, so the fiber unwinds out of the wrapped block:

```kaikai
import fs.file

fn append_tmp(path: String, line: String) : Unit / File = match file.append(path, "#{line}\n") {
  Ok(_)  -> ()
  Err(_) -> ()
}

fn process_log(path: String) : Unit / Stdout + Stderr + File + Cancel {
  match File.read_file(path) {
    Err(m) -> Stderr.eprint("open failed: #{m}")
    Ok(contents) -> {
      let tmp = "#{path}.partial"
      handle {
        each(lines(contents), (line) => {
          Stdout.print("line: #{line}")
          append_tmp(tmp, line)
        })
      } with Cancel {
        raise(resume) -> {
          Stderr.eprint("cancelled: discarding partial #{tmp}")
          # resume is not called; the fiber unwinds
        }
      }
    }
  }
}

fn main() : Unit / Stdout + Stderr + File + Cancel = process_log("app.log")
```

If the fiber is cancelled while iterating lines, the `Cancel`
handler runs the cleanup (log a message, drop the partial
file), and the fiber continues unwinding out of the enclosing
scope. Outside of a wrapping `Cancel` handler, an unhandled
`Cancel.raise()` unwinds the fiber cleanly, releasing any
Perceus-managed values on the way.

### Unwind through nested handlers

When `Cancel.raise()` propagates up the handler stack,
**intermediate handlers' `return` clauses do not run**. The only
cleanup that executes during unwind is the code inside a
`with Cancel { raise(resume) -> ... }` clause the programmer
installed on purpose. Other effects' `return` clauses are
skipped (Doc A §*Discarding the continuation*: `return` runs
only on the normal-completion path, which a `Cancel` unwind is
not). Perceus still decrements reference counts for every value
going out of scope, so memory is not leaked — but explicit
resource closing (closing file handles, rolling back
transactions) requires an explicit `Cancel` handler at the
scope that owns the resource.

Handling `Cancel` at the resource scope is one way to release a
resource, but it is no longer the only one, and it is not the general
one: it ties cleanup to interpreting a particular effect. A handler's
`finally { }` clause runs on every path that unwinds its scope — normal
exit, a clause that abandons `resume` (including one installed further
out, whose jump skips this scope entirely), and cooperative
cancellation — with `initially { }` acquiring into the handler state so
acquisition and release sit in the same construct. `kai info effects`
§*Cleanup* is the reference.

The mechanism is a walk, not a truncation: a non-local exit runs each
node's cleanup before unlinking it, and each cleanup runs in the
evidence context of its own installation point, so an effect it
performs dispatches to handlers that were live then rather than to the
torn-down frames at the jump site.

`panic` is the exception, by design: it aborts the process rather than
unwinding it, so no cleanup runs and the OS reclaims fds at exit.

This is what lets a producer defend itself without handling the
consumer's fault effect — interpreting it would shadow the consumer's
policy choice, which is why `stdlib/stream.kai` still routes faults out
through the row while bracketing its own handle.

### Delivery points

`Cancel.raise()` is delivered by the scheduler only at yield
points — effect operation sites. A tight CPU loop with no
effect calls (pure arithmetic, pure list traversal with no
stdlib ops) cannot be interrupted until it reaches one. The
canonical fix is to call `Spawn.yield()` periodically inside
the loop: yield cedes control to the scheduler, and if the
fiber is flagged for cancellation the scheduler injects
`Cancel.raise()` there. Same discipline as Trio, Kotlin
coroutines, Eio.

```kaikai
fn expensive(i: Int) : Int = i * i

fn crunch(n: Int) : Int / Spawn + Cancel {
  var total := 0
  [1..n] |> each((i) => {
    total := total + expensive(i)
    if i % 1000 == 0 { Spawn.yield() }    # cancellation point
  })
  total
}

fn main() : Unit / Stdout + Spawn + Cancel = Stdout.print("#{crunch(3000)}")
```

Note: the fiber itself never *invokes* `Cancel.raise()` — that
is always the scheduler's job. What the fiber controls is
*where* it is willing to be interrupted, and that is expressed
via `Spawn.yield()` (or any other effect operation already in
the code).

Further delivery details (sibling-crash propagation, timeout
interaction, nursery-driven cancellation) live in
`docs/structured-concurrency.md` — Doc B does not duplicate them.

## `Spawn`

Cross-reference: `docs/structured-concurrency.md`. That doc is
the authoritative spec for fibers, nurseries, and the scheduler.
Here we only pin the effect signature so the catalog is complete.

```kaikai-fragment
effect Spawn {
  yield()                         : Unit
  spawn[t](thunk: () -> t / e)    : Fiber[t]
  await[t](fiber: Fiber[t])       : t
  select[t](fibers: [Fiber[t]])   : t
  cancel[t](fiber: Fiber[t])      : Unit
  set_trap_exit(on: Bool)         : Unit
  scope_enter()                   : Unit
  scope_exit()                    : Unit
}
```

`set_trap_exit`, `scope_enter` and `scope_exit` serve the runtime's
link and nursery machinery; user code reaches fibers through
`spawn`, `await`, `select`, `cancel` and `nursery` (`import spawn`).

`Spawn` uses per-op generics (the amended Doc A §*Out of scope*
item 3, see §`Mutable`) plus a row variable on `spawn`'s
argument. The row variable reuses the existing row polymorphism
from Doc A; the per-op `t` is the type-generic piece shared with
`Mutable`.

### `Spawn.cancel` vs the `Cancel` effect

Two related names, one distinction worth pinning:

- **The `Cancel` effect** is what a fiber *receives* when
  cancellation reaches it — its single op `raise()` is injected
  by the scheduler at the next yield point.
- **`Spawn.cancel(f)`** is what a fiber *calls* to ask the
  scheduler to deliver `Cancel.raise()` into another fiber `f`.

In short: `Spawn.cancel(child)` triggers a `Cancel.raise()` on
`child`'s side. Both names are intentional — `Spawn.cancel`
lives with the rest of the fiber-lifecycle ops; the `Cancel`
effect captures the receiving-end semantics.

### Default handler

The root nursery installed by the runtime when `main`'s row
contains `Spawn`. Nested `nursery { n -> ... }` blocks do not
install a handler: the desugar rewrites each `n.<op>` to
`Spawn.<op>` and strips the cap binder, leaving a plain thunk that
`nursery` brackets with `scope_enter`/`scope_exit`. The cap binder
exists to brand each scope for the mismatch diagnostic, not to
introduce a new handler.

## `Ffi`

The escape hatch for calling into C. Every `extern "C" fn`
declaration installs a synthetic operation on `Ffi`:

```kaikai
extern "C" fn cbrt(x: Real) : Real / Ffi

fn cube_root(x: Real) : Real / Ffi {
  cbrt(x)
}

fn main() : Unit / Stdout + Ffi = Stdout.print("#{cube_root(27.0)}")
```

The kaikai-side identifier is, by default, also the C symbol the
linker resolves. To bind a kaikai name to a differently-named C
symbol — typical for libraries that expose `CamelCase` or
namespaced identifiers — add the override after the ABI literal:

```kaikai
extern "C"("InitWindow") fn init_window(w: Int, h: Int, title: String) : Unit / Ffi
extern "C"("cbrt")       fn cube_root(x: Real) : Real / Ffi

fn main() : Unit / Stdout + Ffi = Stdout.print("#{cube_root(8.0)}")
```

A declaration must match the C prototype exactly: a libc function
declared with other types (`strlen` as `Int`, `abs` as `Int`) clashes
with its system header on some platforms.

The override symbol must be a valid C identifier
(`[A-Za-z_][A-Za-z0-9_]*`); anything else is a parse error. The
ABI literal is mandatory: `"C"` for C, `"js"` for a JavaScript
import on `wasm32-browser` (whose marker effect is `Js`).

The marshalled types, extern structs, opaque handles and the
fixed-width types (`U8`–`I64`, `F32`) are covered in `kai info ffi`.

### Default handler

Compiler-synthesised: `Ffi` operations compile directly to the C
ABI call at the declared symbol. There is no user-written clause
to run; the "handler" is a compile-time lowering step.

### Usage discipline

Direct `Ffi` use is an **audited escape** (CLAUDE.md Tier 1). It
appears in the `runtime/` directory and in the default handlers
for `Stdout`, `Stderr`, `Stdin`, `Env`, `File`, `Mutable`, and `Spawn` —
every effect whose behaviour ultimately touches the OS. Pure
effects (`State[t]`, `Reader[t]`, `Writer[w]`) and
`Cancel` do not use `Ffi`. Userland almost never writes
`extern "C"` directly, because the stdlib exposes `Stdout` /
`File` / `Mutable` etc. for the common cases.

### Safety

`Ffi` is outside the guarantees the rest of the effect system
provides. Specifically:

- The compiler trusts the declared signature of each `extern
  "C" fn`: a mismatch between the kaikai types and the real C
  symbol is **undefined behaviour**, not a type error. The
  author of the declaration is responsible for cross-checking
  the C header.
- Perceus does not manage memory that crosses the FFI boundary.
  Any pointer, buffer, or string passed to C must have its
  lifetime managed by the caller — the RC walker sees kaikai
  values, not C-side allocations.
- Effects other than `Ffi` are not preserved across the call.
  A C callback that wants to raise an effect has to go through an
  explicit bridge back into a handler; it cannot invoke a
  kaikai operation directly.

These constraints are why `Ffi` is listed as an audited escape
alongside `panic` and unfilled `?` in CLAUDE.md Tier 1. Every
`extern "C" fn` declaration should be treated as a small,
reviewed surface — ideally consolidated inside `runtime/` or a
single stdlib module per third-party library.

## `main` and the runtime

### Allowed `main` signatures

Any effect whose default handler the runtime installs may
appear in `main`'s row, individually or in combination:

```text
fn main() : Int                                       # pure, returns exit code
fn main() : Unit / Stdout                             # only prints
fn main() : Int  / Stdout + Env                       # reads args, prints, exits with code
fn main() : Unit / Stdout + Stdin                     # interactive: read lines, echo
fn main() : Unit / File + Stdout                      # batch: open files, log progress
fn main() : Unit / Io                                 # the alias: Stdout + Stderr + Stdin + Env + File
fn main() : Unit / Io + Mutable                       # ... plus array / ref use
fn main() : Unit / Io + Mutable + Spawn               # ... plus fibers
```

Prefer the granular effects when only one or two apply (they
document the program's actual surface); reach for `/ Io` when
the program does essentially all of `Console + Env + File`. Any
effect without a runtime-installed default handler (`State[t]`,
`Reader[t]`, `Writer[w]`, or a user-declared effect with no
`default { }` block) in `main`'s row is rejected by the compiler —
here a user-declared `effect Fail { fail(msg: String) : Nothing }`:

```kaikai-neg
effect Fail { fail(msg: String) : Nothing }

fn main() : Unit / Stdout + Fail {
  Fail.fail("boom")
}
```

```text
error: `main` declares effect `Fail` but no default handler is installed for it
  = help: wrap the body in `handle { ... } with Fail { ... }` so the effect is closed before reaching `main`'s scope
```

### Installation order

The runtime wraps `main` in nested handlers, innermost first.
Only effects present in `main`'s row get a handler installed;
the others are absent from the stack entirely.

```
Ffi                                   (always innermost, compiler-synthesised)
  Mutable                             (if present)
    Stdout / Stderr / Stdin / Env / File / …  (any present; order among them does not matter)
      Cancel                          (if Spawn is present)
        Spawn                         (if present; root nursery)
          main()
```

- `Ffi` is innermost because every other default handler
  ultimately dispatches through it.
- `Stdout`, `Stderr`, `Stdin`, `Env`, `File` and the other IO
  effects sit in the middle as a commutative group: none depends on another, so the compiler
  is free to nest them in any order. Pretty-printers pick a
  canonical order for diagnostics.
- `Cancel` is inside `Spawn` because the root nursery is what
  flags fibers for cancellation and delivers `Cancel.raise()`.

### `bin/kai run` specifics

- `kai run file.kai` → `kai build` + exec the output binary.
- Exit code: `Unit` → 0, `Int` → the returned value, any panic
  → 1 + stderr banner.
- stdin/stdout/stderr inherit from the invoking shell — no
  redirection plumbing inside the runtime.
- Signals:
  - `SIGINT` (Ctrl-C) — with `Spawn` present: triggers
    `Spawn.cancel(root)`, giving cleanup handlers a chance to
    run; without `Spawn`: program exits with code 130 directly.
  - `SIGTERM` — same dispatch as `SIGINT`, exit code 143
    without `Spawn`.
  - `SIGPIPE` — ignored at startup so `EPIPE` surfaces as a
    write error inside the `Stdout` / `Stderr` default handler,
    which absorbs it silently. See §`Stdout` and `Stderr` *Default
    handler* for the fault-handling detail.

## Out of scope

- **Swapping a builtin's default handler.** The runtime's
  defaults for the builtin effects are fixed; a program overrides
  one by handling the effect, not by replacing it at link time.
- **First-class handler values.** Handlers appear only at
  `handle ... with ...` sites; a named instance (`with Eff as a`) is
  a second-class capability value (Doc A §*Desugaring sketch*).
- **Handler composition combinators** (`merge`, `lift`, `rename`
  à la Koka). The nesting rule from Doc A is enough.
- **Distributed actors.** Phase 5+ per `docs/design.md`.

## Open questions

1. **Per-operation type generics.** `Mutable`, `Spawn`, and
   possibly others need operations with their own `[t]`
   quantifier; Doc A §*Out of scope* item 3 currently
   forbids this.
   *Decided:* allow per-op HM generalisation of *type*
   parameters (row parameters stay out of scope). The type
   checker treats `Mutable.array_get` as having type
   `forall t. (Array[t], Int) -> t / Mutable` and each call
   site picks `t` independently. Doc A §*Out of scope*
   item 3 is amended accordingly.

2. **`Writer[w]` as primitive or sugar.** Is `Writer[w]` its own
   effect declaration, or stdlib sugar over `State[[w]]`?
   *Decided:* its own effect declaration.
   Diagnostics say `Writer` instead of `State[[String]]`, and
   the handler can keep a one-line body using `with Writer[w]([])`
   plus the canonical `tell` / `return` clauses — symmetric with
   `State[t](init)`.

3. **Short form for IO ops.** Is `print(s)` callable, or must
   every call name the effect (`Stdout.print(s)`)?
   *Decided:* `print(s)` stays a core function whose row carries
   `Stdout`, so the effect still appears in every caller's row; the
   short name hides nothing.

4. **Exit-code shape of `main`.** `fn main() : Int / Io` is
   accepted; is it idiomatic, or should the convention be
   `fn main() : Unit / Io` plus explicit `exit(code)`?
   *Decided:* accept both. The style guide prefers `Int` return
   for the normal case — clearer, composes with testing — and
   keeps `exit(code)` as the escape hatch for early exits from
   deep call trees that do not want to propagate a `Result`.

5. **Multiple `Mutable` scopes.** The runtime installs one global
   `Mutable` handler. Do we allow user-nested
   `with Mutable { ... }` for observation/mocking, or forbid it
   to keep the handler-stack shape predictable?
   *Decided:* allow nested observation handlers, scoped to the
   qualified `Mutable.array_*` / `Mutable.ref_*` form only. The
   innermost handler wins (Doc A semantics) for those qualified
   calls. Bare core `array_set` / `array_grow` and the
   `a[i] := v` desugar bypass the handler stack and route
   directly to the runtime — see §`Mutable` *Default handler*
   for the gap. A test harness that needs to intercept every
   mutation must use the qualified form explicitly. Doc C pins
   the wire format for the handler-routed path.

## Related docs
<!-- coverage: skip --> cross-references

- **Doc C** — `docs/effects-impl.md`: op dispatch in the stage-2
  pipeline, the handler-stack runtime representation, per-op type
  generics, interaction with monomorphisation and fibers.
- **`docs/actors.md`** — `Actor[msg]`, `Pid`, mailbox policies,
  supervision, links/monitors.
- **`docs/syntax-sugars.md`** — the call-site sugars introduced
  here (trailing lambdas, naked cell read / `cap := v`,
  `var x := init`, `a[i]` / `a[i] := v`).
