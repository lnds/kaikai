# com: stage2

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/Makefile`

### 40-64  net 1, risk low, history-comment
- **Claim** (P1-25, C2-history, 40-64): Issue and lane tags in build-config comments (#834 caught, issue #343, KIR Lane 1, Lane 1.5 'the flip').
  - Evidence: Lines 40-41, 48, 55, 58 and 64. The technical reason stays; the tags go.
  - Defence: Tags and lane names at 40, 48, 55, 58 and 64. Keep the libstdc++, -lm and capability-detection rationale and the doc reference.
- **Second judge** (remove, net 2, risk low): Remove the #834, #343 and Lane 1.5 tags. Keep the platform C++ library, -lm ordering and capability-versus-runtime rules.

### 100-117  net 7, risk low, bloated-comment
- **Claim** (P1-32, C3-bloat, 100-117): A 20-line essay on the LLVM component list and C++ runtime linking follows a single LLVM_COMPONENTS setting and repeats the LLVM_CXXLIB rationale from lines 34-41.
  - Evidence: Facts to keep: nativecodegen not native, passes needed for LLVMRunPasses, the list repeated on --system-libs, webassembly omitted.
  - Defence: Lines 112-117 repeat the LLVM_CXXLIB rationale from 34-41. The rest of 100-111 can be tightened but holds real constraints (nativecodegen, passes, --system-libs repetition), as does 118-119.
- **Second judge** (remove, net 7, risk low): The C++ runtime rationale repeats the one near LLVM_CXXLIB. Keep the traps: nativecodegen not native, components repeated on --system-libs, and webassembly omitted.

### 588-619  net 1, risk low, history-comment
- **Claim** (P1-27, C2-history, 588-619): Milestone labels (m6.2, M6.1) and 'record-projection legacy behaviour preserved'.
  - Evidence: Lines 588, 596-599 and 619.
  - Defence: Milestone labels at 588, 598-599 and 619. Keep the invariant that record_projection has an empty module table, so EField stays a field projection. The range includes a live directory list.
- **Second judge** (remove, net 1, risk low): Drop the milestone labels and 'legacy behaviour' wording.

### 1629-1704  net 2, risk low, history-comment
- **Claim** (P1-30, C2-history, 1629-1704): Issue numbers and incident narrative (every raylib program died; how the M:N miscompile shipped) on the main-thread and M:N gates.
  - Evidence: Lines 1629-1636, 1664, 1692-1695 and 1704.
  - Defence: Narrative can be trimmed, but keep why the sweep covers several thread counts, that AppKit traps off the main thread, and the TLS pointer cached across swapcontext. The range includes live recipes.
- **Second judge** (remove, net 4, risk low): Trim the incident stories. Keep the main-thread affinity and thread-sweep rationale, the TLS-hoist trap and the vacuous-loop trap.

### 2343-2345  net 1, risk low, false-comment
- **Claim** (P4-17, C4-false-comment, 2343-2345): Points to `load_prelude` in driver.kai, which does not exist in stage2.
  - Evidence: grep load_prelude finds it only in stage1/compiler.kai:7045.
  - Defence: load_prelude exists only in stage1/compiler.kai. Keep the invariant that core test blocks are dropped at load time and remove the stale pointer.
- **Second judge** (remove, net 1, risk low): load_prelude does not exist in stage2. Keep that core test blocks are dropped at load.

### 2357-2363  net 3, risk low, history-comment
- **Claim** (P4-39, C2-history, 2357-2363): Issue number and pre-fix internals on test-issue-746.
  - Evidence: 'Before the partition fix (`decide_partition_home` -> anchor) ...'.
  - Defence: Issue number and pre-fix internals. Keep that the gate is compile-time and the symptom.
- **Second judge** (remove, net 4, risk low): Keep the shape under test and that the failure is at compile time. The issue number and pre-fix internals go.

### 2379-2385  net 3, risk low, history-comment
- **Claim** (P4-40, C2-history, 2379-2385): Issue number and the story of the rewrite from the non-tail-recursive form.
  - Evidence: 'grew one C frame per element; rewritten tail-recursive'.
  - Defence: Narrative of the rewrite. Keep the 64 KiB fiber-stack purpose of the run.
- **Second judge** (remove, net 3, risk low): Keep that a non-tail map overflows a 64 KiB fiber stack over 40K elements.

### 2480-2486  net 3, risk low, false-comment
- **Claim** (P4-19, C4-false-comment, 2480-2486): Says the C gate above greps for `kai_arena_variant(`; it greps `kaix_arena_variant`. The block also narrates how the gap shipped. Line 2447 uses the same old name.
  - Evidence: Line 2456: grep -q 'kaix_arena_variant'.
  - Defence: The C gate greps kaix_arena_variant, not kai_arena_variant(. Keep which symbols the native object must reference; drop the narrative.
- **Second judge** (remove, net 3, risk low): The C gate greps kaix_arena_variant, not kai_arena_variant. Keep that native symbols are asserted and drop how the gap shipped.

### 2508-2519  net 4, risk low, history-comment
- **Claim** (P4-38, C2-history, 2508-2519): Narrates the divergence that shipped and how the two backends 'used to split'.
  - Evidence: 'The gap that let the reuse/arena divergence ship', 'used to split by control-flow shape'. The two asserted invariants are the durable part.
  - Defence: History of the shipped divergence. Keep the two asserted invariants, the no-reuse-under-region rule and the tier1-native note.
- **Second judge** (remove, net 4, risk low): Drop the shipped-divergence story. Keep the two assertions, the no-reuse-token rule under a live region and the need for LLVM.

### 2544-2564  net 12, risk low, history-comment
- **Claim** (P4-37, C2-history, 2544-2564): test-trace comment narrates issue and lane history: pre-fix failures, 'false-green', 'lane native-clause-capture-abi', R9/R10/R11 numbers.
  - Evidence: 'Pre-fix, kaic2 produced ...', 'lane native-clause-capture-abi'. What each fixture guards can be kept in about 7 lines.
  - Defence: Issue, lane and pre-fix narrative that repo CLAUDE.md bans. Keep the invariants: capture RC, env index order by handle union, state/log dup.
- **Second judge** (remove, net 12, risk low): Keep one line per fixture on what it guards, including the env index order trap. The pre-fix history goes.

### 2808-2813  net 3, risk low, history-comment
- **Claim** (P4-41, C2-history, 2808-2813): Issue narration about what the fix changed and the former silent acceptance.
  - Evidence: 'The fix is a timing one in the field-access path', 'instead of compiling silently'.
  - Defence: Describes the fix and the former behaviour. Keep the positive/negative contract.
- **Second judge** (remove, net 3, risk low): Keep the positive and negative expectations only.

### 2879-2886  net 5, risk low, bloated-comment
- **Claim** (P4-45, C3-bloat, 2879-2886): Long rationale for the signal-trap ASAN sibling, with issue number and CI wiring notes repeated on every ASAN gate.
  - Evidence: 'Wired into the top-level `tier1-asan` rule so it runs alongside ...'; the same paragraph shape recurs at 2914-2922.
  - Defence: Issue number plus a CI wiring note already visible in root Makefile TIER1_ASAN_LEGS. One or two lines on what ASAN and UBSan watch here suffice.
- **Second judge** (remove, net 6, risk low): Generic ASAN rationale and CI wiring notes. One or two lines naming the sigset and Sig allocation paths are enough.

### 2914-2922  net 6, risk low, bloated-comment
- **Claim** (P4-46, C3-bloat, 2914-2922): Same pasted ASAN rationale on test-log-asan.
  - Evidence: Lists libc calls and hypothetical regressions, then repeats the tier1-asan wiring note.
  - Defence: Same pasted rationale; lists hypothetical regressions and the wiring note. Keep a short statement of what the sanitizers cover.
- **Second judge** (remove, net 7, risk low): Same pasted rationale. A one or two line note on the message buffer is enough.

### 2952-2965  net 14, risk low, false-comment
- **Claim** (P4-11, C4-false-comment, 2952-2965): Two orphaned comment blocks (SecureRandom ASAN and trap-exit/Cancel ASAN) with no target under them.
  - Evidence: The targets are now rows in stage2/gate-variants.txt (test-securerandom-asan, test-trap-exit-cancel-asan). The next code is MONITOR_REF_ASAN_FIXTURES.
  - Defence: Confirmed orphaned: both targets are rows in gate-variants.txt (securerandom-asan, trap-exit-cancel-asan) and the next code is MONITOR_REF_ASAN_FIXTURES. Those rows have no comment, so a short note could be moved there.
- **Second judge** (remove, net 14, risk low): Both blocks are orphaned: the next target is the monitor one, whose own comment starts at line 2966.

### 3052-3067  net 16, risk low, false-comment
- **Claim** (P4-12, C4-false-comment, 3052-3067): Orphaned comment for the Process default-handler ASAN gate, glued onto the test-time comment.
  - Evidence: The target is the test-process-basic-asan row in stage2/gate-variants.txt; the code that follows is test-time.
  - Defence: The target is the test-process-basic-asan row in gate-variants.txt and the code below is test-time. The row lacks the coverage description, so it is better relocated than lost.
- **Second judge** (remove, net 16, risk low): Orphaned Process ASAN comment: that gate now lives in gate-variants.txt. Lines 3068 onward belong to test-time and stay.

### 3070-3072  net 1, risk low, false-comment
- **Claim** (P4-16, C4-false-comment, 3070-3072): Says v0 has no default Clock handler.
  - Evidence: stage0/runtime.h:8325-8349 defines kai_default_clock_wall_now, monotonic_now and sleep_ns.
  - Defence: runtime.h defines the kai_default_clock_* handlers. Keep the reason for the stub handler (deterministic golden), drop the 'no default handler' claim.
- **Second judge** (remove, net 1, risk low): A default Clock handler exists (kai_default_clock_*). Keep that the fixture stubs it for a deterministic golden.

### 3271-3275  net 1, risk low, history-comment
- **Claim** (P4-44, C2-history, 3271-3275): Narrates a retired flag and cites the commit that retired it.
  - Evidence: 'there is no "prelude" and no `--prelude` flag (both retired in 7c1bb4b)'.
  - Defence: Retired-flag history with a commit hash. The auto-loaded core set and the need to import opt-in modules must stay.
- **Second judge** (remove, net 1, risk low): Drop the codename, retired flag and commit hash. Keep that core modules auto-load and opt-in modules must be imported.

### 3408-3409  net 2, risk low, false-comment
- **Claim** (P4-13, C4-false-comment, 3408-3409): Truncated orphan comment about crypto_hash_basic under ASAN, cut mid-sentence above the units comment.
  - Evidence: '... per-block 64-element message schedules,' is followed by 'Unit-of-measure surface'. The gate lives at gate-variants.txt:33 (test-stdlib-crypto-asan).
  - Defence: Truncated first half of a comment whose continuation now sits above test-stdlib-crypto-asan in gate-variants.txt.
- **Second judge** (remove, net 2, risk low): Truncated orphan comment: the gate is in gate-variants.txt.

### 5272-5277  net 5, risk low, false-comment
- **Claim** (P7-21, C4-false-comment, 5272-5277): Orphaned comment about syntax-sugar targets; no sugar target follows.
  - Evidence: The next comment and target are kai lint (test-lint).
  - Defence: Orphaned: a blank line separates it from the lint comment and no sugar target follows. The sugar fixtures are run by targets elsewhere, so 'one target per fixture' here documents nothing.
- **Second judge** (remove, net 5, risk low): Orphaned: no sugar targets follow, only the lint comment.

### 5459-5464  net 6, risk low, false-comment
- **Claim** (P7-22, C4-false-comment, 5459-5464): Orphaned comment about single-dispatch protocol targets; no protocol target follows.
  - Evidence: It is followed by the selfhost comment and then test-effect-runtime.
  - Defence: Orphaned: followed by the selfhost comment and test-effect-runtime; no protocol target there.
- **Second judge** (remove, net 6, risk low): Orphaned: no protocol targets follow.

### 5465-5481  net 8, risk low, bloated-comment
- **Claim** (P7-23, C4-false-comment, 5465-5481): The selfhost determinism comment sits above test-effect-runtime, over 200 lines from the selfhost target. Move it to 5700 and condense it.
  - Evidence: selfhost: is at line 5700; line 5485 is test-effect-runtime.
  - Defence: Misplaced, not useless: keep the invariant (kaic2 output is deterministic; stage1 output need not match, with the decision doc) and move it to the selfhost target. Leave the effect-runtime comment at 5482-5484.
- **Second judge** (remove, net 9, risk low): It is misplaced above the handler-stack test. Move a condensed version to selfhost, keeping determinism and that stage1 C need not match.

### 5491-5495  net 2, risk low, history-comment
- **Claim** (P7-39, C2-history, 5491-5495): Phase-plan narrative on test-link-runtime.
  - Evidence: 'Phase 5:' and 'A kaikai-level link-cascade demo defers to Phase 5.5+'.
  - Defence: Phase labels are plan narrative. Keep that the test drives bare KaiFiber structs without the scheduler.
- **Second judge** (remove, net 3, risk low): Keep that it tests the Link registry on bare KaiFiber structs without the scheduler. The phase plan goes.

### 5612-5618  net 3, risk low, false-comment
- **Claim** (P7-24, C4-false-comment, 5612-5618): test-m4c's comment says the gate is that both backends emit, link and run; the recipe is C only (plus KIR greps). It also narrates the pre-fix collision.
  - Evidence: No KAI_BACKEND=native step in 5619-5662 and no test-m4c native row in gate-variants.txt.
  - Defence: The recipe builds and runs C only, so 'both backends' is false. Keep the invariant that clause symbols must not collide across specialisations, and the doc pointer.
- **Second judge** (remove, net 4, risk low): The recipe builds and runs only C, with KIR greps, not both backends. The pre-fix collision story goes.

### 5708-5714  net 3, risk low, false-comment
- **Claim** (P7-25, C4-false-comment, 5708-5714): The demos-core comment says it uses a --prelude chain, runs both backends and was asked for by a named reviewer. The recipe passes only --path and runs C only.
  - Evidence: Lines 5725-5739: preludes="--path ../stdlib", kaic2 then cc; only '(C)' messages.
  - Defence: Recipe passes only --path ../stdlib and runs C only; no prelude chain or native leg. Keep the directory, golden and .in convention.
- **Second judge** (remove, net 4, risk low): The recipe passes only --path and runs C only; the reviewer note is narrative. Keep the directory, golden and stdin-fixture layout in about 3 lines.

### 5769-5775  net 3, risk low, history-comment
- **Claim** (P7-33, C2-history, 5769-5775): Lane narrative on test-match-backtrack-unify.
  - Evidence: 'Authored during the Front A investigation (see docs/lane-experience-...)'.
  - Defence: Lines 5772-5775 are provenance. Lines 5769-5771 state what the canary stresses and should stay.
- **Second judge** (remove, net 4, risk low): Drop the investigation narrative; keep what the canary stresses (restore entries, sibling-arm instantiation, row-tail unification).

### 5835-5837  net 2, risk low, false-comment
- **Claim** (X-gates-make-10, C4-false-comment, 5835-5837): The M5 comment says the match gate rejects kai_decref(_scr) and kai_op_eq( inside the body, but no such check exists.
  - Evidence: The recipe lines that follow only probe the raw binder `n` and the raw classify_raw signature; no grep for _scr or kai_op_eq appears.
  - Defence: Read the recipe that follows (5838-5841): it probes only the raw binder n and the raw classify_raw signature. Nothing checks for a switch, _scr or kai_op_eq, so the comment describes checks that do not exist. Shrink it to one accurate line.
- **Second judge** (remove, net 2, risk low): No decref or kai_op_eq absence check exists; lines 5838-5841 only check the raw binder and raw return.

### 5892-5907  net 12, risk low, history-comment
- **Claim** (P7-31, C2-history, 5892-5907): Long account of the original interpolation bug, the historical fix and why it was removed. Keep only that the let-bound Int stays raw.
  - Evidence: 'Original bug', 'historical fix', 'no longer happens', 'no longer needed'; repo CLAUDE.md bans issue numbers and narrative.
  - Defence: Mostly history. Keep that interpolation is lowered before the unbox pass, so the let-bound Int stays raw and must not be demoted to boxed.
- **Second judge** (remove, net 14, risk low): Keep only that a let-bound Int read through interpolation stays a raw int64_t.

### 5939-5947  net 4, risk low, false-comment
- **Claim** (P7-26, C4-false-comment, 5939-5947): The comment says the body must use raw kair_n and that the kai_op_eq chain and kai_decref(_scr) must not appear; none of these is checked. Same for the absence claims for the match fixtures at 5835-5848.
  - Evidence: The recipe after it only diffs output and greps the raw return signature (5959).
  - Defence: The recipe only diffs output and greps the raw return signature; the eq-chain and decref absence is unchecked. Keep why the fixture lives outside the unbox_phase2 glob. The same false claim exists at 5835-5837.
- **Second judge** (remove, net 5, risk low): The absence claims are not checked. Keep that the fixture is outside the unbox_phase2 glob and that a PBind catch-all returns raw.

### 5984-5990  net 3, risk low, history-comment
- **Claim** (P7-38, C2-history, 5984-5990): Before-the-fix narrative on the issue-892 gate.
  - Evidence: 'Before the fix the spec kept Param.ptype = TyName("T")...'.
  - Defence: Before-the-fix narrative. Keep the required raw int64_t spec signature, identical to the non-generic twin.
- **Second judge** (remove, net 3, risk low): Keep the invariant (monomorphic spec has a raw signature, no boxing in the loop); drop the pre-fix account.

### 6026-6035  net 5, risk low, history-comment
- **Claim** (P7-34, C2-history, 6026-6035): Issue and re-land history on test-tco-regression.
  - Evidence: 'Issue #43', 'issue #92 (R6) for the full diagnosis and the failed re-land history', 'today'.
  - Defence: Issue and re-land history. Keep that the fixture does not enforce the per-call-site dropmask rule and that a leak there is invisible to a stdout golden.
- **Second judge** (remove, net 6, risk low): Keep that the list.nth shape only checks compile and output and does not enforce rule 3, since stdout cannot show the leak.

### 6045-6052  net 4, risk low, history-comment
- **Claim** (P7-35, C2-history, 6045-6052): Pre-fix narrative on test-tco-zero-arg.
  - Evidence: 'Issue #102 — R12 regression fixture... Before the fix, tcrec_make_sentinel emitted a trailing |'.
  - Defence: Pre-fix narrative. Keep the shape (zero-arg self-tail call, empty param list) and that the State handler bounds termination.
- **Second judge** (remove, net 5, risk low): Keep: zero-arg self-tail-call shape, terminated by a State handler so the test cannot hang.

### 6062-6074  net 7, risk low, false-comment
- **Claim** (P7-27, C4-false-comment, 6062-6074): The tco-309 comment says the fixture validates an int live count of 0 under KAI_TRACE_RC=1; the recipe never sets KAI_TRACE_RC. The rest is pre-fix narrative.
  - Evidence: 6076-6089 runs ./build/tco-309 with no env var and only diffs stdout and greps the body.
  - Defence: No KAI_TRACE_RC in the recipe. The leak is actually guarded by the 'no kaix_decref in count_down' check, so keep a short statement of that and the O(1) stack property.
- **Second judge** (remove, net 10, risk low): The recipe never sets KAI_TRACE_RC, so no live count is checked. Keep that a match-arm tail call must loop without decref'ing a raw scrutinee.

### 6091-6106  net 11, risk low, false-comment
- **Claim** (P7-28, C4-false-comment, 6091-6106): The perceus-wrap comment names a '_kai_<sym>_entry:' label and 'kai_bench_loop', and narrates history; the recipe checks L_entry in unbox_bench__bench_loop.
  - Evidence: Lines 6111-6113 grep 'L_entry:;' and 'goto L_entry;'.
  - Defence: The recipe greps L_entry in unbox_bench__bench_loop, not the names the comment gives. Keep the trap: the TCO rewrite must run before perceus, and N=1000000 is chosen to overflow otherwise.
- **Second judge** (remove, net 12, risk low): The label names are stale and the rest is history. Keep that TCO must run before Perceus so the exit-drop wrap does not hide the tail call.

### 6121-6128  net 3, risk low, history-comment
- **Claim** (P7-36, C2-history, 6121-6128): History of the counters' former #ifdef on the tracer gate.
  - Evidence: 'The counters used to sit behind #ifdef KAI_TRACE_RC...'.
  - Defence: Drop the history, keep the invariant: counters must count without -DKAI_TRACE_RC, otherwise every RC gate passes vacuously.
- **Second judge** (remove, net 4, risk low): Keep the trap: counters must count without -DKAI_TRACE_RC, otherwise balanced-RC gates pass vacuously.

### 6171-6172  net 1, risk low, false-comment
- **Claim** (P7-29, C4-false-comment, 6171-6172): Claims the gate asserts str/cons free_total within a constant of alloc_total; there is no such assertion.
  - Evidence: The recipe at 6175-6189 reads only leaked=.
  - Defence: No free_total/alloc_total assertion in the recipe. Line 6172 also begins the valid 'Cross-checks the iterative cons-spine free' sentence, so only about one line net.
- **Second judge** (remove, net 2, risk low): No free_total versus alloc_total assertion exists. Keep the note that long result lists exercise the iterative cons-spine free.

### 6855-6864  net 5, risk low, history-comment
- **Claim** (P7-37, C2-history, 6855-6864): Fix narrative on the read-loop drop gate; only the invariant (leaked bounded, independent of N, both backends) needs to stay.
  - Evidence: 'Post-#1120 the borrow read stopped consuming...', 'The fix suppresses that dup'.
  - Defence: Fix narrative. Keep the invariant: leaked is bounded independent of N, on both backends (true: gate-variants.txt has a 1126 native row).
- **Second judge** (remove, net 6, risk low): Keep: the re-threaded Array must be dropped, leaked is bounded and independent of N, both fixtures. The recipe only runs C, so the 'BOTH backends' claim should go.

### 6889-6895  net 5, risk low, false-comment
- **Claim** (P10-20, C4-false-comment, 6889-6895): The comment says a closure param is not borrowed in codegen, there is no borrowing call variant and the RC collapse is a follow-up.
  - Evidence: kai_apply_borrow exists (stage2/runtime/core_collections.h:393), fixture borrow_closure_1127.kai marks `^f` and says it is borrowed, and the recipe at 6909-6911 requires incref_total<100.
  - Defence: False: kai_apply_borrow exists (perceus_arm.kai:1221, core_collections.h) and the recipe requires incref_total<100. Keep the sentences describing the closure probe.
- **Second judge** (remove, net 6, risk low): A borrowing call exists (kai_apply_borrow in runtime.h, MkApplyBorrow in perceus_borrow). Keep that the gate pins no leak and no double free, with leaked bounded.

### 7021-7021  net 1, risk low, history-comment
- **Claim** (P10-25, C2-history, 7021-7021): `# --- issue #1131 targets (appended on rebase over #1132) ---`
  - Evidence: Records a rebase and issue numbers; says nothing about current behaviour.
  - Defence: Only records a rebase and issue numbers.
- **Second judge** (remove, net 1, risk low): Rebase marker with no information.

### 7054-7060  net 2, risk low, history-comment
- **Claim** (P10-26, C2-history, 7054-7060): 1295 comment narrates the old discount bug ('once made every read raw').
  - Evidence: Keep the invariant (a nested read in a borrowed slot keeps its ref); drop the issue number and past-tense account.
  - Defence: History can be trimmed. The invariant (a nested read inside a borrowed slot keeps its ref) must stay.
- **Second judge** (remove, net 2, risk low): Keep the trap (a discounted read in a borrowed slot with a compound argument goes raw and causes use-after-free) stated in the present tense.

### 7710-7716  net 3, risk low, history-comment
- **Claim** (P10-29, C2-history, 7710-7716): 1783 comment narrates the former intern-table leak ('leaked was 1024 before'). 7782-7785 (1791) and 7832-7835 share the style.
  - Evidence: Past-tense narration with issue numbers, banned by the repo CLAUDE.md.
  - Defence: Narrates a fixed leak. Keep the rule that data-derived strings use kai_str_dyn and never the intern table.
- **Second judge** (remove, net 3, risk low): Keep the trap: data-derived strings must use kai_str_dyn, never the never-freeing intern table.

### 8022-8026  net 2, risk low, history-comment
- **Claim** (P10-30, C2-history, 8022-8026): Fixed-vec comments narrate past miscompiles ('before the fix native passed the bare pointer'); also 8123-8127, 8159-8163 and 8194-8199.
  - Evidence: Each block has a short current rule plus an account of the old bug.
  - Defence: Each block has a current rule plus an account of the old bug; only the account should go.
- **Second judge** (remove, net 2, risk low): Keep that an inline fixed vec must materialise into a heap Vec at the boxed border; drop the pre-fix symptom.

### 8378-8386  net 4, risk low, history-comment
- **Claim** (P10-31, C2-history, 8378-8386): 747 comment tells the story of the bug and its fix ('The fix descends Real slots in pat_alias_binders').
  - Evidence: Only the rule (Real slot binders need a structural dup; native ASAN is the detector) is durable.
  - Defence: The story of the bug can go. Keep that Real slot binders need a structural dup and that native ASAN without the cell pool is the detector.
- **Second judge** (remove, net 5, risk low): Keep the invariant: Real slots need a structural dup in pat_alias_binders or a consuming use double-frees; gate is native ASAN.

### 8431-8439  net 5, risk low, history-comment
- **Claim** (P10-32, C2-history, 8431-8439): 1104 'Lane 1' and 'Lane 2' (8485-8494) comments carry plan labels and old baselines.
  - Evidence: 'Issue #1104 Lane 1', 'baseline ≈524K', '22.4 -> 4.0'.
  - Defence: Lane labels and old baselines are banned by the repo's rules. Keep the hidden _donor token-donation mechanism and the gate thresholds.
- **Second judge** (remove, net 7, risk low): Drop the lane labels and old baselines in both 1104 blocks; keep the donation and sibling-move invariants and the gate ceilings.

### 8440-8441  net 1, risk low, false-comment
- **Claim** (P10-21, C4-false-comment, 8440-8441): It says the donation lives in emit_c.kai and that native still fresh-allocates.
  - Evidence: stage2/compiler/emit_c.kai does not exist, and test-perceus-1164-cross-call-donation (8461-8483) asserts native donation with alloc_total<150000.
  - Defence: There is no stage2/compiler/emit_c.kai, and the 1164 gate right below asserts native donation.
- **Second judge** (remove, net 1, risk low): Native donation exists and is gated by test-perceus-1164, so native no longer fresh-allocates. Keep at most 'C backend'.

### 9023-9028  net 2, risk low, history-comment
- **Claim** (P13-25, C2-history, 9023-9028): Narrates the pre-fix corruption.
  - Evidence: 'Before the fix the native reuse-in-place path corrupted the value (444 -> 368) or handed a raw i64...'
  - Defence: Pre-fix symptom is history. Keep the sentence that a single rawness verdict keeps binder mode and KSlot in lockstep.
- **Second judge** (remove, net 3, risk low): Keep the invariant: an Int binder read raw and rebuilt into a reused slot must match the C output, with mode and KSlot in lockstep.

### 9180-9187  net 3, risk low, false-comment
- **Claim** (P13-1, C4-false-comment, 9180-9187): test-tco-rule3-basic's comment says rule 3 fires and that the C-side assertion is the explicit drop of xs inside the goto block; the recipe asserts the opposite.
  - Evidence: Comment: 'rule 3 fires ... drops `xs` in the goto block ... without rule 3 the drop is absent and a cons cell leaks'. Recipe 9194-9196 FAILs when `KD(r_xs_N)|kaix_decref(r_xs_N)` is present, and the OK message says 'rule 3 correctly skips match-scrutinee xs'.
  - Defence: Read the recipe: it FAILs when a decref of r_xs is present, and the OK text says rule 3 correctly skips the match scrutinee. The comment says the opposite. 'Slop' means the false sentences go; a short corrected description stays.
- **Second judge** (remove, net 4, risk low): The recipe asserts there is no drop of xs in the goto block, the opposite of the comment.

### 9225-9238  net 11, risk low, false-comment
- **Claim** (P13-2, C4-false-comment, 9225-9238): The issue-678 comment says an inline kill -TERM step below exercises the signal path. The recipe has no such step.
  - Evidence: Recipe 9239-9246 only compiles, redirects stdout to a file and diffs. tools/test-runtime-io.sh (lines 22-45) is where kill -TERM is done.
  - Defence: The recipe only compiles, redirects and diffs; there is no kill step. The kill -TERM path is in tools/test-runtime-io.sh. The 'Fix: _IOLBF' wording also contradicts that script, which says stdout off a TTY is block-buffered and flushed before waiting.
- **Claim** (P388-11, C4-false-comment, 9225-9238): The comment claims stdout is forced to line buffering on pipes and files and that an inline kill -TERM step asserts the first line lands early. Neither is true.
  - Evidence: The recipe at 9239-9246 only compiles, runs with a redirect and diffs; it has no kill step. stage2/runtime/core_ops_io.h:429-431 block-buffers off a TTY. The whole comment goes with the target (see P388-10).
  - Defence: The recipe (9239-9246) has no kill -TERM step, and stdout is line-buffered only on a TTY (core_ops_io.h:429-431). The comment goes with the target if P388-10 is applied; otherwise it needs a short true replacement.
- **Second judge** (remove, net 11, risk low): There is no kill -TERM step. The runtime does set line buffering (runtime.h setvbuf), so keep that and say a normal exit cannot exercise the signal path.

### 9248-9254  net 2, risk low, history-comment
- **Claim** (P13-28, C2-history, 9248-9254): Says what both entry points did previously.
  - Evidence: 'previously discarded it and returned 0, so a CLI signalling failure always looked successful'.
  - Defence: What entry points used to do is history. The two assertions and the os.process.exit contrast stay.
- **Second judge** (remove, net 3, risk low): Keep: main's Int is the exit status on both backends, stdout still flushes, Unit main exits 0.

### 9355-9371  net 9, risk low, history-comment
- **Claim** (P13-29, C2-history, 9355-9371): Pre-fix/Fix narrative for cancel of a parked fiber.
  - Evidence: 'Pre-fix a fiber blocked in time.sleep ... stayed parked' then 'Fix: kai_default_spawn_cancel detaches...'. Keep the timer-park and 100ms/60s notes.
  - Defence: The mechanism is already commented at stage2/runtime/mn_boot.h:867-869 (detach and unpark). Keep the timer-park and 100ms/60s paragraph, which explains why the test discriminates.
- **Second judge** (remove, net 11, risk low): Keep: cancel unparks a reactor-parked fiber, await accepts CANCELLED, and the fixture uses a timer park to avoid the network.

### 9460-9474  net 6, risk low, history-comment
- **Claim** (P13-33, C2-history, 9460-9474): Pre-fix/Fix narrative for the nursery re-raise.
  - Evidence: 'Pre-fix `Spawn.scope_exit` took one of two paths'; 'the two that used to exit 1'.
  - Defence: Pre-fix and Fix text restates the runtime comment at the re-raise. Keep the four-fixture contrast paragraph without 'used to exit 1'.
- **Second judge** (remove, net 8, risk low): Keep the contract and why the four fixtures run as one contrast gate; drop the pre-fix and fix account.

### 9719-9723  net 2, risk low, history-comment
- **Claim** (P13-34, C2-history, 9719-9723): Narrates the old abort and missing thunk.
  - Evidence: 'The native backend aborted on the bare name ... next to the user-fn and lambda forms that already worked.'
  - Defence: Old abort and missing thunk are history. Keep that both backends are pinned against one golden.
- **Second judge** (remove, net 2, risk low): Keep: a bare core builtin as a map pipe function, pinned on both backends against one golden.

### 10003-10006  net 1, risk low, history-comment
- **Claim** (P13-35, C2-history, 10003-10006): Before-the-fix sentence.
  - Evidence: 'before the fix the longjmp to the fiber's pad skipped it entirely.'
  - Defence: The preceding sentence already states that the cancel path drains the evidence chain so finally runs.
- **Second judge** (remove, net 1, risk low): Drop the before-the-fix sentence; keep that cancel drains the evidence chain so finally runs.

### 10016-10021  net 2, risk low, history-comment
- **Claim** (P13-36, C2-history, 10016-10021): Pre-fix symptom narrative.
  - Evidence: 'Pre-fix the alias won unconditionally: ... forcing it through segfaulted'.
  - Defence: Symptom narrative. The rule that both backends skip an alias already bound in scope stays.
- **Second judge** (remove, net 2, risk low): Keep the invariant that handler state/log aliases must not capture an enclosing binding, on both backends.

### 10053-10058  net 2, risk low, history-comment
- **Claim** (P13-37, C2-history, 10053-10058): Describes the superseded runtime-diagnostic contract.
  - Evidence: 'Supersedes the earlier runtime-diagnostic contract, which accepted the program and aborted'.
  - Defence: Superseded contract adds nothing; the compile-time rejection is already stated.
- **Second judge** (remove, net 2, risk low): Drop the superseded runtime contract; keep that the typer must reject the program.

### 10070-10080  net 3, risk low, history-comment
- **Claim** (P13-38, C2-history, 10070-10080): Pre-fix segfault narrative.
  - Evidence: 'Pre-fix the parent handler absorbed the effect from main's row ... segfault (rc 139).'
  - Defence: Segfault narrative goes. Keep per-fiber evidence and the op-field ordering invariant.
- **Second judge** (remove, net 5, risk low): Drop the segfault story; keep that the child resolves to the default and that handler op-thunks follow the default-block order.

### 10154-10159  net 1, risk low, history-comment
- **Claim** (P13-40, C2-history, 10154-10159): Describes the former UB behaviour.
  - Evidence: 'were silent UB returning divergent garbage across backends. They now trap cleanly'.
  - Defence: Former UB is history; the trap contract and controls stay.
- **Second judge** (remove, net 1, risk low): Drop the former UB description; keep the trap contract and the positive control.

### 10185-10192  net 1, risk low, history-comment
- **Claim** (P13-41, C2-history, 10185-10192): Narrates the old segfault.
  - Evidence: 'type-checked but segfaulted (rc 139, both backends) ... crashed'.
  - Defence: Drop the old segfault telling, but keep that cell evidence is fiber-local and the child lookup yields NULL, which justifies the runtime guard.
- **Second judge** (remove, net 3, risk low): Keep: State cells are fiber-local, rejected statically with a runtime guard for the residue, and the fixture breakdown.

### 10229-10241  net 7, risk low, history-comment
- **Claim** (P13-42, C2-history, 10229-10241): Long account of the pre-fix double decref and where the fix lives.
  - Evidence: 'Pre-fix the body ... tripped a double-decref ... The fix lives in `pcs_call_consumers_linear`'.
  - Defence: History of the double decref. Keep that the linearity check must look through __perceus_dup and that lengths of 4 or more crash, hence the depths.
- **Second judge** (remove, net 10, risk low): Keep the fixture shape, that the consumer linearity check must look through __perceus_dup, and that depths of 4 or more expose a double decref.

### 10614-10634  net 21, risk low, false-comment
- **Claim** (P13-13, C4-false-comment, 10614-10634): Orphaned comment blocks for the net.http client ASAN gate and the Env set/unset ASAN gate sit above the type-alias test; the targets they describe are not here.
  - Evidence: 10614-10634 describe http and Env ASAN siblings; the next text is '# issue #376' and test-aliases. Those gates are now rows of gate-variants.txt (test-http-client-asan, test-env-mutate-asan in TIER1_ASAN_LEGS_B).
  - Defence: The described targets are rows in stage2/gate-variants.txt (lines 507 and 509). The setenv ownership invariant is already documented at stage0/runtime.h:7975 onwards.
- **Second judge** (remove, net 21, risk low): Both blocks describe ASAN gates that no target in either Makefile implements; they sit above test-aliases.

### 11184-11196  net 7, risk low, history-comment
- **Claim** (P16-1, C2-history, 11184-11196): 'Lane tier1-perf' comment on test-costly-parallel narrates a lane and before/after timings.
  - Evidence: '# Lane tier1-perf — the five "costly" subtargets', 'serial they are ~106 s, in parallel ~72 s (1.47x)'. The durable facts are memory bound, the common prerequisite to avoid rebuild races, and the COSTLY_JOBS override.
  - Defence: Lane label and timings are narrative. Keep about 5 lines: memory bound, disjoint output suffixes, shared $(TARGET) build prerequisite to avoid rebuild races, COSTLY_JOBS override. Searched .github, root Makefile and tools for 'tier1-perf': only other comments in tools/*.sh, nothing parses this one.
- **Second judge** (remove, net 7, risk low): Drop the lane label and timings; keep disjoint outputs, about 4 GB each, build as a prerequisite to avoid races, and the COSTLY_JOBS override.

### 11200-11217  net 8, risk low, history-comment
- **Claim** (P16-2, C2-history, 11200-11217): Dated narrative ('tier1 wall-time reduction (2026-06-05)', old serial behaviour, timeouts once LLVM lanes ran) plus a stale '~90 light subtargets' count.
  - Evidence: Keep only the race-safety invariants: common $(TARGET) build prerequisite, disjoint build/ prefixes, TEST_JOBS memory cap.
  - Defence: The date, old serial history and '~90' count are narrative. The race-safety invariants and the TEST_JOBS memory cap (about lines 11209-11217) must stay.
- **Second judge** (remove, net 9, risk low): Drop the date, old serial story and stale count; keep the race-safety conditions and the memory-bound TEST_JOBS cap.

### 11482-11488  net 4, risk low, history-comment
- **Claim** (P16-3, C2-history, 11482-11488): test-packages header narrates issue numbers and past bugs (#569, #565, #567, 'because ahu tried to integrate').
  - Evidence: Only 'exercises kaikai as a package consumer through tools/test-packages.sh' describes current behaviour.
  - Defence: Issue numbers and past bugs, which the repo CLAUDE.md bans. The sentence about exercising kaikai as a package consumer via tools/test-packages.sh stays.
- **Second judge** (remove, net 4, risk low): Keep one or two lines: package-mode harness through tools/test-packages.sh.

### 11650-11659  net 2, risk low, false-comment
- **Claim** (X-make-targets-3, W1-passthrough, 11650-11659): test-native-selfhost-gate only forwards to tools/test-native-selfhost-gate.sh, and CI calls the script directly.
  - Evidence: .github/workflows/tier1-native.yml:418 runs tools/test-native-selfhost-gate.sh. No workflow, Makefile, script or doc invokes the target; docs name the script.
  - Defence: CI calls the script directly. The target name appears only in lane docs and .PHONY (line 209); not in the registry. The script header already carries the same explanation.
- **Claim** (P16-7, C4-false-comment, 11650-11656): The native self-host gate comment says there is a known gap that is a documented expected-fail that passes, but the baseline is 0.
  - Evidence: tools/native-selfhost-baseline.txt's integer is 0, so any unbound-register abort now fails the gate.
  - Defence: tools/native-selfhost-baseline.txt holds 0, so 'the known gap is a documented expected-fail that PASSES' is stale. The notes on relink, SKIP without libLLVM and the missing $(TARGET) prerequisite must stay.
- **Second judge** (remove, net 2, risk low): Fix only the comment: it describes a known gap as an expected-fail, but tools/native-selfhost-baseline.txt is 0 and says the gap is closed. Keep the target, which is the local entry point and passes CC and LLVM_CONFIG to the script.

### 11716-11736  net 2, risk low, false-comment
- **Claim** (P16-8, C4-false-comment, 11716-11736): The namespace-collision comment says unimplemented fixtures fail by design and several negatives fail for the wrong reason today. Every axis baseline is now zero.
  - Evidence: All 11 files in tools/baselines/nscol/ contain 0, while the comment says 'the ones the implementation has not reached yet fail here, by design' and 'several fail for the wrong reason today'.
  - Defence: All 11 files in tools/baselines/nscol/ are 0, so 'fail here, by design' and 'several fail for the wrong reason today' are false. The ratchet, axes, flags and the rationale that goldens pin the diagnostic are still durable; only about 2 lines can go, not 5.
- **Second judge** (remove, net 3, risk low): All nscol baselines are 0, so no fixtures fail by design or for the wrong reason. Keep that negative goldens pin the diagnostic, not just the exit code.

## `stage2/gate-variants.txt`

### 25-32  net 4, risk low, false-comment
- **Claim** (P226-19, C4-false-comment, 25-32): The crypto comment starts mid-sentence, says the runtime has no Perceus discipline, and cites a nonexistent 'project_emitter_no_rc_discipline' note. The regex comment at 41-45 repeats the claim.
  - Evidence: Line 25 begins '# repeated `list_append` of byte chunks for padding).' with no preceding sentence. The repo has a Perceus pass with many gates in this same file. The cited name exists only as an agent-memory reference in docs.
  - Defence: Line 25 is an orphan sentence fragment and the 'no Perceus discipline' claim plus the cited note are stale (also at 41-45). Keep the UBSan rationale for the SHA-512 64-bit arithmetic.
- **Second judge** (remove, net 4, risk low): Starts mid-sentence and cites a note that is not in the repo. Keep what the ASAN/UBSan rows guard, including the sha_* overflow trap. Fix the same claim in the regex comment.

### 96-111  net 6, risk low, bloated-comment
- **Claim** (P226-20, C3-bloat, 96-111): The same 'Native half (the tier1 shard's kaic2 is C-only); split out per the #1126 precedent' note is repeated before each native row.
  - Evidence: Lines 96-97, 100-101, 106 and 109 say the same thing. The native column of each row already states it.
  - Defence: The repeated 'Native half, C-only shard, split per precedent' notes restate the native column and cite issue history.
- **Second judge** (remove, net 6, risk low): The same native-half boilerplate is repeated per row; state it once.

### 135-168  net 10, risk low, bloated-comment
- **Claim** (P226-21, C3-bloat, 135-168): The 'ASAN companion, pool OFF' and 'move set is planted by the shared perceus pass' explanations are pasted before each pair of rows, again at 255-260.
  - Evidence: Lines 145-146 and 255-256 are identical. Lines 141-142, 149-150, 157-158 and 259-260 restate one fact.
  - Defence: Repetitive. Keep once why the pool is off (the redzone sees a use-after-free the pool would mask) and why the native half exists (shared perceus pass).
- **Second judge** (remove, net 10, risk low): Pool-off and shared-perceus explanations are pasted per pair. State them once and keep the per-row specifics.

### 264-323  net 14, risk low, history-comment
- **Claim** (P226-22, C2-history, 264-323): Per-issue narration (#1324, #1395, #1410, #1457, #1464, #1637, #1394) describing the past crashes and repeating 'ASAN companion / Native half' boilerplate.
  - Evidence: 'the shape that crashed', '(the #1324 corruption was a use-after-free)', 'the shape that segfaulted'. Repo CLAUDE.md bans issue numbers and narrative in comments. A short present-tense invariant per pair is enough.
  - Defence: Issue numbers and past-crash narration are banned by the repo CLAUDE.md. There are only 33 comment lines in the range, and each pair needs a short statement of what it guards (strict UBSan, no LSan on macOS, leak bound), so 24 is too high.
- **Second judge** (remove, net 18, risk low): Per-issue crash narration. Keep what each gate asserts and the note that macOS ASAN has no LSan.

### 349-431  net 30, risk low, history-comment
- **Claim** (P226-23, C2-history, 349-431): Long 'Before the fix native left free_total=0...' histories for #860, #1048, #1112, #872, #1053 and #995.
  - Evidence: Lines 350-356, 363-367, 375-380 and 388-391 describe the pre-fix behaviour. Only the asserted bound and why it discriminates need to stay.
  - Defence: The pre-fix histories can go. Keep for each row the asserted bound and why it discriminates, plus the 995 note that parity alone would miss a fault shared by both backends (59 comment lines in the range).
- **Second judge** (remove, net 35, risk low): 'Before the fix' histories, with one line duplicated. Keep the bounds and why they are set, and the native-only requirement.

### 443-505  net 20, risk low, history-comment
- **Claim** (P226-24, C2-history, 443-505): Issue and lane narration on the leak-audit ASAN rows (#82, #703, #779, enum-slot lane, #350, #298, #118, #91).
  - Evidence: 'ASAN+UBSan sibling for the enum-slot lane', 'The fixes touch emit-side decref discipline', 'The fix shifts a drop from mid-block'.
  - Defence: Issue and lane narration. Keep the one-line hazard each ASAN row detects and the KAI_NO_CELL_POOL reason.
- **Second judge** (remove, net 20, risk low): Issue and lane narration. Keep the one-line hazard each ASAN row guards.

## `stage2/runtime.h`

### 18-54  net 5, risk low, history-comment
- **Claim** (P229-28, C2-history, 18-54): Milestone labels and debugging narrative in the feature-macro comments: 'm8.x', 'exactly what bit Phase 2 once', '#500', 'why a mac build did not catch it'.
  - Evidence: Lines 18, 25-28, 41, 48 and 50-52. The durable fact is that _XOPEN_SOURCE must precede any system header, or ucontext_t gets the short layout and swapcontext overruns it.
  - Defence: Only the labels and anecdotes are history. Keep the ordering rule, the ucontext_t overrun, the _GNU_SOURCE/-std=c99 trap and the whole KAI_RUNTIME_FEATURES_ONLY paragraph.
- **Second judge** (remove, net 5, risk low): Drop milestone and debugging narrative. Keep the define-before-any-include trap, the ucontext size corruption hazard and the reason for each macro.
