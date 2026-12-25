# com: demos

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `demos/9d9l/huffman/main.kai`

### 34-35  net 1, risk low, false-comment
- **Claim** (P274-20, C4-false-comment, 34-35): Says kaikai has no anonymous tuples.
  - Evidence: demos/mini_ledger/main.kai line 54 uses the tuple expression (from2, to2).
  - Defence: Tuples exist (mini_ledger returns (from2, to2)). Only the note that a record keeps call sites readable is worth keeping.
- **Second judge** (remove, net 1, risk low): Tuples exist (syntax-sugars section 6); only the readability reason for the record remains.

## `demos/9d9l/vectores/main.kai`

### 20-22  net 1, risk low, false-comment
- **Claim** (P274-21, C4-false-comment, 20-22): Says there is no Env.args() yet.
  - Evidence: demos/9d9l/huffman/main.kai line 214 and weather/main.kai line 168 call args.argv().
  - Defence: args.argv() exists and is used by huffman and weather. The note on reading a fixed hermetic input path stays, though the path is relative to demos/9d9l, not to the demo folder.
- **Second judge** (remove, net 1, risk low): args.argv exists; keep only that input is read from a file for a hermetic fixture.

## `demos/9d9l/weather/main.kai`

### 109-123  net 5, risk low, history-comment
- **Claim** (P274-25, C2-history, 109-123): Reactor phase names and lane-scoping narration. The header at lines 14-16 also carries an issue number and date.
  - Evidence: 'for a parser-cost-sensitive lane the right fix is...' is planning context. The durable facts are the brand-scoped cap and the KAI_FIBER_STACK_SIZE requirement.
  - Defence: Phase names and lane planning are narration. The brand-scoped cap trap and the KAI_FIBER_STACK_SIZE requirement are invariants and stay (default 64 KiB confirmed at stage0/runtime.h:9884).
- **Second judge** (remove, net 5, risk low): Drop reactor phase and lane narration; keep the nursery-brand rule and the KAI_FIBER_STACK_SIZE trap.

## `demos/Makefile`

### 14-15  net 1, risk low, false-comment
- **Claim** (P274-12, C4-false-comment, 14-15): Says bin/kai wraps kaic1 with no effects in types, and lists --prelude among the stage 2 features.
  - Evidence: The kai driver is tools/kai/*.kai and builds with kaic2. The same file at line 25 and demos/9d9l/Makefile line 7 say core is auto-loaded and --prelude is retired. benchmarks/ run effectful programs through bin/kai.
  - Defence: Line 15's claim that bin/kai wraps kaic1 is false (installed kai reports stage 2; no bin/kai is tracked in the clone root listing I tried). --prelude is retired. 'Uses kaic2 directly' is true and stays.
- **Second judge** (remove, net 1, risk low): The bin/kai-wraps-kaic1 sentence is stale; keep that demos use kaic2 directly.

### 18-24  net 7, risk low, history-comment
- **Claim** (P274-13, C2-history, 18-24): Prelude-chain history: the retired cmp-shadowing note, m12.8 and Hanga Roa narration.
  - Evidence: 'The earlier note about `cmp` shadowing is retired with the m12.8 scope-aware rename pass'. Only the fact that core is auto-loaded and random needs an import is current.
  - Defence: Retired prelude chain and cmp-shadowing history that nothing depends on. Lines 25-27 (core is auto-loaded, random needs an import) are current and stay.
- **Second judge** (remove, net 7, risk low): Retired prelude-chain history; lines 25-27 already state what loads automatically.

### 122-131  net 6, risk low, history-comment
- **Claim** (P274-14, C2-history, 122-131): The no-regression header carries milestone and reviewer narration ('m12.8.x post-Core REOPEN — Eric level 3') and runs long.
  - Evidence: The durable facts are that baseline.txt holds the minimum OK+PASS count and is edited by hand.
  - Defence: Milestone and reviewer narration. The durable facts (baseline is the minimum OK+PASS count, edited by hand only when a demo legitimately drops) fit in about 4 lines.
- **Second judge** (remove, net 6, risk low): Keep the baseline rule (hand-edit to acknowledge a regression); drop milestone and reviewer labels.

## `demos/concurrent/main.kai`

### 23-29  net 7, risk low, history-comment
- **Claim** (P274-28, C4-false-comment, 23-29): Says the nursery cancel-on-fail semantics are still typed pass-through, and cites a project_stage0_bugs.md that does not exist. The rest is version narration.
  - Evidence: docs/fibers-honesty-targets.md line 308 says `nursery` is no longer a typed pass-through. No project_stage0_bugs.md exists at the root or in docs/.
  - Defence: nursery cancel-on-fail shipped (fibers-honesty-targets.md line 308), and project_stage0_bugs.md does not exist. Ran a copy with the match inlined in the nursery body and it works, so the workaround note is obsolete. Lines 18-22 on cooperative scheduling stay.
- **Second judge** (remove, net 7, risk low): Version narration, a claimed pending gap and a reference to a missing file; keep the pattern description and the ping_pong pointer if wanted.

## `demos/factorials/main.kai`

### 1-7  net 3, risk low, false-comment
- **Claim** (P274-29, C4-false-comment, 1-7): Cites stage2/compiler.kai and milestone ids for the contract desugar.
  - Evidence: stage2/compiler.kai does not exist; the compiler lives in stage2/compiler/*.kai. The m12.6.x labels are plan ids.
  - Defence: stage2/compiler.kai does not exist and the m12.6 labels are plan ids. That the contracts remain runtime asserts is durable and stays.
- **Second judge** (remove, net 3, risk low): stage2/compiler.kai is stale and milestone ids are noise; keep requires/ensures behaviour and that they remain runtime checks.

## `demos/file_concurrent/main.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P274-31, C2-history, 1-7): Issue and phase labels, plus a before-R1 comparison.
  - Evidence: 'issue #611 Phase R1 reactor proof ... before R1 the second write would have started only after the first'.
  - Defence: Issue, phase and before-R1 narration. What the demo proves (writes run on pool workers without blocking the scheduler) stays.
- **Second judge** (remove, net 2, risk low): Drop issue, phase and before-R1 text; keep the pool offload and the /tmp files note.

## `demos/log_stats/main.kai`

### 19-20  net 1, risk low, history-comment
- **Claim** (P274-37, C2-history, 19-20): Points readers to a lane-experience document.
  - Evidence: 'Both points are detailed in docs/lane-experience-stream-dogfood.md.' The constraint itself is already stated.
  - Defence: The pointer to a lane-experience doc (the file exists) is work context. The handler-order constraint is already stated in full on the preceding lines.
- **Second judge** (remove, net 1, risk low): Lane-report pointer; the handler-ordering trap stays.

## `demos/mini_ledger/main.kai`

### 6-8  net 3, risk low, history-comment
- **Claim** (P274-36, C2-history, 6-8): Narrates a prior version of the demo by issue number.
  - Evidence: 'Issue #465: the prior version used `{ acc with field = v }`'. Line 2 also cites #326.
  - Defence: Narrates a prior version by issue number. The record spread form is shown by the code itself; line 2 also cites an issue.
- **Second judge** (remove, net 3, risk low): Narrates a prior version of the demo; the record-update syntax is visible in the code.

## `demos/net_tcp_localhost/main.kai`

### 9-13  net 4, risk low, false-comment
- **Claim** (P274-17, C4-false-comment, 9-13): Claims socket reads and writes block the OS thread because no readiness reactor is wired in.
  - Evidence: docs/fibers-honesty-targets.md line 140 records Reactor Phase R2 (TCP sockets) as shipped: recv and accept park the fiber. demos/9d9l/weather says the same.
  - Defence: fibers-honesty-targets.md records Reactor Phase R2 as shipped, with recv and accept parking the fiber. The single-fiber sequencing rationale on lines 6-8 stays.
- **Second judge** (remove, net 4, risk low): The reactor parks fibers on socket reads. Lines 6-8 on why one fiber works stay.

### 26-29  net 2, risk low, false-comment
- **Claim** (P274-18, C4-false-comment, 26-29): Says kaikai has no first-class Byte type yet.
  - Evidence: Byte exists: stdlib/net/tcp.kai declares send_bytes(c, data: Array[Byte]), and demos/9d9l/huffman uses Byte.
  - Defence: 'No first-class Byte type' is false (stdlib/net/tcp.kai has Array[Byte] ops). The fact that values are 0-255 with higher bits truncated is durable and stays.
- **Second judge** (remove, net 2, risk low): Byte exists; keep that send/recv here use [Int] in 0..255 with higher bits truncated.

## `demos/net_udp_localhost/main.kai`

### 18-23  net 2, risk low, false-comment
- **Claim** (P274-19, C4-false-comment, 18-23): Says kaikai has no first-class Byte type and no tuples.
  - Evidence: Byte is used in demos/9d9l/huffman/main.kai. demos/mini_ledger/main.kai line 54 returns the tuple (from2, to2) as Pair.
  - Defence: 'No Byte' and 'no tuples' are false. The byte range, truncation and the Pair fst/snd return shape of recv are still true and stay.
- **Second judge** (remove, net 2, risk low): Byte and tuples exist; keep the [Int] range/truncation note and that recv returns a Pair with the source address.

## `demos/ping_pong/main.kai`

### 17-27  net 1, risk low, history-comment
- **Claim** (P274-35, C2-history, 17-27): Plan labels 'm8.x Phase 4' and 'R4' with change narration.
  - Evidence: 'the discard path closed by R4 (scheduler-side fiber RC discipline)'.
  - Defence: Only the 'm8.x Phase 4' and 'R4' labels are history. Why receive parking shows round-robin, and why one spawn is deliberately discarded, are intent the code does not show.
- **Second judge** (remove, net 1, risk low): Drop m8.x/R4 labels; keep what the demo exercises and the discard path.

## `demos/poker/main.kai`

### 3-9  net 6, risk low, false-comment
- **Claim** (P274-39, C4-false-comment, 3-9): Says derive(Ord) for sum types is not in Core, and that the Random effect has not landed.
  - Evidence: examples/protocols/derive_ord_sum_basic.kai uses #[derive(Ord)] on a sum type. demos/poker_dealer and demos/blackjack call shuffle from random.
  - Defence: Ran derive(Ord) on a sum with payload variants and it orders correctly. Random has landed and blackjack and poker_dealer use it. The port link on lines 1-2 stays.
- **Claim** (X-comments-history-57, C4-false-comment, 7-9): 'Random effect has not landed; blackjack flags it as todo!'
  - Evidence: blackjack and poker_dealer use Random; no todo! in blackjack
  - Defence: demos/blackjack uses the Random effect, so both claims are false.
- **Second judge** (remove, net 6, risk low): derive(Ord) covers sum types and Random exists; keep the port and source URL.

## `demos/poker_dealer/main.kai`

### 4-6  net 1, risk low, false-comment
- **Claim** (P274-42, C4-false-comment, 4-6): Says the two demos can share types once kaikai has multi-file imports.
  - Evidence: Multi-file imports exist: benchmarks/ghc/rbtree.kai does `import rb_tree`.
  - Defence: Multi-file imports exist (benchmarks/ghc/rbtree.kai imports rb_tree). The note that the classifier is duplicated from demos/poker can stay.
- **Second judge** (remove, net 1, risk low): Multi-file imports exist; keep that the classifier is duplicated from demos/poker.

## `demos/process_wait_concurrent/main.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P274-32, C2-history, 1-7): Issue and phase labels, plus pre-R1 behaviour narration.
  - Evidence: 'issue #611 Phase R1 ... pre-R1 the waits serialised inside waitpid'.
  - Defence: Issue, phase and pre-R1 narration. That the three waits overlap (about 200 ms) and guard SIGCHLD wake-up is durable.
- **Second judge** (remove, net 2, risk low): Drop issue, phase and pre-R1 text; keep what is proved and why wall time is not pinned.

## `demos/signal_concurrent/main.kai`

### 1-23  net 4, risk low, history-comment
- **Claim** (P274-34, C2-history, 1-23): Issue and phase labels and pre-R4 narration.
  - Evidence: 'issue #671 Phase R4', 'pre-R4 this would freeze', 'Pre-R4 the whole nursery froze'. The determinism and ASAN notes are durable.
  - Defence: Only the issue, phase and pre-R4 sentences go. The termination-is-the-proof, determinism and ASAN no-handler notes are traps the code does not show.
- **Second judge** (remove, net 4, risk low): Drop issue and pre-R4 narration; keep the termination proof, output determinism and the ASAN/no-handler trap.

## `demos/sleep_concurrent/main.kai`

### 1-13  net 6, risk low, history-comment
- **Claim** (P274-33, C2-history, 1-13): Issue and phase labels, pre-R1 narration and lane planning.
  - Evidence: 'the lane retro lists for the next pass', 'pre-R1 runtime serialised the sleeps'.
  - Defence: Issue and phase labels, pre-R1 history and lane planning. The timer-wheel behaviour and the unpinned wall time stay.
- **Second judge** (remove, net 6, risk low): Drop issue, pre-R1 and lane-retro planning; keep what is proved and that timing is not pinned.

## `demos/spiral/main.kai`

### 2-9  net 6, risk low, false-comment
- **Claim** (P277-9, C4-false-comment, 2-9): Header says var reads use @name and that bare reads of a cap binder are typed errors (validate_var_uses_decls). The code reads bare names, and the function named does not exist. It also carries milestone labels and demo history.
  - Evidence: Lines 20-52 read top, bottom, left, n without @. grep validate_var_uses in stage2/compiler finds nothing. The demo ships a golden.
  - Defence: The code reads vars bare and the demo ships a golden. validate_var_uses appears only in old docs, not in the compiler.
- **Second judge** (remove, net 6, risk low): The code reads bare var names and the cited validator does not exist; only the description and array/var note remain.

## `demos/stack/main.kai`

### 2-7  net 4, risk low, false-comment
- **Claim** (P277-10, C4-false-comment, 2-7): Header says `var xs = []` is declared at the top of the handler clause list and reads use @xs. The code declares it in a block outside the handle and reads it bare.
  - Evidence: Lines 28-30: '{ var xs := [] handle { run() } with Stack {'; line 37 'match xs'. Also carries issue #148 and m7b labels.
  - Defence: The var is declared in a block around the handle and read without @. The issue number and milestone labels are also history. A pointer to stack_explicit/ can stay.
- **Second judge** (remove, net 4, risk low): The var sits in a block around the handle and is read bare; shrink to a short description plus the stack_explicit pointer.

## `demos/stack_explicit/main.kai`

### 3-10  net 4, risk low, false-comment
- **Claim** (P277-11, C4-false-comment, 3-10): Header refers to state_explicit/ and state/ and says stack/main.kai is blocked on an unimplemented extension. demos/state does not exist and stack/ compiles.
  - Evidence: ls demos/state: No such file or directory. demos/stack has main.out.expected.
  - Defence: demos/state does not exist and stack/ is not blocked. Keep one or two lines explaining the state slot and two-argument resume, which describe this file.
- **Second judge** (remove, net 4, risk low): stack/main.kai is no longer blocked and demos/state does not exist. Keep a short line on the [s] slot and resume(v, ns).

## `demos/state_explicit/main.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P277-12, C4-false-comment, 1-4): Header calls the `var`, @cap and `:=` sugars pending and points at demos/state/, which does not exist.
  - Evidence: demos/spiral and demos/stack use `var` and `:=` today; there is no demos/state.
  - Defence: var and := are used by other demos, and demos/state does not exist. The first line about the parametric State[Int] handler stays.
- **Second judge** (remove, net 2, risk low): The sugars called pending are used elsewhere and demos/state is gone. Keep that State.get/set are used explicitly.

## `demos/state_var/main.kai`

### 1-6  net 4, risk low, false-comment
- **Claim** (P277-13, C4-false-comment, 1-6): Header says the `x := v` short form lands later and that state/ is blocked on it.
  - Evidence: `:=` is used in this very file (line 9, `var n := 0`) and in demos/spiral and demos/stack; demos/state does not exist.
  - Defence: The ':= lands later' note and the pointer to the nonexistent state/ are stale; spiral and stack use :=.
- **Second judge** (remove, net 4, risk low): The code below uses `var n := 0`, while the header says `:=` lands later and points at a missing demo.

## `demos/tcp_concurrent/main.kai`

### 1-30  net 12, risk low, history-comment
- **Claim** (P277-16, C2-history, 1-30): Header carries the issue number, phase label and pre-R2 narration.
  - Evidence: 'issue #630 Phase R2', 'Pre-R2 a single accept() would have frozen', 'With the R2 wiring'. The same pre-R2 deadlock story appears twice (10-16 and 28-30).
  - Defence: Issue number, phase labels and the pre-R2 story told twice. The description of the concurrency proof and the golden can be kept briefly.
- **Second judge** (remove, net 18, risk low): Issue, phase and pre-R2 story. Keep what it proves: socket ops park the fiber, and reaching 'accepted 3' means no deadlock.

## `demos/toquefama/main.kai`

### 7-10  net 3, risk low, history-comment
- **Claim** (P277-18, C2-history, 7-10): Comment narrates the issue number and the earlier Pair-based detour.
  - Evidence: 'Issue #129 ships ... so the Pair[a, b] detour from the m8.5 retrospective is no longer needed.'
  - Defence: Issue number and milestone narration. One line on the multi-argument match can stay.
- **Second judge** (remove, net 3, risk low): Issue number and retrospective. One line about lockstep matching is enough.

### 42-44  net 3, risk low, false-comment
- **Claim** (P277-17, C4-false-comment, 42-44): Comment keeps an unused round counter to sidestep an emitter TCO problem with zero-arg recursive functions that is now fixed and gated.
  - Evidence: stage2/Makefile test-tco-zero-arg: 'zero-arg self-tail-call compiles + runs to completion'. `n` is only passed along (lines 45-71).
  - Defence: Zero-argument self tail calls are gated by test-tco-zero-arg, so the stated reason is stale. Dropping the parameter as well is a separate code edit.
- **Second judge** (remove, net 3, risk low): Justifies the unused counter by an old zero-arg TCO workaround that the first pass reports fixed. I did not re-run it; removing the comment changes no behaviour.

## `demos/vs/elixir/main.kai`

### 35-47  net 6, risk low, bloated-comment
- **Claim** (P277-25, C3-bloat, 35-47): Two comments repeat the header's exhaustiveness pitch, and 'every match below stops compiling' is untrue for counter_drain, which has a catch-all arm.
  - Evidence: Lines 35-39 and 46-47 restate lines 9-12; line 52 `msg -> counter_drain(step(n, msg))` accepts any new variant.
  - Defence: Both comments repeat header lines 9-12, and counter_drain has a catch-all arm, so 'every match below' is inaccurate.
- **Second judge** (remove, net 6, risk low): Exhaustiveness pitch told twice more. The 'every match' claim ignores the catch-all arm the claim cites. One line may stay.

### 55-59  net 3, risk low, false-comment
- **Claim** (P277-23, C4-false-comment, 55-59): Comment says the runtime cannot suspend across fibers and that cross-fiber routing arrives with a future scheduler.
  - Evidence: examples/actors/receive_timeout_race_message.kai and string_inline_cross_fiber.kai route messages between spawned fibers today.
  - Defence: Cross-fiber messaging works today (spawn_actor fixtures in examples/actors). Keep a line or two saying the demo preloads its own mailbox to show exhaustiveness.
- **Second judge** (remove, net 3, risk low): Describes the old inline-eager runtime and a future scheduler. At most a short note on preloading the mailbox.

## `demos/vs/go/main.kai`

### 29-31  net 3, risk low, restating-comment
- **Claim** (P277-27, C3-bloat, 29-31): Comment restates the header's `!` versus `if err != nil` pitch almost word for word.
  - Evidence: 'the pipeline reads as the dataflow it is' appears at lines 9 and 31.
  - Defence: It repeats header lines 8-9 almost verbatim, and lines 42-44 annotate the pipeline again.
- **Second judge** (remove, net 3, risk low): Repeats the file header's `!` versus `if err != nil` explanation.

## `demos/vs/rust/main.kai`

### 55-59  net 3, risk low, false-comment
- **Claim** (P277-24, C4-false-comment, 55-59): Same stale paragraph: v1 cannot suspend across fibers, real routing arrives with m8.x.
  - Evidence: Cross-fiber send and receive is exercised by examples/actors/string_inline_cross_fiber.kai.
  - Defence: Same stale scheduler claim. A short note on why the messages are preloaded can stay.
- **Second judge** (remove, net 3, risk low): Same stale runtime paragraph. Keep at most the line on no shared mutable state.

## `demos/wc.kai`

### 3-14  net 2, risk low, history-comment
- **Claim** (P277-19, C2-history, 3-14): Header carries issue numbers and a pending-work note.
  - Evidence: 'the stream module (#801)' and 'stdin input (no argument) awaits the Console split (#360)'.
  - Defence: Issue numbers and a pending-work note, which the repo CLAUDE.md bans. The behavioural notes about chars and ReadFault should stay. No gate reads this file's comments.
- **Second judge** (remove, net 2, risk low): Drop the issue numbers and pending-work notes. Keep the constant-memory claim and the wc byte-count caveat.
