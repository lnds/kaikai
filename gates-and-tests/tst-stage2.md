# tst: stage2

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/Makefile`

### 2042-2055  net 14, risk low, repeated-test-recipe
- **Claim** (P319-9, H2-unrun-or-rerun, 2042-2055): test-ffi-v2-negatives re-runs v2_struct_field_non_c, v2_callback_param and v2_struct_field_absent, which test-negative and test-check-parity already run with the same goldens.
  - Evidence: test-negative.sh finds every *.err.expected under examples/negative and greps head -1, as this target does. test-check-parity runs them with --check. The target is also listed in stage2/test-registry.txt and tools/tier1-light-costs.txt.
  - Defence: test-negative (tier1) rejects all three with the same head-1 goldens. The target differs only in using --check and no --edition, and these FFI rejections showed no dependence on either. The claim is wrong that check-parity uses --check (it uses --diags-json). Removal must also edit test-registry.txt, tier1-light-costs.txt, the test-fast list and any light-target or .PHONY lists.
- **Second judge** (remove, net 16, risk low): test-negative rejects the same three fixtures with the same first golden line. test-check-parity asserts that the check path (--diags-json) gives the same exit code and stderr. Both are in tier1. Also delete the .PHONY, test-fast and registry entries.

### 2056-2162  net 34, risk low, repeated-test-recipe
- **Claim** (P1-31, C2-history, 2056-2143): Retired-operator and legacy-syntax history, and 'the bug closed here was a typer fault' on the 315, 260/261 and 248 gates.
  - Evidence: Lines 2056-2058, 2073-2078 and 2140-2143.
  - Defence: Only the retired/post-#246 wording and the 'bug closed here' story go. The rejection of // and of the legacy axiom form is current tested behaviour and must stay. The range includes live recipes.
- **Claim** (P1-16, C4-false-comment, 2098-2106): The pub-axiom cross-module header describes `[<extern_c>] pub axiom abs(...)`, a syntax the fixture no longer uses, and narrates the old bug.
  - Evidence: examples/effects/ffi_pub_axiom_cross_module/myffi.kai:21 is `extern "C" pub fn abs(n: I32) : I32 / Ffi`.
  - Defence: Finding holds: myffi.kai uses extern "C" pub fn and its header says the C symbol is emitted verbatim, contradicting kai_myffi__abs. Keep a short note that this is a cross-module pub extern with --path.
- **Claim** (X-make-targets-5, T4-redundant-test, 2135-2162): test-issue-248-loop-sugars only compiles, runs and diffs six fixtures that test-dir-sugars-loop already runs the same way.
  - Evidence: examples/sugars/loop has a C-backend manifest with no only:, so the light-pool unit test-dir-sugars-loop runs all six against their .out.expected. The target has no grep or other assertion. Remove its registry row, .PHONY and test-fast tokens too.
  - Copy that stays: examples/sugars/loop/FIXTURES:1
  - Defence: All six fixtures are in examples/sugars/loop (C manifest, no only:), and fixture-dir.sh compiles, runs and diffs them with the same flags in the light pool. Also drop registry, .PHONY, test-fast and tools/tier1-light-costs.txt entries. test-fast has no test-dir unit, so it loses this coverage.
- **Claim** (P427-7, H2-unrun-or-rerun, 2135-2161): `test-issue-248-loop-sugars` compiles, runs and diffs six fixtures in examples/sugars/loop that the directory runner already runs, because that directory has a FIXTURES manifest (slug sugars-loop). Delete the target and its mentions in .PHONY, test-fast and the test registry.
  - Evidence: examples/sugars/loop/FIXTURES has `backends: c`; tools/fixture-dir.sh runs every .kai there with `--path ../stdlib`, the same CC flags and a `.out.expected` diff. Both `test-dir-sugars-loop` and `test-issue-248-loop-sugars` appear in tools/tier1-light-costs.txt, and the latter is in stage2/test-registry.txt:157.
  - Defence: Same six files, same flags, CC line and golden as fixture-dir.sh on sugars/loop, and test-dir-sugars-loop is in TEST_LIGHT_TARGETS through FIXTURE_UNITS. Caveat: test-fast lists test-issue-248-loop-sugars and test-dir-sugars but not test-dir-sugars-loop, so replace the name there rather than just delete it. Also edit .PHONY, test-registry.txt:157 and tier1-light-costs.txt:187. Other mentions are only historical lane docs.
- **Second judge** (remove, net 34, risk low): test-dir-sugars-loop compiles with the stdlib path, runs and diffs all six issue-248 fixtures, so that target can go. The pub-axiom header describes syntax the fixture no longer uses (it is now 'extern "C" pub fn'), and the other cited lines are history.

### 2175-2180  net 6, risk low, repeated-test-recipe
- **Claim** (X-make-targets-6, T4-redundant-test, 2175-2180): The cc, run and diff steps in test-issue-1179-var-slot-loop repeat test-dir-sugars-loop. Only the emitted-C and KIR greps are unique.
  - Evidence: All four fixtures are in the manifest directory and have .out.expected. The greps read the .c that kaic2 writes and do not need the binary.
  - Copy that stays: examples/sugars/loop/FIXTURES:1
  - Defence: test-dir-sugars-loop runs and diffs the same four fixtures. The greps read only the emitted .c and .kir. The only loss is the run check in test-fast or a standalone invocation.
- **Second judge** (remove, net 6, risk low): test-dir-sugars-loop already compiles with cc, runs and diffs these four fixtures. Keep the kaic2 emission and the C and KIR greps.

### 2227-2232  net 6, risk low, repeated-test-recipe
- **Claim** (X-make-targets-7, T4-redundant-test, 2227-2232): The cc, run and diff steps in test-issue-1214-nonliteral-init repeat test-dir-sugars-loop. Only the emitted-C and KIR greps are unique.
  - Evidence: issue_1214_nonliteral_init is in the manifest directory, which runs it and diffs its golden.
  - Copy that stays: examples/sugars/loop/FIXTURES:1
  - Defence: Fixture and golden are in the manifest directory; the KIR and C greps do not need the binary. 'exp' on 2224 becomes unused.
- **Second judge** (remove, net 6, risk low): The cc, run and diff steps are repeated by test-dir-sugars-loop. Keep the kaic2 C emission and the KIR and awk greps.

### 2530-2535  net 1, risk low, test-cannot-fail
- **Claim** (P4-5, T2-weak-oracle, 2530-2535): Arena parity only compares arena_alloc between C and native: two empty values (counter gone) or two zeros (region not routed to the arena) pass. Line 2534 also cannot fail after 2532-2533 asserted both increfs are 0.
  - Evidence: ac and an come from grep -oE 'arena_alloc=[0-9]+'; the only test is [ "$ac" = "$an" ], with no non-empty or >0 assertion.
  - Defence: stage0/runtime.h prints arena_alloc only when a counter is above 0, so a lost routing gives two empty values that compare equal. Line 2534 cannot fail after 2532-2533. region_tree_1123 routing is guarded by other targets, but the parity assertion itself is weak.
- **Second judge** (remove, net 1, risk low): Line 2534 compares ic and in after lines 2532-2533 have already required both to be "0". Only that line goes. The weak arena_alloc oracle is a test gap, not something to remove.

### 2581-2603  net 23, risk low, repeated-test-recipe
- **Claim** (P4-25, T4-redundant-test, 2581-2603): test-runtime-shadow compiles, runs and diffs one effects fixture that test-effects-goldens already covers on the C backend.
  - Evidence: issue_78_runtime_name_shadow has .out.expected; tools/test-effects-goldens.sh walks all such fixtures, and both targets are in the light pool. The ASAN sibling stays (gate-variants.txt:17).
  - Copy that stays: tools/test-effects-goldens.sh:1
  - Defence: The goldens gate (light pool, also run on linux-aarch64 and natively) diffs issue_78 stdout and exit status on C. The variable is used only here. Caveat: the root test-runtime-shadow-asan is separate and stays; update test-registry.txt and costs.
- **Second judge** (remove, net 24, risk low): test-effects-goldens (tier1 light) builds issue_78_runtime_name_shadow on C through bin/kai, links, runs and compares the same golden. A helper name collision fails there too.

### 2816-2869  net 22, risk low, repeated-test-recipe
- **Claim** (P4-26, T4-redundant-test, 2816-2869): The positive halves of test-issue-743, 842 (lines 2839-2846) and 1542 (2863-2869) repeat what the effects goldens gate already builds, runs and diffs. Only the negative halves are unique.
  - Evidence: issue_743_generic_effect_payload_field, issue_842_multi_param_op_payload_field and issue_1542_row_kind_slot_rejected all have .out.expected in examples/effects.
  - Copy that stays: tools/test-effects-goldens.sh:1
  - Defence: The three positive fixtures have .out.expected and are diffed by the goldens gate, with an empty skip list. Remove only the positive halves (2816-2822, 2840-2846, 2863-2869); keep set -e and the negative canaries.
- **Claim** (P4-42, C2-history, 2831-2837): Issue number and failing-order narration on test-issue-842.
  - Evidence: 'Issue #842 ...', 'the failing order'.
  - Defence: Issue narrative. The row-dedup-must-unify-ty_args invariant and the save-before-find order are worth keeping.
- **Claim** (P4-43, C2-history, 2855-2860): Issue number and description of the former behaviour of row-kind slots.
  - Evidence: 'The slot used to be collected as a generalised row variable'.
  - Defence: Former-behaviour narrative with an issue number. Keep what the two negatives guard.
- **Second judge** (remove, net 22, risk low): All three positive fixtures have .out.expected files that test-effects-goldens builds and compares, and none is skipped. Keep the negative halves; trim the issue history comments.

### 3345-3349  net 5, risk low, test-cannot-fail
- **Claim** (P4-2, T1-cant-fail, 3345-3349): Loop fails if the emitted C contains 'kai_bit_'. No kai_bit_* helper exists, so a leaked call would already fail the C compile in the test-stdlib-fixture-bits_* prerequisite before this runs.
  - Evidence: grep for kai_bit_ in stage0, stage2 runtime and compiler finds no definition; only kaix_core_bit_* exist (stage0/runtime_llvm.c:1435-1451). The prerequisite compiles build/stdlib-bits_*.c with cc.
  - Defence: Searched stage0, stage2 runtime and compiler, stage1, stdlib and tools: no kai_bit_ definition. A leaked call would fail the link in the prerequisite fixture target. The bit operators themselves are pinned by the chk lines. Only a hypothetical locally defined wrapper would compile and be caught here.
- **Second judge** (remove, net 5, risk low): No kai_bit_* helper exists in the runtime, compiler or stdlib. The test-stdlib-fixture-bits_* prerequisites compile and link the C, so a leaked call fails before this grep runs.

### 4107-4187  net 81, risk low, repeated-test-recipe
- **Claim** (P4-27, T4-redundant-test, 4107-4187): test-effects cases m8_3_spawn_console, m8x_2_yield_interleave, m8x_3_cancel_at_yield, m8x_4_recv_blocking and m8x_4_request_reply only compile, run and check stdout of fixtures that have goldens.
  - Evidence: All five have .out.expected (m8x_2 and recv_blocking also .env pinning KAI_THREADS=1), so test-effects-goldens compares their exact bytes and exit status on the C backend. Also remove their TEST_EFFECTS_CASES entries.
  - Copy that stays: tools/test-effects-goldens.sh:1
  - Defence: All five have goldens, and .env pins KAI_THREADS=1 where the recipe does; the goldens gate honours it and compares exact bytes and status. Caveat: test-fast runs test-effects but not the goldens gate, so that local target loses these cases.
- **Second judge** (remove, net 85, risk low): All five fixtures have goldens that test-effects-goldens compares byte for byte with exit 0, honoring the KAI_THREADS .env pins. Also drop the names from TEST_EFFECTS_CASES. The only loss is that stderr is no longer merged into the compared output.
- **Second judge** (remove, net 86, risk low): All five fixtures have .out.expected files, which test-effects-goldens (same light pool) compares byte for byte on the C backend. The two KAI_THREADS=1 pins are carried by .env sidecars that the harness reads, and no skip list of that gate names them. The only loss is that stderr was merged into the compared output. Count: 81 recipe lines plus 5 entries in TEST_EFFECTS_CASES.
- **Second judge** (remove, net 86, risk low): All five fixtures have .out.expected files, so test-effects-goldens (same light pool, C backend) builds, runs and byte-compares them, checking exit status. The KAI_THREADS=1 pins come from their .env files and the skip list is empty. Goldens ignore stderr, which the old recipes diffed, a minor loss. Delete the 81 recipe lines and the 5 TEST_EFFECTS_CASES entries.

### 4238-4302  net 65, risk low, repeated-test-recipe
- **Claim** (P4-28, T4-redundant-test, 4238-4302): Cases m8_trap_exit, issue_103_trap_exit_cancel_handler, m8_spawn_per_op_generics and its row variant duplicate the goldens gate.
  - Evidence: All four have .out.expected; the goldens gate compares exact stdout, stronger than the line greps at 4280-4283 and 4298-4299.
  - Copy that stays: tools/test-effects-goldens.sh:1
  - Defence: All four have goldens not listed in the skip file, and exact diff is at least as strong as the line greps. The ASAN row for issue_103 is independent. Same test-fast caveat as P4-27.
- **Second judge** (remove, net 69, risk low): m8_trap_exit, issue_103 and both m8_spawn_per_op fixtures have exact stdout goldens in the effects goldens gate, which is stricter than the greps. Also drop the case list entries.
- **Second judge** (remove, net 69, risk low): The four fixtures (m8_trap_exit, issue_103 and both m8_spawn_per_op) each have a .out.expected golden. test-effects-goldens (C backend, in the light pool and run directly by linux-aarch64) builds each one, requires exit 0 and compares stdout byte for byte. That is stricter than the greps in the spawn_per_op recipes, and there are no skip entries. The separate issue_103 ASAN row is unaffected. Delete the recipes plus their 4 TEST_EFFECTS_CASES lines. Caveat: test-fast runs test-effects but not the goldens gate, so that dev shortcut stops covering them.
- **Second judge** (remove, net 69, risk low): Survivor is test-effects-goldens (tools/test-effects-goldens.sh). It is in the same tier1 light pool as test-effects, uses the C backend, and its skip list is empty. All four fixtures have .out.expected. It checks exit 0 and compares stdout byte for byte, which is stricter than the greps in the two spawn_per_op cases. It also runs on linux-aarch64 and, natively, on tier1-native. 65 recipe lines plus 4 TEST_EFFECTS_CASES entries. Known losses: stderr is no longer merged into the comparison, and `make test-fast` (test-effects without the goldens gate) no longer runs these four.

### 4526-4540  net 15, risk low, repeated-test-recipe
- **Claim** (P4-29, T4-redundant-test, 4526-4540): m8x_8_nursery_cap greps for 33 in a fixture the goldens gate already diffs exactly.
  - Evidence: examples/effects/m8x_8_nursery_cap.out.expected exists.
  - Copy that stays: tools/test-effects-goldens.sh:1
  - Defence: m8x_8_nursery_cap.out.expected exists, so the goldens gate is stricter than grep 33. Also drop the TEST_EFFECTS_CASES entry.
- **Second judge** (remove, net 16, risk low): m8x_8_nursery_cap.out.expected is compared exactly by test-effects-goldens, which subsumes the grep for 33.

### 4675-4689  net 15, risk low, redundant-fixture
- **Claim** (P7-9, T4-redundant-test, 4675-4689): test-effects-m8_9_supervision_pattern only greps '11' and '22'; test-effects-goldens builds and runs the same fixture and compares its full golden.
  - Evidence: tools/test-effects-goldens.sh walks every examples/effects/*.out.expected on the C backend with exit status and cmp; m8_9_supervision_pattern.out.expected exists. Difference: bin/kai build rather than a single TU.
  - Defence: test-effects-goldens (light pool, and linux-aarch64 CI) builds, runs and cmp-checks the full golden with exit status, which is stronger than grepping 11 and 22. No skip entry, no .env sidecar. Lost: single-TU build path. Also remove the TEST_EFFECTS_CASES entry.
- **Second judge** (remove, net 16, risk low): tools/test-effects-goldens.sh (C, light pool) builds the same fixture and compares the whole stdout golden '11\n22' plus exit status, which is stricter than the two greps. Also delete the TEST_EFFECTS_CASES entry.

### 4710-4725  net 16, risk low, redundant-fixture
- **Claim** (P7-10, T4-redundant-test, 4710-4725): test-effects-m8_fiber_discard only compiles, runs and diffs the golden for two fixtures already covered by test-effects-goldens.
  - Evidence: m8_fiber_discard(.yields).out.expected are both walked by the goldens harness (same C backend, registry pool light). Differences: bin/kai build vs single TU, stderr merged into the diff here.
  - Defence: Both goldens are walked by the harness in the same light pool, and a deadlock shows as timeout or nonzero exit. Lost: stderr merged into the diff and the single-TU kaic2+cc path. Remove the TEST_EFFECTS_CASES entry too.
- **Second judge** (remove, net 17, risk low): Both fixtures have .out.expected, no skip entry and no .env. test-effects-goldens (C, light) checks the same exit status and stdout.

### 4832-4896  net 65, risk low, redundant-fixture
- **Claim** (P7-11, T4-redundant-test, 4832-4896): The three signal targets (issue_107 + pending_before_await, sigwinch, await_parks) repeat what test-effects-goldens does through .driver sidecars.
  - Evidence: All four fixtures have .driver and .out.expected. The harness builds sigharness, passes the --sig args, sets KAI_TRACE_PARK=1 and checks exit status and stdout. Differences: bin/kai build vs single TU, stderr merged here.
  - Defence: All four fixtures have .driver and golden; the harness builds sigharness, passes the args and asserts exit status and stdout. Lost: stderr in the diff, single-TU build, and m8x running without KAI_TRACE_PARK (the harness sets it, a trace switch). Remove the TEST_EFFECTS_CASES entries.
- **Second judge** (remove, net 68, risk low): All four fixtures have goldens and .driver sidecars (sigharness, and --sig WINCH for the sigwinch one). The goldens harness sets KAI_TRACE_PARK=1 and asserts exit 0 and stdout, in the same pool. Count includes three TEST_EFFECTS_CASES entries.
- **Second judge** (remove, net 69, risk low): All four signal fixtures have .driver sidecars (sigharness, and --sig WINCH for sigwinch) and goldens. The goldens gate runs them under KAI_TRACE_PARK=1, asserts exit 0 and matches stdout exactly, with a run timeout the recipes lack. test-signal-trap-asan and SIGNAL_TRAP_FIXTURES are separate and stay. Delete the 3 recipes and their 3 list lines. test-fast no longer covers them.
- **Second judge** (remove, net 68, risk low): All four fixtures (issue_107, signal_pending_before_await, signal_sigwinch_trap with --sig WINCH, m8x_signal_await_parks) have .driver sidecars naming sigharness. test-effects-goldens builds tests/sigharness.c, requires exit 0, sets KAI_TRACE_PARK=1 and compares stdout exactly, in the same tier1 pool and C backend. test-signal-trap-asan is unaffected. 65 recipe lines plus 3 list entries. The rc-leak-skips.txt reason that mentions the 'test-effects block' needs rewording. `make test-fast` loses these cases.

### 4981-5025  net 45, risk low, redundant-fixture
- **Claim** (P7-12, T4-redundant-test, 4981-5025): test-effects-array_mutable_explicit and local_ref_masks_mutable add no assertion beyond compile, run and golden diff, which test-effects-goldens already does.
  - Evidence: All 16 listed fixtures have .out.expected under examples/effects. Differences: bin/kai build vs single TU, stderr merged here.
  - Defence: The recipes only compile, run and diff, and the listed fixtures have goldens that the harness walks with no skips. Lost: stderr merged into the diff and the single-TU build (some without --path, core auto-loads). Remove the TEST_EFFECTS_CASES entries.
- **Second judge** (remove, net 47, risk low): All 16 fixtures have goldens and are unskipped. The recipes only compile, run and diff, which test-effects-goldens does on the C backend. The survivor builds through kai build and compares stdout only; neither is what these recipes assert.

### 6919-6964  net 41, risk low, redundant-fixture
- **Claim** (P10-1, T4-redundant-test, 6919-6964): C recipes 1512-fn-name-hoist, 1127-borrow-hof and 1127-borrow-tco only build a perceus fixture, run it, diff the golden and (first two) bound `leaked<100`. rc-leak-gate already does this more strictly.
  - Evidence: tools/rc-leak-gate.sh builds every examples/perceus/*.kai on the C backend (`kai build`), runs it with KAI_THREADS=1, fails on stdout differing from .out.expected (lines ~300-320) and pins `leaked` exactly in tools/baselines/rc-leak/<name>. None of these fixtures is in rc-leak-skips.txt. It runs in tier1 (Makefile:623, 748, 758). Removal also needs the test-registry.txt, tier1-light-costs.txt and .PHONY entries dropped; fixtures and gate-variants rows stay. The same argument applies to P10-2..P10-12.
  - Copy that stays: tools/rc-leak-gate.sh:274
  - Defence: I could not defend it. All three fixtures are flat perceus programs with a golden, an exact pin (0:0, 0:0, 1:1) and no skip line. rc-leak-gate diffs stdout, fails a crash as NO-LEDGER and runs in tier1 shards 4/5 and in daily tier1-unsharded. Searched: Makefiles, test-registry, gate-variants, tools, CI, wiring audits. Differences: the recipes compile single-TU kaic2 output, and `make test` alone would lose them.
- **Claim** (X-make-targets-34, X1-duplicate, 6953-6964): test-perceus-1127-borrow-tco: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; the runner also fails on non-zero exit, so stack overflow is still caught.
- **Second judge** (remove, net 49, risk low): rc-leak-gate (tier1, C) builds, runs and diffs the three fixtures and pins exact leaked (0, 0, 1), stricter than <100. A stack overflow yields no ledger and fails the pin. It builds via kai build, possibly modular C. Count includes three registry rows.

### 6986-7019  net 28, risk low, redundant-fixture
- **Claim** (P10-2, T4-redundant-test, 6986-7019): 1130-borrow-pipe and 1130-hof-tail-drop check only golden output and `leaked<100`.
  - Evidence: Same fixtures are built, golden-diffed and exact-leak-pinned by rc-leak-gate (see P10-1).
  - Defence: Both fixtures are golden-diffed and pinned at 0:0 by rc-leak-gate, which is stricter than leaked<100. No other consumer of the targets beyond registry, costs and .PHONY.
- **Second judge** (remove, net 36, risk low): Both fixtures have goldens and 0:0 pins in rc-leak-gate, which fails on output drift, crash or any change in leaked. The -native targets stay.

### 7061-7228  net 128, risk medium, redundant-fixture
- **Claim** (P10-3, T4-redundant-test, 7061-7228): Nine single-fixture C recipes (1295, 1303, 1302, 1635, 1758, 1902, 1961-call-raw-border, 2032, owned-scope-unused-param) check only crash, golden output and at most a `leaked` bound.
  - Evidence: All fixtures are flat examples/perceus programs covered by rc-leak-gate with exact pins (e.g. call_raw_result_border_1961 bound 0 is pinned too). Their ASAN and native rows in stage2/gate-variants.txt name the fixtures directly and are unaffected.
  - Defence: All nine fixtures have a golden, an exact pin and no skip. The call_raw_border bound of 0 is pinned 0:0. Crash and stack loss surface as NO-LEDGER. ASAN and native rows name the fixtures directly.
- **Claim** (X-make-targets-35, X1-duplicate, 7061-7072): test-perceus-1295-borrow-slot-nested-arg: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Claim** (P10-27, C2-history, 7074-7079): 1303 comment: 'Pre-fix each such call leaked ... leaked≈15000'.
  - Evidence: Before/after measurements are history; the release rule is the durable part. The same pattern is at 7099-7103 (1302) and 7141-7144 (1758).
  - Defence: The before and after measurements are history. The release-on-skip-path rule stays.
- **Claim** (X-make-targets-36, X1-duplicate, 7127-7137): test-perceus-1635-goto-move-collision: same copied recipe; c-kind row with env=KAI_THREADS=1.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed with env=KAI_THREADS=1.
- **Claim** (X-make-targets-37, X1-duplicate, 7145-7155): test-perceus-1758-cond-exit-drop: same copied recipe; c-kind row with env=KAI_THREADS=1.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed with env=KAI_THREADS=1.
- **Claim** (P10-28, C2-history, 7157-7161): 1902 comment describes what the candidate walk used to miss. 7196-7201 (2032) does the same for the use scanner.
  - Evidence: 'was never a move-at-last-use candidate', 'had no arm'; describes removed behaviour.
  - Defence: Past-tense account of the old candidate walk. Keep the detector sentence (ledger bound and ASAN twin).
- **Claim** (X-make-targets-38, X1-duplicate, 7202-7212): test-perceus-2032-bang-operand-use: same copied recipe; c-kind row with env=KAI_THREADS=1.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed with env=KAI_THREADS=1.
- **Claim** (X-make-targets-39, X1-duplicate, 7218-7228): test-perceus-owned-scope-unused-param: same copied recipe; c-kind row with env=KAI_THREADS=1.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed with env=KAI_THREADS=1.
- **Second judge** (remove, net 177, risk low): All nine fixtures are in examples/perceus with goldens and exact C pins in rc-leak-gate, which covers output, crash, build failure and the leak bounds. The ASAN siblings are separate targets. Count includes nine registry rows.
- **Second judge** (remove, net 97, risk medium): Consolidate; do not just delete. The ASAN and native rows run on other gates or backends, so the C runs must survive. The range has 116 code lines in 9 identical compile/run/diff/bound recipes. fixture-gate.sh has no 'c' kind, so add one: a case arm, about 3 compile lines (-I ../stage2 -I ../stage0), a header line, GATE_C_TARGETS and its prerequisite line, about 8 lines. Then add 9 rows (env=KAI_THREADS=1; bound=leaked<100 on 1303, 1302 and 1902; bound=leaked<1 on 1961; no env on 1295). Net is about 116-9-8=99, less a little for TEST_CORE_CACHE plumbing. The 44 comment lines move with the rows, so trimming their history wording saves only a few. Claimed 128 is too high.
- **Second judge** (remove, net 140, risk low): No new c-kind rows are needed: fixture-gate.sh only has native and asan. The survivor is rc-leak-gate, run on C in tier1 shards 4 and 5 and again at -O2 in daily's tier1-unsharded. All nine fixtures have a tools/baselines/rc-leak pin and a golden, and none is skipped. It builds each one, runs it with KAI_THREADS=1, compares stdout, and requires the exact leaked count and zero growth, which is stricter than the `leaked<100` or `==0` bounds. A crash leaves no ledger and fails. The asan and native rows stay. Also delete the registry and cost rows and the .PHONY names; fixture headers already explain the bugs. Loss: plain `make test` no longer covers them without rc-leak-gate.

### 7236-7268  net 26, risk low, redundant-fixture
- **Claim** (P10-4, T4-redundant-test, 7236-7268): block-let-unused-alias and closure-capture-tail loop recipes only check crash and golden output.
  - Evidence: All six fixtures are in examples/perceus and are golden-diffed and leak-pinned by rc-leak-gate; ASAN rows in gate-variants.txt:173,177 are independent.
  - Defence: All six fixtures are pinned and golden-diffed by rc-leak-gate. The two *_FIXTURES variables are used only by these recipes (the variables and comments above go with them); ASAN rows list the files explicitly.
- **Second judge** (remove, net 35, risk low): All six fixtures are pinned with goldens in rc-leak-gate. The two FIXTURES make variables are used only by these recipes; the asan rows list paths explicitly.

### 7295-7351  net 44, risk low, redundant-fixture
- **Claim** (P10-5, T4-redundant-test, 7295-7351): switch-scrutinee-selftail, arm-branch-read and borrow-own check only golden output and a loose `leaked<100`.
  - Evidence: rc-leak-gate pins the exact leaked count of each (e.g. arm_branch_single_read_2138 is 4:4) and diffs the golden.
  - Defence: All ten fixtures have exact pins and goldens, stricter than leaked<100. The variables are used nowhere else.
- **Second judge** (remove, net 60, risk low): All fixtures of switch-scrutinee-selftail, arm-branch-read and borrow-own have goldens and exact pins, stricter than leaked<100. Their variables have no other users.

### 7385-7496  net 92, risk low, redundant-fixture
- **Claim** (P10-6, T4-redundant-test, 7385-7496): trmc-step-ledger, read-identity, spread-consumes, reuse-untaken-slot, reuse-nested-rebuild, branch-param-selftail and trmc-raw-operand-drop only diff the golden (the first also bounds `leaked<100`). The others set KAI_TRACE_RC=1 and never read the ledger.
  - Evidence: Every fixture is in examples/perceus, so rc-leak-gate diffs it and pins leaked exactly. Keep the REUSE_NESTED_REBUILD variable: stage2/Makefile:10517 uses it.
  - Defence: All thirteen fixtures are pinned and golden-diffed by rc-leak-gate, and only the first recipe reads the ledger. REUSE_NESTED_REBUILD is also used at stage2/Makefile:10517, so the variable must stay.
- **Claim** (X-make-targets-40, X1-duplicate, 7426-7436): test-perceus-spread-consumes: same copied recipe; c-kind row with env=.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed. The row needs env=KAI_TRACE_RC=1 env=KAI_THREADS=1; the counters are never read.
- **Claim** (X-make-targets-41, X1-duplicate, 7442-7452): test-perceus-reuse-untaken-slot: same copied recipe; c-kind row with env=.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Same as 40.
- **Claim** (X-make-targets-42, X1-duplicate, 7473-7483): test-perceus-branch-param-selftail: same copied recipe; c-kind row with env=.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Same as 40.
- **Claim** (X-make-targets-43, X1-duplicate, 7486-7496): test-perceus-trmc-raw-operand-drop: same copied recipe; c-kind row with env=.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Same as 40.
- **Second judge** (remove, net 118, risk low): Every fixture is pinned with a golden in rc-leak-gate, and ASAN rows stay. REUSE_NESTED_REBUILD (line 7457) must remain: Makefile:10517 uses it for the native ASAN target.
- **Second judge** (remove, net 78, risk low): Same consolidation, with the 'c' backend cost counted under K86. There are 86 code lines, replaced by 7 rows (comma fixture lists; bound=leaked<100 only for the step-ledger row). The REUSE_NESTED_REBUILD variable must stay because test-perceus-nested-reuse-asan-native uses it (stage2/Makefile:10517). The ASAN rows carry 'tolerate', so they do not replace these C runs. 86-7-1=78, not 92. Standalone, without K86's harness work, it would be about 70.
- **Second judge** (remove, net 115, risk low): Checked every fixture in all seven recipes, including the 4, 5 and 3 entry lists: each has an exact rc-leak pin and a golden, and none is skipped. rc-leak-gate runs them under the same conditions (C, KAI_TRACE_RC=1, KAI_THREADS=1), compares stdout and pins leaked exactly, which is stricter than the only bound here (trmc-step-ledger <100). The asan and native rows in gate-variants.txt stay. The list variables have no other user. Also delete the 7 registry and 7 cost rows.

### 7534-7544  net 11, risk low, redundant-fixture
- **Claim** (P10-7, T4-redundant-test, 7534-7544): pipe-borrowed-slot-alignment only diffs the golden.
  - Evidence: rc-leak-gate builds and diffs examples/perceus/pipe_borrowed_slot_alignment.kai and pins its ledger.
  - Defence: pipe_borrowed_slot_alignment is golden-diffed and pinned at 0:0 by rc-leak-gate; no other consumer found.
- **Claim** (X-make-targets-44, X1-duplicate, 7534-7544): test-perceus-pipe-borrowed-slot-alignment: same copied recipe; c-kind row with env=.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Same as 40.
- **Second judge** (remove, net 12, risk low): pipe_borrowed_slot_alignment has a golden and a 0:0 pin in rc-leak-gate. The recipe never reads its RC trace.

### 7592-7666  net 56, risk low, redundant-fixture
- **Claim** (P10-8, T4-redundant-test, 7592-7666): borrow-homonym, 1961-trmc-real-elision, 1768-move-gate-positions and 1771-borrow-raw-scrutinee check only compile, golden output and loose leak bounds (<50000, <2000).
  - Evidence: rc-leak-gate compiles the same C (so the 1771 undeclared-symbol failure still shows as BUILD-FAIL), diffs goldens and pins leaked exactly.
  - Defence: All fixtures are pinned. An undeclared-symbol C error shows as BUILD-FAIL. The 1961 real-elision recipe comment says leaked is about 40,001 while the pin is 1:1, so the <50000 bound is far looser than the gate.
- **Claim** (X-make-targets-45, X1-duplicate, 7656-7666): test-perceus-1771-borrow-raw-scrutinee: same copied recipe; c-kind row with env=KAI_THREADS=1.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed with env=KAI_THREADS=1.
- **Second judge** (remove, net 79, risk low): All fixtures of the four targets are pinned with goldens. The exact pins beat the <50000 and <2000 bounds, and the 1771 C compile failure shows as BUILD-FAIL in the gate.

### 7717-7730  net 14, risk low, redundant-fixture
- **Claim** (P10-9, T4-redundant-test, 7717-7730): 1783-interp-intern-leak checks golden output and `leaked<100`.
  - Evidence: rc-leak-gate pins interp_intern_leak_1783 exactly and diffs its golden.
  - Defence: interp_intern_leak_1783 is pinned 0:0 and golden-diffed.
- **Second judge** (remove, net 15, risk low): interp_intern_leak_1783 is pinned 0:0 with a golden in rc-leak-gate, stricter than leaked<100. The native target stays.

### 8083-8083  net 1, risk low, masked-gate
- **Claim** (P10-18, G1-dead, 8083-8083): `grep -q 'kaix_fixed_vec_idx' build/s2-1480fv.c || true; \` has no effect.
  - Evidence: Its status is discarded and it prints nothing. The real check is the recompile and grep at 8084-8086.
  - Defence: grep -q with `|| true` produces no output and no status. The next command recompiles and performs the real check.
- **Claim** (X-gates-make-9, G1-dead, 8083-8083): `grep -q 'kaix_fixed_vec_idx' build/s2-1480fv.c || true` asserts nothing.
  - Evidence: The status is discarded and -q prints nothing. The real assertion for the dynamic-index bounds check is the kaic2 | grep -q pipeline on the next lines.
  - Defence: `grep -q ... || true` has no effect on status or output. The bounds-check assertion is the separate kaic2 | grep -q pipeline on the following lines, against a different fixture. Found no consumer of this line.
- **Second judge** (remove, net 1, risk low): `grep -q ... || true` has no output and no effect. The next command on the dynamic-index fixture is the real assertion for kaix_fixed_vec_idx.

### 8238-8320  net 63, risk low, redundant-fixture
- **Claim** (P10-11, T4-redundant-test, 8238-8320): 1394-byte-box, 1315, 1355 and 1328 recipes check golden output and `leaked<100` only. The plain C fixed-vec/linalg output recipes at 8027-8037, 8128-8138, 8164-8174 and 8200-8210 (44 more lines) are the same case.
  - Evidence: All are flat examples/perceus fixtures; rc-leak-gate diffs them and pins the exact leaked count.
  - Defence: All nine fixtures, plus the plain C fixed-vec and linalg ones, have exact pins and goldens. The extra C recipes contain no IR or C-text greps. KAI_THREADS differences do not matter for these single-threaded programs.
- **Claim** (X-make-targets-57, X1-duplicate, 8238-8248): test-issue-1394-byte-box: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Second judge** (remove, net 87, risk low): All fixtures of 1394, 1315, 1355 and 1328 are in examples/perceus with goldens and exact pins. ASAN and native siblings stay. The extra recipes mentioned outside the range were not judged.
- **Second judge** (remove, net 57, risk low): In 8238-8320, 61 code lines in four recipes become 4 'c' rows (merge for 1394; bound=leaked<100 for 1315, 1355 and 1328; KAI_THREADS=1 only for 1315; 1328 keeps its five fixtures in one row), so about 57. It depends on the 'c' backend from K86. The four fixed-vec/linalg C recipes the claim also names (44 lines) would save about 40 more as merge rows; they are not counted here. Their native halves with IR greps stay.
- **Second judge** (remove, net 125, risk low): Covers the union: the 1394, 1315, 1355 and 1328 recipes plus the plain C halves of 1481, 1491, 1518 and 1517. All 13 fixtures have an rc-leak pin and golden and are not skipped, so rc-leak-gate (tier1, C) fails on the same build, crash, output or leak breakage. 1355 and 1328 would run only at KAI_THREADS=1; no spawn or mailbox use was found in the ones checked. Keep the native halves, the 1480 shapes recipes (they grep the emitted C) and the comments heading the native targets. Also delete the 8 registry and 8 cost rows.

### 8411-8429  net 19, risk low, redundant-fixture
- **Claim** (P10-13, T4-redundant-test, 8411-8429): test-perceus-1053-nested-rotation-reuse runs the same program as the 1164 native gate with a much looser bound. Its `alloc_total<1000000` cannot catch the regression its comment describes (a tripled count, about 300k).
  - Evidence: Comment-stripped nested_rotation_reuse_1053.kai and balance_token_donation_1104.kai have identical md5 (8ff3c44d...). 8467-8483 builds that program natively, diffs output and requires alloc_total<150000 and no reuse_freed, so it fails under anything 1053 would catch.
  - Copy that stays: stage2/Makefile:8467
  - Defence: Confirmed: the fixtures are identical once comments are stripped. 1164 uses the same native build and env, diffs output and requires alloc_total<150000 with no reuse_freed, all stricter than <1000000. Both are native-gates-2. The fixture itself is also listed in tools/rc-detector-corpus.txt.
- **Second judge** (remove, net 26, risk low): nested_rotation_reuse_1053 is identical code to balance_token_donation_1104 (only comments differ, same golden). test-perceus-1164-cross-call-donation runs it natively in the same pool with alloc_total<150000, stricter than <1000000.

### 8644-8702  net 42, risk low, redundant-fixture
- **Claim** (P10-12, T4-redundant-test, 8644-8702): 1156-raw-widen, 1157-full-mask and 1160-de-opaque (and 1136 at 8522-8533, 12 more lines) are C golden diffs only.
  - Evidence: rc-leak-gate runs the same examples/perceus fixtures on C with golden diff; the -native twins are rows in gate-variants.txt:407,413,521,523.
  - Defence: All fixtures are pinned and golden-diffed on C by rc-leak-gate. 1157 and 1160 sit in the native-gates-2 pool, so their C recipes run only in tier1-native, and tier1 already covers C. The range also holds the #882 comment handled in P10-23.
- **Claim** (X-make-targets-58, X1-duplicate, 8644-8654): test-perceus-1156-raw-widen: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Claim** (X-make-targets-59, X1-duplicate, 8662-8672): test-perceus-1157-full-mask: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; it skips TEST_CORE_CACHE, which affects speed only.
- **Second judge** (remove, net 50, risk low): The 1156, 1157 and 1160 fixtures are all pinned with goldens in rc-leak-gate (C, tier1, same triggers as tier1-native, where 1157 and 1160 run). Native twins stay. Keep the unrelated #882 comment that sits inside the range.

### 8824-8826  net 3, risk low, test-cannot-fail
- **Claim** (X-gates-make-8, T1-cant-fail, 8824-8826): The 'truthy survived in spin' KIR negative grep searches for a string the KIR dump never prints.
  - Evidence: kprim_text (kir_syms.kai:19+) and kir_dump.kai have no 'truthy' string; kaix_truthy is added by the C printer (kir_c_fn.kai:122) and native emitter only. The boxed twin kir_while_boxed_cond_1414 dumps `condbr .t3` on a box with no 'truthy'. The neighbouring `: i1 = prim i!=` positive check and bool.box check carry the claim.
  - Defence: Searched stage2/compiler for 'truthy' string literals: only kir_c_fn.kai:122 (C printer), emit_native_term.kai:957 and a symbol list in kir_lin_model.kai. The KIR dump never produces it, and the dumped spin body has none. The neighbouring `: i1 = prim i!=` positive check and the bool.box check carry the claim.
- **Second judge** (remove, net 3, risk low): The KIR lowering builds no truthy symbol and the dump prints 'condbr <val>'. kaix_truthy appears only in the C and native translators and the linearity model. The bool.box check remains.

### 9147-9154  net 3, risk low, masked-gate
- **Claim** (P13-4, H1-masked-gate, 9147-9154): test-native-test-runner-950 passes when the KAI_TRACE_RC line is missing, so the claimed RC balance check is skipped silently.
  - Evidence: `if [ -n "$leaked" ] ... else echo "... OK (... no RC trace line — KAI_TRACE_RC inert)"`, although the run sets KAI_TRACE_RC=1. The sibling gates (issue-1331, field-read) fail on a missing line.
  - Defence: Ran the fixture with installed kai 0.210.2 (may differ from the clone) on C and native with KAI_TRACE_RC=1: the trace line with leaked=0 is printed. The inert arm can only hide a lost line. Side note: that report shows alloc_total=0, so the balance check itself is weak.
- **Second judge** (remove, net 3, risk low): The RC report is env-gated at exit, so a missing line should fail; the else branch reports OK. A scratch run with installed kai 0.210.2 did print the line, but with alloc_total=0, so the leak check itself may be vacuous.

### 9239-9246  net 8, risk low, test-cannot-fail
- **Claim** (P13-3, T1-cant-fail, 9239-9246): test-issue-678-stdout-buffered cannot detect the buffering regression it names; a normal exit flushes anyway.
  - Evidence: Its own comment (9234-9235): 'this golden also passes pre-fix'. The fixture header says the SIGTERM guarantee is checked by tools/test-runtime-io.sh, run by test-runtime-io. Removing the target also means dropping it from .PHONY and test-fast.
  - Defence: test-runtime-io does not run this fixture, but its stdout_before_sleep (SIGTERM) and stdout_many_lines (redirected output) checks cover the behaviour. Both targets are light rows in test-registry.txt. The only other reference to the fixture is this target. Removal also touches .PHONY, test-fast, test-registry.txt, tools/tier1-light-costs.txt and the fixture files.
- **Claim** (X-make-targets-60, X1-duplicate, 9239-9246): test-issue-678-stdout-buffered: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; the kill -TERM step the comment mentions does not exist in the recipe, and stdout still goes to a file in the runner.
- **Second judge** (remove, net 23, risk low): The recipe comment admits it passes without the fix, and the kill -TERM step it mentions does not exist. test-runtime-io (light, C) checks the signal-time flush (stdout_before_sleep) and redirected line output (stdout_many_lines). The count includes the comment and registry row.

### 10893-10899  net 2, risk low, masked-gate
- **Claim** (P13-10, H1-masked-gate, 10893-10899): test-modular-build accepts a case whose golden is missing.
  - Evidence: `else echo "modular OK $name (no golden, linked + ran clean)"`. Every entry of MODULAR_FIXTURES resolves to a golden today, so the arm only hides a deleted or renamed one.
  - Defence: Resolved all 15 MODULAR_FIXTURES, including the main.out.expected fallback: each has a golden. The diff should be unconditional.
- **Second judge** (remove, net 4, risk low): All 15 MODULAR_FIXTURES resolve to a golden, so the no-golden OK branch is only a way to pass silently. A plain diff already fails on a missing file.

### 10937-10979  net 27, risk low, repeated-test-recipe
- **Claim** (P13-21, X1-duplicate, 10937-10979): Four cross-module single-TU gates (963, 1426, 1852, 1870) repeat the same recipe.
  - Evidence: Bodies differ only in the fixture directory and output stem; 1870 uses ./$(TARGET) where the others use $(KAIC2).
  - Defence: Identical apart from directory and stem. The 1870 use of ./$(TARGET) only drops $(EDITION_FLAG) from KAIC2 := ./$(TARGET) $(EDITION_FLAG). The separately defined -native targets are unaffected.
- **Claim** (X-make-targets-68, X1-duplicate, 10937-10946): test-issue-963-cross-module-mono: same copied recipe; c-kind row (main.out.expected is already the runner convention).
  - Evidence: Template match; the c kind must resolve sibling modules (--path of the fixture dir).
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; the c kind must add --path of the fixture directory.
- **Claim** (X-make-targets-69, X1-duplicate, 10948-10957): test-issue-1426-cross-module-derive-show: same copied recipe; c-kind row.
  - Evidence: Template match; needs sibling-module resolution.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Same as 68; the native-modular sibling is a different path and stays.
- **Claim** (X-make-targets-70, X1-duplicate, 10959-10968): test-issue-1852-cross-module-derive-json: same copied recipe; c-kind row.
  - Evidence: Template match; needs sibling-module resolution.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Same as 68.
- **Claim** (X-make-targets-71, X1-duplicate, 10970-10979): test-issue-1870-derive-json-contested-field: same copied recipe; c-kind row.
  - Evidence: Template match; needs sibling-module resolution.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Same as 68.
- **Second judge** (remove, net 27, risk low): The four recipes (stage2/Makefile:10937-10979) differ only in the fixture directory, output names and message text, and each target name is test- plus the directory name, so one static pattern rule on $* serves all four. The claimed 'c-kind row' does not exist: fixture-gate.sh accepts only native and asan and passes no --path for the fixture. 1870 uses ./$(TARGET) without EDITION_FLAG, so unifying on $(KAIC2) adds the flag there.
