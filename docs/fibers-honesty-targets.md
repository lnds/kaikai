# Fibers — honesty targets

Decision pinned 2026-04-29 (post m4c Phase 1 + 2 full landed; PR #22 + #23
merged; v0.11.0). Three tiers of "fibers done", what each one means
concretely, and which items belong in which tier. Cost numbers are
real-day estimates with the runtime-engineering velocity calibration
(~5–10× faster than spec, not the 20–50× ratio that applied to
mechanical lanes).

This is a **scope decision**, not a roadmap: it says *which
followups are required for which honesty claim*. Nothing here
promises a calendar. The §*Residual m8.x items* section below
inventories what is left after the R2 lane closed (`0.4.0`) and the
2026-04-30 Tier 2 retrofit landed.

## Where we are today (2026-05-16)

> **Last verified 2026-05-20.** The R1+R2+R3 reactor wave landed
> 2026-05-15→2026-05-16 (#611, #620, #630); the LLVM
> default-handler trio (Spawn, Cancel, Link/Monitor — #570, #582,
> #587) closed during the bug-bash week 2026-05-14. **R4 reactor
> (signal trap fiber-aware) shipped 2026-05-20 (issue #671)** —
> `Signal.await()` now parks the fiber on the reactor's signal
> self-pipe via an async-signal-safe `sa_handler`; concurrent
> fibers progress while it sits there. The Tier 2 bullets below
> were spot-checked against runtime symbols, fixtures, and closing
> PR numbers — all green.

Tier 1 + Tier 2 closed. The runtime is a BEAM-style cooperative M:N
scheduler: fibers yield at well-defined points and run on a pool of
scheduler threads (`KAI_THREADS`, default the host CPU count capped at
32; `KAI_THREADS=1` runs one). Everything that surfaced in a 30-minute live demo
or in the 1.0-honesty target list is shipped and verifiable.

- R2 cooperative scheduler landed v0.4.0 (`ucontext`, READY/RUNNING/
  PARKED/DONE state machine, intrusive ready queue, blocking
  mailbox with waiter chains, Cancel cooperative at yield points,
  Link runtime registry).
- m8 bug #12 fixed via per-fiber `in_dispatch_node` (commit
  `3553e9f`). Self-delegating handlers no longer SIGSEGV; m8x_2
  yield interleave runs to completion.
- `demos/ping_pong/` produces observable round-robin output —
  the cooperative interleave is publicly verifiable, not just a
  type-system claim.
- Tier 1 quick wins shipped 2026-04-29: fiber-discard deadlock
  (R4) + stack guard pages.
- Tier 2 production-honest set shipped 2026-04-29 — 2026-05-02:
  Monitor + `spawn_actor`, region-brand region walker (Fiber +
  Pid + sum-type-payload + cap-binding nursery), LLVM
  op-dispatch parity, trap-exit semantics, per-op generics
  including ROW generics on spawned thunks (issue #72).
- **R1 reactor shipped 2026-05-15 (issue #611)** — `Spawn.sleep`,
  `File.read_file` / `write_file`, and `Process.wait` park the
  *fiber*, not the OS thread. Wait primitive is `poll()` on two
  self-pipes (SIGCHLD + a 4-worker file pool) plus a sorted timer
  wheel keyed on `CLOCK_MONOTONIC`. 10 concurrent fibers each
  sleeping 100 ms finish in ~100 ms total (`demos/sleep_concurrent`),
  3 concurrent `Process.wait`s on a 200 ms child sleep finish in
  ~200 ms (`demos/process_wait_concurrent`), and 4 file writes
  share the disk in parallel (`demos/file_concurrent`).
- **R3 reactor shipped 2026-05-15 (issue #620)** — `Stdin.read_line`
  and `Stdin.read_bytes` park the *fiber* on a singleton
  `kai_reactor_stdin_waiter` slot. Fd 0 is set to `O_NONBLOCK`
  once per process with an `atexit`-restored cleanup; the
  scheduler's `poll()` set grows a third slot for `STDIN_FILENO`
  whenever a waiter is registered, and POLLIN / POLLHUP / POLLERR
  promote the parked fiber. `demos/stdin_concurrent` shows the
  compute fiber running while the reader is parked on a slow pipe
  (`(echo a; sleep 0.5; echo b) | demo`); the same demo runs
  cleanly under the regression harness with stdin closed because
  the empty-pipe case maps to `None` on the first iteration.
  Multiple concurrent stdin readers panic with a clear diagnostic
  (`stdin: multiple fibers reading concurrently is undefined;
  serialize via an actor`).
- **R2 reactor shipped 2026-05-16 (issue #630)** — `NetTcp.connect`,
  `NetTcp.accept`, `NetTcp.send`, and `NetTcp.recv` park the *fiber*
  on socket read/write readiness. Two intrusive waiter lists
  (`kai_reactor_socket_read_waiters` + `..._write_waiters`) extend
  the existing `poll()` set with every live socket fd. Each fd is
  flipped to `O_NONBLOCK` at creation time; `send` loops internally
  on partial writes; `connect` handles `EINPROGRESS` and checks
  `SO_ERROR` post-wake. `demos/tcp_concurrent` runs three concurrent
  client/server handshakes that pre-R2 would have deadlocked under
  the OS-thread-blocking accept. `Cancel` stays cooperative — a
  fiber parked in a socket op is interrupted at the park boundary,
  not mid-syscall (the mid-syscall redesign with `close(fd)` +
  `pthread_kill` is Orongo territory).
- **R4 reactor shipped 2026-05-20 (issue #671)** — `Signal.await()`
  parks the *fiber* on a singleton `kai_reactor_signal_waiter`
  slot. The implementation replaces the v1 sigwait body with an
  async-signal-safe `sa_handler` that writes `signo` to a self-pipe
  (`kai_reactor_signal_pipe`), drained by the existing `poll()` set
  on the next loop iteration. The signo is parked in the waiter's
  `reactor_wait_status` and the await handler builds the matching
  `Sig` variant on resume (variant construction is not
  async-safe). Two concurrent `Signal.await()` calls panic with a
  clear diagnostic, mirroring the R3 stdin contract. Coverage:
  `examples/effects/m8x_signal_await_parks.kai` (compute fiber
  interleaves with await) and `demos/signal_concurrent`
  (Spawn.cancel reaches the parked fiber). This unblocks
  `lnds/ahu`'s `run_app(root)` spawn+multiplex+cancel pattern and
  the todo-demo (#606) graceful-shutdown story.
- §*Residual m8.x items* below now reduces to two minor
  items, none of which surface as runtime errors today
  (structured auto-join + cancel-on-fail shipped — see that
  section's item 3).

## Tier 1 — *Show HN honest* (~1 day)

The two bugs a curious visitor hits in five minutes:

| Item | Cost | Why |
|---|---:|---|
| ~~**R4 — fiber-discard deadlock**~~ ✅ shipped 2026-04-29 | ~0.5d | First thing anyone tries (`let _ = fiber_spawn(…)`); fixed via scheduler-side fiber RC discipline |
| ~~**Stack guard pages**~~ ✅ shipped 2026-04-29 | ~0.5d | Overflow now hits a `PROT_NONE` page; handler prints `kai: fiber stack overflow at <ptr>` and exits 1 (`m8_fiber_stack_overflow.kai`). Holds on any scheduler thread: each installs its own `sigaltstack`, gated at `KAI_THREADS` 1/4/8/16 |

**Tier 1 closed 2026-04-29.** The two bugs that *would*  show up in a
30-minute live demo on unfamiliar code are both addressed. Everything
else (deferred items above) is debt the visitor would never trigger in
a casual browse.

## Tier 2 — *Production-honest 1.0* (~8–11 days)

The set that lets the project drop the "fibers are inline-eager
syntactic" caveat and claim "Tier 1 #2 (runtime-efficient) holds
without footnotes". Order of attack is mostly independent — they
can be parallelised across short lanes.

| Item | Cost | Why |
|---|---:|---|
| ~~R4 — fiber-discard deadlock~~ ✅ shipped 2026-04-29 | ~0.5d | (carry-over from Tier 1) |
| ~~Stack guard pages~~ ✅ shipped 2026-04-29 | ~0.5d | (carry-over from Tier 1) |
| ~~**Monitor + `spawn_actor`**~~ ✅ shipped 2026-04-30 | ~2–3d | Phase 5.5+ retrofitted; runtime walker mirrors Link + trap-exit, MonitorRef simplified to Pid[Nothing] in v1 |
| **Region-brand full machinery** ⚠ partial 2026-05-02 | ~3–5d | Pid symmetric with Fiber in the shallow check (2026-04-30); sum-type-payload escape closed via `SumInfo` registry + `handle_walk` walker (2026-05-02 commit `c18cd4b`, issue #71 option (a)). Full `TyBranded(Ty, BrandId)` propagation with sibling-nursery brand mismatch is option (b), gated on m7b #4 cap-binding form not yet landing — see §*Residual m8.x items* |
| ~~**LLVM op-dispatch `in_dispatch_node`**~~ ✅ shipped 2026-04-30 | ~0.5–1d | Wave A follow-up; same bug #12 shape but in the LLVM backend — three runtime helpers (`kaix_evidence_lookup_node` / `kaix_in_dispatch_enter` / `kaix_in_dispatch_leave`) keep the KaiFiber struct out of the IR |
| ~~**Trap-exit semantics**~~ ✅ shipped 2026-04-29 | ~1d | `Spawn.set_trap_exit(Bool)` opts current fiber in; DONE → "Normal" / CANCELLED → "Crashed" pushed to mailbox instead of cancel_requested |
| ~~**Per-op generics in Spawn API**~~ ✅ shipped 2026-05-02 | ~0.5d | TYPE generics retrofitted 2026-04-30 on `spawn` / `await` / `select` / `cancel`; ROW generics on the spawned thunk closed in issue #72 — `Spawn.spawn[t, e](f: () -> t / e)` is the canonical entry point, wrappers in `stdlib/spawn.kai` reduced to one-line aliases |
| ~~**Reactor — Phase R1 (file + sleep + process)**~~ ✅ shipped 2026-05-15 | ~1d | Issue #611. Sorted timer wheel + SIGCHLD self-pipe + 4-worker file pool, woken via a single `poll()` on the scheduler thread. `Clock.sleep_ns`, `File.read_file` / `write_file`, `Process.wait` no longer freeze the scheduler; sockets (`NetTcp`) queue for R2 in Orongo |
| ~~**Reactor — Phase R3 (stdin)**~~ ✅ shipped 2026-05-15 | ~0.1d | Issue #620. Singleton `kai_reactor_stdin_waiter` slot reuses the existing `poll()` set; fd 0 is flipped to `O_NONBLOCK` once per process with an `atexit`-restored cleanup. `Stdin.read_line` and `Stdin.read_bytes` park on EAGAIN; multiple concurrent readers panic. |
| ~~**Reactor — Phase R2 (TCP sockets)**~~ ✅ shipped 2026-05-16 | ~0.2d | Issue #630. Per-direction socket waiter lists (`socket_read_waiters` + `socket_write_waiters`) join the existing `poll()` set; every socket fd is `O_NONBLOCK` from creation; `connect` handles `EINPROGRESS` + `SO_ERROR`, `send` loops on partial writes, `accept` / `recv` park on read-readiness. `demos/tcp_concurrent` proves three concurrent handshakes interleave. |
| ~~**Reactor — Phase R4 (Signal trap)**~~ ✅ shipped 2026-05-20 | ~0.3d | Issue #671. Singleton `kai_reactor_signal_waiter` + `kai_reactor_signal_pipe` self-pipe in the existing `poll()` set; an async-signal-safe `sa_handler` writes one signo byte, the drain helper maps it to the `Sig` variant on the waiter path (variant alloc is not async-safe in the handler). Closes `lnds/ahu` `run_app` blocker and the todo-demo graceful shutdown story (#606). Closes the reactor for Hanga Roa. |

After this set, `docs/effects.md`, `docs/structured-concurrency.md`,
`docs/actors.md`, and `docs/fibers-impl.md` claims are all
verifiable by running code, not by reading the typer.

## Tier 3 — *Production-grade real* (post-MVP)

Items that don't belong in 1.0. Listed for completeness so they
don't accidentally get pulled into a 1.0-scoped lane.

| Item | Cost | Why post-MVP |
|---|---:|---|
| **Optimised context switch** | ~5–7d | `ucontext` is deprecated on macOS and ~1–2 µs per switch; production needs asm-level (~50–100 ns) like `boost.context`. v1 numbers are good enough for correctness. |
| ~~**Multi-threaded scheduler**~~ ✅ **shipped, on by default** | — | M:N work-stealing landed (design `docs/mn-scheduler-design.md`): state partition + isolated reactor, then the M:N scheduler, then the reactor serving N schedulers, then the default flip. `KAI_THREADS` unset resolves to the host CPU count (capped at 32); `KAI_THREADS=1` is the escape hatch and stays byte-identical. Cross-thread sends are physically copied so per-fiber RC stays non-atomic — the "requires atomics" concern was resolved by copy-at-the-boundary, not atomics. TSAN, ASAN, macOS M:N determinism and a corpus-wide N>1 determinism gate (native on every PR, both backends nightly) guard it. Measured against Elixir 1.20.2/OTP29 in `benchmarks/mn-throughput/`: ~3.6x serial (3.74x native, 3.72x C — the backends are within 1% of each other since #1354), 10.5x scaling on 16 cores. |
| ~~**Work-stealing fiber-identity hazard**~~ ✅ **closed** | — | A parking fiber's post-resume `kai_active_fiber = current` resolved its thread-local slot address before the swapcontext and reused it after. A fiber parked on one thread and resumed on another (a steal) then stored through the *parking* thread's slot, rotating every thread's active pointer — which truncated the reactor timer wheel (hang) and misrouted effect dispatch (`Actor` unhandled). The `-O0` runtime owner did not neutralise it: on darwin the TLS slot is a `tlv_get_addr` result that `-O0` still spills across the swap. Fixed by writing `kai_active_fiber` from the out-of-line `kai_set_active_fiber`, re-resolved on the resuming thread. Regression fixture `examples/effects/mn_park_resume_steal.kai`, wired into the M:N determinism gate. |
| ~~**Trampoline-tail identity residue**~~ ✅ **closed** | — | The same hazard on the frame the fix above did not cover. `kai_fiber_trampoline`'s frame spans the fiber's whole body, so clang resolves the `kai_active_fiber` slot in the prologue and spills that address onto the fiber's own stack, where it survives every `swapcontext` the body performs. A fiber first dispatched on one thread and finishing on another then handed off through the *dispatching* thread's slot, leaving that thread's active pointer on a fiber it was not running — usually the successor the tail had just dispatched, whose evidence chain is still empty, so the next op there reported `Actor` unhandled. `kai_bootstrap_trampoline` held the same address in a callee-saved register across the whole of user `main`. Both now write through `kai_set_active_fiber`. Regression fixture `examples/effects/mn_trampoline_tail_steal.kai`, looped at `KAI_THREADS=8` inside `test-effects` — which builds the emitted C as a single TU at `-O2`, the path with no `-O0` owner split, and redirects stdout to a file (through a pipe the window closes and the bug is invisible). |
| ~~**Stranded sleeper on the ownerless `-O2` build**~~ ✅ **closed** | — | The read-side of the same hazard, and the last frame the two fixes above did not cover. `kai_nursery_join_child` and the two await sites read a bare `kai_active_fiber` to find themselves; inlined into a caller whose frame spans the join loop, clang resolved the thread-local slot once in the prologue and spilled the address onto the fiber's own stack, reusing it after every `kai_sched_park`. A parent stolen while joining then read the *parking* thread's slot, linked whatever fiber that thread was running onto the child's awaiter chain, and parked itself on no chain at all — nothing could ever wake it, so every worker idled in `kai_worker_loop` and the reactor slept in `kai_reactor_wait` with no output produced. Fixed by routing every park-spanning read through the out-of-line `kai_current_fiber()`, which the write path already used. Guarded by `examples/effects/mn_recv_timeout_wheel.kai` and `examples/effects/mn_fiber_free_race.kai` on the M:N gate's single-TU `-O2` arm. |
| ~~**Scheduler owner pinned at `-O0`**~~ ✅ **closed** | — | The runtime owner compiled at `-O0` so that clang could not keep a thread-local address across a context switch, which left suspend, resume, the mailbox and the segment switch unoptimised. Each scheduler thread's state now lives in one `KaiWorker` read only through `kai_worker_here`, and code that crossed a switch reaches it through the running fiber's `worker`, stamped on every dispatch (the fiber variant of `docs/formal/FiberWorker.tla`). The owner compiles at `-O2`; `tools/tls-hoist-gate.sh --owner` fails when a function of the optimised owner materialises a thread-local and can switch context, hands one to its caller, or reads `kai_worker` outside its accessor, and `bin/kai` refuses a C program object that names `kai_worker`. The gate also found the free drain keeping the thread's free stack across a continuation drop that discontinues a segment; the drain stack is now per fiber. |
| ~~**Cross-generation unpark on the dual-park receive**~~ ✅ **closed** | — | A wake delivered to a LATER park of the same fiber. The reactor drains splice fibers off the wheel under `kai_reactor_mu` but unpark them after releasing it; in that gap a message send can wake the fiber off the recv chain, run it, and re-park it — the reactor's batched unpark then flips the NEW park READY. `receive_timeout` read that resume as its deadline firing: it returned a premature `None` while still linked into the wheel, and its next park re-inserted the same node, corrupting the wheel's list and the parked accounting until a sleeper stranded. The same stale-wake shape existed via `wake_pending` permits consumed at a later park, and `kai_sched_remote_unpark` could classify the target under a stale home slot's lock. Closed by making every park site treat a resume as a hint, not a proof: reactor drains stamp `reactor_fired` when they splice, sites re-check their own predicate (deadline elapsed, message present, child terminal) and re-park on a spurious resume, `kai_sched_park` detaches any reactor link left behind by a non-reactor wake, park commits consume pending wake permits on both the slot and reactor branches, and `remote_unpark` locks the target's current home slot via the retry loop and never writes permits into terminal fibers. Guarded by `examples/effects/mn_recv_timeout_deadline_race.kai` (deadline set equal to the producer's pacing so both wake sources collide on nearly every receive) on the M:N determinism gate. |
| ~~**Lost wake-up on the dual-park receive**~~ ✅ **closed** | — | `receive_timeout` found its mailbox empty under one acquisition of the mailbox lock and linked itself onto the recv-waiter chain under a second. A send from another scheduler thread that landed between the two enqueued its message, found no waiter to wake, and left; the receiver then parked with the message already queued, and only its deadline ended the wait — a `None` after the full timeout with the reply in the mailbox. A ping-pong that parks on every round lost on the order of a thousand waits per million at `KAI_THREADS=4`; `KAI_THREADS=1` never did. Closed by taking the message or linking the waiter under the same acquisition, the discipline plain `receive`, the blocked-sender path, `await`, `select` and the nursery join already followed. Guarded by `examples/effects/mn_recv_timeout_no_lost_wakeup.kai` (every wait carries a deadline no honest reply can miss, so a wait that runs out is a lost wake-up) on the M:N determinism, corpus and TSAN gates. |
| ~~**Deadlock-detector false positive in the dispatch window**~~ ✅ **closed** | — | `kai_worker_loop` dequeued a fiber and only then left the idle pool, so a worker preempted between the dequeue and the `kai_sched_idle_count` decrement held a fiber that was invisible to the global-quiescence check: off every deque, not RUNNING, its worker still counted idle. With everything else asleep the check observed "all workers idle, deques empty, fibers parked", declared a terminal wedge, and killed a healthy process — the same `all workers idle with fibers parked` report a true strand produces, indistinguishable in CI. Closed by leaving the idle pool BEFORE searching for work, so a worker is non-idle from before it can acquire a fiber until the dispatch completes and the quiescence argument is airtight again. |
| ~~**Idle workers polled instead of blocking**~~ ✅ **closed** | — | An idle worker retried its deque search on a 200 µs `nanosleep`, so an M:N program burned CPU whenever it had fewer runnable fibers than workers: one that only sleeps used ~40% of a core at the default `N`. Idle workers now spin for a bounded spell, then park on a per-slot condvar; a producer wakes the slot owner or a parked peer with a permit unless a spinning worker will pick the fiber up. A worker announces itself parked before its final recheck of every deque, so no wakeup is lost; the deadlock check runs as a worker parks and as the reactor goes quiescent. Gate `test-mn-idle-cpu` (fixture `examples/effects/mn_idle_sleep_cpu.kai`) bounds the process CPU of an all-sleeping run. |
| ~~**Fiber switches invisible to ThreadSanitizer**~~ ✅ **closed** | — | Not a scheduler defect, but it made the M:N merge gate report on a runtime it could not follow. TSAN keys its shadow stack and sync clocks to the OS thread; a `swapcontext` is invisible to it, so a fiber pushed frame records on the thread that started it and popped them on the thread that resumed it. The imbalance is a random walk, and one bad walk ran a shadow stack off its mapping — a store fault inside the sanitizer that the process then spun on at 100% CPU with no race report and no crash, presenting as an intermittent deadlock (~1 run in 75 at `KAI_THREADS=4`, never without a sanitizer in 700 runs). Fixed by annotating every fiber switch with the TSAN fiber API. Two details are load-bearing and cost a round each to find: the switch is a macro, because a helper function changing fiber identity in its middle pushes its own entry record on the outgoing fiber and pops it from the incoming one, leaking one per switch; and each thread's root handle is captured eagerly at the top of its scheduler loop, because `__tsan_get_current_fiber()` called from inside a fiber aliases the root onto that fiber's state. The annotations compile away outside a TSAN build. Regression fixture `examples/effects/mn_deep_stack_migration.kai` — yield points deep in a non-tail call chain, so each steal migrates a tall stack of live frames — fails 40/40 unannotated at N=4 and is clean at N=1; on both the TSAN gate and the determinism gate. |
| ~~**`main` migrated off the process main thread**~~ ✅ **closed** | — | The default flip to the parallel scheduler put the entry fiber on thread 0's deque as an ordinary stealable fiber, so a worker picked it up and user `main` ran on a worker thread. A thread-affine C library traps rather than degrades when called from there: AppKit checks its caller and executes a bare `brk` inside `NSUpdateCycleInitialize`, so on macOS **every** GLFW/raylib/SDL program — the whole GUI/game class — compiled clean and died at window creation with SIGTRAP and no kaikai-level diagnostic. `KAI_THREADS=1` was the only workaround, which cost the user the entire parallel scheduler. Closed by pinning the entry fiber to thread 0 (the OS thread the process entered on) — the shape Go exposes as `runtime.LockOSThread` — enforced at the two points that can move a fiber: the thief skips a pinned head, and `kai_sched_enqueue` routes a pinned fiber to slot 0 no matter which thread the enqueue runs on. Only the entry fiber is pinned; everything it spawns migrates as before, so the load balance the lane bought is intact. Regression fixture `examples/ffi/main_thread_affinity.kai` asserts the property directly through a `pthread_main_np`/`gettid` shim (no GUI dependency in CI) and sweeps `KAI_THREADS` 1/2/4/8 on both backends — N=1 always passed, so a default-only fixture would have gone green on the broken runtime. |
| ~~**A waiting `main` starved by a child on its thread**~~ ✅ **closed** | — | `main` runs only on thread 0, and a child it spawned could be taken by that same thread once `main` parked on the reactor: a child that never yields then held the thread past the timer, so a `sleep` followed by `cancel` ran only after the child finished. While `main` waits on the reactor, thread 0 now leaves queued work to a worker that is running no fiber. When every other worker is busy with fibers that do not yield (and at `KAI_THREADS=1`) `main` still waits for one of them: scheduling is cooperative. Fixture `examples/scheduler/cancel_while_main_sleeps.kai`. |
| ~~**Root nursery did not join**~~ ✅ **closed** | — | `main` ran with no scope, so a fiber it spawned outside any `nursery` was dropped when `main` returned at `KAI_THREADS=1` and survived only by scheduling luck at N>1. `main` now runs inside an implicit root scope that joins its `Spawn.spawn` children at every thread count. Faults stay contained as before: a child that traps or raises `Cancel` unrequested neither cancels its siblings nor fails `main`. Actors are not children of the root (one parked in `receive` never ends). Fixtures `examples/effects/root_nursery_join_1.kai`, `root_nursery_join_default.kai`, `root_child_trap_contained_1.kai`, `root_child_trap_contained_default.kai`. |
| ~~**Finished children held until the nursery ended**~~ ✅ **closed** | — | Only the implicit scopes dropped terminated children, so a `nursery` that spawns for as long as it runs kept every child's stack and struct. Every scope now drops them as its list grows, keeping the newest failed child of an explicit one for the join to find; an eager sibling walk takes the same lock as the dropping. Guarded by `examples/runtime/nursery_reaps_finished_children.kai` (`make test-root-reaps-children`). |
| ~~**Worker pool started eagerly**~~ ✅ **closed** | — | A `Clock + Stdout` program started the whole pool. Workers 1..N-1 now start on the first `Spawn.spawn`, `spawn_actor` or foreign-thread export (all three go through `kai_spawn_fiber_stamped`), and the reactor thread on the first fiber parked on the reactor; a program that does neither runs on thread 0 alone. Unstarted workers are counted idle, so the all-idle flush and the deadlock check still compare against N. Fixture `examples/effects/lazy_pool_sleep_then_spawn.kai`. |
| **Profiling + observability** | ~1w | Fiber lifetime traces, mailbox contention, richer deadlock detection. Tooling, not correctness. |

The old guidance to "not design against a multi-threaded scheduler"
is retired: the scheduler exists. What stays pinned is its invariant —
no shared mutation crosses a thread boundary; the copy at the crossing
is what keeps object RC atomic-free.

## Residual m8.x items

After the R2 lane closed (`0.4.0`), the 2026-04-30 Tier 2 retrofit
landed, and issue #72 closed on 2026-05-02, one typer-side item from
the original m8.x scope remains open. It is independent of the
runtime and tracked by a GitHub issue. It does not block the
disclaimer sweep that closes issue #59 — it was always scoped as a
separate lane.

### 1. Full `TyBranded` region brand (issue #71)

**Option (a) closed 2026-05-02 (commit `c18cd4b`).** The walker now descends into
user-defined sum-type constructor payloads via a `[SumInfo]`
registry collected during `infer_program` and threaded through
`infer_all_loop` → `infer_decl` → `check_no_fiber_escape`. The
`handle_walk` predicate substitutes the sum's tparams
into each variant's payload TypeExpr and recurses, with a
`visited` set guarding recursive sums (`type Tree[t] = Leaf(t) |
Node(Tree[t], Tree[t])`). When the breach goes through a sum
payload the diagnostic adds a note citing the constructor +
sum type. Coverage: `examples/effects/m8x_7_fiber_in_sum.kai`,
`m8x_7_pid_in_sum.kai`, `m8x_7_recursive_sum_no_breach.kai`. The
pre-existing `m8x_6_*` fixtures continue to fire via the
`HBDirect` path (no behavioural regression for direct/parametric
breaches).

**Option (b) closed 2026-05-02 (PR pending merge).** Both halves
of issue #71 are now closed:

- **Cap-binding nursery surface (m7b #4 prerequisite).** A
  pre-typecheck rewrite turns
  `nursery { n -> ... n.spawn(task) ... n.await(f) ... }` into
  the runtime-equivalent `nursery { ... Spawn.spawn(task) ...
  Spawn.await(f) ... }` the typer already accepts: the lambda's
  `n` parameter is stripped and every `n.<spawn|await|select|
  cancel|yield|set_trap_exit>(...)` inside the body
  is rewritten to the corresponding `Spawn.<op>` call. Each
  rewritten site is tagged with a fresh BrandId and recorded
  in a registry the brand-mismatch checker reads. Coverage:
  `examples/effects/m8x_8_nursery_cap.kai` (positive),
  `m8_5_nursery_join.kai` (migrated to the cap-binding form).

- **Brand-mismatch detection at consume sites.** A walker over
  the post-rewrite AST tracks brand attribution of bindings
  (binding name → brand id) and, at each rewritten
  `Spawn.await(arg)` / `Spawn.cancel(arg)` /
  `Spawn.select(args)`, cross-checks the arg's brand against
  the call's own brand. A mismatch (sibling-nursery breach) is
  rejected with a diagnostic that names both brand ids and
  their allocation sites (`nursery { n -> ... }` file:line:col)
  so the user can trace the breach. Coverage:
  `examples/effects/m8x_8_sibling_nursery_mismatch.kai`
  (negative — direct cross-nursery use),
  `m8x_8_brand_propagation_let_chain.kai` (negative —
  three-step let-chain propagates the brand). The
  `--dump-brands` flag (with `m8x_8_brand_dump.brands.expected`
  golden) lets fixtures pin the registry deterministically.

- **Brand propagation through helper calls.** Each top-level fn
  is summarised as *brand-transparent at parameter `i`* when its
  body is syntactically that parameter (`fn id[t](x: t) : t = x`,
  including a block body whose tail is the parameter and whose
  statements do not rebind it), and *opaque* otherwise. The
  mismatch checker follows a brand across a transparent call, so
  `let g = id(f)` keeps `f`'s brand and the sibling-nursery
  breach at `n2.await(g)` is still rejected. Coverage:
  `examples/effects/m8x_8_brand_through_generic.kai` (negative —
  breach survives the round-trip),
  `m8x_8_brand_generic_roundtrip_ok.kai` (positive — a
  same-nursery round-trip is not a false mismatch).

- **Brand-tracking loss is announced, not silent.** When a value
  with a known brand flows into a call whose result the checker
  cannot attribute (an opaque callee), a `warning:` names the
  fiber's originating nursery and states that sibling-nursery
  misuse of the result is not detected. Coverage:
  `examples/effects/m8x_8_brand_opaque_helper_warns.kai`.

**Implementation note — why brands are not in `Ty`.** The
original brief prescribed `TyBranded(Ty, BrandId)` woven into
the unifier. That design does not hold up, for reasons of
soundness rather than size:

- A brand is a *scope-instance* property, not a type property.
  A constant `BrandId` inside `Ty` has no way to unify: given
  `fn pick[t](a: t, b: t) : t` applied to two different brands,
  the unifier must either reject a legal program, or join to
  "unbranded" — which silently launders the brand and detects
  nothing. Doing it soundly requires brands to be a fourth
  quantified sort with their own unification (alongside tyvars,
  rowvars and unitvars), i.e. brand polymorphism.
- Even with that, escape ("brand outlives its scope") is not a
  unification property. It needs a skolem escape check in the
  style of `runST`, which is rank-2 and therefore not inferable
  under the Tier-1 "HM + effect rows, decidable" constraint.
- A brand inside `Ty` would also enter `mangle_ty`, the
  monomorphisation key, splitting one function into per-brand
  symbols for a distinction that does not exist at runtime.

So brands stay a pre-typer side-table, and propagation is
carried by the transparency summaries above. What remains
uncovered — a fiber stored in a record, list or closure, or
crossing a module — is uncovered by design, and now warns
instead of failing silently. Closing it is a language-design
question (mandatory annotation on `nursery`?), not a
type-representation refactor. Documented in
`docs/structured-concurrency.md` §*Type system* and
§*Debugging brand inference*.

### 2. Other minor items left behind by the R2 lane

- Failure-at-nursery-level recovery. A child that fails through a
  user-declared abort effect (rather than `Cancel`) is not yet caught
  and re-raised by the scope — that needs the nursery to reshape the
  body's inferred row, which is its own type-design lane.

That is a note for future agents — it does not surface to user code as
a runtime error today, and it does not block the issue #59 close.

Two items lived here and are now shipped. User-installed
`with Cancel { raise(_) -> cleanup }` handlers DO run on a
runtime-triggered cancel. `kai_check_cancel_yield_point` walks the
target fiber's evidence stack for the innermost live Cancel frame and
dispatches through its clause exactly as a synchronous `Cancel.raise()`
would; the `cancel_pad` longjmp is the fallback taken only when no user
handler is in scope. This entry claimed the opposite well after the fix
landed — see §*Cancel-handler dispatch on remote cancel* below.
`Spawn.select` likewise races now: it parks on every candidate, returns
the first to terminate, and cancel-requests the losers (issue #1539).

### 3. Structured auto-join + cancel-on-fail in `nursery` (shipped)

`nursery` is no longer a typed pass-through. It opens a runtime scope
(`Spawn.scope_enter`); children spawned inside register on it, and at
the closing brace `Spawn.scope_exit` joins every child FIFO before the
nursery returns — no explicit `await` required. If a child terminates
CANCELLED without anyone requesting its cancellation (it raised
`Cancel` on its own), the surviving siblings are cancelled and the
failure re-raises out of the scope. That re-raise takes the same path
as a direct `Cancel.raise()`: `Spawn.scope_exit` walks the running
fiber's evidence stack for a user Cancel frame and dispatches its
clause, so a `with Cancel` enclosing the nursery is reachable at any
nesting level. The terminal paths — the fiber's cancel pad, and the
`no survivors` banner plus non-zero exit at the program root, which has
no pad — are the fallback when no user frame is in scope.
A child cancelled on request (`n.cancel`, or the cancel-on-fail walk
itself) terminates CANCELLED with `cancel_requested` set and is an
expected, non-propagating outcome. The scope state is a per-fiber
stack of `KaiNursery` so nested nurseries compose. Coverage:
`examples/effects/m8x_9_nursery_autojoin.kai` (auto-join order),
`m8x_10_nursery_cancel_on_fail.kai` (sibling cancel + banner fallback),
`issue_1970_nursery_reraise_handler_root.kai` and
`issue_1970_nursery_reraise_handler_nested.kai` (the handler reached in
the root fiber and one fiber down).

A cancel aimed at a fiber parked in a nursery join or in `n.await` wakes
it. A join cancels the scope's children and keeps waiting until they have
all terminated, then re-raises like a failed child; an await leaves the
child's awaiter chain and unwinds. A fiber that unwinds by cancel with
scopes still open (a cancel inside the nursery body) cancels and joins
their children before it terminates, so none outlives it. Coverage:
`examples/effects/cancel_interrupts_join.kai`. A cancel delivered inside
`receive_timeout` leaves the waiter chain and the wheel before it
unwinds (`examples/effects/cancel_in_receive_timeout.kai`).

A wait on a socket or a file op gives back what it held when a cancel
unwinds it: buffers, a connecting socket, the op's arguments. A file op a
pool worker has already started runs to its end on data of its own, and its
result is dropped; one still queued is not started. Coverage:
`examples/runtime_edges/cancel_net_op.kai`, `cancel_file_op.kai`.

An await of a fiber that ended without a value raises `Cancel` instead of
returning a unit typed as the value. Coverage:
`examples/runtime_edges/await_without_value.kai`.

When `main` returns, the root scope joins its `Spawn.spawn` children, then
cancels the actors still alive (a server parked in `receive` included) and
joins them, so no fiber outlives `main` and actor cleanup runs. Every spawned
fiber's body is an implicit scope for its plain children: they are joined when
the body ends, and a cancel aimed at the fiber reaches them, so no plain fiber
is orphaned. Actors spawned outside a `nursery` stay with the root scope. A fiber unwinding by cancel ends its
children before any of its handlers' `finally` clauses run. Coverage:
`examples/effects/fiber_body_joins_plain_child.kai`,
`fiber_body_cancels_blocked_child.kai`, `fiber_spawns_server_actor.kai`,
`examples/effects/actor_cancelled_at_main_return.kai`,
`actor_server_parked_at_main_return.kai` and their `_n1` variants.

### 4. Cancel-handler dispatch on remote cancel (shipped)

A user `with Cancel { raise(_) -> cleanup }` installed in a fiber runs
when a sibling calls `Spawn.cancel` on it — the same clause the
synchronous `Cancel.raise()` path runs. `kai_cancel_dispatch_user_handler`
walks the target's evidence stack for the innermost frame carrying a
live `handle_jmp`, dispatches the clause, then longjmps to that
handle's landing pad; it reports no handler rather than unwinding, so
each caller picks its own fallback. Both runtime-initiated cancels go
through it: the yield-point hook `kai_check_cancel_yield_point` (a
remote `Spawn.cancel`) and `Spawn.scope_exit` (a nursery's re-raise
after a child crash). The trampoline `cancel_pad` is the fallback for a
target with no user Cancel frame in scope. This makes wrapping a fiber
body — or a whole nursery — in a Cancel handle the working pattern for
graceful shutdown, as `kai info fibers` §*Cancellation* describes.

Measured identically on both backends at `KAI_THREADS=1` and above —
the dispatch is in the shared runtime, not in either emitter. Coverage:
`examples/effects/issue_682_cancel_sibling_handler.kai` (flat handler),
`issue_1533_remote_cancel_runs_handler.kai` (innermost-first with
nested handles, plus the no-handler pad fallback in the same program),
and the `issue_1970_*` set (the nursery re-raise against a direct raise
and a scheduler-delivered cancel).

The one documented bypass is trap-exit: a fiber linked to a peer with
`Spawn.set_trap_exit(true)` unwinds straight to the pad, crossing every
`with Cancel` in the chain, so the supervisor observes the termination
through its mailbox. That is deliberate — OTP-style layered supervision
would not compose otherwise — and is specified in `docs/actors.md`
§*Trap-exit semantics* (issue #103).

### 5. Cancel reaches a fiber parked on its mailbox (shipped)

A fiber parked in `Actor.receive()` on an empty mailbox is woken by a
cancel, the way a fiber parked on the reactor is. No message may ever
arrive, so the flag alone would leave it parked and the program would
end as a deadlock. The parked fiber marks itself as waiting on a
mailbox; the canceller reads the mark after setting the flag and
unparks it; the fiber takes itself off the mailbox's waiter chain and
unwinds, running each `finally` and `with Cancel` on the way. All three
requests go through it: `Spawn.cancel`, a nursery's cancel-on-fail
walk, and the loser cancel of `Spawn.select`.

Measured identically on both backends at `KAI_THREADS=1` and above.
Coverage: `examples/effects/cancel_wakes_mailbox_receive.kai`.

Two parks are still not woken by a cancel; the flag is observed when
the park ends on its own:

- a sender parked on a full `BlockSender` mailbox, which resumes when
  the receiver frees a slot or its mailbox closes;
- a fiber parked in `Spawn.await` or in a nursery join, which resumes
  when the fiber it waits for terminates.

## What this document is NOT

- Not a calendar. Cost estimates assume nothing else competes for
  attention; in practice runtime engineering frequently REOPEN-s
  on first try (m12.8 precedent), add 1–2d per lane.
- Not a complete inventory of every m8.x deferred item — only the
  ones that affect honesty claims and the typer-side residuals
  that survived after the runtime lane closed (see §*Residual
  m8.x items*). Spec-compliance items that don't surface to user
  code (e.g. internal RC bookkeeping in the scheduler queue) are
  not tracked here.
- Not an excuse to defer Tier 1. Show HN honesty is one day of
  work; not paying it means the next external reader gets a bad
  impression on minute 5.
