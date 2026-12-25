# ffi

Foreign function interface — calling C via the `Ffi` capability.

## Description

kaikai reaches C through `extern "C"` declarations. Every FFI call
crosses the `Ffi` capability, so an extern signature MUST carry `/ Ffi`
in its effect row. C reaches kaikai through an `extern "C" fn` with a body
(*Exporting kaikai functions to C*, below). There is one ABI (`"C"`); the symbol the linker
binds is the kaikai identifier, or an explicit override.

```kaikai-fragment
extern "C" fn cos(x: Real) : Real / Ffi             # binds C `cos`
extern "C"("DrawCircleV") pub fn draw(c: Real) : Unit / Ffi   # override
```

## Boundary types

Scalars cross directly:

| kaikai      | C            |
|-------------|--------------|
| `Int`       | `int64_t`    |
| `Real`      | `double`     |
| `Bool`      | `int`        |
| `Char`      | `int32_t` (Unicode codepoint) |
| `String`    | `const char *` (copied on return; a `NULL` return traps) |
| `Unit`      | `void` (return only) |

`Int32`, `UInt32` and `UInt64` also cross at their exact C width. Any other
type in an `extern "C" fn` signature, parameter or return, is rejected at
check time unless it names a declared `extern "C" type` or `opaque`, or is one
of the pointer forms below.

The declaration IS the binding contract: the compiler declares each symbol
over the C types written and binds it by name, on both backends, without
reading any C header. A type narrower or wider than the C one is not detected,
so bind the C-exact width — `abs(n: I32) : I32` for libc's `int`. Writes past an
`out` slot are the exception (*A C struct longer than the declaration*, below).

No kaikai value points into C memory, an opaque handle aside: a `String`, a
struct or a byte array C hands over is copied during the call, before the
arguments are released, so a result pointing into an argument is safe.
The library keeps ownership of what it returned.

## Fixed-width boundary types

`U8 U16 U32 U64 I8 I16 I32 I64 F32 USize ISize` annotate the EXACT C width at
the boundary — `uint8_t`, `int32_t`, `float`, `size_t`, `ptrdiff_t`, … They are
boundary annotations ONLY: a value flowing through one is a plain `Int` (or
`Real` for `F32`) on the kaikai side, so it unifies with integer/real
literals and feeds arithmetic. The shim C-casts at the call (no
range-check — exactly C's own truncation). There is no `U8 + U8` in
kaikai-land; the wider numeric-primitive question is separate.

```kaikai-fragment
extern "C"("SetVolume") fn set_volume(level: U8) : Unit / Ffi
extern "C" fn strlen(s: String) : USize / Ffi
```

`USize` and `ISize` are not available to `extern "js"`. A type the program
declares under one of these names, or `CPtr`, wins over the annotation.

## Nullable pointers

`Option` of a pointer type maps `NULL` to `None`: `Option[String]`,
`Option[H]` for an opaque `H`, and `Option[CPtr[S]]` for a struct `S`. It is
accepted in parameters, returns, `out` parameters and struct fields.

```kaikai-fragment
extern "C" opaque Repo
extern "C" fn getenv(name: String) : Option[String] / Ffi
extern "C" fn repo_parent(r: Option[Repo]) : Option[Repo] / Ffi
```

A `NULL` where the declared type is a `String` or a `CPtr[S]` traps, naming
the C symbol. A plain opaque return is not checked: `NULL` travels in the
handle, so declare `Option[H]` where the library can return it. A scalar has no
`NULL`, and `Option[Int]` is rejected.

## Out-parameters

`out name: T` in an imported function is a pointer C writes through. The
caller does not pass it; its value comes back in the return type, which lists
the C return, if there is one, followed by every `out` value in parameter order.
One value is written as itself, two to four as a tuple.

```kaikai-fragment
extern "C" opaque Repo

# int git_repository_open(git_repository **out, const char *path);
extern "C" fn git_repository_open(out repo: Option[Repo], path: String) : (I32, Option[Repo]) / Ffi

# void version(int *major, int *minor);
extern "C" fn version(out major: I32, out minor: I32) : (I32, I32) / Ffi
```

- `T` is a scalar, an opaque, an `extern "C" type` struct, `String`, `CPtr[S]`,
  or `Option` of `String`, an opaque or `CPtr[S]`.
- Every slot is zeroed before the call. A slot C leaves `NULL` reads as `None`
  under an `Option` and traps otherwise; an untouched scalar or struct reads as
  zeros. Libraries that fill the slot only on success want `Option`.
- A `String` or `CPtr[S]` slot is for a pointer C sets (`char **`); a struct
  slot is storage C fills (`S *`).
- An export cannot declare `out` parameters. `out` is a marker only when a name
  follows it; `fn f(out: Int)` declares a parameter called `out`.

## Struct pointers

`CPtr[S]`, `S` an `extern "C" type`, is `S *` in C and plain `S` in kaikai. As
a parameter, the call gets a pointer to a C copy of the record that lives for
that call only. As a return, an `out` value or a field, the pointee is copied
into a new record, following nested pointers.

```kaikai-fragment
extern "C" type Signature = { name: String, email: Option[String], time: I64 }
extern "C" fn commit_author(id: Int) : CPtr[Signature] / Ffi
extern "C" fn signature_check(s: CPtr[Signature]) : Int / Ffi
```

Writes C makes through a parameter pointer are discarded: take the result
through `out`. C must not keep a parameter pointer after the call returns.

## Struct-by-value

`extern "C" type Name = { field: <C type>, ... }` maps a kaikai record to a C
struct. A field is one of:

| field | C member | kaikai value |
|---|---|---|
| fixed width, `USize`, `ISize` | the same width | `Int` (`Real` for `F32`) |
| another `extern "C" type` | the nested struct | that record |
| `String`, `Option[String]` | `const char *` | `String`, `Option[String]` |
| `Option[H]`, `H` opaque without `drop` | `void *` | `Option[H]` |
| `CPtr[S]`, `Option[CPtr[S]]` | `S *` | `S`, `Option[S]` |
| `[U8; N]`, `[I8; N]` | `uint8_t[N]` | `Vec[Byte]` of length `N` |

`Int` and `Real` are rejected: they name no C width. A struct cannot contain
itself, through a pointer or otherwise. A `[T; N]` field given a `Vec` of
another length traps.

A struct whose fields are fixed widths and such structs crosses BY VALUE, both
ways (including return-by-value). One holding a pointer or an array crosses
only through `CPtr[S]` or `out`.

The layout is trusted — fields in C order, natural alignment, no packing — unless
the declaration names its C type (*Checking a struct against its C type*, below).
Declare every member of a struct C writes into (*A C struct longer than the
declaration*, below).

```kaikai-fragment
extern "C" pub type Color = { r: U8, g: U8, b: U8, a: U8 }
extern "C" pub type Vector2 = { x: F32, y: F32 }

extern "C"("DrawCircleV")
pub fn draw_circle_v(center: Vector2, radius: F32, color: Color) : Unit / Ffi

extern "C"("GetMousePosition")
pub fn get_mouse_position() : Vector2 / Ffi
```

An extern type is a record on the kaikai side: `Vector2 { x: 1.0, y: 2.0 }`
builds one, `Vector2 { ...v, x: 5.0 }` copies one with a field changed, and
a field reads as `v.x`. It follows the visibility rules of `type`: declare
it `pub` (the keyword goes after `extern "C"`, as on `extern "C"("sym") pub
fn`) to use it from another module, and a `pub` fn signature cannot name a
private one. An importer builds it with `m.Vector2 { ... }` or imports the
name.

The shim unwraps the record's fields into a local C struct with the
real widths, calls by value, and re-boxes a returned struct into a
fresh record. The C ABI (small struct in registers vs. memory per
SysV / AAPCS) is the C compiler's job — kaikai emits the struct type
and lets the C compiler classify it.

### The shim names the struct from `kai_ffi.h`

A program with an `extern "C" type` struct generates a `kai_ffi.h`
beside the build, with one `typedef` per declared type. A hand-written
C shim `#include`s it and names the SAME type — so the boundary is one
authoritative struct definition the C compiler can check, not a layout
twin the linker silently matches:

```c
#include "kai_ffi.h"        /* provides Color, Vector2, ... */

void draw_circle_v(Vector2 center, float radius, Color color) { ... }
Vector2 get_mouse_position(void) { ... }
```

Build with the shim on `CFLAGS`: `CFLAGS="shim.c" kai build --backend=c app.kai`.
A header the generated code must see first rides the same variable,
`CFLAGS="-include shim.h shim.c"`; it may include system headers freely.

In a package, declare the shim in `kai.toml` instead — a `[native]`
table (`sources`/`include`/`libs`) travels with the dependency, so
consumers build with plain `kai build` and no `CFLAGS` (see
`kai info packages`). A `[native]` source includes `kai_ffi.h` the same
way a `CFLAGS` shim does.

`kai` writes `kai_ffi.h` per build, under the build's scratch dir, and
puts that directory on the include path of the C sources it compiles
by hand (`CFLAGS` shims and `[native]` sources), on every backend and
in `kai build`, `kai run` and `kai test`. The header is regenerated from
the program, so a struct that changes rebuilds the shim against it.
`kaic2 --ffi-header-out <file>` writes it during a compile.

> Struct-by-value works on **both backends**. The C-direct backend
> (`--backend=c`) lets the C compiler own the ABI; the native (libLLVM)
> backend classifies each aggregate in the emitter and coerces it to the
> platform calling convention (`iN` / `[N x float]` / `sret`), so a
> clang-compiled callee receives it correctly. AArch64 (arm64 Darwin,
> AAPCS64) and x86-64 SysV are marshalled; a target the classifier does
> not model falls back to an actionable `--backend=c` diagnostic naming
> the function.

### A C struct longer than the declaration

`out s: S` and a `CPtr[S]` parameter hand C memory the size of the DECLARED
struct, nested `CPtr` copies included. 64 guard bytes follow each such block and
are checked as soon as C returns, on both backends. A write into them aborts the
process, naming the C symbol and the struct:

```text
panic: FFI `make_pair`: C wrote past the end of `Pair1` (declared 8 bytes) in an `out` slot; declare every member of the C struct
```

A scalar `out` slot is guarded the same way, so `out n: I32` where C writes an
`int64_t` aborts too. It is an abort, not a panic a fiber contains: the memory
beyond the guard may be damaged as well.

Unless the struct names its C type (below), still trusted and not detected:

- a write that lands only past the 64 bytes, or leaves the guard bytes unchanged;
- a struct crossing by value, as a parameter or a return;
- a declaration longer than the C object behind a `CPtr[S]` return, `out` value
  or field, which reads past it;
- field order, and field widths that stay within the declared size.

### Checking a struct against its C type

A struct that names its C type and the header declaring it has its layout
checked at build time, on both backends:

```kaikai-fragment
extern "C"("struct pair", "pair.h") type Pair = { a: I32, b: I32 }

# typedef struct { uint8_t type; int64_t count; } Event;
extern "C"("Event", "events.h") pub type Event = {
  #[c(member = "type")] kind: U8,
  count: I64
}
```

The C type is `struct <name>` or a typedef name; the header is a path as
`#include "..."` names it. `kai build`, `kai run` and `kai test` compile a
generated C file with `$CC`, the build's `CFLAGS` and the `include` dirs and
pkg-config flags of the `[native]` tables, asserting that the declaration and
the C type agree in size and alignment, and that each field agrees in offset
and width with the C member of the same name. A field named otherwise in C,
a kaikai keyword or a name that is not `snake_case`, names its member with
`#[c(member = "...")]`; a field C does not have is a compile error of the
check. A mismatch fails the build, the C compiler naming the field:

```text
error: static assertion failed: "`Pair.b` and `struct pair` member `b` differ in offset"
kai: error: the layout check of the extern "C" structs that name a C type failed; the C compiler's report above says where
```

A declaration that passes is exactly as long as the C type and agrees with it on
every field it declares, by value and behind a pointer alike; a C member it
omits can only hide in what the declaration leaves as padding. The check
renames the declared structs, so a kaikai name may be the C typedef's, as
`Event` is above. Put the header's directory on the include path:
`CFLAGS="-I vendor/include"`, or `include` in a `[native]` table. A struct
that names no C type is not checked, and the check costs nothing at run time.

## Opaque handles

`extern "C" opaque Name` is a value the kaikai side passes around but
never inspects — the database / socket-driver case (`PGconn *`,
`PGresult *`). Backed by a reference-counted box that parks the C
`void *`.

```kaikai-fragment
extern "C" opaque Conn

extern "C"("PQconnectdb") fn connect(s: String) : Conn / Ffi
extern "C"("PQexec")      fn exec(c: Conn, q: String) : Int / Ffi
extern "C"("PQfinish")    fn finish(c: Conn) : Unit / Ffi
```

**Ownership.** kaikai's reference counting manages the handle BOX (it is
dup'd before each use and freed at the handle's last use). Without `drop`
it NEVER frees the parked C resource: the driver author calls the C
destructor explicitly (`PQfinish` above). A handle may be threaded through
any number of calls; passing it to two calls does not double-free it.
Opaque handles work on BOTH backends.

### Handles freed by the runtime — `drop`

`drop sym` names the C destructor of the handle, `void sym(void *)`. The
last reference to a handle calls it, so a binding cannot leak one:

```kaikai-fragment
extern "C" type Oid = { id: [U8; 20] }
extern "C" opaque Repo drop git_repository_free
extern "C" opaque Commit drop git_commit_free

extern "C" fn git_repository_open(out r: Option[Repo], path: String) : (I32, Option[Repo]) / Ffi
extern "C" fn git_commit_lookup(out c: Option[Commit], r: Repo, id: CPtr[Oid]) : (I32, Option[Commit]) / Ffi
```

- Every value of the type owns its pointer: a return, an `out` value, and
  either of them under `Option`. A `NULL` handle is never passed to `sym`.
- A pointer the library keeps owning (`git_commit_owner`) is another type:
  bind it as an opaque without `drop`.
- `sym` is the runtime's to call: an `extern "C" fn` binding it is an
  error, and so is a struct field or an exported function's parameter or
  return of the type, since C keeps those pointers.
- The destructor runs on the thread that drops the last reference. A handle
  sent to another fiber is shared, not copied, and freed once.
- The order two handles are freed in is not specified. When a C object must
  outlive another one (a repository its commits), keep it reachable from
  the dependent value, for instance a record holding both.

An opaque may take phantom type parameters, `extern "C" opaque Conn[t]`. The
parameter tags the handle on the kaikai side only: the typer keeps `Conn[Db]`
and `Conn[Cache]` apart, C never sees it, and the ABI stays `void *`.

```kaikai-fragment
type Db = | MkDb
extern "C" opaque Conn[t]

extern "C"("open_db")    fn open_db() : Conn[Db] / Ffi
extern "C"("query_db")   fn query(c: Conn[Db], q: String) : Int / Ffi
```

A `char *` a C function returns while borrowing from a live handle
(e.g. `PQgetvalue` tied to a `PGresult`) is COPIED at the boundary
(same as a returned `String`), so it never dangles when the handle is
later destroyed.

## Borrowed buffers

A result carrying a pointer and a length comes back as `ffi.CBuffer`, an opaque
handle, and `ffi.copy_bytes` copies it into a `Vec[Byte]`:

```kaikai-fragment
import ffi

extern "C" fn blob_content(id: Int) : CBuffer / Ffi
extern "C" fn blob_size(id: Int) : USize / Ffi

fn content(id: Int) : Vec[Byte] / Ffi = copy_bytes(blob_content(id), blob_size(id))
```

The length is trusted. A negative one, or a `NULL` buffer with a positive one,
traps.

## Exporting kaikai functions to C

`extern "C" fn` WITH a body exports a top-level kaikai function under the
C ABI, so C can call it or take its address (`qsort`, iterators, webview
bindings). Without a body it imports a C function, as above.

```kaikai-fragment
extern "C" fn on_save(id: Int, req: String) : Unit / Stdout =
  Stdout.print("saving #{id}: #{req}")
extern "C"("app_cmp") pub fn cmp(a: Int, b: Int) : Int = a - b   # symbol named
```

The `("sym")` override names the EXPORTED symbol.

Rules, all checked at compile time:

- Top-level functions only — no closures, no type parameters.
- The row is closed and lists only effects with a default handler
  (`Stdout`, `Stderr`, `Clock`, `Random`, `Log`, `Spawn`, ...). C calls
  with no `handle` on the stack, so `State`, a user effect or an
  open row is an error at the declaration naming the effect. `Ffi` is
  not required: the body is kaikai code, and it may list `Ffi` when it calls `take_userdata`.
- Scalars, fixed-width types and `extern "C" opaque` handles declared without
  `drop` cross as they do for imports. A `String` is accepted as a PARAMETER
  only (copied in from the C string, which the caller keeps; `NULL` traps).
  Structs, `Option`, `CPtr`, `out` and function-typed parameters are rejected.

**Where the call runs.** The adapter picks per call:

1. C called back from inside an FFI call on a kaikai fiber (`qsort`'s
   comparator): the body runs on that fiber, synchronously.
2. A thread the runtime does not own (a `pthread`, a GUI thread): the
   body runs on a scheduler fiber and the calling thread blocks until it
   returns. The body may park (`await`, actor round trips, sleeps) like
   any fiber. Rule: an exported function called from a foreign thread
   must not wait on that same thread, or the two deadlock. This needs
   the scheduler pool: with `KAI_THREADS=1` the call aborts with
   `set KAI_THREADS>1 (or unset it)`.

**Panics stop at the boundary.** A panic, trap or cancellation inside the
body never unwinds through C frames: the process prints
`kai: panic in exported function <name>` and aborts.

**Callbacks.** An imported function takes a C function pointer as a parameter
of function type, spelled with the C types an export takes and returns. Its
argument is an exported function, named at the call; C receives that
export's C entry, which stays valid after the call returns:

```kaikai-fragment
# int64_t fold(int32_t n, int64_t (*cb)(int32_t, int64_t), int64_t k)
extern "C" fn fold(n: I32, cb: (I32, Int) -> Int / Stdout, k: Int) : Int / Ffi

extern "C" fn scaled(i: I32, k: Int) : Int / Stdout {
  Stdout.print("visiting #{i}")
  i * k
}

fn total() : Int / Ffi = fold(3, scaled, 10)
```

A context the callback needs travels as a `Userdata[t]` argument beside it,
as C's `void *payload` does.

Checked at compile time: the argument names an `extern "C" fn` with a body
(not a lambda, a parameter or a plain function) whose parameter and return
types cross as the same C types; and an import that takes a callback is only
called, never used as a value. The function type's row is the export's, as
for any function value.

**Context as a value.** A C API with a `void *userdata` carries a kaikai
value through `ffi.retain_userdata`, which parks a private copy of it behind a
`Userdata[t]` handle (an `extern "C" opaque`, so it crosses as `void *`; `t` is
the parked value's type). The exported function receives the handle and reads
the value back with `ffi.take_userdata`; `ffi.release_userdata` frees the
parked copy. All three need `Ffi`, so an exported callback that takes the value
back lists `Ffi` in its row. State belongs in actors: park the owner's `Pid`
and forward from the callback with `mailbox_send(pid, msg)`.

```kaikai
import ffi

type Msg = Tick(Int) | Done

extern "C" fn on_event(ud: Userdata[Pid[Msg]], n: Int) : Unit / Ffi = {
  let pid = take_userdata(ud)
  mailbox_send(pid, if n < 0 { Done } else { Tick(n) })
}

fn main() : Int = 0
```

The handle's `t` is checked at every take, so a take cannot read another type.
A handle names a slot and its generation, not a pointer: a take or release of
a released handle (or of a value C forged) traps with `released or invalid`,
also after the slot is reused by a later `retain_userdata`.

## JavaScript imports

`extern "js"("path") fn ...` declares a JavaScript import for the
`wasm32-browser` target. Its capability is `Js`, not `Ffi`: the row MUST
carry `/ Js`. The path is mandatory.

```kaikai-fragment
extern "js"("console.log")     fn log(s: String) : Unit / Js
extern "js"("document.title=") fn set_title(s: String) : Unit / Js
extern "js"("document.title")  fn title() : String / Js
```

The page host resolves a path by walking it from `globalThis` and
calls the function with `this` bound to the parent object. The path
forms:

| Path | Meaning |
|------|---------|
| `a.b.c` | call `a.b.c(args)`; a zero-argument decl whose target is not a function reads the property |
| `a.b.c=` | write the property; exactly one parameter, returns `Unit` |
| `.name` | member of the FIRST argument: `.appendChild(parent, child)` calls `parent.appendChild(child)`; with no further arguments and a non-function member, reads it |
| `.name=` | write a member of the first argument: `(n, s)` sets `n.name = s` |

A package that needs code which is not a global lists its own module
in `kai.toml`; the modules of the entry package and of its dependencies are
loaded, the entry package's exports win over a dependency's, and both win
over `globalThis`:

```text
[js]
module = "glue.mjs"
```

Boundary types: `Real` is an `f64`, `Bool` a boolean, `Int` and
`U64`/`I64` an `i64` (a `BigInt` in JavaScript), the narrower
fixed-width types a `Number`. A `String` is copied both ways as UTF-8
(pointer and length through the host). `extern "js" opaque Node`
declares a handle: an index into a table the host keeps, released the
moment the last reference dies (the same Perceus drop as any value), so
the table never outlives the program's use. The host builtin
`kai.handles` (declare `extern "js"("kai.handles") fn live() : Int / Js`)
returns the number of live handles.

Rejected: a function-typed parameter or return (a callback cannot cross
to JavaScript; deliver events as values), a struct by value, and a
member path with no first parameter.

`Js` type-checks on every target and has no handler: a `main` whose row
reaches it is refused on a host build (`kai build` with no `--target`)
and runs on `--target=wasm32-browser`. The native backend does not
reach JavaScript; the target builds through the C backend.
`extern "C"` on `wasm32-browser` is unchanged: a C symbol linked into
the module.

## Thread affinity

`main` runs on the OS thread the process entered on, at every
`KAI_THREADS`. That is a guarantee, not an accident of scheduling: a
thread-affine C library refuses to work anywhere else. AppKit — and
through it GLFW, raylib, SDL, GTK — traps outright if a window is
created or events are pumped off the process main thread.

So the calls those libraries demand be made "on the main thread" can
be made directly from `main`, with the parallel scheduler on. The
fibers `main` spawns are NOT covered: they migrate across the worker
pool by design, so a thread-affine call belongs in `main` itself, not
in a spawned fiber.

## The thread's own stack — `#[native_stack]`

Fibers, stack segments and `main` run on stacks the runtime maps itself.
A C library that checks its stack pointer against the OS thread's bounds
(JavaScriptCore is one) aborts on them, however large they are.
`#[native_stack]` on an `extern "C" fn` makes that call run on the OS
stack of the thread executing it, and switch back on return:

```kaikai-fragment
#[native_stack]
extern "C" fn js_evaluate(script: String) : Int / Ffi
```

The attribute takes no parameters. It is an error on anything but an
`extern "C" fn` without a body.
The call is a plain C call: it cannot yield or be cancelled. An exported
kaikai function it calls back may compute and return; if it suspends the
fiber (receive, await, I/O, sleep) or leaves the call (an aborting handler
outside, cancellation), the program panics with `a callback cannot suspend
or escape a #[native_stack] call`. A trap in the callback prints its own
message, then that line, and ends the process: a trap in a spawned fiber
normally stays contained, but inside a native call it cannot be.

- On a worker thread the stack is the pthread stack, sized by
  `KAI_WORKER_STACK_SIZE` (bytes, 1 MiB to 1 GiB, default 32 MiB). The
  kernel reserves it and commits only the pages touched.
- On the thread `main` runs on it is the stack the OS gave the process,
  bounded by `ulimit -s`; the runtime does not resize it.
- `--target=wasm32-browser` has a single call stack, so the attribute
  has no effect there.

## Still rejected

These are out of scope and rejected at compile time:

- C unions, bitfields, variadic functions.
- A lambda, a closure or any function value but an export named at the call
  as a callback argument: a closure is a heap box with captures, not a bare C
  function pointer.
- A struct field outside the table above, and a recursive struct.

## See also

`kai info syntax`, `docs/ffi.md`.
