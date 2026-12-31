# Decision: one object and one interface per module

**Date:** 2026-12-27
**Issue:** #3746
**Status:** accepted by the owner on 2026-12-27, with the answers recorded in
[Decided by the owner](#decided-by-the-owner)

## The decision

A module is compiled once, on its own, from its source and the interfaces of
the modules it uses. The result is one object and one interface. Neither is
made again until the source changes, or something the module used from those
interfaces does.

Nine rules follow. The rest of this record justifies them.

1. **The unit is a module, or a whole import cycle.** Nothing after import
   scanning sees more than one unit.
2. **An exported function's calling convention comes from its signature.** A
   private function's may still come from its body.
3. **A body crosses units only on purpose:** generic functions, functions that
   take a function, and very small functions.
4. **Generic code compiles once, as ordinary code with extra parameters** that
   carry what it needs to know about its types. This copy is always correct.
5. **Specialised copies are bought from a budget** that depends only on the
   buying function and what it reaches. A copy's name settles its code.
6. **Program-wide numbers are given at link time,** by one small generated
   *program unit*, never while a module is compiled.
7. **A unit records every question it asked an interface, "not there" answers
   included.** It is compiled again when an answer changes.
8. **The store holds the current state:** one interface and one object per
   unit and configuration, replaced in place.
9. **The standard library is ordinary units, shipped compiled.**

## What the present code costs

Measured on this tree (0.210.7, Apple silicon, a loaded machine), `kaic2`
compiling its own source to C, two runs at the same time that agree within
0.1 s:

| Part of the compile | Seconds | Share |
|---|---:|---:|
| Front end: parsing to checked types | 7.6 | 34 % |
| Monomorphisation, unboxing, ownership | 5.1 | 23 % |
| KIR, inlining, tail calls, C text | 9.4 | 43 % |

The last two rows, 66 % of the time, take the whole program on every build, and
no cache of typed modules can reach them.

Generic code is a small part of the compiler. Of 18 936 emitted functions, 213
are specialised copies or bodies lifted out of them, and they hold 11 037 of
1 226 011 lines of C (0.9 %). Only 160 functions reach one. The library is where
generics live: 156 of its 832 exported functions are generic, against 16 of the
compiler's 4 702.

## What depends on the whole program today

Found by reading each pass. Every row makes a module's object change when
something the module never mentions does, or needs another module's body.

| Dependency | Where | Replaced by |
|---|---|---|
| Specialisation: worklist over all instances | `monomorph_pass.kai`, deleted | Shared copy and budget (§ Generic code) |
| Constructor tags: a 16-bit hash, collisions settled over all constructors | `emit_shared_syms.kai`, `suv_assign` | Program unit |
| Type head tags: the position of the declaration in the program | `rec_stamp.kai`, `htd_sym_loop` | Program unit |
| Emitted name of a type: longer when another module declares the same one | `spec_names.kai`, `sym_contested` | Always the home-qualified name |
| Layout of a constructor: a payload type is found by name, and boxed when the name is contested | `type_home.kai`, `payload_slot_kind` | The resolved identity, fixed where the type is declared |
| Var cells become registers only if no function in the program performs a bare `State` | `kir_inline.kai`, `kvs_program_unaliased` | A condition on the installing function: nothing called under the handler has a bare `State` in its row, nor takes a value that could bring one |
| Known-function specialisation only at call sites in the root file | `closure_spec.kai`, deleted | Same rule in every unit, under the budget |
| Raw or boxed parameters: a lambda, a handler or an extern in the body forces boxed | `fnreg.kai`, `classify_unbox_sig` | Signature only, when exported |
| Which slots consume their argument | `perceus_borrow.kai`, `pcs_build_consume_map` | Exported: every slot without `^` is consumed |
| The donated-cell parameter | `emit_reuse.kai`, `rd_scan_capable` | Private functions only |
| `memory(none)` and `nounwind` on a declaration | `purity.kai`, `purity_traps.kai` | Inside a unit only |
| Functions that may return a bounce | `kir_tail_plan.kai` | A fact in the interface (§ Conventions) |
| Tail groups | `tailfuse.kai` | Per unit: a cycle of calls across modules needs an import cycle, which is one unit |
| Constructors rebuilt in place, which are not interned | `reusable_tags` | Listed by each unit, joined by the program unit |
| Defaults `main` installs: any effect some function handles | `emit_shared_rows.kai` | Listed by each unit, joined by the program unit |
| Op-name collisions: is the effect handled anywhere | `evidence.kai`, `obl_is_collision` | The function's own row and handlers |
| Impl registry, impl table, runners, exports, `main` | `emit_native_core.kai`, deleted | Program unit |
| Which effects unwind: any handler that drops a continuation, any row with `Spawn` or `Link` | `unw_abandoning`, deleted | The row of the callee |
| Unused code | `ncore_prune_unreachable`, deleted | The linker (`--gc-sections`, `-dead_strip`) |
| The unit a lambda, a clause or the thunk of a function value is emitted in | the root's unit | The unit that writes it |

> **Status (2026-12-29):** stages 1, 2 and 3 removed every row but unused
> code, which stage 5 leaves to the linker. A lambda, a clause and a
> test body are emitted in the unit of the declaration they are written in. A
> thunk is written, under a name local to the object, by each unit that takes the
> function as a value (`fn_thunks.kai`). A function C calls is the exception: the
> runtime knows it by the address of its thunk, so its own unit writes the only
> one. `tools/unit-text-gate.py` holds the rest.

Two things are already right. A symbol's id is a hash of its class, home and
name (`sym_derive_word`), not a position. And the borrow convention of a `pub`
function is already only what it writes with `^` (`pcs_borrow_params_hybrid`).

## The six questions

### 1. The shared copy of a generic function

It exists today. The compiler emits every generic function once over
`KaiValue *`, and in that copy a protocol operation searches a run-time table
by the value's head tag. That is not enough: `default()` has no value to look
at, a refinement alias or a unit is not visible in the value, and a type
without an impl stops the program instead of the build.

**Needs.** Generic code is rewritten, before unboxing, into code without type
parameters that takes its *needs* as hidden parameters:

| Need | What is passed | Used by |
|---|---|---|
| `P` for `t` | a dictionary: the operations of the impl, and the needs of that impl | protocol operations, `==` and `<` |
| unit `u` | its canonical text | `unit_name`, `Show for Real<u>` |
| key of `t` | the instance text of the type | `handle ... with State[t]`, whose label names the instance |

A need is an ordinary `KaiValue`: an immortal constant when it is known, a
counted cell when it is built. So lambdas capture it, fibers copy it, and
ownership counts it with the rules that exist. No pass below learns a new idea.

**Where needs come from.** From the signature, by the rule effect rows already
follow. A `pub` or `pub(pkg)` function states every protocol its type parameters
must have, and a missing one is an error that shows the bound to add. In a
private function they are inferred, per group of mutually recursive functions:
the operations the body uses on its parameters, plus the needs of what it calls.
A stated bound that the body does not use stays a need, since the signature
decides.

Today a bound can be missing anywhere: `pub fn dbl[t](x: t) : String = show(x) ++
show(x)` compiles and runs. Such exported functions must gain their bounds
(`t: Show`), also for `==` (`Eq`) and `<` (`Ord`), and `kai migrate` writes them.
The hidden parameters are never written and appear in no type; the protocols are
written, as effects are.

A need always reduces to one on a bare parameter: `Show` for `[t]` is built
from `Show` for `t`, because there is one impl per protocol and head. The set
is therefore finite, and polymorphic recursion works: `nest[t]` calling
`nest[[t]]` builds a dictionary at each level. The error "polymorphic recursion
at a growing type" goes away. When an impl is for particular arguments of a
head, the need stays whole and the caller, who knows the types, solves it.

A missing impl is an error at the call that fixes the type. Today it is reported
inside the generic body, which the caller may not own. A private function whose
need was inferred names the operation that asks for it in a note.

**What one representation does not cover:**

| Case | In the shared copy |
|---|---|
| Parameters declared `Int`, `Real`, `Bool` … | Raw, as in any function. Only slots whose type names a parameter are boxed |
| `Real`, 128-bit and other wide numbers at `t` | Boxed at the call; one allocation each. This is what a copy saves |
| Constructor and record slots | No difference: raw slots follow the *declared* type, so a slot of type `t` is a pointer at every instance |
| `Vec[t]`, `Array[t]` | No difference: a vector records how its elements are stored, an array boxes them |
| `Vec[e]<n>`, a flat block of `n` scalars | Turned into a dynamic vector at the call and back on return. `n` is a unit need |
| Structs passed by value to C | Never generic: the shim of an `extern` takes boxed values |
| Reuse in place | No difference: it depends on the cells the function takes apart, whose shape is declared, never on `t` |
| Effect rows | A row variable specialises nothing today either. The frame carries the effects the signature names; the others travel in the closure |
| Handlers | The handler's label comes from the key need |

**Operations with bounds or parameters of their own.** An impl's bounds are
fields of its dictionary. A protocol has no default bodies in kaikai, so there
is nothing to say about them. A derived impl is an ordinary impl of the module
that writes `#[derive]`. The automatic `Eq` of a record is a dictionary whose
operation is the structural walk that `==` runs today.

One program accepted today has no shared copy: an operation with its *own* type
parameter, whose impl needs something of it that the protocol does not say
(`put[a](h: Self, x: a)` with a body that calls `show(x)`). A caller holding
only the dictionary cannot know that need. The operation takes bounds instead
([decided](#decided-by-the-owner)).

**Copies.** A copy is made for known type arguments and, when a function takes
functions, for a known function with nothing captured. That replaces
`closure_spec`. A direct call of an operation whose impl is known is not a
copy, costs nothing and is always done.

**What a copy buys.** `--release`, five runs:

| Program | Specialised | Shared |
|---|---:|---:|
| Maximum of 100 000 `Int`, 500 times | 0.42 s | 0.95 s |
| `sort` of 100 000 `Int`, 10 times | 1.65 s | 1.65 s |

The shared side calls through a closure, the nearest thing that exists to a
dictionary. The gain is large in a tight loop and nothing where allocation
rules, which is why loops and small callees are paid first.

**The budget.** The rules follow Rattle's `quick-specialize`
(`anthropics/rattle`, its README; ideas only):

- A function that is not generic may spend `N` times its own size. Copies earn
  nothing.
- It pays once for each copy it reaches, whether or not another function has
  made it. If it can pay for all, it gets all.
- The first copy of each generic function is free up to a fixed size.
- Otherwise the budget is divided from the top, first to callees in loops, then
  to small ones, and what is left out runs shared.
- Sizes are KIR statements after inlining, so they do not depend on the backend.

How far a budget goes, counted in lines of C over the 160 functions of the
compiler that reach a copy:

| | nothing free | 60 lines free | 120 | 240 |
|---|---:|---:|---:|---:|
| `N` = 1 | 59 % | 69 % | 88 % | 94 % |
| `N` = 2 | 83 % | 84 % | 94 % | 98 % |
| `N` = 4 | 94 % | 95 % | 97 % | 99 % |
| `N` = 8 | 98 % | 98 % | 99 % | 100 % |

Each cell is the share of functions that get every copy they have today.
Starting values: **4 with 240 free** by default, **16** for `--release`, and
**1** for `--debug`, which copies only generics of its own unit, so that
line tables stay in the file they name.

**The values, settled.** Stage 2 kept 4, 16 and 1, and made the free size **30
statements**. The compiler of 0.212.0 compiled to C under each pair, against what
that release takes for it (303.4 G instructions, 1 286 722 lines):

| `N` and free size | Instructions | Lines of C | Copies |
|---|---:|---:|---:|
| no copies | -1.4 % | 1 280 248 | 0 |
| 4, 16 | +0.6 % | 1 312 436 | 779 |
| 4, 30 | +0.8 % | 1 315 660 | 807 |
| 4, 45 | +0.8 % | 1 316 864 | 811 |
| 4, 60 | +1.4 % | 1 329 192 | 906 |
| 16, 30 | +1.6 % | 1 333 647 | 946 |

At 16 a function of one line that calls `hashmap.put` (19 statements) or
`hashmap.remove` (17) runs the shared copy; at 30 none of the operations of the
lists, vectors, maps and hash maps tried does.

**Names.** A copy is called by the function, its arguments and a digest of its
code: the hash of the body, and for each call inside it the copy it runs or
"shared". Equal names mean equal code, so units emit them as mergeable symbols
(`linkonce_odr`; `weak` in C) and the linker keeps one. If every requesting
module of the compiler makes its own, the copies are 16 565 lines, against
11 037 today: 0.5 % more code to compile, and none to run.

**No silent cliff.** `kai build --explain` reports why a `handle` runs on a
stack segment, and each call left shared, with the size it needed and the budget
there was. Once units are stored the notes are stored with them, so a build that
compiles nothing still prints them.

### 2. Import cycles

They are allowed inside one package and an error elsewhere
(`driver_imports.kai`, `report_import_cycle`). The compiler has two: one of two
modules, one of six. **A cycle is one unit**: one object, one interface, compiled
again when any member changes. This is what the documentation promises today
("Editing one member rebuilds the cycle").

The sixteen core modules see one another without importing. They will write
their imports, and the implicit prelude is what every *other* module gets. A
group that turns out to be a cycle must be cut, since the library allows none.

A file may also use `m.f` without importing `m`, if another file of the
program imports it. That makes a file's meaning depend on the program, so it
becomes an import of the file, with a warning, and later an error
([decided](#decided-by-the-owner)).

### 3. Impl lookup

One impl per protocol and head, and the orphan rule, make lookup local. An impl
of `P[A]` for `T` can live only in the home of `P`, of `T`, or of the head of an
`A`. So the compiler asks those interfaces, at most one per name in the
question, and no others. All of them are reachable from the module, since it
holds the types.

Adding an impl changes the answer to one question, "`P` for `T` in this home".
Units that asked it recorded "no" and are compiled again; no other is. This
matters most for `Eq`: a record without an impl is compared by structure, so
"no impl" is an answer that generates code.

Two modules can both claim an impl only if each imports the other, so a
duplicate is always inside one unit and is found there.

### 4. What else crosses modules

- **Handlers and evidence.** The frame's slots are the effects of the written
  row, in order, except the per-fiber ones. That is the signature. An
  operation's place is its order in the effect's declaration.
- **Constructor numbers.** See below.
- **Constants.** A `pub const` states its type. A literal value is in the
  interface and pasted. Any other is a call of its getter, and the value lives
  in the object of its module. Constants need no order at start-up because each
  is computed at first use.
- **`main`.** An ordinary function. The program unit starts it.
- **`test`, `bench`, `check`.** Blocks are compiled with their module, whose
  private names they use, under a configuration of their own. Modules whose
  blocks do not run are shared with an ordinary build. The rows that name the
  blocks go to the program unit, which holds the runner. Coverage probes work
  the same way.
- **FFI.** Each interface lists its `extern "C"` types, imports and exports.
  `kai_ffi.h` is written from those lists in import order. A module's layout
  check is compiled with the module. That two modules bind one C symbol
  differently is checked by the program unit. The JavaScript paths of
  `extern "js"` are listed too.
- **WebAssembly.** A target is part of the configuration. Its two modes change
  the runtime and the link, not this design. `wasm-ld` merges equal symbols.
- **Refinements and contracts.** The predicate and the `requires` clause are in
  the interface, because callers check them.
- **Warnings.** Stored with the unit and printed again when it is not compiled.

**Constructor numbers.** The tag in a cell does two jobs. A `match` needs to
tell apart the constructors of *one type*. The runtime needs to find a
constructor's name, slot kinds and head among *all* of them. Only the second
needs the program. The cell keeps both, in the same 8 bytes: an 8-bit place
in the type, which is a compile-time constant and serves `match`, and the
16-bit program-wide number, which construction reads from a constant defined in
the program unit. The constant holds the upper half of the header, tag, place
and number, so a cell's header is stored whole. An enum slot holds the same
word. The slot count that had the 8 bits moves to the table that the runtime
already reads for slot kinds. Generated code never looks it up there for a cell
a pattern matched: it passes the count. A type with more constructors than the
byte tells apart (244 beside the 12 reserved places) is matched by the
program-wide number minus the type's first; the largest in the compiler and
library has 98. Builtin constructors keep their fixed numbers.

Places repeat between types, so the static type of the value decides, never the
arms. Where that type declares every constructor that can build the value, the
`match` reads the place, in a cell or in an enum slot. Over a union of types it
compares the whole word, one constructor after another, even when the arms name
one component only. So it does where the type is not known.

Measured on the red-black tree benchmark with the C backend at `-O2`: the
constants defined in another object against constants the C compiler folds, and
the base compiler, nine alternating runs of each, three times:

| | Instructions | Fewest cycles | Best user time |
|---|---:|---:|---:|
| Before, constants and slot count in the cell | 2.27 G | 1.13 G | 0.29 s |
| Word and place, constants folded | 2.20 G | 1.13 G | 0.29 s |
| Word and place, constants read | 2.09 G | 1.14 G | 0.29 s |

Reading the word costs no time that can be told from noise. The machine was not
idle (load 4 to 10), so the columns are minima.

The native backend on x86-64 runs the same program in 1 243.9 M instructions,
against 1 241.0 M for 0.210.8 (callgrind).

### 5. Conventions, and what a body may change

Today a body can change its function's convention: adding a lambda makes raw
parameters boxed. **For an exported function the signature decides alone**:

- A slot is raw when its declared type is a scalar. A body that needs boxes
  makes them on entry.
- A slot is borrowed when it is written `^`, and owned by the callee otherwise.
- The hidden parameters are the evidence frame, then the needs, in signature
  order. There is no donated cell.

Private functions keep every inferred convention, solved within the unit in
groups of mutually recursive functions. So do private functions reached from an
exported body, but there the convention is stored with the body it belongs to.

**One inferred fact stays: whether a function may return a bounce.** A tail call
through a closure runs in constant stack because each caller on the way passes
the bounce up. A caller in another unit must know, or a loop that crosses
modules would grow the stack, which changes what the program does. The fact is
one bit. It is computed callee first, which is import order. It changes only
when a function starts or stops tail-calling closures, and then only units that
tail-call the function are compiled again.

The rule for the future: *an inferred fact may be in an interface only if a
program's behaviour depends on it.* An optimisation is not a reason, except in
`--release`, where [the speed of programs](#speed-of-programs) comes first.
`nounwind` and `memory(none)` leave under this rule.

The small-function rule follows from the same aim. A body in an interface makes
an edit to it reach every user. So only leaves of up to 16 KIR statements are
exported, the present limit of the inliner. The larger limits for loops and
rebuilds apply inside a unit.

### 6. The bootstrap

`stage2.c` stays one stream. It is the C of each unit, in import order, then the
program unit. Each unit's C is a complete text whose names carry its module, so
the stream is a join and not another way of compiling. A copy that several units
hold is written once, by name. `KAIC_BOOT_MODULAR` cuts the stream at the same
seams.

Nothing changes for the seed or the frozen stages. The seed compiles the next
`stage2.c` as a program, whatever that program does inside. The check that two
hops give the same C stays, and becomes stronger: it now covers every unit
alone. The compiler may use polymorphic recursion only from the release after
stage 2.

## The interface

One file per unit, `<module>.kaii`, in the derived `BinSerialize` encoding.

### Content

| Section | Holds | In the identity |
|---|---|---|
| Header | magic, format number, compiler digest, configuration digest, package, edition, members of the unit | yes |
| Names | for each member: exported names by class, `pub` or `pub(pkg)`, `#[unstable]`, and the entity each means | yes |
| Entities | a table sorted by identity: the two hashes and the offset of the entry | yes |
| Impls | protocol, target head, argument heads, the impl entity | yes |
| Link | what the program unit needs, below | yes |
| Uses | the questions this unit asked and the digests of the answers | no |
| Source | digest of each member's source, the imports, and the paths tried before each was found | no |
| Notes | warnings and `--explain` notes | no |
| Places | file, and line and column of each entity | no |

An **entity** is one of these, public, `pub(pkg)`, or private and reached from
something exported. A private one is marked: an importer may compile against it,
and may not name it.

| Entity | Typing part | Code part |
|---|---|---|
| Function | type parameters with kinds and bounds, parameter types and `^`, result, full row, needs, `requires` / `ensures`, `#[must_use]` | emitted name, bounce bit, exported body |
| Record, sum | parameters, fields or constructors with types and which are private, `#[constructor]` | slot kinds, constructor numbers inside the type, whether values carry a head |
| Alias, union, refinement | what it stands for, with its predicate | |
| Unit, kind, theory | its definition | |
| Effect | parameters, operations with types, in order | which operations have a default, and its function |
| Protocol | parameters, operations with types, in order | |
| Impl | parameters and bounds, target, arguments | the entity of each operation, needs |
| Constant | type | literal value, or the getter |
| Axiom, extern function, extern type | signature or fields, C name | |

An **exported body** has one of two forms. A generic function, or one that takes
a function, exports its typed tree before unboxing, because its copies have yet
to be unboxed. A small leaf exports its KIR after ownership.

The **link section** lists constructors, record heads, impl rows, default
handlers, constructors rebuilt in place, runner blocks, C exports and imports,
JavaScript paths, and the C sources and libraries of `[native]`.

### What makes it identical for identical input

- Entities, names and impls are sorted by identity. Rows are in written order.
- Type variables are numbered by first appearance inside each entity.
- Local ids count from the declaration.
- A position inside a body is a line counted from the declaration and a column.
  Only *Places* holds absolute lines, so a blank line changes no hash.
- A trap in a copy that prints a line adds its offset to a symbol that the home
  object defines, so a copy does not go stale when its source moves.
- A lifted body is named by its order in the declaration, not by its line.
- Files are named relative to the package. There are no dates and no absolute
  paths, in the object either: debug information is mapped the same way.
- Hashes have 128 bits. A collision would be a wrong program with no error, and
  the 64-bit hash of today's keys was not chosen for that.

### Two hashes, and the record of use

Each entity has a **typing hash** and a **code hash**, one for each part above.
A unit that only names a function in a signature, and every unit under
`kai check`, records the first. A unit that compiles a call records both.

A hash covers the entity's own text and the *identities* it mentions, not what
those contain. A unit that looks inside a mentioned type asks about that type,
and that question is recorded too. So a changed type reaches exactly the units
that looked at it.

This is sound only if every question is recorded. So there is **one door**: a
module of the compiler through which every pass asks about another unit, and
which writes the record. No pass holds a list of all declarations.

A record holds, for each unit asked:

- the names this file looks up, as a list, and one digest of the answers. A
  name that starts to exist and would now win, or clash, changes the digest;
- each entity used, with the hash or hashes;
- each impl asked for, with the entity found or "none".

A unit is compiled when its source, its configuration, or one of those answers
changed. If the identity of an interface is the recorded one, its answers are
not checked one by one.

## The build

1. `kai` finds the root module and scans imports. An unchanged source has its
   imports in its interface.
2. Units are ordered by import. Each is checked, and compiled if needed, once
   the interfaces it asks are ready.
3. The program unit is made from the link sections, and compiled if they
   changed.
4. Link.

**The program unit** is the only code generated from the whole program. It holds
the numbers of constructors and heads, the impl table, the constructors rebuilt
in place, the default handlers, the runner and the start of `main`. It reads
link sections and never a body. Numbers go in order of module and declaration.
It also makes the checks that need the program: two declarations with one
identity, more constructors than 16 bits hold, C symbols bound twice.

**One process, many threads.** Units are compiled inside one `kaic2`, which
decodes each interface once and freezes it, as
[typing bodies in parallel](function-bodies-typed-in-parallel-2026-12-25.md)
does with its tables. A unit's result depends only on its input, so the number
of threads changes nothing.

An interface is ready before its object: after typing, or after ownership when
the unit exports small leaves. Importers start then. Without that, the longest
chain of imports limits the gain. By lines of source:

| Package | Modules | Lines | Longest chain | Most it can gain |
|---|---:|---:|---:|---:|
| The compiler | 439 | 201 644 | 40 933 | 4.9 times |
| The standard library | 97 | 21 416 | 2 352 | 9.1 times |
| `tools/kai` | 67 | 10 874 | 4 024 | 2.7 times |

(The library's figure leaves out the core modules' implicit imports.)

**The store.** `<cache>/units/<package root>/<configuration>/<module>.{kaii,o}`.
The configuration is the target, backend, profile, budget, block kind and
coverage. A unit that has no blocks to run, or is not probed, is looked up and
stored under the plain configuration, so a test build shares it. The compiler's
digest is in the header and not in the path, so a new
compiler replaces files instead of adding a directory. A fetched dependency has
its package root in the checkout of its version, so its users share it. A build
holds a lock on its configuration, and files are renamed into place. What is
left to trim is whole packages: those whose root is gone, and those not used for
some days.

**Shipping the library.** A release carries the interfaces and objects of the
library for the default and `--debug` profiles, read-only, with the runtime
object. They are found by the compiler's digest, which is computed when it is
built and is not its modification time. The digests of the sources are checked.
On any difference the library is compiled into the user's store like any other
package. This answers #3735.

**`--release`** compiles the same units and gives the linker their bitcode, so
it may optimise across them. It is an addition and never the only way a program
is correct.

## Stages

Each leaves `main` working and removes what it replaces. The order in the issue
changes in three ways. Link-time numbers come first, since nothing can be
compared unit by unit before them. The front end gets a stage of its own: some
fifteen passes run on the whole program before typing. The disk comes after both
halves are per unit, or it would store results that depend on the program.

| Stage | Adds | Removes |
|---|---|---|
| **0. The speed gate** | `benchmarks/` checked in CI against 0.210.8 | |
| **1. Facts through the door** | The door, with interfaces as values in memory. Conventions from signatures. The program unit and its numbers. Qualified names everywhere | Every row of the table above except specialisation and pruning; the convention scans over all declarations |
| **2. Shared generics and budgets** | Needs, dictionaries, budgeted copies, `--explain` for shared calls | `monomorph_pass`, `monomorph_discover`, `monomorph_growth`, `monomorph_instances`, `closure_spec`, the leak check, the run-time dispatchers of generic bodies |
| **3. Back half per unit** | Unboxing, ownership and KIR as one function of a unit, for both backends, and emission that prints each unit alone | The passes from unboxing to KIR over the program |
| **4. Front half per unit** | Scoping, kinds, aliases, protocols, resolution and typing from interfaces | The program-wide tables of `driver_front.kai`, `driver_lower.kai` and `driver_solve.kai` |
| **5. The store** | `.kaii` and `.o` on disk, records of use, the check | The parse caches, the object caches (§ What is deleted), the core object with its settle pass, the partitions of `emit_native_core.kai` and their keys, the core cuts and demand-driven typing |
| **6. Parallel units, compiled library** | Units on all cores, the library in the release, bitcode for `--release` | `warm-core`, the start-up preparation of the runtime |

Stages 1 and 2 change what is generated; 3 and 4 only who generates it.
Until stage 5 every build compiles every unit, so stages 3 and 4 gain no time.

> **Status (2026-12-28):** stage 2 is done, in three pull requests. The first:
> exported signatures, impls and protocol operations state their protocols,
> private functions infer them (`needs.kai`), a missing impl is an error at the
> call that fixes the type, and `kai migrate` writes the missing bounds. The
> second: the shared copy of a generic function takes dictionaries and units
> (`shared_copy.kai`, `dictionary.kai`), so no generic body looks an impl up at
> run time and polymorphic recursion works. The third: copies are bought
> (`copy_budget.kai`), named by their code (`copies.kai`), defined in each unit
> that reaches them (`copy_units.kai`) and forced by `#[specialize]`, and
> `--explain` lists the calls left shared. The worklist, `closure_spec` and the
> leak check are gone.
>
> The second part differs from [the shared copy](#1-the-shared-copy-of-a-generic-function)
> in three points. The hidden parameters are owned and not borrowed: a recursion
> that builds a dictionary at each step would have to release it after the call,
> which would no longer be a tail call. Every unit parameter is a need, used or
> not. The key of `t` is not passed: a function with a handler of its type
> parameter, or that awaits a fiber of it, is copied at every type whatever the
> budget. A growing recursion through such a handler is an error; through such
> an await it ends in the shared copy, which takes a value lost to a cancel for a
> `Unit`.
>
> The third differs from [copies](#1-the-shared-copy-of-a-generic-function) in
> these points:
>
> - Sizes are counted on the typed tree and not on KIR, which exists only after
>   the copies are chosen: one statement for each part of a body that is not a
>   name, a literal or a block.
> - Everything is bought in one order: first what is always copied, then what a
>   loop calls, then the smallest. When all fits, all is bought.
> - The shared copy of a generic function buys too, with its own size. What it
>   calls at known types is as known as in any other function.
> - A copy that would be the shared one again is never made: at types that are
>   all pointers, of a function that needs nothing of them, takes no scalar, is
>   given no known function and reaches nothing that gains.
> - A lambda that only hands its parameters on to a declared function counts as
>   that function.
> - The unit that names a copy defines it. A lambda or a clause lifted out of
>   one is still emitted once, in the root's unit, until stage 3.
> - What a generic function sends to another fiber is a fact of the function
>   (`fiber_cross.kai`), so no diagnostic depends on the copies a build makes.
>
> The dispatchers that find an impl by a value's head remain for one caller: the
> structural `==` and `<` of the runtime, when an `Eq` or `Ord` impl needs a
> protocol other than those two of its type parameter.

> **Status (2026-12-29):** stage 3 is done, in three parts:
>
> 1. Lifted bodies and thunks in the unit that writes them.
> 2. Only small leaves are inlined across units, and a call unwinds by the row of
>    its callee alone.
> 3. Every pass from typed declarations to tail-shaped KIR takes one unit
>    (`back_half.kai`), callee first. It reads other units through `BackDoor`
>    (`back_door.kai`), which holds their declarations, and through what the same
>    pass established of them: how their functions are called, their small leaves
>    and which may return a bounce. No other body reaches a pass, so none can
>    read one.
>
> It differs from this record in these points:
>
> - The core modules are one unit, because they see one another without imports.
> - A pass goes over all the units before the next one starts, where the record
>   takes a unit through all of them. Units are small, and changing pass at each
>   one loads the code of the back half again from memory.
> - A copy goes through the passes with every unit that reaches it, and comes out
>   equal in all. The join keeps the first.
> - The emitters receive the joined program and print it unit by unit, because
>   the partitions of the core object still cut across units. They read nothing
>   of a unit's neighbours but declarations. They take one unit when the
>   partitions go, in stage 5.
> - The warning for a recursion that is not in tail position is asked of the
>   joined program: a closure that another unit runs can close the cycle. It
>   reports, and changes no code.
> - A frame looks its fiber up once and hands it to the operations it performs.
>   That pays for the brackets that the row of the callee alone adds.
>
> Two rules of this record contradict each other. Stage 3 removes the core object
> and the core cuts, every stage keeps `cost-ab` within its limit, and what makes
> up for them, the store, comes in stage 5. Compiling an empty program to C takes
> 1.13 G instructions with the cuts and 3.91 G without them (`--full-core`). So
> the core object, `core_cut.kai`, `core_reach.kai`, `core_impl_hold.kai` and
> `ncore_prune_unreachable` go in stage 5, with the caches.

> **Status (2026-12-30):** stages 5 and 6 have five parts. The first is done,
> and so is the second but for the core cuts, which stay. Bitcode for
> `--release` was measured and is not worth keeping. Units are compiled in
> batches in import order; the front end and the back half stay on one thread.
> Interfaces in the place of sources are pending in #3797.
>
> The cuts stay because the store does not make up for them yet. With a full
> store the empty program costs about 1.35 G instructions, and 0.72 G before
> stage 5. A build reads of a clean unit only the functions it reaches
> (`unit_load.kai`), but it still opens every module.
>
> 1. **The store of units for the native backend, and the library shipped
>    compiled.** Deleted: the core object with its index, pre-keys and settle
>    pass, `emit_native_core.kai`, `ncore_prune_unreachable`, the `nmodular`
>    cache, `KAI_NATIVE_CORE_OBJ`, their tests and
>    `tools/ncore-prekey-gate.sh`.
> 2. **The C backend from the same units.** Deletes the `cmodular` cache,
>    `KAI_MODULAR`, the core cuts, `--full-core`, `KAI_CORE_PRUNE`,
>    demand-driven typing, `tools/prune-differential.sh` and the
>    `tools/core-*-gate.sh`, and the row `llvm_emit_object`: `cost-ab` compiles the
>    sources of the base with the compiler of the branch, so a primitive goes one
>    pull request after its last call.
> 3. **Interfaces read in the place of sources.** Deletes `user_cache`, the core
>    blobs, their flags, `docs/cache-design.md` and the sections of
>    `docs/build-system.md` about them. Brings the test that traces the files
>    opened.
> 4. **Bitcode for the linker under `--release`.**
> 5. **Units scheduled by import on all cores.** Deletes `warm-core` and the
>    start-up preparation of the runtime.
>
> Part 5 is done for the back half. The units that wait to be compiled are
> taken in levels of the calls between them, and the units of a level go through
> the back half, build their module and hand it to the emitter on every thread,
> over frozen tables. Objects are verified, optimised and emitted on all cores.
> The front end stays on one thread but for the bodies it types. `warm-core` is
> gone. The runtime's bitcode is still parsed at process start: that runs beside
> the front end.
>
> The order of 2 and 3 is forced by `cost-ab`: a compile to C keeps no units, so
> without the cuts the empty program costs 3.91 G instructions and not 1.13 G.
>
> Measured on 16 cores with the first one, the compiler as the program (440
> modules): 39.4 s and 3.9 GB from an empty store, 5.6 s and 0.7 GB after an edit
> to one body, which compiles one object. The front end still
> parses every module and reads the interfaces as one program. A one-line program
> with the shipped library builds in 0.43 s with an empty cache.
>
> It differs from this record in these points:
>
> - The store is flat, shared by all packages, and named by content, where
>   [the build](#the-build) replaces one file for each module under a lock. Two
>   configurations or two checkouts share what is equal, no lock is needed, and
>   the trim by last use bounds it.
> - There is no `.kaii` yet. A unit has a record of its text and of what it
>   shows (`unit_plan.kai`), and a record of its object with the questions it
>   asked and what it tells the units after it (`unit_record.kai`). The source is
>   still read, and stands for the interface.
> - What a unit shows is told by the tokens of its declarations
>   (`unit_surface.kai`), and what it sees by the rows its text can reach
>   (`unit_reach.kai`). Both err on the side of compiling more. An exported body
>   counts with its absolute lines, because a trap in it prints one: moving a
>   generic function compiles its users again.
> - A private function reached from an exported body is shown with its body when
>   its needs are read off it, which includes one that uses type parameters
>   without listing them.
> - The interface of the core is told whole to every unit.
> - The unit of the root file is read whole in each build, and so is a unit that
>   gave a warning, which is how the warning is given again.
> - The warning for a recursion that is not in tail position is given for the
>   root module alone.
> - A unit is known by what the build made of its test blocks, so a module with
>   none to run is shared by builds and tests.
> - The debug profile of the library is not shipped: its objects name the
>   directory of the sources. The profile of `kai test` is `-O0`, and only the
>   core is shipped for it. The modules of `web` build only for a browser.
> - `--coverage` and `--kir-verify` keep no units.

> **Status (2026-12-30):** stages 5 and 6 have five parts. The first is done,
> and so is the second but for the core cuts. The rest is pending: the cuts in
> #3800, interfaces in #3797, bitcode in #3798, scheduling in #3799 and the row
> `llvm_emit_object` in #3801.
>
> The cuts stay because the store does not make up for them yet. With a full
> store the empty program costs about 1.35 G instructions, and 0.72 G before
> stage 5. A build reads of a clean unit only the functions it reaches
> (`unit_load.kai`), but it still opens every module.
>
> 1. **The store of units for the native backend, and the library shipped
>    compiled.** Deleted: the core object with its index, pre-keys and settle
>    pass, `emit_native_core.kai`, `ncore_prune_unreachable`, the `nmodular`
>    cache, `KAI_NATIVE_CORE_OBJ`, their tests and
>    `tools/ncore-prekey-gate.sh`.
> 2. **The C backend from the same units.** Deletes the `cmodular` cache,
>    `KAI_MODULAR`, the core cuts, `--full-core`, `KAI_CORE_PRUNE`,
>    demand-driven typing, `tools/prune-differential.sh` and the
>    `tools/core-*-gate.sh`, and the row `llvm_emit_object`: `cost-ab` compiles the
>    sources of the base with the compiler of the branch, so a primitive goes one
>    pull request after its last call.
> 3. **Interfaces read in the place of sources.** Deletes `user_cache`, the core
>    blobs, their flags, `docs/cache-design.md` and the sections of
>    `docs/build-system.md` about them. Brings the test that traces the files
>    opened.
> 4. **Bitcode for the linker under `--release`.**
> 5. **Units scheduled by import on all cores.** Deletes `warm-core` and the
>    start-up preparation of the runtime.
>
> Part 5 is done for the back half. The units that wait to be compiled are
> taken in levels of the calls between them, and the units of a level go through
> the back half, build their module and hand it to the emitter on every thread,
> over frozen tables. Objects are verified, optimised and emitted on all cores.
> The front end stays on one thread but for the bodies it types. `warm-core` is
> gone. The runtime's bitcode is still parsed at process start: that runs beside
> the front end.
>
> The order of 2 and 3 is forced by `cost-ab`: a compile to C keeps no units, so
> without the cuts the empty program costs 3.91 G instructions and not 1.13 G.
>
> Measured on 16 cores with the first one, the compiler as the program (440
> modules): 39.4 s and 3.9 GB from an empty store, 5.6 s and 0.7 GB after an edit
> to one body, which compiles one object. The front end still
> parses every module and reads the interfaces as one program. A one-line program
> with the shipped library builds in 0.43 s with an empty cache.
>
> It differs from this record in these points:
>
> - The store is flat, shared by all packages, and named by content, where
>   [the build](#the-build) replaces one file for each module under a lock. Two
>   configurations or two checkouts share what is equal, no lock is needed, and
>   the trim by last use bounds it.
> - There is no `.kaii` yet. A unit has a record of its text and of what it
>   shows (`unit_plan.kai`), and a record of its object with the questions it
>   asked and what it tells the units after it (`unit_record.kai`). The source is
>   still read, and stands for the interface.
> - What a unit shows is told by the tokens of its declarations
>   (`unit_surface.kai`), and what it sees by the rows its text can reach
>   (`unit_reach.kai`). Both err on the side of compiling more. An exported body
>   counts with its absolute lines, because a trap in it prints one: moving a
>   generic function compiles its users again.
> - A private function reached from an exported body is shown with its body when
>   its needs are read off it, which includes one that uses type parameters
>   without listing them.
> - The interface of the core is told whole to every unit.
> - The unit of the root file is read whole in each build, and so is a unit that
>   gave a warning, which is how the warning is given again.
> - The warning for a recursion that is not in tail position is given for the
>   root module alone.
> - A unit is known by what the build made of its test blocks, so a module with
>   none to run is shared by builds and tests.
> - The debug profile of the library is not shipped: its objects name the
>   directory of the sources. The profile of `kai test` is `-O0`, and only the
>   core is shipped for it. The modules of `web` build only for a browser.
> - `--coverage` and `--kir-verify` keep no units.

### What each stage must prove

**A pull request stays fast.** It runs what it runs today plus the speed gate,
and nothing in this table lengthens it. The heavy proofs run once a day on
`main`: the corpus with no budget and with no limit, the random edits against
clean builds, the runs at several thread counts, and the unrelated-module
changes of stage 1. A pull request runs a short sample of the one it touches, a
minute at most.

| Stage | Gate |
|---|---|
| all | The speed gate passes. Two hops give the same `stage2.c`. The generated-program test and backend parity pass. `cost-ab` stays within its limit |
| 1 | For each unit, the emitted text does not change when unrelated modules are added, renamed or reordered. Red-black tree, `alloc-trmc` and `vec-layout` are not slower, on a quiet machine. No program of the corpus changes between accepted and rejected, which is what the new rule for op-name collisions must show |
| 2 | The corpus and generated programs give the same results with no budget, the default and no limit (`tools/copy-policies.py`). `benchmarks/` is not slower with the default |
| 3 | `benchmarks/` is not slower with only small leaves inlined across units. An object from a unit alone equals the one from the whole program. A pass that reads another unit's body fails to compile, since the door does not offer it |
| 4 | Same for typing. Diagnostics equal, place included, on the negative corpus |
| 5 | The random-edit gate: after each edit, objects equal those of a clean build byte for byte, and the units compiled are exactly the expected ones. A test traces the files opened and finds no other module's source. After an edit a build is never slower than one with an empty store |
| 6 | Same objects at 1, 4 and 16 threads. A program built with the shipped library equals one built without it. Damaged shipped files are noticed |

The random-edit gate gains the edits that matter here: add and remove an impl,
add a name that shadows another, change the body of a generic function, make a
function bounce, rename a file.

## What is deleted

| What | Files | Stage |
|---|---|---|
| Parse caches | `user_cache`, the core blobs of `core_front` and `driver_core_load` | 5 |
| Core object, its index and pre-keys | `ncore_index`, the split in `emit_native_core`, `stage_settle` | 5 |
| Core cuts | `core_cut`, `core_reach`, `core_impl_hold`, `ncore_prune_unreachable` | 5 |
| Whole-program back half | the files named in stages 2 and 3 | 2 and 3 |
| Per-module object caches of `kai` | `nmodular` and `cmodular` | 5 |
| Flags and variables | `--user-cache`, `--core-cache-dir`, `--core-cache-stats`, `--toolchain-id`, `--full-core`, `KAI_CORE_CACHE*`, `KAI_NATIVE_CORE_OBJ`, `KAI_CORE_PRUNE`, `KAI_MODULAR` | with their code |
| Tests | `examples/cache/{corec,emitc,ncoreobj,nmodular,userb}_*`; the gates `tools/core-{early-cut,typed-cut,defer,front,full}-gate.sh`, `tools/ncore-prekey-gate.sh` and `tools/prune-differential.sh`, with their targets | with their code |
| Documents | `docs/cache-design.md`, the cache sections of `docs/build-system.md` | 5 |

A test that checks a behaviour users keep (a damaged file, a read-only
directory, a planted object) moves to the store, not to the bin. The memo of
linked binaries stays: it makes an unchanged `kai run` fast, and it keys on what
the link reads. The random-edit tool and its cases stay.

The typed cache is gone already:
[it cost more than it saved](typed-cache-removed-2026-12-27.md).

`docs/design.md` and principle 2 of `CLAUDE.md` said "generics monomorphised", and
`docs/protocols.md` said "no dictionary, no hidden parameter". Stage 2 corrected
all three.

## What it guarantees

- **An edit to one body compiles its unit** and links. Two exceptions, both by
  the rule that only used answers count: a body that is exported (generic, or a
  leaf of 16 statements) reaches the units that use it, and a function that
  starts or stops bouncing reaches those that tail-call it.
- **An edit to an exported signature** compiles its unit and those that use that
  entity.
- **Compiling a unit opens no other source.** The scan of imports reads only
  changed files.
- **Files that change nothing cost nothing:** a comment or a blank line compiles
  its own unit, whose interface comes out the same.

## Alternatives rejected

- **Keep whole-program specialisation and cache the back half by function.** The
  set of copies would still need every body on every build, and a cache key per
  function is the machinery this removes.
- **Copies always, made by whoever asks.** Simple, but code grows without limit,
  polymorphic recursion stays an error, and an edit to a generic body is paid by
  all its users.
- **Shared code found by the value's head tag, as today.** It cannot serve
  `default()`, aliases or units, and turns missing impls into run-time failures.
- **A hash of everything reachable, as the identity of an entity.** Simpler to
  check, but a change deep in a type reaches units that never looked at it.
- **Constructor numbers kept in a file between builds.** The object would depend
  on the history of edits, against the first rule.
- **One process per module, as `ghc -c` does.** Each would decode the same
  interfaces. The compiler already shares frozen tables between threads.
- **One unit per package.** The compiler is one package.

## Not measured

- The cost of needs in the compiler's own time, and of dictionaries at run time.
  The closure in the table above stands in for them.
- The time saved after an edit. The figures give what is repeated today, not what
  a build will take. Stage 5 must report it.
- The size of interfaces and the time to read them. If a large package shows
  decoding, entries are read by offset, which the format allows.

## Speed of programs

A program built with `--release` is not slower than one built with the compiler
from before this change, and neither is one built with the default profile. This
is a condition of every stage and not a hope. Three things put it at risk:

| Risk | What guards it |
|---|---|
| A generic call left shared goes through a dictionary | The budget, `#[specialize]`, and the list of shared calls in `--explain` |
| An exported function loses what is inferred from its body today: borrowed parameters, raw parameters that a lambda in the body allows, the donated cell | `^` in the signature; a lint that tells when a `pub` function would gain from it. If a benchmark still loses, the fact goes into the interface for `--release` only, or its body is exported |
| Bodies above the size limit are no longer inlined across modules | Link-time optimisation in `--release`, and a larger limit for that profile |

`--release` may compile more and export more than the other profiles. It pays in
build time, never in the speed of the program.

**The gate comes before stage 1.** CI measures what the compiler costs and not
what programs cost. The gate runs `benchmarks/` on both backends, compares
instructions and allocations, which a busy machine does not change, and reports
time apart. The base is a fixed release, 0.210.8, and not the previous pull
request: small losses that each pass as noise must not add up. A stage that
cannot meet it does not merge.

## Decided by the owner

1. **Protocols are explicit in exported signatures**, as effects are in the row.
   Private functions infer them.
2. **An operation's own type parameter takes bounds** (`put[a: Show](...)`), and
   an unstated need there is an error that shows the bound to add. This rejects
   some programs accepted today. In this repository one protocol, a test
   fixture, declares such an operation, and its impl needs nothing.
3. **`m.f` without `import m`** is treated as an import of the file, with a
   warning, and the next edition makes it an error.
4. **`#[specialize]`** on a generic function makes its copies always bought, at
   no cost to the buyer. It has a limit: a chain of copies at growing types ends
   in the shared copy, with a note in `--explain`, so the build always ends.
5. **Budgets** start at 1 for `--debug`, 4 by default and 16 for `--release`,
   with the free size in the same unit as the budget, KIR statements. Stage 2
   settles them with the library and the benchmarks.
