# dup: stage2

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/Makefile`

### 676-866  net 75, risk medium, duplicate-logic
- **Claim** (P1-7, X1-duplicate, 676-866): Six module targets (collision, derive-export, const-export, transitive-privacy, uom-privacy, privacy-matrix) repeat the same compile, cc, run, diff block over examples/modules/<d>. Their negative halves repeat the same rc check and line-by-line grep loop. One define taking a directory list (positive and negative) would serve all.
  - Evidence: Bodies at 678-690, 709-721, 731-742, 768-779, 797-808 and 838-850 differ only in build prefix, message label and --path. Negative loops at 752-756, 817-822 and 859-864 are identical apart from the label.
  - Defence: The blocks are the same compile, cc, run, diff and negative grep loop. No existing runner covers C multi-file rows (gate-variants is native/asan only). A shared define needs parameters for directory list, label, build prefix and the extra --path ../stdlib used by derive-export and const-export. Keep target names, which test-registry uses. The count excludes comments claimed by P1-22 to P1-24.
- **Claim** (P1-22, C2-history, 691-697): Tombstone recipe comment about a removed upfront rejection and a fixture moved elsewhere. It names issue and PR numbers and a `test-shadowing` target that does not exist.
  - Evidence: No `^test-shadowing:` rule in stage2/Makefile; only test-shadowing-*-native variants exist in the registry.
  - Defence: Tombstone narrative. The moved fixture does run, through examples/shadowing/FIXTURES (test-dir-shadowing), but no test-shadowing target exists.
- **Claim** (P1-23, C2-history, 699-705): Issue number and account of the earlier bug (`previously hid the type`). Only the coverage description needs to stay.
  - Evidence: CLAUDE.md bans issue numbers and narrative in comments.
  - Defence: Issue number and past-bug account. Keep the description of the three shapes covered. Delete only the history lines, not the whole range.
- **Claim** (P1-24, C2-history, 723-765): Bug-story comments (`matched every other pub form but DConst`, `Before the fix ...`, issue #565).
  - Evidence: Lines 723-726 and 759-764 describe past behaviour, not what the targets assert.
  - Defence: History is confined to comment lines 723-726 and 759-764. The rest of the range is live recipe. Keep what each target asserts.
- **Second judge** (remove, net 62, risk medium): The six module targets share one positive compile/cc/run/diff loop and one negative grep -q loop. A define taking the prefix, positive and negative directory lists and an optional --path ../stdlib covers them; keep the target header lines so audit-test-wiring still sees them. The tombstone comment naming a nonexistent test-shadowing target and the bug-story comments can also be trimmed.
- **Second judge** (remove, net 75, risk low): The six recipes run the same compile, cc, run and diff block, and the three negative loops are the same rc check plus grep loop. A positive and a negative define taking label, build prefix, directory list and path arguments covers them without flags. Keep the target names (registry and costs files list them), and keep --path ../stdlib only where it is today (derive-export, const-export). The comment at 691-697 is stale: neither test-shadowing nor the export_ambiguous_constructor fixture exists. The count includes the defines and call sites.
- **Second judge** (remove, net 90, risk low): The positive and negative recipes differ only in label, build prefix, directory list and whether --path ../stdlib is passed (derive-export and const-export only, so make it an argument). A drafted modules_pos/modules_neg pair with lists and target headers is 55 lines against 141 code lines, plus the stale tombstone comment (it names a nonexistent test-shadowing target) and bug-history trims. Keep literal `test-...:` headers with $(call ...) in the recipe, because audit-test-wiring.sh greps for them.

### 1016-1132  net 38, risk low, duplicate-logic
- **Claim** (P1-28, C2-history, 1016-1132): Milestone and issue tags plus past-bug narration on the module-path, loop, reader, foreign-prelude, 672 and 1263 gates.
  - Evidence: Lines 1016, 1041, 1052, 1073, 1089-1093 (`fired and dropped the binder`) and 1127-1128 (`Both backends emitted the lone pop`).
  - Defence: Tags and narrative can go, but the rationale stays: the var escape check and interp spans (1089-1093), and why native-vs-C parity cannot see the 1263 shape so a golden is needed (1122-1128). The range is mostly live recipes.
- **Claim** (P1-8, X1-duplicate, 1043-1119): test-loop, test-reader, test-writer, test-foreign-prelude, test-issue-672 and test-issue-1194 are the same single-file compile, cc, run, diff recipe with only paths and labels changed.
  - Evidence: Recipes at 1043-1050, 1055-1062, 1064-1071, 1080-1087, 1095-1102 and 1108-1119 share the same commands and flags.
  - Defence: Same single-file recipe. gate-variants has no C run+diff row kind, so a new define must be subtracted. The define must take --path (loop, reader and writer only) and keep full fixture paths so audit-golden-wiring still sees the goldens. Comments and target names stay.
- **Claim** (X-make-targets-21, X1-duplicate, 1043-1050): test-loop: single-fixture C compile/run/diff copy; one row once fixture-gate.sh gets a c kind (it has only native and asan).
  - Evidence: Strict template match; golden is the .out.expected sibling; registry row keeps the name.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Plain compile, cc, run and diff; no other consumer of its outputs. Needs a new 'c' kind in fixture-gate.sh and the Makefile (one-time cost of some 20 lines, passing CPPFLAGS_CORE and TEST_CORE_CACHE).
- **Claim** (X-make-targets-22, X1-duplicate, 1055-1062): test-reader: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs the c kind.
- **Claim** (X-make-targets-23, X1-duplicate, 1064-1071): test-writer: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs the c kind.
- **Claim** (X-make-targets-24, X1-duplicate, 1080-1087): test-foreign-prelude: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed. No --path originally; adding ../stdlib should be harmless.
- **Claim** (X-make-targets-25, X1-duplicate, 1095-1102): test-issue-672: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs the c kind.
- **Claim** (X-make-targets-26, X1-duplicate, 1108-1119): test-issue-1194-reassigned-record-field-in-interp: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs the c kind.
- **Second judge** (remove, net 38, risk low): loop, reader, writer, foreign-prelude, 672 and 1194 are the same single-fixture C compile/run/diff recipe. A canned recipe taking source, golden, output name and label replaces them, without the proposed c kind in fixture-gate.sh. Keep the target names, leave the 1263 timeout gate alone, and trim the past-bug narration.

### 1793-1875  net 45, risk medium, duplicate-logic
- **Claim** (P1-9, X1-duplicate, 1793-1875): Five native-modular targets (1426, 1852, 1869, 1870, const-export-native) repeat one copy-to-work-dir, emit, link with runtime_llvm.c, run and diff recipe.
  - Evidence: 1793-1806, 1808-1821, 1826-1840, 1844-1857 and 1862-1875 differ only in fixture path, build tag and label.
  - Defence: Five copy, emit, link, run, diff recipes. They are not identical: 1869 and 1870 omit --edition (see P1-B2), and 1869 copies one file renamed to main.kai with a differently named golden. A define must handle the copy step, and merging with $(KAIC2) changes what those two test.
- **Claim** (X-make-targets-8, X1-duplicate, 1808-1821): Native-modular emit, link, run and diff block copied from the 1426 target.
  - Evidence: Differs only in fixture directory and build names; one define with call sites replaces it.
  - Copy that stays: stage2/Makefile:1793
  - Defence: Body matches 1793 except directory and build names. A define preserves both target names; fixture-gate cannot express it since it does not use native-modular emission.
- **Claim** (X-make-targets-9, X1-duplicate, 1826-1840): Same native-modular block as 1426, for a single-file fixture.
  - Evidence: Only the copy step, golden name and ./$(TARGET) spelling differ.
  - Copy that stays: stage2/Makefile:1793
  - Defence: Same emit, link and diff; the define needs a parameter for the single-file copy and golden name. KAIC2 is ./$(TARGET) plus EDITION_FLAG, so behaviour matches.
- **Claim** (X-make-targets-10, X1-duplicate, 1844-1857): Same native-modular block as 1426.
  - Evidence: Differs only in fixture directory and build names.
  - Copy that stays: stage2/Makefile:1793
  - Defence: Same recipe as 1793 apart from names and ./$(TARGET) spelling.
- **Claim** (X-make-targets-11, X1-duplicate, 1862-1875): Same native-modular block as 1426 (modules-const-export-native).
  - Evidence: Differs only in fixture directory and build names.
  - Copy that stays: stage2/Makefile:1793
  - Defence: Same recipe as 1793 apart from names.
- **Second judge** (remove, net 45, risk medium): The five native-modular targets repeat the same work-dir, emit, link with runtime_llvm.c, run and diff recipe. A define needs only the name, build tag, copy command and golden. 1869 and 1870 call ./$(TARGET) rather than $(KAIC2), so unifying adds the edition flag to them.

### 2251-2264  net 13, risk low, duplicate-logic
- **Claim** (X-make-targets-14, X1-duplicate, 2251-2264): test-ffi-extern-c-asan is a single-fixture ASAN compile, run and diff that a gate-variants asan row covers.
  - Evidence: The runner captures stderr apart from stdout, so the makecontext noise filter is unneeded. The original also diffed stderr, a small loss to check.
  - Copy that stays: tools/fixture-gate.sh:1
  - Defence: The golden is only the two stdout lines, so dropping the merged stderr and the makecontext filter loses nothing. The runner omits -Wno-absolute-value, which only affects warnings.
- **Second judge** (remove, net 17, risk low): One asan row for ffi_extern_c_basic in gate-variants.txt does the same C emit, ASAN+UBSan build, run and golden diff under the same target name. The missing -Wno-absolute-value only affects warnings, and the fixture has no fibers, so the makecontext filter is irrelevant.

### 2303-2337  net 32, risk low, duplicate-logic
- **Claim** (P4-23, X1-duplicate, 2303-2337): test-prelude-qualified-call and test-issue-219-modcall re-implement the test-stdlib-fixture-% recipe for two fixtures that line 3338 filters out of it.
  - Evidence: Same flags ($(TEST_CORE_CACHE) --path ../stdlib), same cc line, same .out.expected diff as lines 3374-3406. Both fixtures and their _lib modules are in examples/stdlib; dropping them from the filter-out covers them.
  - Copy that stays: stage2/Makefile:3374
  - Defence: Same flags, cc line and golden diff as test-stdlib-fixture-%. Removing also needs the filter-out at 3338 (and 3289), .PHONY, test-fast, test-registry.txt and cost rows. No other caller found.
- **Claim** (X-make-targets-27, X1-duplicate, 2309-2318): test-prelude-qualified-call: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed. STDLIB_FIXTURES excludes this fixture, so the row is its only runner and must remain.
- **Claim** (X-make-targets-28, X1-duplicate, 2328-2337): test-issue-219-modcall: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed. Also excluded from the stdlib pool, so the row must remain.
- **Second judge** (remove, net 32, risk low): test-stdlib-fixture-% uses the same flags and golden diff. Dropping the two names from the filter-out makes test-stdlib-fixture-qualified_call_in_prelude and -issue_219_typer_modcall fail on the same breakage. Also remove the entries in test-registry.txt, test-fast, .PHONY and tier1-light-costs.

### 2925-2950  net 23, risk low, duplicate-logic
- **Claim** (X-make-targets-13, X1-duplicate, 2925-2950): test-log-asan is hand-written but expressible as one asan row in gate-variants.txt.
  - Evidence: Same compile flags and ASAN/UBSan env as the runner. The four timestamp-line greps map to stderr-match= options.
  - Copy that stays: tools/fixture-gate.sh:1
  - Defence: The runner's asan row has the same compile and sanitizer env, diffs stdout, and stderr-match covers the four regexes with ~ for spaces. The target name in TIER1_ASAN_LEGS is kept. LOG_DEFAULT_FIXTURES at 2923 also goes.
- **Second judge** (remove, net 23, risk low): fixture-gate asan rows already do sanitizer grep, stdout golden diff and stderr-match regexes, with ~ for spaces. One row with four stderr-match options keeps every assertion under the same target name.

### 2970-2989  net 14, risk low, duplicate-logic
- **Claim** (P4-36, X1-duplicate, 2970-2989): test-monitor-ref-asan and test-perceus-asan are the same ASAN pool-off loop differing in directory, fixture list and build prefix.
  - Evidence: Compare 2972-2989 with 2997-3012: same CC flags, ASAN_OPTIONS, rc handling and diff. The native siblings already share tools/asan-native-fixtures.sh.
  - Copy that stays: stage2/Makefile:2995
  - Defence: Same flags, ASAN options and checks; differences are directory, prefix, list and what is printed on failure. A shared script or define works. The fixtures and both targets must remain.
- **Second judge** (remove, net 14, risk low): The two ASAN pool-off loops (KAI_THREADS=1) differ only in label, prefix, directory and fixture list; failure output differs trivially. One define serves both and keeps the fixture variables shared with the native siblings.

### 3074-3081  net 6, risk low, duplicate-logic
- **Claim** (X-make-targets-29, X1-duplicate, 3074-3081): test-time: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed. examples/time's manifest has only: duration_operators, so main.kai has no other runner.
- **Second judge** (remove, net 6, risk low): test-time is the same single-fixture recipe as K5 and should use the same canned recipe. The proposed c kind in fixture-gate does not exist, so the saving is only through that recipe.

### 3132-3157  net 18, risk low, duplicate-logic
- **Claim** (P4-35, X1-duplicate, 3132-3157): test-mutate-return-shapes is a copy of test-mutate-negate-shapes with the operator name, fixture and minimum count changed.
  - Evidence: Lines 3111-3130 and 3138-3157 match line for line after substituting negate/return and 4/10.
  - Copy that stays: stage2/Makefile:3109
  - Defence: Line-for-line copy of the negate target with operator, fixture and minimum changed. A define with three parameters preserves behaviour; keep the two-line comment on return.
- **Second judge** (remove, net 18, risk low): The return and negate mutate gates are identical except for operator name, fixture path and minimum count (10 against 4). A three-parameter define preserves all the checks and messages.

### 3743-3796  net 22, risk low, duplicate-logic
- **Claim** (P4-30, X1-duplicate, 3743-3796): Five compile-accepts targets (row_match_higher_order, row_pure_to_effectful, op_call_basic, handle_alias, handle_removes_effect) differ only in fixture name and message.
  - Evidence: Each is kaic2 $f > c 2> err && echo OK || fail, inside a one-item for loop. One pattern rule or list covers them.
  - Copy that stays: stage2/Makefile:3743
  - Defence: The five compile-accepts targets are identical apart from name and message; handle_basic inside the range uses --ast and stays. A define keeps one target per case for make -j; net saving is nearer 25 than 38.
- **Second judge** (remove, net 22, risk low): The five compile-accepts targets differ only in fixture and OK/FAIL text. One canned recipe keeps each target line and message and drops the single-item for loops.

### 4189-4236  net 24, risk low, duplicate-logic
- **Claim** (P4-32, X1-duplicate, 4189-4236): block_sender and the two issue_763 targets are the same compile, run with KAI_THREADS, diff recipe repeated.
  - Evidence: Bodies at 4192-4202, 4209-4219 and 4225-4235 differ only in fixture, thread count and message; same shape as 4125-4139.
  - Copy that stays: stage2/Makefile:4125
  - Defence: Same recipe three times, differing in fixture, KAI_THREADS (1 versus 8, which must be preserved) and message. A shared define saves about 25 lines. The cited keep copy at 4125 would disappear under P4-27.
- **Second judge** (remove, net 24, risk low): The three targets are the same compile, run with KAI_THREADS and diff recipe. Only the fixture list, thread count (1, 1, 8) and messages differ, so a canned recipe preserves behaviour.

### 4441-4508  net 45, risk low, duplicate-logic
- **Claim** (P4-33, X1-duplicate, 4441-4508): Four rejection targets (fiber_escapes, fiber_in_result, pid_escapes, fiber_in_sum) are copies of the expected-diagnostic loop at 4050-4068.
  - Evidence: The loop bodies are identical except the success message; one fixture list covers all, including 4593-4610.
  - Copy that stays: stage2/Makefile:4050
  - Defence: The four rejection loops match apart from the message. Use a static pattern rule rather than one loop, to keep per-case make -j fan-out.
- **Second judge** (remove, net 45, risk low): The four rejection targets are the same expected-diagnostic loop with grep -qF, differing in fixture list and success message. One canned recipe keeps the target names used by TEST_EFFECTS_CASES.

### 4542-4572  net 14, risk low, duplicate-logic
- **Claim** (P4-34, X1-duplicate, 4542-4572): brand_through_match and brand_generic_roundtrip_ok are identical compile, run, grep-one-line targets.
  - Evidence: 4545-4555 and 4561-4571 differ only in fixture, expected number and message.
  - Copy that stays: stage2/Makefile:4510
  - Defence: Identical compile, run and grep targets apart from fixture, number and message. Both fixtures' behaviour would be preserved by a parametrised recipe.
- **Second judge** (remove, net 28, risk low): Both recipes have exactly the shape of test-effects-stdout-specs: same --path, cc line, 2>&1 run and grep -q. Each becomes one spec row (^123$, ^7$); delete the two targets and their TEST_EFFECTS_CASES entries. No outside consumer of the target names, only docs that cite the fixtures.

### 5181-5230  net 28, risk low, duplicate-logic
- **Claim** (P7-16, X1-duplicate, 5181-5230): Three file_stream recipes are the compile, run, grep-one-line shape that test-effects-stdout-specs already tabulates.
  - Evidence: roundtrip, mock and open_missing each grep one pattern; only roundtrip adds C wiring greps. Adding rows (plus those greps) removes the copies.
  - Defence: mock and open_missing fit the stdout-specs table (which adds --path ../stdlib). roundtrip has five C wiring greps that the table cannot express, so it should stay or keep those greps. TEST_EFFECTS_CASES entries go with the removed targets.
- **Second judge** (remove, net 28, risk low): file_stream_mock and file_stream_open_missing fit stdout-specs as two rows. The only difference is that specs add --path ../stdlib, which these fixtures do not test the absence of. Keep file_stream_roundtrip: it also greps the emitted C for five kaix_ symbols.

### 5717-5767  net 18, risk low, duplicate-logic
- **Claim** (P7-17, X1-duplicate, 5717-5767): test-demos-core and test-aspirational are the same loop over examples/<dir>/<name>/<name>.kai; only the root directory, list and optional .in differ.
  - Evidence: Lines 5718-5740 and 5751-5767 run identical existence checks, kaic2, cc, run and diff steps.
  - Defence: The bodies match apart from directory, list, label, file prefix and the optional .in branch, a superset that also works for aspirational. A shared define keeps both registry target names.
- **Claim** (P7-32, C2-history, 5742-5747): Milestone and reviewer narrative on test-aspirational.
  - Evidence: 'm12.8.x post-Core REOPEN — Eric level 3', 'the milestone did not anticipate'.
  - Defence: Milestone and reviewer narrative. Keep that these demos exercise feature combinations to probe the typer.
- **Second judge** (remove, net 18, risk low): One define taking label, root/output prefix and list covers both loops; the optional .in branch is harmless for aspirational. fixture-dir cannot replace it (nested layout, stdin). Trim the milestone comment too. Top-level Makefile calls test-demos-core, so keep the target names.

### 6017-6024  net 7, risk low, duplicate-logic
- **Claim** (X-make-targets-30, X1-duplicate, 6017-6024): test-tco: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Second judge** (remove, net 7, risk low): Pure compile, cc, run, diff golden. A c backend in tools/fixture-gate.sh makes it one gate-variants row with the same target name. The added --path ../stdlib is harmless. Depends on the c kind, whose cost is counted in K77.

### 6036-6043  net 7, risk low, duplicate-logic
- **Claim** (X-make-targets-31, X1-duplicate, 6036-6043): test-tco-regression: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Second judge** (remove, net 7, risk low): Pure golden recipe, same as K68: one c-kind row. Keep the explanatory comment. c-kind helper counted in K77.

### 6053-6060  net 7, risk low, duplicate-logic
- **Claim** (X-make-targets-32, X1-duplicate, 6053-6060): test-tco-zero-arg: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Second judge** (remove, net 7, risk low): Pure golden recipe: one c-kind row. c-kind helper counted in K77.

### 6199-6366  net 70, risk medium, duplicate-logic
- **Claim** (P7-18, X1-duplicate, 6199-6366): Hand-written C-side ledger gates (map-pipe leak, pipe fusion variants) repeat one recipe: build, run with KAI_TRACE_RC, diff, extract a counter, compare to a bound. The declared-gate runner already expresses this for native via env= and bound=; give it a c kind.
  - Evidence: stage2/gate-variants.txt has rows such as 'test-perceus-1143-pipe-fusion-ring-native native ... env=KAI_THREADS=1 bound=alloc_total<100', the same contract as the C recipe at 6351-6366. tools/fixture-gate.sh accepts only native|asan.
  - Defence: Only part fits: 1117, terminal, lambda, ring and tco-borrow-drop (two rows) can be expressed as c rows. 1134-pipe-fusion bounds 'tag cons allocs=', which counter() cannot select; 1186 greps the C for map_sum; ordering has no counter. The two 1134 native rows have no bound, so the C checks must be preserved. fixture-gate needs a new c kind.
- **Claim** (X-make-targets-33, X1-duplicate, 6290-6300): test-perceus-1134-pipe-fusion-ordering: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; only messages differ.
- **Second judge** (remove, net 60, risk medium): With a c backend in fixture-gate.sh (about 15 lines, counted here), these become rows using the existing bound= and env=: map-pipe leak (leaked<1000), terminal, lambda and ring (alloc_total<100), the ordering golden, and the two borrow-drop lists. counter() reads the same first K= match as the recipes. Keep 1134-pipe-fusion: its 'tag cons allocs=' extraction is not expressible.
- **Second judge** (remove, net 70, risk medium): 1117, 1134-ordering, 1134-terminal, 1143-lambda, 1143-ring and tco-borrow-drop-1902 (two rows) can be expressed with the existing env= and bound= options once fixture-gate.sh gets a c backend. test-perceus-1134-pipe-fusion does not fit: it reads 'tag cons allocs=N', which bound= cannot parse, so it stays handwritten. The existing -native rows do not replace these light-tier C runs, so each becomes a C row under the same target name. The runner also needs CPPFLAGS_CORE, TEST_CORE_CACHE and a GATE_C_TARGETS list in the Makefile; that cost is charged here.
- **Second judge** (remove, net 88, risk medium): Six of the seven gates fit gate-variants.txt rows once fixture-gate.sh gets a `c` kind (compile branch passing CPPFLAGS_CORE and TEST_CORE_CACHE, target list, .PHONY). test-tco-borrow-drop-1902 needs two rows (drop fixtures with KAI_THREADS=1 and bound=leaked<1000, keep fixtures unbounded). test-perceus-1134-pipe-fusion must stay handwritten: it bounds `tag cons allocs=`, which bound=K<N cannot express, so a naive row would silently lose the assertion. The figure charges the c kind (about 13 lines), which is shared with K95.

### 7737-7780  net 13, risk low, duplicate-logic
- **Claim** (P10-15, X1-duplicate, 7737-7780): The 1784-variant-rebuild and 1786-record-rebuild recipes are the same body (build, run, diff, leaked<100, reuse_in_place>=1500) with different fixture lists and messages.
  - Evidence: 7739-7756 and 7763-7780 differ only in the list variable, temp name and message text. One recipe over both lists, or a C row kind in tools/fixture-gate.sh, covers them.
  - Copy that stays: stage2/Makefile:7739
  - Defence: The two recipes differ only in fixture list, temp name and messages. A shared recipe or define keeps both behaviours; registry rows need care if a target name goes.
- **Second judge** (remove, net 13, risk low): The 1784 and 1786 bodies are identical, with the same thresholds (leaked<100, reuse_in_place>=1500). A define taking label, fixture list and messages preserves behaviour and both target names.

### 7819-7971  net 80, risk medium, duplicate-logic
- **Claim** (P10-10, T4-redundant-test, 7819-7971): 1801, 1803, 1765, 1324, 1395, 1410, 1457, 1464 and 1637 C recipes only check crash and golden output.
  - Evidence: Fixtures are under examples/perceus or examples/effects; rc-leak-gate diffs the golden for both corpora. ASAN and native rows for them are declared separately in gate-variants.txt (253, 267-315, 607, 249-251).
  - Defence: The perceus fixtures have exact pins. The five capability_param fixtures under examples/effects have no exact pin, but the gate diffs their golden, fails a crash as NO-LEDGER and holds growth at 0. ASAN and native rows are independent.
- **Claim** (X-make-targets-46, X1-duplicate, 7858-7868): test-perceus-1765-binop-base-tail: same copied recipe; c-kind row with env=KAI_THREADS=1.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed with env=KAI_THREADS=1.
- **Claim** (X-make-targets-47, X1-duplicate, 7877-7887): test-perceus-1324-char-binder-goto: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; row needs merge because of 2>&1.
- **Claim** (X-make-targets-48, X1-duplicate, 7894-7904): test-perceus-1395-char-param-raw: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Claim** (X-make-targets-49, X1-duplicate, 7911-7921): test-perceus-1410-byte-raw-ops: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Claim** (X-make-targets-50, X1-duplicate, 7929-7939): test-perceus-1457-fixed-raw-ops: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Claim** (X-make-targets-51, X1-duplicate, 7945-7955): test-perceus-1464-fixed-raw-ops: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Claim** (X-make-targets-52, X1-duplicate, 7961-7971): test-perceus-1637-int-wrap-ops: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Second judge** (remove, net 85, risk low): The nine C recipes check only that the run succeeds and matches the golden. One c-kind row each, with env=KAI_THREADS=1 where set and merge for the 2>&1 ones. The claimed 121 overstates it. The 1454 probe gate is not among them. c-kind helper counted in K77.
- **Second judge** (remove, net 75, risk medium): The nine C recipes (1801, 1803, 1765, 1324, 1395, 1410, 1457, 1464, 1637) only compile, run and diff, and fit c-kind rows in the gate runner. Rows need env=KAI_THREADS=1 for 1801, 1803 and 1765, and merge for the six that compare 2>&1. These are light-tier C runs that the -native and -asan rows do not replace. The claimed 121 is too high: the recipes are about 100 lines, the rationale comments must move or stay, and the rows plus the c backend (if applied without K77) come off the total.
- **Second judge** (remove, net 80, risk medium): All nine recipes only compile, run and diff the golden, and the runner already covers their -asan and -native siblings. About 103 code lines become 9 rows plus the `c` kind (about 13 lines, shared with K77 and charged here too). Rows for 1801, 1803 and 1765 need env=KAI_THREADS=1; the other six redirect 2>&1, so they need `merge`. The claimed 121 is more than the code in the range, and comments that move to gate-variants.txt are not savings.

### 8027-8037  net 9, risk low, duplicate-logic
- **Claim** (X-make-targets-53, X1-duplicate, 8027-8037): test-issue-1481-fixed-vec-border: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Second judge** (remove, net 9, risk low): 1481 C half is a pure golden check: one c-kind row. c-kind helper counted in K77.

### 8128-8138  net 9, risk low, duplicate-logic
- **Claim** (X-make-targets-54, X1-duplicate, 8128-8138): test-issue-1491-fixed-vec-param: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Second judge** (remove, net 9, risk low): 1491 C half is a pure golden check: one c-kind row. c-kind helper counted in K77.

### 8144-8192  net 18, risk low, duplicate-logic
- **Claim** (P10-16, X1-duplicate, 8144-8192): The native recipes for 1491-fixed-vec-param and 1518-fixed-vec-param-raw are identical apart from the fixture name and messages.
  - Evidence: 8144-8157 and 8179-8192 run the same native build, the same `kaix_vec_raw_slot` and `alloca [3 x i64]` greps, and the same run and diff.
  - Copy that stays: stage2/Makefile:8144
  - Defence: The two native recipes have the same greps, build and diff, with only the fixture name and messages different. The range also contains the 1518 C recipe, which is not part of this duplicate.
- **Claim** (X-make-targets-55, X1-duplicate, 8164-8174): test-issue-1518-fixed-vec-param-raw: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Claim** (X-make-targets-12, X1-duplicate, 8179-8192): test-issue-1518-fixed-vec-param-raw-native has the same recipe as the 1491 native target.
  - Evidence: Same build flags, same two IR greps (kaix_vec_raw_slot, alloca [3 x i64]), same run and diff; only fixture and messages differ. One loop over both fixtures suffices.
  - Copy that stays: stage2/Makefile:8144
  - Defence: Same build flags and IR greps as 8144; only fixture and messages differ. Use a define so both registry target names survive.
- **Second judge** (remove, net 18, risk low): The 1491 and 1518 native recipes differ only in fixture, stem and label (same IR greps, diff and crash check), so one define with two calls saves about 9. The 1518 C recipe becomes a c-kind row, saving about 9.

### 8200-8210  net 9, risk low, duplicate-logic
- **Claim** (X-make-targets-56, X1-duplicate, 8200-8210): test-issue-1517-linalg-matrix-ops: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed; needs merge.
- **Second judge** (remove, net 9, risk low): 1517 C half is a pure golden check: one c-kind row. The native half keeps its IR assertions.

### 8726-8761  net 12, risk low, duplicate-logic
- **Claim** (P10-17, X1-duplicate, 8726-8761): test-kir-while-slot-1158 and test-kir-while-param-slot-1173 are the same recipe with a different fixture and awk function name. The other KIR gates through 8852 repeat the build/run/diff prefix.
  - Evidence: 8728-8741 and 8748-8761 match line for line: same native build, diff, `install State|perform State` negative and `__slot_|__vcell_` positive.
  - Copy that stays: stage2/Makefile:8726
  - Defence: Same build, diff and KIR greps. Only the fixture and the awk function name (kaiu_main against kaiu_..._lcg) differ, so a parameterised define preserves both.
- **Second judge** (remove, net 12, risk low): The two while-slot recipes differ only in fixture, awk function name and messages, so a three-parameter define keeps the checks identical. Leave the other KIR gates alone; they only share a prefix.

### 9029-9091  net 24, risk low, duplicate-logic
- **Claim** (P13-17, X1-duplicate, 9029-9091): Three native-vs-C gates (1110 reuse int slot, 1229 arm binder, 1229 write side) are the same recipe with different fixture names; native-static-slot-read and 1083-field-read above share most of it plus an alloc check.
  - Evidence: 9029-9044, 9052-9067 and 9076-9091 differ only in src/exp, the build stem and the messages. One define taking fixture and stem covers them.
  - Defence: The three recipes differ only in fixture, stem and messages. Net after a define and three calls is about 24, not 32. Target names are in test-registry.txt and must stay.
- **Claim** (P13-26, C2-history, 9046-9051): Narrates how rawness used to be re-derived.
  - Evidence: 'Before the fix the KSlot re-derived rawness by scanning the perceus-mutated body'.
  - Defence: Narrative goes, but keep the trap: rawness must not be re-derived from the perceus-mutated body, because a dropped read desyncs the KSlot.
- **Claim** (P13-27, C2-history, 9069-9075): Narrates the removed register leak.
  - Evidence: '`<join>$sd` exit-drop register used to leak into the sibling arms'.
  - Defence: History of the leak. Keep that mscr is restored per group so a sibling arm does not drop a stale register.
- **Second judge** (remove, net 24, risk low): The 1110, 1229 arm-binder and write-side recipes are identical apart from fixture, stem and messages (native golden, C build, native-versus-C diff). One define, plus trimming the before-the-fix narration. A native gate row would drop the C-oracle leg, so it is not a substitute. Leave the alloc-check gates.

### 9278-9296  net 9, risk low, duplicate-logic
- **Claim** (P13-19, X1-duplicate, 9278-9296): test-random-inverted-range and its -native twin duplicate the whole recipe.
  - Evidence: 9280-9286 equal 9290-9296 except --backend and the -c/-n suffix.
  - Defence: Duplicate, but two 9-line recipes minus define, endef and two calls saves about 4.
- **Claim** (X-make-targets-17, X1-duplicate, 9288-9296): test-random-inverted-range-native is expressible as a native gate row.
  - Evidence: exit=1, stderr-has= and nogold are all existing runner options; the registry row keeps the target name.
  - Copy that stays: tools/fixture-gate.sh:1
  - Defence: exit=1, nogold and stderr-has with ~ cover every assertion, and KAI_BACKEND=native equals --backend=native. The registry name is kept.
- **Second judge** (remove, net 9, risk low): The native twin is expressible today as a gate-variants native row: exit=1, nogold, stderr-has with ~ for spaces. The runner builds with KAI_BACKEND=native with the same prerequisites, and the registry keeps the target name.

### 9303-9338  net 9, risk low, duplicate-logic
- **Claim** (P13-18, X1-duplicate, 9303-9338): The isatty C and native recipes are copies differing only in backend and output stem; neighbouring gates already use a define called per backend.
  - Evidence: 9306-9319 and 9325-9338 match line for line (build, pipe run, diff, util-linux PTY check).
  - Defence: Bodies match apart from backend and stem; the ifeq/else skip arm and both target names stay, so net is about 10.
- **Second judge** (remove, net 9, risk low): The isatty C and native bodies differ only in backend selection, output stem and label. A define called per backend, keeping the KAI_LLVM ifeq and SKIP stub, preserves the behaviour including the pty half.

### 9372-9458  net 50, risk low, duplicate-logic
- **Claim** (P13-20, X1-duplicate, 9372-9458): Single-fixture effect gates (679, 1539, 682, 1533, also 1537 at 10007-10015) repeat one compile/cc/run/diff recipe.
  - Evidence: 9372-9380, 9397-9405, 9426-9434 and 9450-9458 differ only in fixture name, stem and message.
  - Defence: Same compile, cc, run, diff recipe. Target names are registry rows and must stay. Net after define and calls is about 16 for the four cited.
- **Claim** (X-make-targets-61, X1-duplicate, 9372-9380): test-issue-679-cancel-parked: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Claim** (P13-30, C2-history, 9382-9396): Pre-fix/Fix narrative for Spawn.select.
  - Evidence: 'Pre-fix select scanned once ... Fix: the selector links a waiter node'.
  - Defence: The select-chain mechanism is documented in kai_default_spawn_select in mn_boot.h. Keep that the head sleeps 60s and the second returns at once.
- **Claim** (X-make-targets-62, X1-duplicate, 9397-9405): test-issue-1539-select-races: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Claim** (P13-31, C2-history, 9407-9425): Pre-fix/Fix narrative plus dependency on an earlier fix.
  - Evidence: 'Pre-fix `kai_check_cancel_yield_point` longjmped straight...', 'Builds on the #679 fix'.
  - Defence: Dispatch behaviour is documented on kai_cancel_dispatch_user_handler in stage2/runtime/segments.h. Keep the header contract sentence.
- **Claim** (X-make-targets-63, X1-duplicate, 9426-9434): test-issue-682-cancel-sibling-handler: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Claim** (P13-32, C2-history, 9436-9449): Recounts that a doc once contradicted the fix.
  - Evidence: '`docs/fibers-honesty-targets.md` claimed the opposite of #682 long after the fix landed'.
  - Defence: Only the doc-contradiction sentence (3 lines) is history; the two regression cases above it are invariants the fixture pins.
- **Claim** (X-make-targets-64, X1-duplicate, 9450-9458): test-issue-1533-remote-cancel-runs-handler: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Second judge** (remove, net 50, risk low): 679, 1539, 682 and 1533 are pure golden recipes and become c-kind rows (about 32 lines). Shortening the Pre-fix/Fix narratives to the invariant saves the rest. c-kind helper counted in K77.

### 10007-10015  net 8, risk low, duplicate-logic
- **Claim** (X-make-targets-65, X1-duplicate, 10007-10015): test-issue-1537-finally-cancel-scope: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Second judge** (remove, net 8, risk low): 1537 cancel-scope is a pure golden recipe: one c-kind row. c-kind helper counted in K77.

### 10242-10249  net 7, risk low, duplicate-logic
- **Claim** (X-make-targets-66, X1-duplicate, 10242-10249): test-tco-issue-680: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Second judge** (remove, net 7, risk low): tco-issue-680 is a pure golden recipe: one c-kind row. c-kind helper counted in K77.

### 10259-10266  net 7, risk low, duplicate-logic
- **Claim** (X-make-targets-67, X1-duplicate, 10259-10266): test-tco-param-shadow: same copied recipe; c-kind row.
  - Evidence: Template match.
  - Copy that stays: stage2/Makefile:11272
  - Defence: Template confirmed.
- **Second judge** (remove, net 7, risk low): tco-param-shadow is a pure golden recipe: one c-kind row. c-kind helper counted in K77.

### 10328-10612  net 95, risk low, duplicate-logic
- **Claim** (P13-15, X1-duplicate, 10328-10612): Eleven perceus golden targets (issue82, issue703, 779, enum-slot, 298, 350, trmc-spread, nested-reuse, int-cache, int-field-inline, issue118) repeat one compile/cc/run/diff loop, differing only in the fixture list and message.
  - Evidence: Bodies at 10330-10339, 10354-10363, 10373-10382, 10417-10426, 10441-10450, 10463-10472, 10482-10491, 10504-10513, 10527-10536, 10549-10558, 10603-10612 are line-for-line the same. A define, or a C row type in gate-variants.txt (which already runs their -asan twins), replaces them.
  - Defence: The eleven loops are identical apart from list and message. gate-variants rows are only native or asan, so use a Make define, not a row type. Target names (registry, root Makefile) and *_FIXTURES variables (NESTED_REUSE is reused by the asan-native target) must survive.
- **Claim** (P13-44, C2-history, 10341-10351): Pre-fix/Post-fix narrative.
  - Evidence: 'panicked ... while LLVM was right by accident. Pre-fix `perceus_decl` skipped the WHOLE UFn body'.
  - Defence: Keep why the UFn body needs the dup/exit-drop walk and that the ASAN sibling is the real gate; the rest is pre-fix narrative.
- **Claim** (P13-45, C2-history, 10428-10438): Pre-fix leak story with a percentage measurement.
  - Evidence: 'Pre-fix `kai_apply` borrowed its closure argument ... leaking 27.97% of all closure allocations'.
  - Defence: The leak story and percentage are repeated in the closure_lifecycle_298 fixture header. Keep the list of shapes exercised.
- **Claim** (P13-46, C2-history, 10452-10458): Benchmark before/after numbers of the fix.
  - Evidence: 'reduces rb_tree benchmark `leaked` from 21.96 M to ~3.6 M and RSS from 1929 MB to ~325 MB'.
  - Defence: Benchmark before/after numbers are history; the exit-drop rule and fixture shapes stay.
- **Claim** (P13-47, C2-history, 10493-10501): Lane narrative.
  - Evidence: 'Guards the lane that taught the 1:1 variant reuse...', 'the double-use bug the lane hit'.
  - Defence: Lane references go, but the double-use explanation of why size comes out short is the oracle and must stay, so only about 1 line net.
- **Claim** (P13-48, C3-bloat, 10560-10593): 34-line per-fixture essay, with issue history, above a plain fixture list.
  - Evidence: Each bullet repeats what the fixture is and cites 'Anga Roa wave v1', issue #210/#212, 'pre-#210 lexical predicate'. One line per non-obvious fixture is enough, and the fixtures' own headers hold the detail.
  - Defence: Checked the headers of all ten fixtures in the list: each documents itself in more detail than the bullet. Issue and wave history breaks the CLAUDE.md comment rule.
- **Claim** (P13-16, T4-redundant-test, 10598-10598): reuse_nested_subpattern is built and diffed by both test-perceus-issue118 and test-perceus-nested-reuse with identical flags and backend.
  - Evidence: Listed in PERCEUS_NESTED_REUSE_FIXTURES (10502) and PERCEUS_ISSUE118_FIXTURES (10598); both recipes use KAIC2 $(TEST_CORE_CACHE), CC $(CFLAGS), same golden.
  - Defence: Same flags and golden in two light-tier targets. The asan twins are explicit rows in gate-variants.txt, so removing the Make list entry does not affect them; only the nested-reuse twin uses nocellpool.
- **Claim** (P337-12, H2-unrun-or-rerun, 10598-10598): reuse_nested_subpattern is run by both the issue118 gate and the nested-reuse gate with the same recipe, and again under ASAN by both gate variants.
  - Evidence: It is listed in PERCEUS_NESTED_REUSE_FIXTURES (line 10502) and PERCEUS_ISSUE118_FIXTURES (line 10598), both compiled with KAIC2 and CC then stdout-diffed. gate-variants.txt line 496 and line 624 both list it for asan (624 with nocellpool).
  - Defence: Read both recipes: the same compile and stdout diff for reuse_nested_subpattern in test-perceus-issue118 and test-perceus-nested-reuse, both light and both in tier. The ASan copy in nested-reuse uses nocellpool, which is stricter, and a native ASan sibling also lists it. Dropping it should also drop it from gate-variants.txt line 496.
- **Second judge** (remove, net 95, risk low): All eleven targets are the same compile, cc, run, diff loop, so each becomes a c-kind row mirroring its existing asan row. PERCEUS_NESTED_REUSE_FIXTURES must stay because the asan-native target uses it. Trim the history and benchmark comments. c-kind helper counted in K77.
- **Second judge** (remove, net 85, risk low): Eleven loops differ only in label, fixture list and success note, so one define with a call per target behaves the same. Keep the target names and list variables: PERCEUS_NESTED_REUSE_FIXTURES also feeds the asan-native target. test-exit-report-asan and test-perceus-nested-reuse-asan-native sit inside the range and must survive. The count includes the define and some trimming of pre-fix and benchmark narrative; the per-fixture coverage notes should stay in shortened form.
- **Second judge** (remove, net 95, risk low): The eleven targets are the same 10-line compile, cc, run, diff loop. A drafted 11-line perceus_golden define plus 11 header and call pairs turns 110 lines into 33 (about 77 saved), and trimming the pre-fix and lane narratives adds about 18. Keep the fixture list variables (asan-native uses PERCEUS_NESTED_REUSE_FIXTURES) and the text saying what each fixture pins. test-exit-report-asan and nested-reuse-asan-native sit inside the range but are not part of the pattern. Only the OK/DIFF message wording is lost.

### 10644-10806  net 36, risk medium, duplicate-logic
- **Claim** (P13-22, X1-duplicate, 10644-10806): test-aliases, test-violations and test-attributes each hand-roll the same directory walker: expected-error substring check, else compile/cc/run/diff.
  - Evidence: 10646-10676, 10716-10767 and 10777-10806 share the structure; they differ in directory, grep flags and the extra run-error/checks cases. The copies already diverge (test-aliases uses grep without -F, the other two use -F).
  - Defence: Three hand-rolled walkers over three directories. The two examples/types .err.expected files have no line that depends on regex in basic grep, so -F is safe. A shared helper still has to carry the run-error and checks arms of test-violations.
- **Claim** (P13-7, H1-masked-gate, 10672-10674): test-aliases accepts a fixture with no golden as OK.
  - Evidence: The else arm echoes 'OK (no golden, ran clean)'. Every examples/types/*.kai currently has .out.expected or .err.expected, so the arm can only hide a lost golden.
  - Defence: Checked every examples/types/*.kai: all have a golden. The fix must diff unconditionally; deleting only the else arm would still pass silently.
- **Claim** (P13-12, K1-unset-knob, 10773-10776): `preludes` in test-attributes is set to the empty string and never changed; the comment claims a stdlib prelude is loaded through it.
  - Evidence: `preludes=""; \` at 10776, expanded at 10782 and 10794, no other assignment. Comment 10773: 'Stdlib prelude is loaded so `Show`/`Eq` resolve.'
  - Defence: preludes is a recipe-local shell variable set to empty and never reassigned, so no env or make override can reach it.
- **Second judge** (remove, net 65, risk medium): tools/fixture-dir.sh already does the walk: examples/types with a FIXTURES manifest (backends: c, diagnostics: regex) and examples/attributes (diagnostics: fixed) replace test-aliases and test-attributes, including the unused `preludes`. Target names become test-dir-*, so update registry, test-fast and cost files. test-violations stays: run.err and checks.expected are not supported.

### 11838-11860  net 6, risk medium, duplicate-logic
- **Claim** (P16-9, X1-duplicate, 11838-11860): Three axis-group targets repeat the same run-all-and-keep-status loop and differ only in the target list; one define or one pattern rule would serve all three.
  - Evidence: c-axes-1, c-axes-2 and modular-axes bodies are all 'rc=0; for t in ...; do $(MAKE) $$t || rc=1; done; exit $$rc'.
  - Defence: The three loops are identical apart from the list; CI calls them by target name, which a define keeps. Traps: the recipe using $(call ...) needs a '+' prefix, or make no longer sees $(MAKE) and loses the jobserver. A plain '$(MAKE) -k a b' is not equivalent, because an inherited -j would run the axes in parallel.
- **Second judge** (remove, net 6, risk medium): The three loops differ only in the axis list; one static rule with a per-target list variable does it. Keep a literal $(MAKE) in the recipe (hiding it in $(call) loses jobserver and recursive-make handling), and keep the axis names off lines starting with test-...:, which audit-test-wiring.sh ignores as references.
