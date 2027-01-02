# Perceus — honesty targets

What "Perceus done" means concretely, in three tiers of honesty, and
which follow-ups belong to which claim. This is a **scope decision**,
not a roadmap. It is the lane-close discipline's job to keep this file
matching reality; when a lane retro disagrees with this file, this file
wins (see CLAUDE.md *Primary docs vs. lane bitácora*).

Sister doc: `docs/fibers-honesty-targets.md` (same shape, applied to
the m8.x scheduler).

## Where we are today (refreshed 2026-06-03, HEAD `99e4f90`)

The honesty claims are all met for emitted user programs:

- **Tier 1 #2 "runtime-efficient"** — honest without footnotes. The
  canonical Perceus workload (red-black tree, 1 M random inserts) runs
  at **2.64× C wall, 1.17× C RSS, garbage-free** (`free_total ==
  alloc_total`, the spine is fully reclaimed). Against Koka 3.2.3 on
  the same machine + keystream + algorithm: **2.36× Koka** (Koka is
  1.12× C). Full numbers: `docs/benchmarks/rb_tree_2026-06-02.md`.
- **Compute parity** — fib(35) 1.00× C, Euler #4 1.05× C
  (`docs/benchmarks/compute_2026-05-09.md`).
- **Tier 1 #3 "mandatory TCO"** — honest on both backends, mutual
  tail-call groups included (see the TCO section below).
- **RC-corruption detection covers BOTH backends** (2026-08-06). The
  directed `rc-detector` gate (ASAN + no-cell-pool + strict ledger) runs
  per RC-path PR on both backends; the full golden corpus (320 fixtures,
  `examples/perceus` + `examples/effects`) is additionally censused on
  the **native** backend — the default users run — under ASAN +
  no-cell-pool with the runtime cc-compiled so ASAN instruments it
  (`tools/rc-native-census.sh`, daily cron `rc-native-census.yml`).
  First census: **zero RC corruption on native** across the corpus; the
  only sanitizer hit is arithmetic UB (#1639, native mirror of #1637),
  and the C backend's live nested-reuse UAF (#1636) does **not**
  reproduce on native. Coverage caveat: the LLVM-emitted program object
  is not ASAN-instrumented — detection rides the instrumented runtime
  ops plus the malloc/free interceptors, so an emitted-code stale *read*
  that never crosses the runtime can still hide.

> **v1 status (2026-06-17):** the block below is the **2026-06-07 LLVM-text
> backend** snapshot (`--emit=llvm`, a flag that no longer exists). That
> backend was **removed (#850)**; the in-process **native** backend
> (`--backend=native`) is now the default. Its bitcode-link (P2, #854) already
> merges the runtime module before O2 — the "build-chain Tier-2 lane" this note
> says the gap "needs". Current native-vs-C numbers and the live residuals live
> in `docs/native-codegen-perf-plan.md` (scalar at C parity; #860 cons leak
> FIXED — `free_total` now cascades as the C oracle; #861 non-tail re-box
> remains). The block below is retained for the RC-discipline
> genealogy (#747), not as a current perf claim.

> **Backend note (LLVM RC, 2026-06-07, #747 CLOSED — historical):** the numbers above
> are the **C backend** (the primary, behind the honesty claims). The
> **LLVM-text backend** (`--emit=llvm`, since removed in #850) had never implemented the Perceus match
> RC discipline at all — it leaked every scrutinee and boxed slot in every
> match (rb-tree: `frees=0`, 3.7 GB RSS). PASO 1 (PR #756) ported the C RC
> protocol + the unified stage2 runtime (slab + tagged-Int); the rb-tree
> went garbage-free and RSS reached parity (55.4 vs 55.2 MB @ 1M). #747
> then ported the **i64-inline representation**: Int variant slots ride
> raw `i64` (construction `kaix_variant_masked` + `[n x i64]` buffer +
> int-only `slot_mask`; read `kaix_variant_arg_i64` straight from `.i64`;
> reuse-in-place `kaix_variant_at_masked`; literal-Int pattern test via
> `icmp eq i64`), plus the **fast ctor paths** (`kai_variant_u_fast` with
> startup payload-ctor registration, and `kaix_nullary_fast` array-load
> with a startup nullary seed). Result (callgrind @ 100K): LLVM
> **1,331.93M → 897.15M (4.87× C)** in the production separate-compile path,
> **534.87M (2.90× C)** with the shim module merged (`llvm-link` / `-flto`);
> −60% from baseline. Correctness exact (height == C), RSS in parity,
> selfhost byte-id on both backends, ASan-clean. Gated by `test-issue-747`
> (asserts the raw representation) and `test-issue-747-mixed-slots` (the
> `k == 1` Int-only coherence gate vs Real/enum/ptr slots).
>
> The residual gap (2.90×–4.87× depending on link) is the `kaix_*` shim
> **call boundary** (the LLVM backend keeps `%KaiValue` opaque and routes
> every cell access through an external shim, where the C backend inlines
> the whole runtime in one TU) plus the structurally heavier `insert_loop`
> codegen. Closing it needs the production link to merge the shim module
> (`-flto` / `llvm-link`) — a **build-chain Tier-2 lane**, measured on
> Linux (the wall is cache-bound on Mac and does not move with LTO there) —
> not a codegen change. The design ceiling is ~1.5× C (the same the C
> backend hits vs hand-written C), not 1.0×: the opaque-IR / one-runtime /
> two-ABI invariant forbids inlining cell-interior access into the IR.

The 2026-05 doc generation cited the rb-tree at **12.6×–15.9× C**.
**Those numbers are dead.** The reuse-in-place cascade of 2026-06-01/02
(four perf commits, below) moved the wall ~5.4× and the RSS ~5.3×. Do
not cite the old figures.

### The reuse-in-place cascade (2026-06-01 → 2026-06-02)

Each step cited from the commit that shipped it (measured on rb-tree,
1 M inserts):

| Commit | Lever | Effect |
|---|---|---|
| `c44a445` (#741) | Koka tagged-Int + reuse-token + borrow | 14.78× C → ~5× C wall |
| `5ca630d` | arm-binder move + linear reuse-token | 6.2× C → 4.4× C wall |
| `141b1b7` | consume-map + tl-gated cons-overwrite | RSS **38.6× C → 2.29× C** (live-peak 1920 → 114 MB); reuse_in_place 5.6 M → 19.6 M |
| `e345393` | borrow-pure unique branch (Koka move model) | incref/decref −43%; wall 0.63 s → **0.54 s** |

After the cascade `free_total == alloc_total` holds at HEAD — Perceus
is garbage-free on this workload, which is why process RSS sits at
1.17× C rather than the 6.26× C of the pre-cascade baseline.

### Read-only array borrow (#1120)

`array_get` / `array_length` are borrow-annotated on their container
(arg0): the caller no longer dups the array to pass it, and a `_borrow`
runtime variant reads the slot without decref'ing the container.
Bulk-read of an `Array[Int]` (idiomatic tail-recursive `a[i]` sum) used
to pay a fixed **2 rc ops per access** (container incref + decref) that
the borrow-free Perceus model does not need — the array outlives every
borrow. Those per-access container ops now collapse to **0**; the
residual is the element escaping the array (owned by the caller), which
the boxing gap — not this lane — governs. Measured on a 10 M-element
sum: container `incref_total`/`decref_total` fell from `20 M` / `20 M`
to `0` / `0` (only the element's `10 M` incref remains). A container
read *only* through borrowed slots (never re-threaded to a consumer)
stays consuming so its ref is still reclaimed — the borrow fires on the
loop shape, where the recursive re-thread keeps the array alive.
`vec_get` / `vec_length` join the same seed with `_borrow` variants:
Vec read loops pay zero container rc ops, and the fused inline-record
paths (`vec_get(v, i).f`, push/set of a record literal) additionally
delete the per-access boxed-record round-trip while every raw write
still rides the one unique-or-copy decision.

The **module surface reaches the same paths as the builtin spelling**:
a resolved lowercase `mod.fn(...)` callee is a linear consumer (the
loop param moves instead of dup'ing, so the callee sees a unique
container), and a trivial forwarder (`pub fn push(v, x) = vec_push(v,
x)`) inlines to the primitive call pre-monomorph, exposing the fused
raw paths and borrow reads at the call site. An idiomatic
`vec.push`/`vec.get` fill+sum loop measures identical wall and RSS to
the builtin-prim spelling on both backends.

**A lend that ends before the hand-over leaves the container unique.**
A read in a borrowed slot that runs before the container's one owning
read on that path does not raise its count: `vec_set(v, i, vec_get(v, i)
+ 1)` writes in place whether the read sits in the write's arguments or
in an earlier `let`, on a param threaded through a tail-recursive loop
or on a local. A bare argument is handed over when its call runs, after
its sibling arguments were evaluated; a read that runs after the
hand-over keeps the dup, and that write copies. A `let` read on several
exclusive paths, once on each, moves on every one, as a param does.

**A holder releases its reference before the write that replaces it.**
A `var` reassigned from its own value (`v := vec_set(v, i, x)`, with or
without a read of `v` in the right-hand side) writes in place: when the
slot is private to its frame, the last read the right-hand side makes
takes the slot's reference, and the assignment refills the slot. A
vector bound from a constructor field writes in place too
(`Box(v, n) -> Box(vec_set(v, i, x), n + 1)`, or the arm returning the
written vector): an owned match releases its scrutinee as an arm over a
flat constructor pattern starts, unless the arm rebuilds into the cell.
The arm takes the cell apart: a sole owner passes its children to the
binders with no dup and frees the shell alone, with no cascade; a shared
cell gives each binder a reference and loses one. Behind a guard or
inside a region the cell is not taken apart: the arm dups its binders
and, when it hands one on, drops the cell before its body runs.

**A projection of a dead owner hands the field over.** A field read
`s.buf` whose owner `s` is owned, and which no later read of that field or
of `s` as a whole follows, takes the field out of the cell when the cell
is held only by its owner and the read's own reference; a record pattern
does the same for each binder (nested records too; behind a guard, once
the guard has passed, for the fields it does not read), and a spread
copies the fields it keeps the same way. "Later" is the order the read
walk meets, not source position: a record literal evaluates its fields in
declaration order. A stateful handler's `resume(v, f(.., state, ..))`
takes the state out of the slot at its last read when the callee has an
empty effect row and no operand after the read holds a call, so no exit
of the clause can find the slot taken. A capture takes its own reference,
so a read that follows every capture in the walk is free to move, and a
non-`pub` parameter the closure only reads stays borrowed. Fixtures
`examples/perceus/vec_own_*` pin the shapes on both backends.

> **Current state:** three shapes still copy on every write. A `let` bound
> inside a loop or closure body and then written: every read inside such a
> body takes a reference. An arm binder read and then written
> (`Box(v, n) -> Box(vec_set(v, i, vec_get(v, i) + 1), n)`): the lend rule
> above covers params and `let`s only. On the C backend only, an arm that
> rebuilds an `Option` or `Result` in place around the written vector
> (`Some(v) -> Some(vec_set(v, i, x))`).

### User-parameter borrow (#1127)

The borrow **surface** extends to **user function parameters**: `^` on a
`pub` parameter (calling convention = ABI, serialized in the module
interface), plus inference on non-`pub` functions. The emit soundness gates
that make a borrowed scrutinee safe on the native backend (arm-move /
goto-tail / reuse recogniser inhibited, TCO dropmask unions the borrow set)
ship too.

Both borrow wins now ship — the two DEFERRED footnotes are gone.

The **closure borrow (HOF win) shipped in #1130**: the runtime
`kai_apply_borrow` / `kaix_apply_borrow` invokes a closure without consuming
it, so a `^`-borrowed function-typed parameter routes its indirect call to the
borrowing variant. `foldl` / `foreach` / `any` / `all` and the other self-
recursive HOFs pay zero closure RC per element (borrow-through); `map` /
`filter` and the loop-delegating HOFs take one dup-on-consume at the owned
private-loop entry (rule 3, Koka `parcBorrowApp`) — one incref per HOF call,
not per element. The decision is local (uses only the callee's borrow-map
positions), so it survives the sep-comp oracle. Because the runtime call
variant now exists, `pcs_closure_param_names` is no longer subtracted from the
effective borrow set — a called closure param borrows soundly.

The **relaxed read-path inference** shipped in #1131. A non-`pub` param is
borrowed when every use is an INSPECTION (a bare match scrutinee), a CALLEE
position, or a SELF-BORROW-THROUGH. A read-only tree descent
(`examples/perceus/borrow_descent_1127.kai`) drops from **23097 → 21097**
increfs with NO annotation — the per-level dup is elided. The soundness
gate that makes it sep-comp-safe: a child the arm binds is an **interior
pointer** of the borrowed scrutinee (the RC pass does not dup it at the
bind), so the borrow is refused if any arm lets a child ESCAPE — returned in
tail position, stored in a ctor/record/list, captured, or passed owned. A
pure read (binop operand, callee inspection) does not escape. The escape
walk lives in `compiler/borrow_infer.kai`. This is decided whole-program
but is sound per-function (bounded to what the RC pass guarantees), so it
survives the sep-comp oracle that the pre-gate revert (#1129) did not.

### A projection of a value that stays alive counts nothing

A read of a field, a constructor slot or a tag out of a value that is used
again is lowered as `dup; read; drop`. `compiler/kir_rc_pairs.kai` cancels the
pair, so the read borrows the cell. The window it cancels across holds reads
and dups of other registers, or dups and drops of other registers, never a
drop followed by a read: that drop could free what the read reaches. It runs
with inlining, so a build that does not inline keeps the pairs. A last read
that takes the field out of the cell (`kai_op_field_take_dup_at`) tests the
count and is left alone. Fixture:
`examples/perceus/field_read_pair_cancel.kai`.

Parameter borrow inference reaches little of the compiler (about 1% of its
boxed parameters). The limit is the shape of the code, not the escape rule:
see `docs/borrow-design.md` §What inference reaches.

### Literals are static cells

A String or Real literal is one immortal cell in the program's image, so
evaluating it allocates nothing and counts nothing: the C backend emits it
with `KAI_STR_LIT` / `KAI_REAL_LIT`, and the native backend replaces each
constant `kaix_str_n` / `kaix_real` call by the same cell before the runtime
is linked in (`kai_llvm_static_literals`). A String `const` that repeats its
literal is the same. The cell and its bytes are read-only: nothing mutates a
cell whose count is saturated. Fixture: `examples/perceus/static_literals.kai`.

A list or record made only of literals is built the first time it is reached,
pinned immortal and read from a cell of the program afterwards, as a computed
`const` is (`compiler/kir_lower_static.kai`). Inside a region it is built each
time. Fixture: `examples/perceus/static_aggregates.kai`.

### An interpolated string is one cell

`string_concat_all` over a list literal, which is what `"a#{x}b"` lowers to,
becomes one `KpInterp` (`compiler/kir_lower_interp.kai`): no list is built,
and an `Int`, `Real`, `Bool` or `Char` hole is formatted into the result
instead of into a String of its own. A hole of any other type calls its
`Show` once and copies the result. Fixture:
`examples/perceus/interp_one_alloc.kai`.

`println` and `print` of an interpolated string build none: the parts are
written to stdout under one lock. `Stdout.print`, which a handler can
intercept, still builds the String. Fixture:
`examples/perceus/print_interp_no_alloc.kai`.

### `string.byte_at` allocates nothing

A `Byte` is an immortal cell and so is the `Some` of each one
(`kai_some_byte_cache`), so a byte read that answers `Option[Byte]` allocates
nothing, and so does `char_at` on an ASCII character. `string.chars` and
`string.bytes` still build a list, one cell per element. Fixtures:
`examples/perceus/byte_at_no_alloc.kai`, `char_at_no_alloc.kai`.

### `a ++ b` appends in place when `a` is unshared

`kai_core_string_concat` takes both arguments. When it holds the only
reference to `a`, it writes `b` after it: in the same byte block while there
is room, else in a block twice as large, so a run of appends is linear. A
String anything else holds is copied, as before. Fixture:
`examples/perceus/string_append_in_place.kai`.

### Lazy cells (`Seq`): a write no program can observe

`stdlib/seq.kai` is the one place a pure value is written after it is
built. A `Seq[t]` is a runtime node of its own (`KAI_SEQ`): one slot
holding the thunk that computes the cell's step, then the step, with
the state in the header. `force` reads it:

- **Shared cell (`rc > 1`)**: the thunk runs once and the cell is
  overwritten in place with its step; the thunk is released after the
  write. Every other holder of the cell then reads the step. The write
  replaces a computation by its value, and the thunk is pure, so no
  program can tell the cell from one that held the step all along —
  the same argument as Perceus reuse, which also writes memory a pure
  program still names.
- **Unshared cell (`rc == 1`)**: nobody else can read it, so the cell
  is freed before its thunk runs and nothing is written back.
- **While the thunk runs** the cell is marked; a read that reaches it
  again panics with `sequence depends on itself` instead of recursing.
  An exit past the evaluation (a trap, a cancellation, an abandoned
  `resume`) gives the cell its thunk back through the fiber's unwind
  stack, so a later read evaluates it again.

A `filter` stage is a cell the runtime reads itself: it holds its
source and its predicates where another cell holds a thunk. A stage
whose reader holds its only reference becomes the stage over the rest,
and an unshared step is rewritten in place, so the read allocates
nothing. The filter stages under it that nobody else holds become part
of it, one stage with a list of predicates read in a loop. A stage two
readers hold is evaluated once and keeps its step, like any shared
cell.

A stage reads the stage before it from inside its own read, so a chain
of stages that do not merge nests one activation each. Past the middle
of the running stack, `force` applies the thunk on a fresh stack
segment, the ones a handler's body runs on, and a filter stage reads
its source on one; a trap or a cancellation inside it unwinds that
segment and continues in the frame that read the cell. The half kept
free is the room that unwinding needs.

The rc and the write are plain, not atomic: a cell never leaves the
fiber that made it. The typer rejects a `Seq` in a fiber's result, in
an actor message and in a thunk run on another fiber, as it does a
continuation, and `kai_deep_copy` traps on one at the thread border.
The region border copies the cell with its step.

Measured (mac arm64, `KAI_THREADS=1`, both backends alike unless
noted): the 1,000-prime sieve of `examples/perceus/seq_sieve.kai`
allocates 29,918 cells and frees all but the `SeqEnd` singleton, peak
3,012 live.

A `const` whose type holds a `Seq` is the one constant with storage.
Every other constant is re-evaluated at each read; this one is built
once by each fiber that reads it (`kai_seq_once`, a table on the fiber
keyed by the constant's initialiser) and kept until the fiber ends, so
its reads share one value and it may name itself in its own
initialiser. It retains the prefix it has computed for the fiber's
life, like a CAF. A sequence defined through itself ends in a cycle:
the cell not yet read holds, in its thunk, cells that lead back to it.
When the fiber ends the runtime empties each cell of the constant's
spine before releasing it, which ends every such cycle, so
`examples/perceus/seq_const_fibs.kai` frees everything but the `SeqEnd`
singleton. A constant read while its own initialiser runs panics with
`constant depends on itself`.

What does NOT hold yet:

- **Force depth is the number of stages.** Each stage of a chain is a
  call frame while the innermost cell is read. On the main stack the
  1,000-prime sieve runs; in a spawned fiber (64 KiB stack) it
  overflows once the chain passes 336 filter stages on the C backend
  and 212 on native.
- **The head is boxed and the step is its own node**: a cell, its
  thunk and its `SeqCons` are three allocations per element.

### The lever the rb-tree measurement named, and what is NOT the lever

These counts predate the value-immediate `Int`, which has since landed
(see *Unboxing*). At the time, the gap to Koka was a **constant factor**,
not a chasm, and the instruction counts located it precisely:

- kaikai retires **8.37 G instructions vs Koka's 1.09 G (7.7×)** for a
  bit-identical tree. Allocations are already at parity (6.30 M, an
  RC-traffic lever now exhausted) and reuse-in-place is firing
  (5.6 M → 19.6 M cells). **The gap is neither allocation nor missing
  reuse.**
- It is the boxed↔unboxed `Int` frontier: every key comparison and
  argument pass still routes a small `Int` through a `kai_int` heap
  box, where Koka uses a value-immediate (tagged pointer, register-move
  field read). Phase 3 signature-unboxing does not reach into the
  `RBNode`-with-pointer-children layout. **Value-immediate `Int` was the
  single remaining large lever.**
- Further reuse work is explicitly *not* the lever — the reuse retro
  notes C and Koka pay the same random-descent cache miss, so chasing
  `reuse_freed` does not move the wall.

## What the corpus measures

`tools/rc-leak-gate.sh` runs every `examples/perceus` fixture under the
runtime RC ledger (`KAI_TRACE_RC=1`) and pins its allocation count in
`tools/baselines/rc-leak/`, one column per backend. Before it, the
corpus asserted stdout only, so a leak was invisible: the program printed
the right answer and took the memory with it.

An exact pin cannot tell a leak from state that lives until exit, so the
gate also runs `main` twice in one process (`KAI_TRACE_RC_RUNS=2`):
growth = leaked(2 runs) − leaked(1 run) is what one run of the work
retains. Growth must be 0 except for the known leaks pinned in
`tools/baselines/rc-growth/` (`examples/perceus`) and
`tools/baselines/rc-effects-growth/` (`examples/effects`, held to growth
only). Both directories are ratchets that only shrink.

Reading the numbers: a program that still holds its structure when `main`
returns exits without a final free walk, so whatever is live at exit
counts as leaked. `leaked` at or below `live_peak` is that residue — a
fixture that deliberately keeps a 200k-node spine reports ~200k. The
defect signature is `leaked` well ABOVE `live_peak`: memory accumulated
and was dropped on the floor. On the first full measurement, 97 of 240
fixtures reported `leaked > 0` and none exceeded its `live_peak`.

## What does NOT work today (residual leak sources)

These leak on `kaic2` self-compile but do **not** surface below the
Tier 2 boundary (no demo a user would try in a tutorial hits them).

- **`kai_truthy` non-consuming** — intentional, not a bug. The LLVM
  short-circuit phi returns `lhs` in the early-exit branch, so consuming
  the truthy probe's argument would alias-free a value still referenced
  downstream.
- **`kai_core_*` C helpers that borrow** — `9fe6f6d` flipped 12 of
  them to callee-consume (print/eprint, int/real string conversion,
  array & list ops). The remaining hand-written core helpers in
  `runtime.h` still borrow rather than consume.
- **Stage 0 eager-dup retrofit** — `emit_ident_value` in `stage0/emit.c`
  still emits `kai_internal_dup` on every multi-use / captured /
  unresolved local read. The single-use, non-captured fast path landed
  in two steps (`7ab3d64` fn params, `b3b1e2f` lets + match-arm binds),
  keyed by binding identity so disjoint scopes don't collapse.
  Lambda-body lets are still on the brute-force path — a per-lambda-body
  counter is the follow-up.

Five sources that used to sit here are **closed**. An effect-op
argument now reaches its handler as an owned reference and is released on the
handler side, so nothing an op is called with is orphaned; a param, match-arm
or block `let` binder read at most once per path, each read a move, is
released on entry to the alternatives that skip it, the skipped edge of an
`and`/`or` and a guard's fall-through included, and an arm whose tails are
self-calls releases its binders on its value leaves too; a block-local
whose only read sits in the block's tail gets its exit drop after the tail
value is bound, the one position the block-exit pass cannot reach; the
string-intern table no longer pins data-derived strings (number renders,
paths, dir entries) immortal — interning is for the runtime's own fixed
texts only, so unique-value
interpolation runs with a flat ledger; and a modulo-cons step, like the
tcrec goto, releases what the enclosing match exits it jumps over would
have, after the binder's last read even when that read sits in a raw argument
of the self-call. The first two were
unbounded on spawn-heavy code: each pinned fiber wrapper keeps a 64 KiB stack
mmap alive for the life of the process.

A non-local exit (a handler clause that abandons `resume`, a delivered
cancellation) releases what the frames it jumps over still owned, through
the per-fiber unwind stack (`docs/effects-impl.md`). A mailbox scope frees its
mailbox in its handler's `finally`, so the mailbox is released on those paths too.

Every Perceus decision reads one table of binder reads, keyed by binder
identity (a function's repeated binder names are renamed apart first), so the
rewriter and the payers can no longer disagree on how often a binder is read.

The named architectural debt of early 2026 is **closed**:
`perceus_pass` multi-read let dup (`pcs_rewrite_estr_span`),
match-scrutinee real plug (stages 0/1/2), and `kai_field`/`pat_test`
balance (`kai_field_borrow`) all landed in the perceus-tier-2 lane
(2026-04-29). The #82 leak sweep (PR #123, 2026-05-02) closed the four
leak sources that issue catalogued. Branch-aware dup elimination
(#599 — the `pcs_pass` conservative-dup wall regression) is also
CLOSED.

### Leak bound under a trap

A trap raised from pure code (an out-of-range index, a division by zero, a
`panic`) inside a spawned fiber, or a failed `assert` under `kai test`, is
**leak-free on native and leaks a bounded amount per trap on C**. The trap
leaves through the unwinder, and on the native backend every frame it crosses
has a landing pad that releases what the frame still owned. The C backend has
no pads: each trap leaks what its frames held, a fixed amount per trap. On
either backend, the runtime's own higher-order functions register the list,
closure and accumulator they hold on the unwind stack, which the trap releases
first. `examples/perceus/trap_releases_pending` and
`trap_through_runtime_callback` pin both bounds.

## Tier 1 — *Show HN honest*

**Met.** The R1 atomic flip (v0.2.0) did the Show-HN work: 13 runtime
primitives consume their args linearly, `__perceus_dup`/`__perceus_drop`
wrappers, small-int + char cache. A live demo on unfamiliar code never
reaches the self-compile leak ceiling. Self-compile peak RSS is ~530 MB
post-Phase-3-unboxing (it was 3 GB at flip time). The two correctness
bugs that would embarrass a 5-minute browse — R2 (m8x_2 SIGSEGV,
`3553e9f`) and R3 (interp panic, `235638f`) — are closed. No Perceus
debt surfaces below the Tier 2 boundary.

## Tier 2 — *Production-honest 1.0*

**Met** for emitted user programs. Tier 1 #2 ("runtime-efficient")
holds without footnotes: rb-tree at 2.64× C / 1.17× C RSS / garbage-free
(above), compute at ~1× C. The architectural leak debt is closed; the
residual self-compile leak sources listed above are perf hotspots on the
25 k-line compiler self-compile, not honesty footnotes on user code.

Remaining Tier 2 polish (perf, not honesty):

| Item | Status |
|---|---|
| Remaining `kai_core_*` borrowing helpers | open — audit `runtime.h`, mirror the `9fe6f6d` 12-helper callee-consume pattern |
| Stage 0 eager-dup retrofit (lambda-body lets) | open — per-lambda-body counter to extend the `7ab3d64`/`b3b1e2f` fast path |

## Unboxing — Phases 1–4

| Phase | What it does | Status | Perf vs C |
|---|---|---|---:|
| Phase 1 — small-int + char cache | Cache hits for ints in `[-65536, 65535]` / chars `[0, 127]` reuse pinned slots; no alloc. Range widened from `[-128, 127]` in Phase 1.A (per-entry lazy warm: RSS scales with the working set, not the range). | ✅ landed (`69c6166`); widened 2026-05-29 | 50–100× (hits free, miss boxes) |
| Phase 2 — locals + return values unboxed | `Int`/`Bool`/`Char`/`Real` live in C `int64_t`/`int`/`double` inside fn bodies; boxing only at call boundaries and storage edges. | ✅ landed | 5–10× (call-boundary boxing) |
| Phase 3 — call boundaries unboxed (#383) | Top-level fns with all-primitive concrete signatures emit raw C signatures (`int64_t fib(int64_t)`); recursive sites pass raw scalars. | ✅ landed 2026-05-09 | **~1× C on compute** (fib 1.0×, Euler #4 1.05×) |
| Phase 4 Option A — variant field unboxing (#440) | Each user variant whose declaration spells `Int`/`Real` literally gets a typed payload slot in `slot_mask`; runtime walkers (free, eq, to_string, reuse) branch per-slot; all-pointer cells stay on the legacy hot path. | ✅ landed; superseded by the reuse cascade | folded into the 2.64× C rb-tree result above |
| Tuples returned as components | A function declared to return a pair, triple or quad hands its components to a caller that only takes the result apart: the first as the result, the others in per-thread return slots. No cell is built, in debug and release builds alike. A caller that stores or passes on the result gets the cell, as does a call through a closure. A body that passes on another call's result is compiled twice when it is small, and builds the cell when it is not. A tuple with two or more `Real` components keeps its cell, which holds them raw; one whose result is built into a dying tuple keeps that reuse for callers that hold the cell. Records other than tuples are not covered. | ✅ landed | take-apart allocates nothing |
| `Option` / `Result` in one word | A function declared to return `Option` or `Result` hands its caller one word (`None` is the null word, `Some` and `Ok` are the payload, `Err` is the payload under low tag bits, an immediate payload included), and a value built, matched and dropped inside one body never gets a cell. It boxes where it is stored, captured, passed on or returned through a closure; only an `Err` whose integer payload does not survive a three-bit shift, or is misaligned, keeps a cell. Every build profile calls the word form; without the inliner only values returned by a call are held as words. User sum types are not covered. | ✅ landed | return-and-match allocates nothing |
| Value-immediate `Int` | Small `Int` as a tagged value-immediate (Koka's `n*2+1` encoding) instead of a `kai_int` heap box; dup/drop on it are no-ops, and only `|n| > 2^62` falls back to a heap Int. | ✅ landed | — |
| Phase 4 full unboxing (Tier 3) | Drop specialisation, regions, cross-fiber unboxed messages, type-erased layouts. | ⏳ post-MVP | matches C across the whole alloc mix |

Phases 2 + 3 are contained chunks that do **not** depend on the
multi-threaded scheduler's cross-thread machinery.

## Tier 3 — *Full Perceus* (post-MVP)

The Koka feature set the m5 lane named "future milestone". Listed so it
doesn't accidentally get pulled into a 1.0-scoped lane.

| Item | Status / note |
|---|---|
| **Reuse-in-place** | **v1 landed #118, v1.1 #209 (2026-05-03); production-active since the 2026-06 cascade** (`c44a445`→`e345393`). Runtime helpers `kai_reuse_or_alloc_{cons,record,variant}` + `kai_check_unique`; recogniser + magic-name dispatch in the compiler. Fires 19.6 M cells on rb-tree at HEAD. The "self-compile firing remains 0" note from the v1.1 retro is obsolete — the cascade activated it on the linear-rebuild shape. Record rebuilds pass a kept-binder mask so the alias guard still pays the donor's claim on same-field kept children. Native keeps the fresh path for a nested-pattern arm with a flat rebuild (the move overwrite cannot pay the deconstructed inner cell); the C helper's 1:1 old-slot decref covers that shape, so only native forfeits the reuse there. |
| **Scalar replacement of records** | A record or tuple that never leaves its function is not built: its fields stay in registers, loop variables and landing pads included. A record that replaces one dying next to it is written into that cell when nothing else holds it, so a record updated on every turn of a loop allocates nothing, a nested record updated in the same rebuild included. The rebuild takes over the dying record's reference, so reuse costs no count traffic of its own. Both run in every profile and need no inlining; a function that installs a handler reuses cells but does not scalar-replace. |
| **Raw integer conversions** | `int_to_int32`, `int_to_uint32`, `int_to_uint64`, `int_to_int128`, their inverses and `byte_to_int` are instructions when the operand is already a raw register, so fixed-width arithmetic between them allocates nothing. A boxed operand (a pattern binder, a generic result) still takes the runtime call. |
| **Raw scalars inside a function** | A `Real`, `Int` or fixed-width value boxed only to be copied, converted between `Int` and `Real`, computed on and unboxed again is never boxed, so a tuple or local record of `Real`s costs what one of `Int`s does. A `Real` constructor or record field is written from the raw value. A `Real` read from a variant payload by a pattern is still boxed. |
| **Numbers in generic containers** | A `Real`, or an `Int` beyond 2^62, held by a list costs one box. An `Array[Real]` filled by `array_make` or `array_grow` holds raw doubles, so a read or write where the element is written `Real` boxes nothing (`test-perceus-flat-real-array`). The first read by code generic in the element turns that array back into boxes, once. `Array` of `Int32`, `UInt32`, `UInt64` or a `Char` above 127 holds one box per element. Arithmetic between an element and a raw value unboxes the element and computes on registers. Two elements combined before they meet a raw value (`acc + h * h`) still box the intermediate. |
| **Value-immediate `Int`** | Landed (see *Unboxing* above). |
| **Drop specialisation** | Investigated 2026-05-01 — closed doc-only: end-to-end working (selfhost byte-identical, tier1 green) but −1.7% wall at `-O2`, +5.4% at `-O0`. Phase 2 unboxing already absorbed the addressable overhead. Re-evaluate after the alloc-mix shift from reuse stabilises. Retro: `docs/lane-experience-drop-specialisation.md`. |
| **Opt-in regions** | Arena allocation for parser scratch / lexer state. Power-user feature; only where RC demonstrably costs more than an arena reset. |

## TCO half of Tier 1 #3

Self-tail-calls and mutual tail-call groups (`f → g → f`, generic ones
included) run in constant stack on both backends: `tcrec_rewrite_decls`
turns a self-tail-call into a rebind and a jump back to the function's
entry (a `goto` on C, a loop back-edge on native), and a mutual group is
fused into one function whose members are entry points
(`examples/tco/mutual_*`). A boxed accumulator threaded through the loop
(a `String`, a list) stays boxed across the back-edge on both backends.
The compiler itself is built by a release whose codegen carries the same
rewrite, so its own loops are constant-stack too.

## What this document is NOT

- **Not a calendar.** No cost estimates: gate by soundness +
  verifiable measurement, never by days.
- **Not a list of all Perceus follow-ups** — only those that affect an
  honesty claim. Internal scaffolding lives in the closed `perceus`
  issues (#77, #78, #82→#123, #440, #599).
- **Not an excuse to defer Tier 2** — Tier 2 shipped. The flip's wall
  regression was reversed by Phase 3 unboxing (#383) + the #82 sweep
  (#123) + the 2026-06 reuse cascade + the value-immediate `Int`. What
  remains in Tier 3 is performance toward Koka, not an honesty footnote.

## Pipe chains

A chain of `map` / `filter` / `take` / `drop` stages over a list or an `Int` range, ending
in a fold-shaped consumer or a collected result, allocates only its
result (`test-perceus-pipe-fusion-loops`). Chains with an effect, other
stages (`enumerate`, `zip`), `max` / `min` / `find`
over elements other than `Int`, `string.bytes` and
`lazy` sequences still build their intermediate cells.
`foreach` and `each` walk a range without building a cell
(`test-perceus-range-foreach-cells`). The walk is a runtime
loop: like any kaikai loop it is cancelled at the effect operations of its
body, not between them (`test-perceus-foreach-cancel`).
