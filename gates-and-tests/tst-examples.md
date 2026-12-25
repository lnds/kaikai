# tst: examples

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `examples/aggregates/record_sum.kai`

### 1-16  net 16, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-1, T4-redundant-test, 1-16): Same program and golden in two fixture directories.
  - Evidence: Raw-identical .kai and .out.expected. Both FIXTURES say c native / regex; the raw_slots copy also runs the RC and ASan gates (stage2/gate-variants.txt:639-640).
  - Copy that stays: examples/raw_slots/record_field_sum.kai:1
  - Defence: Code and golden are identical; both manifests run c and native with regex and no opt. The survivor also runs the raw-slots RC and ASan gates. No other reference to record_sum; aggregates/ keeps 3 fixtures.
- **Second judge** (remove, net 17, risk low): Source and golden are identical to raw_slots/record_field_sum. That directory has the same FIXTURES (c and native) and is also in test-raw-slots-rc and its asan variant. No gate names record_sum.

## `examples/attributes/attr_constructor_dup.kai`

### 1-12  net 12, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-3, T4-redundant-test, 1-12): Duplicate rejection fixture for a second #[constructor].
  - Evidence: Same code. test-attributes greps a fragment; the survivor .diag.expected (test-negative, test-check-parity) asserts the full message plus line:col.
  - Copy that stays: examples/negative/type_name_collision/constructor_attr_twice.kai:1
  - Defence: Code identical. The survivor .diag.expected is checked line by line by test-negative (message plus position) and by test-check-parity, so it covers the fragment test-attributes greps. Only a lane doc names the removed file.
- **Second judge** (remove, net 13, risk low): Same program as negative/type_name_collision/constructor_attr_twice. test-negative (tier1) checks its .diag.expected, which includes the same message plus the position.

## `examples/cache/userb_edit_import.sh`

### 1-44  net 44, risk low, redundant-fixture
- **Claim** (P283-3, T4-redundant-test, 1-44): Same path as userb_edit_source: warm the cache, edit a module that main imports directly, expect the new output through bin/kai with KAI_CACHE=1.
  - Evidence: userb_edit_source.sh:17-42 edits lib.kai, a direct import of main.kai, and checks the new value. Both are picked by the userb_*.sh wildcard in stage2/Makefile:11525 with identical configuration. The parse key is the file's own content (user_cache.kai header), so there is no separate import-hash path to reach.
  - Defence: Same path as userb_edit_source: lib is a direct import of main, only the import is edited, and the output is checked. Both run by wildcard with the same config, and edit_source adds a second warm run. Only other mentions are README.md line 27 (drop it too) and a lane-experience doc.
- **Second judge** (remove, net 45, risk low): userb_edit_source also edits a directly imported module (lib) with main unchanged, warms the cache and expects the new output under the same test-user-cache gate. The script is picked up by wildcard; also drop its README line.

## `examples/dup_tail/mutual_tail_dead_param_user_type.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (P284-17, T4-redundant-test, 1-7): Byte-identical to mutual_tail_record_two_heap.kai in the same FIXTURES directory, with the same backends, opt and expected output.
  - Evidence: md5 of both is 1d36b3af51bd534f22de27d6dca6e543. It was created as a 100% copy in 2d49901e1. The .out.expected can go with it.
  - Copy that stays: examples/dup_tail/mutual_tail_record_two_heap.kai:1
  - Defence: Identical source and expected output in the same FIXTURES directory (c and native, opt 0). It is a copy made in 2d49901e1, and only per-directory cost entries reference dup_tail. Delete the .out.expected with it.
- **Claim** (X-identical-fixtures-2, T4-redundant-test, 1-7): Byte-identical fixture under a second name in the same directory.
  - Evidence: Raw-identical .kai and .out.expected, same FIXTURES (c native, opt: 0), no sidecars, neither name referenced elsewhere.
  - Copy that stays: examples/dup_tail/mutual_tail_record_two_heap.kai:1
  - Defence: Byte-identical with the same golden, directory and FIXTURES (c native, opt: 0, no only: list). git grep finds no other reference.
- **Second judge** (remove, net 8, risk low): cmp shows it is byte-identical to mutual_tail_record_two_heap.kai, in the same FIXTURES directory. No reference to its name elsewhere.

## `examples/effects/default_block_no_return.kai`

### 1-22  net 22, risk low, redundant-fixture
- **Claim** (P286-11, T4-redundant-test, 1-22): Parser smoke for a default block without return, under a user handle. A golden-backed fixture covers the same shape.
  - Evidence: default_block_full_user_handle.kai has a default block with no return clause under a full user handle and checks output; default_kaikai_resume_value.kai also relies on a return-less default. No target names this file.
  - Copy that stays: examples/effects/default_block_full_user_handle.kai:12
  - Defence: No golden, no target names it. The named survivor has an extern body, but a return-less kaikai default is executed with a golden in default_kaikai_resume_value and many default_merge_* and default_kaikai_* fixtures.
- **Second judge** (remove, net 22, risk low): default_block_full_user_handle also has a default block and a user handle without return, and it has a golden gated by test-effects-goldens (C and native). Plain clause bodies in a default block are covered by default_return_overridden.

## `examples/effects/default_block_parses.kai`

### 1-27  net 27, risk low, redundant-fixture
- **Claim** (P286-12, T4-redundant-test, 1-27): Parser smoke for a default block with return under a user handle, covered by a stronger fixture. Its header claim that the rest of the pipeline ignores default blocks is stale.
  - Evidence: default_return_overridden.kai has a default with return and a user handle with its own return, and pins output; default_root_* fixtures show defaults are executed. No target names this file.
  - Copy that stays: examples/effects/default_return_overridden.kai:1
  - Defence: default_return_overridden covers default plus return under a user handle with a golden, and default_kaikai_params_only covers parameterised default ops. No target names it; only default_block_no_return's comment mentions it. The header claim that the pipeline ignores default blocks is stale.
- **Second judge** (remove, net 27, risk low): default_return_overridden has a default block with return under a user handle with return, and its golden proves the user clause wins. It runs under test-effects-goldens on both backends.

## `examples/effects/extern_handler_user_effect.kai`

### 1-23  net 23, risk low, redundant-fixture
- **Claim** (P286-10, T4-redundant-test, 1-23): Same program as default_block_full_user_handle.kai apart from the message string; its header also says Stage B coverage is not yet wired.
  - Evidence: Both declare MyLog.info with a default $extern_handler("kai_default_log_info"), handle it with info -> resume(()), return 7 and print 'result: 7'. Both run under test-effects-goldens and backend parity. default_block_full_user_handle is also listed in tools/test-check-parity.sh:48.
  - Copy that stays: examples/effects/default_block_full_user_handle.kai:12
  - Defence: Same program as default_block_full_user_handle except the message; both only have stdout goldens, no flags or env. Referenced only by lane-experience docs. The .out.expected sidecar must go with it.
- **Second judge** (remove, net 24, risk low): Same program as default_block_full_user_handle apart from the message string. Both have goldens under the same effects-goldens gate. Remove the .out.expected too.

## `examples/effects/interp_recursive_walk.kai`

### 50-56  net 7, risk low, check-not-run
- **Claim** (P289-7, H2-unrun-or-rerun, 50-56): `test` block that never executes.
  - Evidence: stress-fixtures only compiles and runs main. prune-differential runs tests only for files with .out.expected (none here) and there is no `# fixture: test` marker.
  - Defence: No runner passes --test: stress-fixtures runs main only, prune-differential needs .out.expected, rc-leak needs the fixture marker. Caveat: adding the golden of P289-12 would make the nightly prune-differential run this block, so wiring is the alternative to deleting.
- **Second judge** (remove, net 7, risk low): Only stress-fixtures names this file, and it builds without --test. No --test sweep over examples/effects was found, so the block never executes.

## `examples/effects/issue_1970_worker_handler_on_cancel.kai`

### 1-30  net 30, risk medium, redundant-fixture
- **Claim** (P289-31, T4-redundant-test, 1-30): Same scheduler-delivered cancel into the worker's own handler as issue_682_cancel_sibling_handler.
  - Evidence: Same worker/canceller/nursery shape, parked in time.sleep; only strings and delay differ. Both goldens run on C and native. The 1970 native gate variant also lists this file, so update it.
  - Copy that stays: examples/effects/issue_682_cancel_sibling_handler.kai:31
  - Defence: It is a deliberate reference leg of the 1970 gate (Makefile comment), but issue_682 fails under the same breakage (scheduler cancel into own handler), in tier1 and in goldens on both backends. Removal must edit ISSUE_1970_FIXTURES, its comment and gate-variants.txt line 528.
- **Second judge** (remove, net 34, risk medium): issue_682_cancel_sibling_handler delivers a scheduler cancel to a parked worker's own handler and then awaits it; its golden runs in test-issue-682 and in effects-goldens C and native. Also edit ISSUE_1970_FIXTURES and gate-variants.txt line 528.

## `examples/effects/m12_8_y_phase4_main_implicit.kai`

### 1-16  net 16, risk low, redundant-fixture
- **Claim** (P289-30, T4-redundant-test, 1-16): print under an explicit main / Console row, already covered by helper_explicit. The inference its name promises is not exercised.
  - Evidence: main declares / Console; m7e_24 is the actual inferred-row fixture. Same glob and runner.
  - Copy that stays: examples/effects/m12_8_y_phase4_helper_explicit.kai:8
  - Defence: Explicit main row with print is covered by helper_explicit; main inference is not exercised. Glob target; only a lane doc names it.
- **Second judge** (remove, net 17, risk low): helper_explicit, in the same test-effects-m12_8_y_phase4 wildcard, prints under an explicit Console row with main declaring Console. The inference this fixture's name promises is not exercised.

## `examples/effects/m12_8_y_phase4_subtyping.kai`

### 1-22  net 22, risk low, redundant-fixture
- **Claim** (P289-29, T4-redundant-test, 1-22): Same program as helper_explicit; its own header says there is no subtyping left to test. Remove its .out.expected too.
  - Evidence: fn say(s) : Unit / Console = print(s) called from main / Console; same m12_8_y_phase4_* glob.
  - Copy that stays: examples/effects/m12_8_y_phase4_helper_explicit.kai:8
  - Defence: Same shape as helper_explicit; its header says no subtyping is left. Picked up by glob, so deleting .kai and golden suffices. Lane docs mention it only as history.
- **Second judge** (remove, net 23, risk low): Same shape as helper_explicit (a helper printing under / Console, called from main) in the same wildcard target. Remove the .out.expected too.

## `examples/effects/m4c_flow_through.kai`

### 31-39  net 9, risk low, check-not-run
- **Claim** (P289-8, H2-unrun-or-rerun, 31-39): Two `test` blocks that never execute.
  - Evidence: test-m4c and stress-fixtures build without --test; no .out.expected, so prune-differential skips the file.
  - Defence: test-m4c and stress-fixtures build without --test; no golden and no marker. The KIR greps depend on main's Int/String instantiations, which remain.
- **Second judge** (remove, net 9, risk low): test-m4c and stress-fixtures build without --test, so the blocks never execute. main already makes the same Int and String calls that the KIR greps depend on.

## `examples/effects/m4c_run_with.kai`

### 60-70  net 11, risk low, check-not-run
- **Claim** (P289-9, H2-unrun-or-rerun, 60-70): `test` block that never executes.
  - Evidence: test-m4c builds without --test; no .out.expected and no `# fixture: test` marker.
  - Defence: Never executed: same runner search as P289-8. main instantiates run_with with the same type tuples that test-m4c greps for.
- **Second judge** (remove, net 11, risk low): test-m4c is the only gate naming the file and builds without --test. main already asserts run_with with both type tuples.

## `examples/effects/m7a_6a_struct_emit.kai`

### 1-19  net 19, risk low, redundant-fixture
- **Claim** (P289-24, T4-redundant-test, 1-19): Claims to check the Ev<Eff> struct shape but only compiles and runs an empty main. The C emitter no longer emits a typed struct per user effect. Delete it with its make target.
  - Evidence: test-effects-m7a_6a_struct_emit has no grep. Effect declarations are compiled by every other effects fixture (e.g. m7a_6b, which also greps the lowering); kir_c_fx_stmt.kai installs through kaix_ev_set_op.
  - Defence: Emitted C has no Ev<Eff> struct and the target has no grep; the empty main checks only that unused effect decls compile, which other fixtures cover. Only references: stage2/Makefile target and TEST_EFFECTS_CASES (remove both) plus history.
- **Second judge** (remove, net 32, risk low): It only compiles and runs an empty main with unused effect declarations; the recipe checks no struct shape. test-effects-m7a_6c compiles effect declarations and m7b_2a_op_distinct_types covers multi-argument ops. Remove its target and TEST_EFFECTS_CASES entry.

## `examples/effects/m7a_6d_resume_check.kai`

### 1-26  net 26, risk low, repeated-test-recipe
- **Claim** (P289-25, T4-redundant-test, 1-26): Same program as m7a_6c_op_dispatch.kai. Move the two kaix_cont_* greps into the 6c target.
  - Evidence: Both declare Counter, tick twice then get, resume(7), assert r == 7; the targets differ only in grep patterns.
  - Copy that stays: examples/effects/m7a_6c_op_dispatch.kai:17
  - Defence: Code is identical to m7a_6c. 6c's emitted C contains kaix_cont_init_identity and kaix_cont_resume (checked), so the two greps can move there. Drop the 6d target too.
- **Claim** (X-identical-fixtures-21, T4-redundant-test, 1-26): Same effect program as m7a_6c, compiled and run again only to grep two other C symbols.
  - Evidence: Identical code. Move the kaix_cont_init_identity and kaix_cont_resume greps (stage2/Makefile:3849-3864) into test-effects-m7a_6c_op_dispatch and drop the 6d target.
  - Copy that stays: examples/effects/m7a_6c_op_dispatch.kai:1
  - Defence: Code identical. Required: move the two greps (kaix_cont_init_identity, kaix_cont_resume) into the 6c target and drop the 6d target and its entry at stage2/Makefile:3629. No rc-leak baseline or registry row exists.
- **Second judge** (remove, net 41, risk low): The non-comment code is identical to m7a_6c_op_dispatch. Move the two kaix_cont_* greps into the 6c recipe (about 2 lines), then delete the file, its target and the list entry.

## `examples/effects/m7b_11_reader_basic.kai`

### 1-17  net 17, risk low, redundant-fixture
- **Claim** (P289-26, T4-redundant-test, 1-17): Contained in m7b_11_followup_distinct_types.kai.
  - Evidence: Its r1 is the identical Reader[Int](42) ask() + 1 == 43 handle; both run in the same test-effects-m7b_11_state_basic loop.
  - Copy that stays: examples/effects/m7b_11_followup_distinct_types.kai:10
  - Defence: r1 in followup_distinct_types is the identical handle, in the same make loop. Referenced only by that loop; update the list.
- **Second judge** (remove, net 18, risk low): The first handle and assert in m7b_11_followup_distinct_types are identical to this program, in the same test-effects-m7b_11_state_basic loop.

## `examples/effects/m7b_12_row_var_console.kai`

### 1-19  net 19, risk low, redundant-fixture
- **Claim** (P289-28, T4-redundant-test, 1-19): Contained in m7b_12_row_var_compose.kai.
  - Evidence: compose defines the same say/say_hi and calls say(body) through say_twice; same loop and flags.
  - Copy that stays: examples/effects/m7b_12_row_var_compose.kai:7
  - Defence: compose instantiates the row var with Console through say_twice/say, and concrete_plus_var does it directly from main. Only the Makefile loop references it.
- **Second judge** (remove, net 20, risk low): m7b_12_row_var_compose instantiates a row-polymorphic helper to Console from main and calls say on a named fn, in the same target.

## `examples/effects/m7b_2a_op_id_basic.kai`

### 1-23  net 23, risk low, redundant-fixture
- **Claim** (P289-27, T4-redundant-test, 1-23): Contained in m7b_2a_op_distinct_types.kai.
  - Evidence: distinct_types performs Box.id(Int) and Box.id(String) on one handler plus a two-tparam op; same make loop.
  - Copy that stays: examples/effects/m7b_2a_op_distinct_types.kai:13
  - Defence: distinct_types covers id at Int and String on one handler in the same loop. docs/effects-impl.md (lines 1173, 1271, 1679) names this fixture and needs editing.
- **Second judge** (remove, net 24, risk low): m7b_2a_op_distinct_types has the same Box.id calls at Int and String with the same clause, plus pair, in the same loop.

## `examples/effects/subsumption/mixed_pure_and_effectful_in_same_pipeline.kai`

### 1-25  net 25, risk low, redundant-fixture
- **Claim** (P297-1, T4-redundant-test, 1-25): A pure named filter followed by an effectful foreach is a strict subset of chained_pure_callbacks.
  - Evidence: chained_pure_callbacks.kai runs map_list(inc), map_list(double), filter_list(even), then foreach_list with a println lambda, with the same helper definitions and the same goldens runner. The .out.expected goes with it.
  - Copy that stays: examples/effects/subsumption/chained_pure_callbacks.kai:30
  - Defence: chained_pure_callbacks has identical filter_list, foreach_list and even, and runs filter then an effectful foreach in the same goldens and parity walks. I found no breakage that only the shorter pipeline would hit. Only docs/lane-experience names the file. The golden goes with it.
- **Second judge** (remove, net 27, risk low): chained_pure_callbacks has the same pure filter_list(even) followed by an effectful foreach_list, after two more pure stages. Both have goldens under the same effects-goldens gate. Remove the .out.expected too.

## `examples/effects/subsumption/pure_to_effectful_named_callback.kai`

### 1-13  net 13, risk low, repeated-test-recipe
- **Claim** (P297-2, T4-redundant-test, 1-13): A pure named fn passed to a row-polymorphic higher-order fn is already covered by chained_pure_callbacks. The only difference is callback arity.
  - Evidence: chained_pure_callbacks passes the pure inc, double and even to [e]-row combinators under the same goldens gate. pure_to_effectful_via_higher_order covers the `Stdout + e` slot.
  - Copy that stays: examples/effects/subsumption/chained_pure_callbacks.kai:32
  - Defence: The phantom row is added per fn decl that omits '/', independent of arity or return type (infer_env_schemes.kai:294-345). chained_pure_callbacks and pure_to_effectful_via_higher_order cover pure named callbacks into [e] and Stdout+e slots. Only docs name the file. The golden goes with it.
- **Second judge** (remove, net 14, risk low): chained_pure_callbacks.kai passes pure named fns (inc, double, even) to row-polymorphic HOFs, which is the same row instantiation; arity does not enter it. Both are picked up by the recursive golden walk in tools/test-effects-goldens.sh (C and native). Delete the golden too.

## `examples/effects_borders/rebound_bare_op_through_caller.kai`

### 1-25  net 25, risk low, repeated-test-recipe
- **Claim** (P299-1, T4-redundant-test, 1-25): The same work() (a bare op inside an `as lg` handler, called under an outer handler) is already exercised by reaches_outer.
  - Evidence: reaches_outer.kai:5-14 and 29-34 run work() under `with Logger` in the same FIXTURES directory with the same flags. Only the string literal differs. It also serves as a smaller reproducer, hence medium risk.
  - Copy that stays: examples/effects_borders/rebound_bare_op_reaches_outer.kai:5
  - Defence: work() is identical apart from the string literal and is called under the same unnamed outer handler in reaches_outer.kai, whose golden pins the outer line. Same FIXTURES backends (c, native). Both were added by 850373568 and no other file names them. It only loses a smaller reproducer; its golden goes too.
- **Second judge** (remove, net 26, risk low): work() is identical apart from the string. rebound_bare_op_reaches_outer calls it under only the outer handler and pins 'outer through caller'. Same effects_borders FIXTURES manifest (C and native). Delete the golden too.

## `examples/ffi/extern_c_basic.kai`

### 1-15  net 15, risk low, repeated-test-recipe
- **Claim** (P298-4, T4-redundant-test, 1-15): A single direct puts binding with the I32 return width, already contained in the effects fixture, which also calls abs.
  - Evidence: examples/effects/ffi_extern_c_basic.kai declares puts the same way. It is built on the C backend and diffed (stage2/Makefile:1174-1179) and also run under ASAN (2253-2261). This copy runs only in the test-issue-260-261 loop (2081), whose other member, name_override, would remain.
  - Copy that stays: examples/effects/ffi_extern_c_basic.kai:1
  - Defence: effects/ffi_extern_c_basic.kai binds puts the same way, is diffed on C and run under ASAN. The one difference is the Ffi-only main row, which is also run positively by packages/export_from_module and export_same_package (tools/test-packages.sh). Removal also means deleting the golden and editing the loop at stage2/Makefile:2081.
- **Second judge** (remove, net 16, risk low): effects/ffi_extern_c_basic.kai declares the same puts : I32 extern. It runs in test-ffi-extern-c (C) and in the effects goldens (C and native). Also drop the name from the loop in test-issue-260-261-extern-c-fn and delete the golden.

## `examples/fmt/coalesce_break.input.kai`

### 42-45  net 4, risk low, repeated-test-recipe
- **Claim** (P300-17, T4-redundant-test, 42-45): `trailing` has the same shape as `between`: a comment on its own line before `??`. No trailing comment is tested, despite the name. The same lines repeat in the expected file.
  - Evidence: Lines 26-29 and 42-45 differ only in the function name and comment text.
  - Copy that stays: examples/fmt/coalesce_break.input.kai:26
  - Defence: trailing has the same shape as between, including in the original commit 1ae1fdd2a. Ran kai fmt on a real trailing comment before ??: it normalises to that same own-line shape, which the fixture never feeds as input. Remove the same lines from the expected file.
- **Second judge** (remove, net 10, risk low): `trailing` has the same layout as `between` (own-line comment before `??` in an expression body), with no trailing comment. Remove it from both .input and .expected; tests/fmt_fixtures.sh still checks `between`.

## `examples/llvm/driver_smoke.kai`

### 1-27  net 27, risk low, repeated-test-recipe
- **Claim** (P304-4, T4-redundant-test, 1-27): Contained in m3b.kai: int and string literals, arithmetic, calls, if/else-if and the same classify/describe body. Its header also claims bool literals, which the file does not contain.
  - Evidence: Neither file is in the FIXTURES only: list or has a golden. Both run only through the same corpus.sh walk of examples/llvm. grep finds no reference to driver_smoke outside docs, and it contains no true or false.
  - Copy that stays: examples/llvm/m3b.kai:1
  - Defence: Searched tree and tools/*.txt for driver_smoke: no skip, shard or FIXTURES entry. It has no golden and is only walked by corpus.sh. m3b.kai covers literals, calls, multiplication, unary minus and the identical if/else-if body.
- **Second judge** (remove, net 27, risk low): m3b.kai has the same literals, calls, unary minus and if/else-if body as describe. Both sit in the same parity corpus (examples/llvm), neither has a golden, and nothing names driver_smoke.

## `examples/match/nested_ctor_tags_in_cons_arm_siblings.kai`

### 1-28  net 28, risk low, repeated-test-recipe
- **Claim** (P304-2, T4-redundant-test, 1-28): Byte-identical copy of the examples/llvm fixture, golden included.
  - Evidence: diff of the .kai and .out.expected files is empty. test-match and test-match-native run the match copy on C and native. The llvm copy is in the examples/llvm FIXTURES only: list (backends c native) and is also walked by the corpus.sh parity and M:N gates.
  - Copy that stays: examples/llvm/nested_ctor_tags_in_cons_arm_siblings.kai:1
  - Defence: Empty diff for source and golden. test-match and test-match-native run examples/match on C and native. The llvm copy runs through FIXTURES (c native) and the parity and M:N corpus walks. No name reference to the match copy found in Makefiles, tools or CI.
- **Claim** (X-identical-fixtures-14, T4-redundant-test, 1-28): Same match program and golden in match/ and llvm/.
  - Evidence: Raw-identical .kai and .out.expected. llvm/FIXTURES lists it (c native) and llvm is in the backend-parity corpus; test-match and test-match-native repeat the same backends.
  - Copy that stays: examples/llvm/nested_ctor_tags_in_cons_arm_siblings.kai:1
  - Defence: Raw-identical source and golden. llvm/FIXTURES runs it on c and native and llvm is in the parity corpus; test-match and test-match-native add no other backend or flag.
- **Second judge** (remove, net 33, risk low): Source and golden are byte-identical to examples/llvm, which is listed in llvm/FIXTURES (C and native), so it covers the match/ run on C.

## `examples/match/nested_nullary_tag_in_cons_arm.kai`

### 1-21  net 21, risk low, repeated-test-recipe
- **Claim** (P304-3, T4-redundant-test, 1-21): Byte-identical copy of the examples/llvm fixture, golden included. Its header also narrates a past bug.
  - Evidence: diff of the .kai and .out.expected files is empty. Both directories run on C and native, and only the llvm copy also gets the corpus walk.
  - Copy that stays: examples/llvm/nested_nullary_tag_in_cons_arm.kai:1
  - Defence: Same as P304-2: byte-identical, and the llvm copy has at least the same backend coverage. The only name references are a docs lane note pointing at the llvm copy.
- **Claim** (X-identical-fixtures-15, T4-redundant-test, 1-21): Same match program and golden in match/ and llvm/.
  - Evidence: Raw-identical .kai and .out.expected; same coverage argument as the sibling-tags pair.
  - Copy that stays: examples/llvm/nested_nullary_tag_in_cons_arm.kai:1
  - Defence: Raw-identical source and golden, with the same coverage argument as the sibling-tags pair.
- **Second judge** (remove, net 25, risk low): Source and golden are byte-identical to examples/llvm, which is listed in llvm/FIXTURES (C and native).

## `examples/modules-qualified/const_home_scope/main.kai`

### 27-28  net 2, risk low, test-cannot-fail
- **Claim** (P304-48, T2-weak-oracle, 27-28): The header claims a local binder shadows the const, but the local is `limit` while the const is `LIMIT`, so nothing is shadowed.
  - Evidence: Line 4 says 'a local binder still shadows'. Line 12 declares const LIMIT and line 27 binds let limit = 55. A resolver that preferred the const over a same-named local would still pass.
  - Defence: Ran kai: a local cannot be named LIMIT (binders must be lowercase) and a const cannot be named limit (UPPER_SNAKE_CASE). Shadowing is impossible, so the header's 'a local binder still shadows' is false and these lines check nothing about consts. Removing them means dropping the matching golden line and the header sentence.
- **Second judge** (remove, net 3, risk low): Local `limit` does not shadow `LIMIT`. An uppercase binder is rejected ('a pattern binder must be lowercase', checked with the installed kai), so the lines cannot be repaired by renaming the local. Drop both lines, the golden line and the 'local binder still shadows' phrase.

## `examples/modules/pub_enforced_negative_import/lib.kai`

### 1-7  net 7, risk low, check-not-run
- **Claim** (P307-4, H2-unrun-or-rerun, 1-7): Library of the unrun negative-import fixture (P307-3).
  - Evidence: Same as P307-3.
  - Defence: Library of P307-3 with no other user.
- **Second judge** (remove, net 7, risk low): No runner executes the directory. privacy_matrix_values (test-modules-privacy-matrix) rejects the same bare call of a non-pub imported fn.

## `examples/modules/pub_enforced_negative_import/main.kai`

### 1-6  net 6, risk low, check-not-run
- **Claim** (P307-3, H2-unrun-or-rerun, 1-6): Negative privacy fixture that no runner executes. The case (bare call of a non-pub fn of an imported module) is already covered by privacy_matrix_values.
  - Evidence: examples/modules/FIXTURES has `only: runtime_binder_names runtime_helper_names`. The stage2/Makefile PRIVM and MUOMP lists omit this dir. tools/audit-test-wiring.sh checks only top-level examples/*/ dirs. It has no .out.expected, so the prune-differential corpus skips it. PRIVM_NEG_DIRS runs privacy_matrix_values, whose golden pins `hidden` is private.
  - Defence: Not in any dir list or walker that asserts its diagnostic. privacy_matrix_values, which is in PRIVM_NEG_DIRS, has the same bare call to a non-pub fn of an imported module and pins the message. main.err.expected goes too.
- **Claim** (X-unwired-fixtures-1-2, H2-unrun-or-rerun, 1-6): Negative private-fn import fixture that no gate runs. privacy_matrix_values covers the same rejection. Delete the directory (14 lines in all).
  - Evidence: No recipe or script names it, and with no .out.expected the pruning differential skips it. privacy_matrix_values pins `hidden` is private to module `lib` and runs under PRIVM_NEG_DIRS.
  - Copy that stays: examples/modules/privacy_matrix_values/main.kai:1
  - Defence: No runner found. privacy_matrix_values (in PRIVM_NEG_DIRS) pins rejection of a private fn called bare, as a higher-order value and in interpolation, plus an axiom. It still rejects correctly under kai 0.210.2 but nothing runs it. Whole directory is 14 lines.
- **Second judge** (remove, net 7, risk low): Unrun; the same rejection is gated by privacy_matrix_values. Count is main.kai 6 plus main.err.expected 1. The comment in pub_enforced_negative_prelude/lib.kai that names this fixture needs a touch-up.

## `examples/modules/pub_enforced_positive/lib.kai`

### 1-7  net 7, risk low, check-not-run
- **Claim** (P307-8, H2-unrun-or-rerun, 1-7): Library of the unrun positive fixture (P307-7).
  - Evidence: Same as P307-7.
  - Defence: Library of P307-7 with no other user.
- **Second judge** (remove, net 7, risk low): Library of an unrun positive fixture. privacy_matrix_positive covers a pub fn wrapping a private helper.

## `examples/modules/pub_enforced_positive/main.kai`

### 1-5  net 5, risk low, check-not-run
- **Claim** (P307-7, H2-unrun-or-rerun, 1-5): Positive privacy fixture whose golden is never compared. It is covered by privacy_matrix_positive.
  - Evidence: No Makefile or script names it. Only the nightly tools/prune-differential.sh corpus walk builds it, comparing pruned against unpruned and not against main.out.expected. PRIVM_POS_DIRS runs privacy_matrix_positive.
  - Defence: Only the nightly prune differential builds it (pruned against whole core; the golden is not read). privacy_matrix_positive runs importer calls to pub fns, bare and qualified, against a golden. main.out.expected goes too.
- **Claim** (X-unwired-fixtures-1-4, H2-unrun-or-rerun, 1-5): Positive `pub` fixture whose golden no gate checks. privacy_matrix_positive covers it. Delete the directory (13 lines in all).
  - Evidence: No recipe names it. Only the nightly pruning differential executes it, comparing pruned against whole core without reading the golden. privacy_matrix_positive imports a pub fn that sits beside private helpers and runs under PRIVM_POS_DIRS.
  - Copy that stays: examples/modules/privacy_matrix_positive/main.kai:1
  - Defence: Only the nightly prune differential runs it, which compares pruned with whole core and never reads the golden. privacy_matrix_positive (PRIVM_POS_DIRS, golden checked) calls a pub fn beside a private helper. Output matches when run today. Whole directory is 13 lines.
- **Second judge** (remove, net 6, risk low): Golden is never compared; privacy_matrix_positive is gated and covers it. Count includes the golden.

## `examples/modules/pub_type_pub_ctors/lib.kai`

### 1-10  net 10, risk low, check-not-run
- **Claim** (P307-10, H2-unrun-or-rerun, 1-10): Library of the unrun pub_type_pub_ctors fixture (P307-9).
  - Evidence: Same as P307-9.
  - Defence: Library of P307-9 with no other user.
- **Second judge** (remove, net 10, risk low): Library of an unrun fixture. Exported nullary constructors are covered by privacy_matrix_positive (Color = Red | Green) and pub_type_used_in_main.

## `examples/modules/pub_type_pub_ctors/main.kai`

### 1-8  net 8, risk low, check-not-run
- **Claim** (P307-9, H2-unrun-or-rerun, 1-8): `pub type` constructor export fixture with no golden runner. privacy_matrix_positive and pub_type_used_in_main cover it.
  - Evidence: grep -w pub_type_pub_ctors finds no runner. MUOMP_POS_DIRS (pub_type_used_in_main) reads A and B unqualified from an imported pub type.
  - Defence: No golden runner. pub_type_used_in_main (MUOMP_POS_DIRS) uses imported ctors unqualified, and privacy_matrix_positive uses an imported type in signatures with its ctor as an argument.
- **Claim** (X-unwired-fixtures-1-5, H2-unrun-or-rerun, 1-8): `pub type` exports its constructors: the golden is never checked and privacy_matrix_positive covers the contract. Delete the directory (20 lines in all).
  - Evidence: No recipe names it; only the golden-blind nightly pruning differential executes it. privacy_matrix_positive declares `pub type Color = Red | Green` and uses the constructor bare from the importer.
  - Copy that stays: examples/modules/privacy_matrix_positive/main.kai:1
  - Defence: Golden is never read (prune differential only). privacy_matrix_positive declares `pub type Color = Red | Green`, annotates with it and uses `Green` bare from the importer, under a checked golden. Whole directory is 20 lines.
- **Second judge** (remove, net 10, risk low): Golden is never checked. The gated privacy_matrix_positive and pub_type_used_in_main use imported nullary constructors. Count includes the 2-line golden.

## `examples/namespace-collisions/constructor_attr_homonym/ka.kai`

### 1-6  net 6, risk low, repeated-test-recipe
- **Claim** (P307-39, T4-redundant-test, 1-6): constructor_attr_homonym is byte-identical to ctor_attr_two_modules_ok, sources and golden, and runs on the same axes.
  - Evidence: diff -r of the two dirs is empty. tests/namespace_matrix.tsv:329 lists both in one row with axes c,native; drop the name there too.
  - Copy that stays: examples/namespace-collisions/ctor_attr_two_modules_ok/ka.kai:1
  - Defence: diff -r against ctor_attr_two_modules_ok is empty, and both are in the same matrix row with the same axes. The only other reference is namespace_matrix.tsv:329, which must drop the name. main.out.expected goes too.
- **Claim** (X-identical-fixtures-30, T4-redundant-test, 1-6): Module of the duplicate constructor_attr_homonym fixture.
  - Evidence: Raw-identical; goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/ctor_attr_two_modules_ok/ka.kai:1
  - Defence: Identical module; goes with constructor_attr_homonym/main.kai.
- **Second judge** (remove, net 6, risk low): diff -r shows the directory is identical to ctor_attr_two_modules_ok, and both are in the same namespace_matrix.tsv cell (C and native). Drop the name from that row.

## `examples/namespace-collisions/constructor_attr_homonym/kb.kai`

### 1-6  net 6, risk low, repeated-test-recipe
- **Claim** (P307-40, T4-redundant-test, 1-6): Duplicate of ctor_attr_two_modules_ok/kb.kai.
  - Evidence: Same as P307-39.
  - Copy that stays: examples/namespace-collisions/ctor_attr_two_modules_ok/kb.kai:1
  - Defence: Identical to ctor_attr_two_modules_ok/kb.kai.
- **Claim** (X-identical-fixtures-31, T4-redundant-test, 1-6): Module of the duplicate constructor_attr_homonym fixture.
  - Evidence: Raw-identical; goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/ctor_attr_two_modules_ok/kb.kai:1
  - Defence: Identical module; goes with constructor_attr_homonym/main.kai.
- **Second judge** (remove, net 6, risk low): Identical to ctor_attr_two_modules_ok/kb.kai, in the same matrix cell.

## `examples/namespace-collisions/constructor_attr_homonym/main.kai`

### 1-4  net 4, risk low, repeated-test-recipe
- **Claim** (P307-41, T4-redundant-test, 1-4): Duplicate of ctor_attr_two_modules_ok/main.kai.
  - Evidence: Same as P307-39.
  - Copy that stays: examples/namespace-collisions/ctor_attr_two_modules_ok/main.kai:1
  - Defence: Identical to ctor_attr_two_modules_ok/main.kai.
- **Claim** (X-identical-fixtures-29, T4-redundant-test, 1-4): Byte-identical fixture directory listed in the same matrix cell.
  - Evidence: All files identical; tests/namespace_matrix.tsv:329 lists both with axes c,native.
  - Copy that stays: examples/namespace-collisions/ctor_attr_two_modules_ok/main.kai:1
  - Defence: All files identical to ctor_attr_two_modules_ok in the same matrix cell. Remove the name from that row; the cell keeps two fixtures.
- **Second judge** (remove, net 5, risk low): Identical main and golden to ctor_attr_two_modules_ok, in the same matrix cell. Count includes the golden.

## `examples/namespace-collisions/diag_const_candidates/main.kai`

### 1-4  net 4, risk low, redundant-fixture
- **Claim** (P310-11, T4-redundant-test, 1-4): Byte-identical program to neg_ambiguous_const_bare.
  - Evidence: diff -r shows only the golden files differ. Move DIAG.expected to the survivor, add the diag axis and repoint the 'quality' row.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_const_bare/main.kai:1
  - Defence: main/ca/cb identical to neg_ambiguous_const_bare. Moving DIAG.expected there, adding diag to a row's axes and repointing keeps the same assertions; thin count does not change.
- **Second judge** (remove, net 4, risk low): main.kai, ca and cb are byte-identical to neg_ambiguous_const_bare and give the same output. Condition: the survivor has no DIAG.expected and the neg axis checks only 'is exported by multiple modules'. Move DIAG.expected ('ca, cb') into the survivor and repoint matrix row 100 (diag) to it, so the diag gate still asserts the candidate list on the C path. A plain delete would lose that assertion.

## `examples/namespace-collisions/diag_ctor_candidates/main.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (P310-2, T4-redundant-test, 1-7): Same program as neg_ambiguous_ctor_bare (and as diag_states_consequence).
  - Evidence: diff of main/pa/pb is empty. The survivor runs on neg and diag. Add the needles 'pa, pb' and 'pa.Tok(' to its DIAG.expected and repoint the matrix row.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/main.kai:1
  - Defence: main/pa/pb are identical to neg_ambiguous_ctor_bare, which already runs on neg and diag; no flags or env files differ. The survivor's real stderr contains 'pa, pb' and 'pa.Tok('. Net: 7 minus 2 needles added to its DIAG.expected. Repoint the matrix quality row.
- **Claim** (X-identical-fixtures-41, T4-redundant-test, 1-7): Same program compiled again only for extra diagnostic substrings.
  - Evidence: All .kai identical; the survivor runs neg,diag. Move 'pa, pb' and 'pa.Tok(' into its DIAG.expected and repoint matrix:189.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/main.kai:1
  - Defence: Sources identical. Move 'pa, pb' and 'pa.Tok(' into the survivor DIAG.expected and repoint the row.
- **Second judge** (remove, net 7, risk low): Byte-identical to neg_ambiguous_ctor_bare, which is already on the diag axis (row 188), with the same output. Condition: append 'pa, pb' and 'pa.Tok(' to the survivor's DIAG.expected, which lacks them, and repoint row 189 to it. The deleted 3-line golden offsets the added lines.

## `examples/namespace-collisions/diag_ctor_candidates/pa.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-3, T4-redundant-test, 1-1): Module of the duplicated diag_ctor_candidates fixture.
  - Evidence: Identical to the survivor's pa.kai; goes with P310-2.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/pa.kai:1
  - Defence: Identical module; only referenced through the fixture directory. Goes with P310-2.
- **Claim** (X-identical-fixtures-42, T4-redundant-test, 1-1): Module of the duplicate diag_ctor_candidates fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/pa.kai:1
  - Defence: Identical module; goes with diag_ctor_candidates/main.kai.
- **Second judge** (remove, net 1, risk low): Byte-identical to neg_ambiguous_ctor_bare/pa.kai. Goes with the diag_ctor_candidates merge (K2300).

## `examples/namespace-collisions/diag_ctor_candidates/pb.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-4, T4-redundant-test, 1-1): Module of the duplicated diag_ctor_candidates fixture.
  - Evidence: Identical to the survivor's pb.kai; goes with P310-2.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/pb.kai:1
  - Defence: Identical module; goes with P310-2.
- **Claim** (X-identical-fixtures-43, T4-redundant-test, 1-1): Module of the duplicate diag_ctor_candidates fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/pb.kai:1
  - Defence: Identical module; goes with diag_ctor_candidates/main.kai.
- **Second judge** (remove, net 1, risk low): Byte-identical to neg_ambiguous_ctor_bare/pb.kai. Goes with the diag_ctor_candidates merge (K2300).

## `examples/namespace-collisions/diag_extern_type_candidates/exa.kai`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P310-27, T4-redundant-test, 1-3): Module of the duplicated extern-type fixture.
  - Evidence: Identical; goes with P310-26.
  - Copy that stays: examples/namespace-collisions/extern_type_homonym/exa.kai:1
  - Defence: Identical module; goes with P310-26.
- **Claim** (X-identical-fixtures-54, T4-redundant-test, 1-3): Module of the duplicate diag_extern_type_candidates fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/extern_type_homonym/exa.kai:1
  - Defence: Identical module; goes with diag_extern_type_candidates/main.kai.
- **Second judge** (remove, net 3, risk low): Byte-identical to extern_type_homonym/exa.kai. Goes with K2324.

## `examples/namespace-collisions/diag_extern_type_candidates/exb.kai`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P310-28, T4-redundant-test, 1-3): Module of the duplicated extern-type fixture.
  - Evidence: Identical; goes with P310-26.
  - Copy that stays: examples/namespace-collisions/extern_type_homonym/exb.kai:1
  - Defence: Identical module; goes with P310-26.
- **Claim** (X-identical-fixtures-55, T4-redundant-test, 1-3): Module of the duplicate diag_extern_type_candidates fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/extern_type_homonym/exb.kai:1
  - Defence: Identical module; goes with diag_extern_type_candidates/main.kai.
- **Second judge** (remove, net 3, risk low): Byte-identical to extern_type_homonym/exb.kai. Goes with K2324.

## `examples/namespace-collisions/diag_extern_type_candidates/main.kai`

### 1-4  net 4, risk low, redundant-fixture
- **Claim** (P310-26, T4-redundant-test, 1-4): Identical program to extern_type_homonym.
  - Evidence: diff -r shows only the goldens differ. neg_extern_type_layout_conflict also covers this path with names Pt/ea/eb. Move DIAG.expected to the survivor and repoint the row.
  - Copy that stays: examples/namespace-collisions/extern_type_homonym/main.kai:1
  - Defence: Identical program to extern_type_homonym; its stderr has 'Color' and 'exa, exb', so DIAG.expected moves over with the diag axis. exb.err.expected is read by no harness found.
- **Claim** (X-identical-fixtures-53, T4-redundant-test, 1-4): One program split into a neg fixture and a diag fixture.
  - Evidence: All .kai identical; move DIAG.expected into extern_type_homonym and add diag to its axes (matrix:317/406). exb.err.expected here is read by no axis.
  - Copy that stays: examples/namespace-collisions/extern_type_homonym/main.kai:1
  - Defence: Sources identical. Move DIAG.expected into extern_type_homonym and repoint the diag row. No runner found that reads exb.err.expected (nscol reads only main.*).
- **Second judge** (remove, net 4, risk low): Identical program and diagnostic to extern_type_homonym. Condition: move DIAG.expected ('Color', 'exa, exb') to the survivor and repoint row 317 (diag). The neg golden alone does not assert the module list.

## `examples/namespace-collisions/diag_kind_candidates/ka.kai`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P310-24, T4-redundant-test, 1-3): Module of the duplicated kind fixture.
  - Evidence: Identical; goes with P310-23.
  - Copy that stays: examples/namespace-collisions/neg_kind_theory_conflict/ka.kai:1
  - Defence: Identical module; goes with P310-23.
- **Second judge** (remove, net 3, risk low): Byte-identical to neg_kind_theory_conflict/ka.kai. Goes with K2321.

## `examples/namespace-collisions/diag_kind_candidates/kb.kai`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P310-25, T4-redundant-test, 1-3): Module of the duplicated kind fixture.
  - Evidence: Identical; goes with P310-23.
  - Copy that stays: examples/namespace-collisions/neg_kind_theory_conflict/kb.kai:1
  - Defence: Identical module; goes with P310-23.
- **Second judge** (remove, net 3, risk low): Byte-identical to neg_kind_theory_conflict/kb.kai. Goes with K2321.

## `examples/namespace-collisions/diag_kind_candidates/main.kai`

### 1-4  net 4, risk low, redundant-fixture
- **Claim** (P310-23, T4-redundant-test, 1-4): Third copy of the Metric kind-conflict program.
  - Evidence: ka, kb and main are identical. Add DIAG.expected to neg_kind_theory_conflict with the diag axis and repoint the row.
  - Copy that stays: examples/namespace-collisions/neg_kind_theory_conflict/main.kai:1
  - Defence: Identical program. Built neg_kind_theory_conflict: stderr contains "'Metric' is exported by multiple modules: ka, kb", so DIAG.expected transfers with the diag axis. The stray kb.err.expected is read by no harness found.
- **Second judge** (remove, net 4, risk low): Same program and diagnostics as neg_kind_theory_conflict. Condition: move DIAG.expected ('ka, kb' list) to the survivor and repoint row 312 (diag). The neg golden checks only the headline.

## `examples/namespace-collisions/diag_no_false_cause/alpha.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (P310-18, T4-redundant-test, 1-7): Module of the duplicated false-cause fixture.
  - Evidence: Identical; goes with P310-17.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload/alpha.kai:1
  - Defence: Identical module; goes with P310-17.
- **Claim** (X-identical-fixtures-48, T4-redundant-test, 1-7): Module of the duplicate diag_no_false_cause fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload/alpha.kai:1
  - Defence: Identical module; goes with diag_no_false_cause/main.kai.
- **Second judge** (remove, net 7, risk low): Byte-identical to ctor_same_payload/alpha.kai. Goes with K2315.

## `examples/namespace-collisions/diag_no_false_cause/beta.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (P310-19, T4-redundant-test, 1-7): Module of the duplicated false-cause fixture.
  - Evidence: Identical; goes with P310-17.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload/beta.kai:1
  - Defence: Identical module; goes with P310-17.
- **Claim** (X-identical-fixtures-49, T4-redundant-test, 1-7): Module of the duplicate diag_no_false_cause fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload/beta.kai:1
  - Defence: Identical module; goes with diag_no_false_cause/main.kai.
- **Second judge** (remove, net 7, risk low): Byte-identical to ctor_same_payload/beta.kai. Goes with K2315.

## `examples/namespace-collisions/diag_no_false_cause/main.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (P310-17, T4-redundant-test, 1-7): Same RepositoryFailure program as ctor_same_payload.
  - Evidence: diff -r shows the .kai files are identical; only the goldens differ. Move DIAG.forbidden to ctor_same_payload (already on diag) and repoint the false-cause row.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload/main.kai:1
  - Defence: .kai files identical to ctor_same_payload, which is already on diag. Move DIAG.forbidden and also add the 'alpha, beta' needle (absent from the survivor's DIAG.expected, present in its stderr).
- **Claim** (X-identical-fixtures-47, T4-redundant-test, 1-7): Same program compiled again for one forbidden line.
  - Evidence: All .kai identical, both on the diag axis. Move DIAG.forbidden and 'alpha, beta' into ctor_same_payload and repoint matrix:213.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload/main.kai:1
  - Defence: Sources identical. Move DIAG.forbidden and 'alpha, beta' into ctor_same_payload and repoint the false-cause row.
- **Second judge** (remove, net 7, risk low): Byte-identical to ctor_same_payload, already on the diag axis (row 397). Condition: move DIAG.forbidden to the survivor, add 'alpha, beta' to its DIAG.expected and repoint row 213. The forbidden line is the unique assertion and must not be dropped.

## `examples/namespace-collisions/diag_protocol_candidates/main.kai`

### 1-4  net 4, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-50, T4-redundant-test, 1-4): One program split into a neg fixture and a diag fixture.
  - Evidence: All .kai identical; move DIAG.expected into the survivor and add the diag axis (matrix:264/266).
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_protocol_bare/main.kai:1
  - Defence: Sources identical. Move DIAG.expected into the survivor and repoint the existing diag row to it, which avoids adding diag to the neg row.
- **Second judge** (remove, net 4, risk low): Byte-identical to neg_ambiguous_protocol_bare, with the same output. Condition: move DIAG.expected ('qa, qb') to the survivor and repoint row 266 (diag). The neg golden does not assert the list.

## `examples/namespace-collisions/diag_protocol_candidates/qa.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-51, T4-redundant-test, 1-7): Module of the duplicate diag_protocol_candidates fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_protocol_bare/qa.kai:1
  - Defence: Identical module; goes with diag_protocol_candidates/main.kai.
- **Second judge** (remove, net 7, risk low): Byte-identical to neg_ambiguous_protocol_bare/qa.kai. Goes with K3547.

## `examples/namespace-collisions/diag_protocol_candidates/qb.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-52, T4-redundant-test, 1-7): Module of the duplicate diag_protocol_candidates fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_protocol_bare/qb.kai:1
  - Defence: Identical module; goes with diag_protocol_candidates/main.kai.
- **Second judge** (remove, net 7, risk low): Byte-identical to neg_ambiguous_protocol_bare/qb.kai. Goes with K3547.

## `examples/namespace-collisions/diag_states_consequence/main.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (P310-5, T4-redundant-test, 1-7): Third copy of the ambiguous-Tok program.
  - Evidence: diff against diag_ctor_candidates is empty. Only DIAG.expected differs (adds 'qualify'). Fold that needle into neg_ambiguous_ctor_bare and repoint the 'constructor/consequence' row.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/main.kai:1
  - Defence: Same program again. Only the 'qualify' needle is extra, and the survivor's diagnostic contains it. Repoint the 'constructor consequence' row; the row still has two distinct fixtures.
- **Claim** (X-identical-fixtures-44, T4-redundant-test, 1-7): Same program compiled again only to assert 'qualify'.
  - Evidence: All .kai identical; append 'pa, pb' and 'qualify' to the survivor DIAG.expected and repoint matrix:403.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/main.kai:1
  - Defence: Sources identical. Move 'pa, pb' and 'qualify' into the survivor DIAG.expected and repoint the consequence row.
- **Second judge** (remove, net 7, risk low): Byte-identical to neg_ambiguous_ctor_bare, which is on the diag axis. Condition: add 'qualify' (and 'pa, pb', shared with K2300) to the survivor's DIAG.expected and repoint row 403. As it stands the survivor does not assert the help advice.

## `examples/namespace-collisions/diag_states_consequence/pa.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-6, T4-redundant-test, 1-1): Module of the duplicated diag_states_consequence fixture.
  - Evidence: Identical; goes with P310-5.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/pa.kai:1
  - Defence: Identical module; goes with P310-5.
- **Claim** (X-identical-fixtures-45, T4-redundant-test, 1-1): Module of the duplicate diag_states_consequence fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/pa.kai:1
  - Defence: Identical module; goes with diag_states_consequence/main.kai.
- **Second judge** (remove, net 1, risk low): Byte-identical to neg_ambiguous_ctor_bare/pa.kai. Goes with K2303.

## `examples/namespace-collisions/diag_states_consequence/pb.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-7, T4-redundant-test, 1-1): Module of the duplicated diag_states_consequence fixture.
  - Evidence: Identical; goes with P310-5.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/pb.kai:1
  - Defence: Identical module; goes with P310-5.
- **Claim** (X-identical-fixtures-46, T4-redundant-test, 1-1): Module of the duplicate diag_states_consequence fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_ctor_bare/pb.kai:1
  - Defence: Identical module; goes with diag_states_consequence/main.kai.
- **Second judge** (remove, net 1, risk low): Byte-identical to neg_ambiguous_ctor_bare/pb.kai. Goes with K2303.

## `examples/namespace-collisions/diag_states_consequence_nullary/main.kai`

### 1-10  net 9, risk low, redundant-fixture
- **Claim** (P310-8, T4-redundant-test, 1-10): Same nullary Ready|Busy ambiguity as ctor_same_payload_nullary, with other module names.
  - Evidence: Both write bare `let s = Ready` with two imported homes. The survivor runs neg and diag and only has extra unused `show` fns. Add the needle 'qualify the constructor' to its DIAG.expected and repoint the row.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload_nullary/main.kai:1
  - Defence: Built ctor_same_payload_nullary: its stderr has 'bare name Ready ... alpha, beta', 'alpha.Ready', 'beta.Ready' and 'qualify the constructor', the same shape the sa/sb fixture asserts. The extra show fns do not change the diagnostic. Add the 'qualify the constructor' and 'alpha, beta' needles to the survivor and repoint the consequence row. The nullary-help comment could move too.
- **Second judge** (remove, net 10, risk low): Same nullary ambiguity as ctor_same_payload_nullary (diag axis, row 397). Output is identical apart from module names. Condition: add 'qualify the constructor' and 'alpha, beta' to the survivor's DIAG.expected and repoint row 403. The survivor does not assert the help line today.

## `examples/namespace-collisions/diag_states_consequence_nullary/sa.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-9, T4-redundant-test, 1-1): Module of the redundant nullary fixture.
  - Evidence: Goes with P310-8.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload_nullary/alpha.kai:1
  - Defence: Module of the redundant nullary fixture; no other referrer.
- **Second judge** (remove, net 1, risk low): Module of the nullary duplicate. ctor_same_payload_nullary/alpha.kai exercises the same Ready|Busy shape. Goes with K2306.

## `examples/namespace-collisions/diag_states_consequence_nullary/sb.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-10, T4-redundant-test, 1-1): Module of the redundant nullary fixture.
  - Evidence: Goes with P310-8.
  - Copy that stays: examples/namespace-collisions/ctor_same_payload_nullary/beta.kai:1
  - Defence: Module of the redundant nullary fixture; no other referrer.
- **Second judge** (remove, net 1, risk low): Module of the nullary duplicate. ctor_same_payload_nullary/beta.kai covers it. Goes with K2306.

## `examples/namespace-collisions/diag_type_position_owner/dp.kai`

### 1-6  net 6, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-57, T4-redundant-test, 1-6): Module of the duplicate diag_type_position_owner fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/type_bare_contested_in_imported_module/dp.kai:1
  - Defence: Code identical, comments differ; goes with diag_type_position_owner/main.kai.
- **Second judge** (remove, net 6, risk low): Code is identical to type_bare_contested_in_imported_module/dp.kai; only the comment differs, and the diagnostic is the same. Goes with K3550.

## `examples/namespace-collisions/diag_type_position_owner/main.kai`

### 1-4  net 4, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-56, T4-redundant-test, 1-4): One program split into a neg fixture and a diag fixture.
  - Evidence: All .kai identical; the diag copy only asserts 'dp.kai'. Move DIAG.expected into the survivor and add the diag axis (matrix:152/153).
  - Copy that stays: examples/namespace-collisions/type_bare_contested_in_imported_module/main.kai:1
  - Defence: Sources identical apart from comments. Move DIAG.expected into the survivor and repoint the diag row (together with the return variant).
- **Second judge** (remove, net 4, risk low): Same program as type_bare_contested_in_imported_module. Condition: move DIAG.expected ('dp.kai', the owning file) to the survivor and repoint row 153 (diag). The survivor's neg golden checks only the headline, so it would not catch a wrong owning file.

## `examples/namespace-collisions/fmt_qualified_roundtrip/main.kai`

### 1-11  net 11, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-32, T1-cant-fail, 1-11): Named a formatter round-trip, but the harness only builds and runs it, like ctor_qualified_pattern.
  - Evidence: Same code and golden; tools/nscol-run.sh never invokes kai fmt. The survivor runs c,native,asan. Repoint tests/namespace_matrix.tsv:394 or write a real round-trip.
  - Copy that stays: examples/namespace-collisions/ctor_qualified_pattern/main.kai:1
  - Defence: It does build, run and diff, but identically to ctor_qualified_pattern, and nscol-run.sh never calls kai fmt. Repoint the fmt matrix row (the matrix gate fails on a missing directory).
- **Second judge** (remove, net 13, risk low): diff -r shows it is identical to ctor_qualified_pattern, which runs on c, native and asan (a superset of c, native). Nothing runs kai fmt on it specifically, and the tree-wide fmt check still sees the survivor. Delete main, the golden and matrix row 394.

## `examples/namespace-collisions/fmt_qualified_roundtrip/pa.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-33, T1-cant-fail, 1-1): Module of the redundant fmt_qualified_roundtrip fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/ctor_qualified_pattern/pa.kai:1
  - Defence: Identical module; goes with fmt_qualified_roundtrip/main.kai.
- **Second judge** (remove, net 1, risk low): Byte-identical to ctor_qualified_pattern/pa.kai. It goes with the fmt_qualified_roundtrip directory.

## `examples/namespace-collisions/fmt_qualified_roundtrip/pb.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-34, T1-cant-fail, 1-1): Module of the redundant fmt_qualified_roundtrip fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/ctor_qualified_pattern/pb.kai:1
  - Defence: Identical module; goes with fmt_qualified_roundtrip/main.kai.
- **Second judge** (remove, net 1, risk low): Byte-identical to ctor_qualified_pattern/pb.kai. It goes with the directory.

## `examples/namespace-collisions/green_const_interp/ca.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-30, T4-redundant-test, 1-1): Module of the redundant const interpolation fixture.
  - Evidence: Identical; goes with P310-29.
  - Copy that stays: examples/namespace-collisions/green_const_homonym/ca.kai:1
  - Defence: Identical module; goes with P310-29.
- **Second judge** (remove, net 1, risk low): Identical to green_const_homonym/ca.kai. It goes with the redundant directory.

## `examples/namespace-collisions/green_const_interp/cb.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-31, T4-redundant-test, 1-1): Module of the redundant const interpolation fixture.
  - Evidence: Identical; goes with P310-29.
  - Copy that stays: examples/namespace-collisions/green_const_homonym/cb.kai:1
  - Defence: Identical module; goes with P310-29.
- **Second judge** (remove, net 1, risk low): Identical to green_const_homonym/cb.kai. It goes with the redundant directory.

## `examples/namespace-collisions/green_const_interp/main.kai`

### 1-6  net 6, risk low, redundant-fixture
- **Claim** (P310-29, T4-redundant-test, 1-6): green_const_homonym already reads both qualified constants inside an interpolation.
  - Evidence: homonym prints "#{ca.MAX} #{cb.MAX}", interp prints "a=#{ca.MAX} b=#{cb.MAX}". Same modules, same c,native axes. Repoint the interpolation row.
  - Copy that stays: examples/namespace-collisions/green_const_homonym/main.kai:1
  - Defence: green_const_homonym reads both qualified consts inside one interpolated string on the same c,native axes. The only difference is literal text and a block body, neither of which affects qualifier resolution. Repoint the interpolation row.
- **Second judge** (remove, net 8, risk low): green_const_homonym reads ca.MAX and cb.MAX inside an interpolation on the same c and native axes, and its golden distinguishes the two values. Only the body form and literal text differ. Delete main, the golden and matrix row 97.

## `examples/namespace-collisions/kind_theory_import_order/ka.kai`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P310-21, T4-redundant-test, 1-3): Module of the duplicated kind fixture.
  - Evidence: Identical; goes with P310-20.
  - Copy that stays: examples/namespace-collisions/neg_kind_theory_conflict/ka.kai:1
  - Defence: Identical module; goes with P310-20.
- **Second judge** (remove, net 3, risk low): Identical to neg_kind_theory_conflict/ka.kai, and nothing else references it.

## `examples/namespace-collisions/kind_theory_import_order/kb.kai`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P310-22, T4-redundant-test, 1-3): Module of the duplicated kind fixture.
  - Evidence: Identical; goes with P310-20.
  - Copy that stays: examples/namespace-collisions/neg_kind_theory_conflict/kb.kai:1
  - Defence: Identical module; goes with P310-20.
- **Second judge** (remove, net 3, risk low): Identical to neg_kind_theory_conflict/kb.kai, and nothing else references it.

## `examples/namespace-collisions/kind_theory_import_order/main.kai`

### 1-4  net 4, risk low, redundant-fixture
- **Claim** (P310-20, T4-redundant-test, 1-4): Identical to neg_kind_theory_conflict. Despite the name it never reverses the import order.
  - Evidence: main, ka, kb and main.err.expected have the same contents; both run neg,neg-native. There is only one order (ka, kb). Repoint the row or write a real reversed-order variant.
  - Copy that stays: examples/namespace-collisions/neg_kind_theory_conflict/main.kai:1
  - Defence: git history shows it was born with `import ka; import kb` and never reversed; neg_kind_theory_conflict is identical on the same axes. The 'import-order' matrix cell is already hollow; a reversed variant would be the better fix.
- **Second judge** (remove, net 6, risk low): The whole directory is identical to neg_kind_theory_conflict (diff -r), on the same neg and neg-native axes. The import order is not reversed. Delete main, the golden and matrix row 408.

## `examples/namespace-collisions/ladder_ambiguous_errors/main.kai`

### 1-4  net 4, risk low, redundant-fixture
- **Claim** (P310-32, T4-redundant-test, 1-4): Same ambiguous bare-function call as neg_ambiguous_fn_bare, with other identifiers.
  - Evidence: xa/xb `shared` against na/nb `helper`, same DIAG shape. The survivor runs neg, neg-native and diag. Repoint the ladder row.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_fn_bare/main.kai:1
  - Defence: Same shape as neg_ambiguous_fn_bare, which runs neg, neg-native and diag. The one extra pin, the 'error: ' prefix (severity), is covered by the neg axes asserting a non-zero exit.
- **Second judge** (remove, net 8, risk low): neg_ambiguous_fn_bare has the same program shape and runs on diag, with equivalent DIAG lines, plus neg and neg-native. Only the 'error:' prefix is extra here, and the neg axis already fails if the call is accepted. Delete main, DIAG.expected and matrix row 416.

## `examples/namespace-collisions/ladder_ambiguous_errors/xa.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-33, T4-redundant-test, 1-1): Module of the redundant ladder fixture.
  - Evidence: Goes with P310-32.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_fn_bare/na.kai:1
  - Defence: Same module body apart from names; goes with P310-32.
- **Second judge** (remove, net 1, risk low): Module of the redundant ladder fixture. na.kai in neg_ambiguous_fn_bare plays the same role.

## `examples/namespace-collisions/ladder_ambiguous_errors/xb.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (P310-34, T4-redundant-test, 1-1): Module of the redundant ladder fixture.
  - Evidence: Goes with P310-32.
  - Copy that stays: examples/namespace-collisions/neg_ambiguous_fn_bare/nb.kai:1
  - Defence: Same module body apart from names; goes with P310-32.
- **Second judge** (remove, net 1, risk low): Module of the redundant ladder fixture. nb.kai in neg_ambiguous_fn_bare plays the same role.

## `examples/namespace-collisions/neg_ambiguous_effect_bare/ea.kai`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P310-15, T4-redundant-test, 1-3): Module of the redundant effect fixture.
  - Evidence: Identical; goes with P310-14.
  - Copy that stays: examples/namespace-collisions/diag_effect_candidates/ea.kai:1
  - Defence: Identical module; goes with P310-14.
- **Claim** (X-identical-fixtures-36, T4-redundant-test, 1-3): Module of the duplicate neg_ambiguous_effect_bare fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/diag_effect_candidates/ea.kai:1
  - Defence: Identical module; goes with neg_ambiguous_effect_bare/main.kai.
- **Second judge** (remove, net 3, risk low): Identical to diag_effect_candidates/ea.kai. It goes with the redundant directory.

## `examples/namespace-collisions/neg_ambiguous_effect_bare/eb.kai`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P310-16, T4-redundant-test, 1-3): Module of the redundant effect fixture.
  - Evidence: Identical; goes with P310-14.
  - Copy that stays: examples/namespace-collisions/diag_effect_candidates/eb.kai:1
  - Defence: Identical module; goes with P310-14.
- **Claim** (X-identical-fixtures-37, T4-redundant-test, 1-3): Module of the duplicate neg_ambiguous_effect_bare fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/diag_effect_candidates/eb.kai:1
  - Defence: Identical module; goes with neg_ambiguous_effect_bare/main.kai.
- **Second judge** (remove, net 3, risk low): Identical to diag_effect_candidates/eb.kai. It goes with the redundant directory.

## `examples/namespace-collisions/neg_ambiguous_effect_bare/main.kai`

### 1-6  net 6, risk low, redundant-fixture
- **Claim** (P310-14, T4-redundant-test, 1-6): Fully covered by diag_effect_candidates.
  - Evidence: Identical sources and main.err.expected. The survivor runs diag, neg, neg-modular and neg-native, a superset of the axes. Repoint the 'diagnose' row.
  - Copy that stays: examples/namespace-collisions/diag_effect_candidates/main.kai:1
  - Defence: Sources and main.err.expected identical; diag_effect_candidates runs diag, neg, neg-native and neg-modular, a superset. Only the matrix references the fixture.
- **Claim** (X-identical-fixtures-35, T4-redundant-test, 1-6): Same program and main.err.expected as diag_effect_candidates.
  - Evidence: All .kai identical; the survivor runs diag,neg,neg-native,neg-modular (matrix:229), a superset.
  - Copy that stays: examples/namespace-collisions/diag_effect_candidates/main.kai:1
  - Defence: Sources and main.err.expected identical; the survivor runs a superset of axes. Repoint the effect diagnose row to diag_effect_candidates, or the cell drops to one fixture and trips the thin ratchet.
- **Second judge** (remove, net 7, risk low): Same program and err golden as diag_effect_candidates, which runs diag, neg, neg-native and neg-modular (a superset). Repoint matrix row 228 to diag_effect_candidates rather than leaving one fixture there, so the thin-cell ratchet does not rise.

## `examples/namespace-collisions/neg_ambiguous_type_bare/main.kai`

### 1-6  net 6, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-38, T4-redundant-test, 1-6): Same program as diag_type_candidates with a weaker golden.
  - Evidence: All .kai identical; the survivor is on neg,neg-native,neg-modular too (matrix:114) and asserts the full 'bare name ... modules: ta, tb' line.
  - Copy that stays: examples/namespace-collisions/diag_type_candidates/main.kai:1
  - Defence: Same sources; diag_type_candidates is in the same cell with a stronger main.err.expected, and the cell keeps two.
- **Second judge** (remove, net 7, risk low): Same program as diag_type_candidates, which is in the same matrix row 114 on neg, neg-native and neg-modular, also runs diag, and has a stricter golden. The row keeps two fixtures.

## `examples/namespace-collisions/neg_ambiguous_type_bare/ta.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-39, T4-redundant-test, 1-1): Module of the duplicate neg_ambiguous_type_bare fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/diag_type_candidates/ta.kai:1
  - Defence: Identical module; goes with neg_ambiguous_type_bare/main.kai.
- **Second judge** (remove, net 1, risk low): Same as diag_type_candidates/ta.kai. It goes with the redundant directory.

## `examples/namespace-collisions/neg_ambiguous_type_bare/tb.kai`

### 1-1  net 1, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-40, T4-redundant-test, 1-1): Module of the duplicate neg_ambiguous_type_bare fixture.
  - Evidence: Goes with its main.kai.
  - Copy that stays: examples/namespace-collisions/diag_type_candidates/tb.kai:1
  - Defence: Identical module; goes with neg_ambiguous_type_bare/main.kai.
- **Second judge** (remove, net 1, risk low): Same as diag_type_candidates/tb.kai. It goes with the redundant directory.

## `examples/namespace-collisions/own_fn_from_handler_clause/main.kai`

### 1-6  net 6, risk medium, repeated-test-recipe
- **Claim** (P314-9, T4-redundant-test, 1-6): Driver of the redundant own_fn_from_handler_clause fixture (see P314-8). Its main.out.expected goes with it.
  - Evidence: Its output 101/101 is the direct and in_clause lines of own_fn_call_forms_matrix's golden.
  - Defence: Driver of the redundant fixture; its 101/101 output is already in the matrix golden. git grep finds only matrix row 86 naming the directory. Same condition as P314-8: repoint the row.
- **Second judge** (remove, net 8, risk medium): own_fn_call_forms_matrix (and _nested) has the same direct call and the same clause `resume(one(1))` against stdlib `one`, on c, native and modular. own_fn_from_handler_clause_two_modules isolates the clause path without a lambda. Count includes the 2-line golden. Condition: matrix row 86 must name own_fn_call_forms_matrix in place of this fixture, or the thin ratchet fails. Residual risk: emission order in the matrix (lambda before clause) could mask a rotation bug against a stdlib homonym.

## `examples/namespace-collisions/own_fn_from_handler_clause/pkg.kai`

### 1-16  net 16, risk medium, repeated-test-recipe
- **Claim** (P314-8, T4-redundant-test, 1-16): Fully contained in own_fn_call_forms_matrix: the same `effect Ask`, `fn one(n) = n + 100`, a direct call, and a handler clause `resume(one(1))` against the stdlib homonym.
  - Evidence: own_fn_call_forms_matrix/pkg.kai lines 5-21 have direct and in_clause with identical bodies. Both run on c,native,modular (namespace_matrix.tsv:86 and :88). own_fn_from_handler_clause_two_modules stays for matrix row 86. The row entry needs editing. No script names the fixture.
  - Defence: own_fn_call_forms_matrix has the identical effect, fn one, direct call and resume(one(1)) clause on the same axes. Clause-table rotation is per item and pure (e9fcc13a6), so lambdas in the same module cannot mask a failure. Condition: matrix row 86 must be repointed to own_fn_call_forms_matrix, not just trimmed. Thin count is 72 and the baseline is 72, so a one-fixture row fails test-namespace-matrix.
- **Second judge** (remove, net 16, risk medium): Module of the same fixture. Effect, fn, direct call and clause are all contained in own_fn_call_forms_matrix/pkg.kai, on the same axes. It goes with K2446 and the matrix row edit.

## `examples/namespace-collisions/reexport_same_home/base.kai`

### 1-1  net 1, risk low, repeated-test-recipe
- **Claim** (P314-12, T4-redundant-test, 1-1): Base module of the redundant reexport_same_home fixture.
  - Evidence: Equivalent to reexport_two_levels/lvl0.kai.
  - Defence: Same shape as reexport_two_levels/lvl0.kai. It goes with P314-10.
- **Second judge** (remove, net 1, risk low): reexport_two_levels has the same direct call plus one-hop wrapper (and a second hop), on the same c and native axes.

## `examples/namespace-collisions/reexport_same_home/main.kai`

### 1-4  net 4, risk low, repeated-test-recipe
- **Claim** (P314-10, T4-redundant-test, 1-4): reexport_same_home is a strict prefix of reexport_two_levels: a base fn called qualified, both directly and through a one-hop wrapper module.
  - Evidence: reexport_two_levels/main.kai prints lvl0.origin() and lvl1.hop(), the same shape as base.origin() and mid.passthru(), then adds a second hop. Both run on c,native (namespace_matrix.tsv:358-359). Row 358 would need repointing.
  - Defence: reexport_two_levels contains the same direct qualified call and one-hop wrapper call, plus a second hop, on the same axes. Row 358 already has one fixture, so deleting or repointing it does not raise the thin count. Only that row names the directory.
- **Second judge** (remove, net 6, risk low): Strict prefix of reexport_two_levels. Count is main (4), golden (1) and matrix row 358 (1), which must be dropped. That row is already thin, so the ratchet only improves.

## `examples/namespace-collisions/reexport_same_home/mid.kai`

### 1-3  net 3, risk low, repeated-test-recipe
- **Claim** (P314-11, T4-redundant-test, 1-3): Middle module of the redundant reexport_same_home fixture.
  - Evidence: Equivalent to reexport_two_levels/lvl1.kai.
  - Defence: Same shape as reexport_two_levels/lvl1.kai. It goes with P314-10.
- **Second judge** (remove, net 3, risk low): Middle module of the same redundant fixture; lvl1.kai plays this role in reexport_two_levels.

## `examples/namespace-collisions/type_param_vs_contested_import/main.kai`

### 1-12  net 12, risk low, test-cannot-fail
- **Claim** (P316-1, T1-cant-fail, 1-12): The collision under test is gone. The binder is `t`, but pa.kai and pb.kai still export `T`, so no contested name exists. The comment still describes `T`. Restore it (for example by pinning an edition that accepts uppercase type parameters) or delete the directory, including pa.kai, pb.kai, the golden and the matrix reference.
  - Evidence: git log -p: b2e1302df changed `fn ident[T](x: T)` to `fn ident[t](x: t)`. Current pa.kai is `pub type T`. Listed in tests/namespace_matrix.tsv row 151. Static reading only.
  - Defence: Binder is `t`, imports export `T`, so no name is contested. `kai build` rejects both `[T]` and a lowercase type name, so the collision cannot be restored. imported_upper_tparam already pins the uppercase rejection. Deleting also requires editing namespace_matrix.tsv row 151 (N/A or removal), because namespace_matrix.sh fails on a dangling directory.
- **Second judge** (remove, net 15, risk low): The binder is now `t` while the imports export `T`, so no contested name exists. It cannot be restored: uppercase type parameters parse only under `kai migrate` (parse_program_legacy), in no edition. Count includes pa, pb and golden. Matrix row 151 must become an N/A row.

## `examples/namespace-collisions/type_param_vs_contested_import_nested/main.kai`

### 1-11  net 11, risk low, test-cannot-fail
- **Claim** (P316-3, T1-cant-fail, 1-11): Same as P316-1: `type Holder[t]` cannot collide with the imported `T`.
  - Evidence: Line 7 uses `t`; pa.kai and pb.kai export `T`. Matrix row 157.
  - Defence: `Holder[t]` cannot collide with `T`. Matrix row 157 must change with the deletion.
- **Second judge** (remove, net 14, risk low): `Holder[t]` cannot collide with the imported `T`, and the collision cannot be written again. Count includes pa, pb and golden. Matrix row 157 becomes N/A.

## `examples/namespace-collisions/type_param_vs_contested_import_on_type/main.kai`

### 1-11  net 11, risk low, test-cannot-fail
- **Claim** (P316-4, T1-cant-fail, 1-11): Same as P316-1: `type Holder[t]` cannot collide with `T`. The comment says `[T]` binds `T`, which is false.
  - Evidence: Lines 4-8; pa.kai and pb.kai export `T`.
  - Defence: Comment says `[T]` binds `T` but the code uses `t`; nothing is contested. Matrix row 157 must change with the deletion.
- **Second judge** (remove, net 14, risk low): Same as K2561: the comment says `[T]` binds `T`, but the code binds `t`. Shares matrix row 157.

## `examples/namespace-collisions/type_param_vs_contested_import_return/main.kai`

### 1-12  net 12, risk low, test-cannot-fail
- **Claim** (P316-2, T1-cant-fail, 1-12): Same as P316-1: `first[t]` cannot collide with the imported `pa.T` or `pb.T`.
  - Evidence: Lines 7-10 use `t`; pa.kai and pb.kai export `T`.
  - Defence: Same: `first[t]` cannot collide with `T`. The only references are matrix row 151, which must change with it.
- **Second judge** (remove, net 15, risk low): `first[t]` cannot collide with `pa.T` or `pb.T`. Shares matrix row 151 with K2559.

## `examples/native/stdout_hello.kai`

### 1-15  net 15, risk low, repeated-test-recipe
- **Claim** (P317-11, T4-redundant-test, 1-15): Subsumed by stdout_multi.kai, which installs the same default Stdout handler and prints twice under the same runner. The header is lane history.
  - Evidence: Both are run only by the tools/test-native-parity.sh glob with identical flags.
  - Defence: stdout_multi installs the same default Stdout handler under the same runner and prints twice. No gate names stdout_hello; only docs/lane-experience-kir-native-builtin-defaults.md mentions it.
- **Second judge** (remove, net 15, risk low): stdout_multi.kai installs the same default Stdout handler under the same test-native-parity glob and prints twice. No list names stdout_hello.

## `examples/negative/effects/rigid_row_points_at_argument.kai`

### 1-7  net 7, risk low, repeated-test-recipe
- **Claim** (P318-6, T4-redundant-test, 1-7): Byte-identical program to rigid_row_into_pure_param.kai. One .diag.expected on the latter can pin both the message and the 4:12 location.
  - Evidence: Both define run_pure, leak[e] and main identically; goldens differ only in which needle they check, same runner.
  - Defence: diff shows the programs identical. One .diag.expected on rigid_row_into_pure_param can hold both the message and its own filename with :4:12 (delete its .err.expected). No references to either name elsewhere.
- **Claim** (X-identical-fixtures-8, T4-redundant-test, 1-7): Same program twice, one golden pinning the message and the other the position.
  - Evidence: Raw-identical .kai, same runner and flags. Give the survivor a .diag.expected holding both the message and ':4:12' (with its own stem).
  - Copy that stays: examples/negative/effects/rigid_row_into_pure_param.kai:1
  - Defence: Raw-identical. Safe only if the position line moves into a new survivor .diag.expected together with the message (test-negative checks every .diag.expected line), using the survivor's file stem.
- **Second judge** (remove, net 7, risk low): Identical program to rigid_row_into_pure_param. Condition: replace the survivor's .err.expected with a .diag.expected holding both the message and `rigid_row_into_pure_param.kai:4:12`. A second line in .err.expected would be ignored (head -1).

## `examples/negative/mutable/param_array_write_no_row.kai`

### 1-14  net 14, risk medium, repeated-test-recipe
- **Claim** (X-identical-fixtures-4, T4-redundant-test, 1-14): Same program rejected twice; this copy asserts only half of the message.
  - Evidence: test-effects-array_mutable_required (stage2/Makefile:5040) requires both lines, this one only 'effect not handled: Mutable'. Trade-off: the survivor is not in test-check-parity; param_ref_write_no_row.kai:2 names this file.
  - Copy that stays: examples/effects/array_mutable_required.kai:1
  - Defence: The survivor target requires both diagnostic lines. The loss is --check parity for this exact shape, which sibling negative/mutable fixtures also exercise for the same diagnostic. Update the comment at param_ref_write_no_row.kai:2.
- **Second judge** (remove, net 15, risk medium): Same code as effects/array_mutable_required, which asserts both message lines under test-effects; that and test-negative are both in tier1. The survivor runs flagless (oldest edition), but param_array_write_other_row still covers the missing-Mutable rejection at the current edition. The build/check parity run of this exact program is lost.

## `examples/negative/oneshot/resume_let_then_tail.kai`

### 1-21  net 21, risk low, repeated-test-recipe
- **Claim** (P319-15, T4-redundant-test, 1-21): Same clause body as resume_twice (`let _ = resume(()); resume(())`), with only the effect and op names changed.
  - Evidence: Identical golden '`resume` may be called twice on one path' and identical runner.
  - Copy that stays: examples/negative/oneshot/resume_twice.kai:13
  - Defence: Added with the resume splitter (3993ee796), but its clause body is identical to resume_twice. Only the names, a zero-argument op and a let-bound handle differ, none of which the clause scan depends on.
- **Second judge** (remove, net 22, risk low): Same clause body as resume_twice (`let _ = resume(()); resume(())`). The twice check in resume_split depends only on the clause, not on the op name or where the handle sits. Count includes golden.

## `examples/negative/oneshot/resume_with_values_twice.kai`

### 1-19  net 19, risk low, repeated-test-recipe
- **Claim** (P319-16, T4-redundant-test, 1-19): A let-bound resume then a tail resume, differing from resume_twice only in the argument literals.
  - Evidence: Same AST shape, golden and runner. resume_collect_pair covers the non-tail pair.
  - Copy that stays: examples/negative/oneshot/resume_twice.kai:13
  - Defence: Let-bound then tail resume, as in resume_twice. The named-binder variant is also exercised by resume_collect_pair.
- **Second judge** (remove, net 20, risk low): Let-bound resume then tail resume, as in resume_twice. The scan treats `let v` and `let _` alike unless the binder shadows resume, and resume_collect_pair covers named binders. Count includes golden.

## `examples/negative/parser_syntax/let_if_pattern.kai`

### 1-7  net 7, risk low, repeated-test-recipe
- **Claim** (P319-14, T4-redundant-test, 1-7): A reserved word used as a let binding (`if`) repeats let_keyword_pattern (`fn`).
  - Evidence: Both goldens read '`X` is a reserved word and cannot name a pattern binding', the same branch.
  - Copy that stays: examples/negative/parser_syntax/let_keyword_pattern.kai:6
  - Defence: is_reserved_word in parse_state.kai is one generic predicate over lowercase non-identifier tokens, so `if` and `fn` take the same path. Also drop the fmt_tree_exempt.txt entry.
- **Second judge** (remove, net 9, risk low): `if` and `fn` take the same generic is_reserved_word path in the pattern parser, which let_keyword_pattern covers. Count includes golden and the fmt_tree_exempt.txt entry.

## `examples/negative/patterns/non_exhaustive_match.kai`

### 1-12  net 12, risk low, repeated-test-recipe
- **Claim** (X-identical-fixtures-7, T4-redundant-test, 1-12): Same non-exhaustive match program; asserts only the headline.
  - Evidence: Same code and runners. The survivor .diag.expected includes the headline plus position, missing and covered variants.
  - Copy that stays: examples/negative/diagnostic_quality/missing_variant_help.kai:1
  - Defence: Code identical; the survivor .diag.expected contains the headline and more, with the same runners. Only lane docs name the removed file.
- **Second judge** (remove, net 13, risk low): Same program as diagnostic_quality/missing_variant_help. Its .diag.expected includes the headline plus more lines and runs under the same test-negative and check-parity gates. No other consumer names this fixture.

## `examples/negative/type_invariants/arith_string.kai`

### 1-9  net 9, risk medium, repeated-test-recipe
- **Claim** (X-identical-fixtures-6, T4-redundant-test, 1-9): Same type error as the caret fixture, asserting only its first line.
  - Evidence: Both run by test-negative and test-check-parity; the survivor .diag.expected contains this golden plus location and expected/found. Repoint test-typecheck (Makefile:1251), which reads <stem>.err.expected.
  - Copy that stays: examples/negative/diagnostic_quality/caret_arith_operator.kai:1
  - Defence: The survivor asserts a superset in test-negative and check-parity. Required: change the test-typecheck recipe (Makefile:1251) to use the survivor and read .diag.expected, since it has no .err.expected.
- **Second judge** (remove, net 10, risk medium): Same program as caret_arith_operator, which checks more. The root Makefile test-typecheck (line ~1251) names arith_string.kai, so in the same change repoint it to the caret fixture and its .diag.expected, whose first line is the same headline. Deleting without that breaks the gate.

## `examples/packages/native_diamond/check.sh`

### 16-16  net 1, risk low, masked-gate
- **Claim** (P325-5, D1-impossible, 16-16): Guard that exits 0 (reported as ok by the harness) when git is unavailable, although the package suite and repository already require git.
  - Evidence: tools/test-packages.sh git fixtures and `kai fetch` need git; a skip here is counted as pass by run_check_script.
  - Defence: The guard exits 0, which run_check_script counts as ok. The git fail-open policy in test-packages.sh reports a skip, not ok, and other unconditional rows (stale_cache_detect exits 2 with no rendered manifest) already fail without git. No reason found to keep the guard.
- **Second judge** (remove, net 1, risk low): The guard reports success when git is missing. Sibling check.sh scripts run git with no such guard, and without it set -e fails loudly.

## `examples/packages/native_shim/check.sh`

### 98-103  net 2, risk low, masked-gate
- **Claim** (P325-6, D1-impossible, 98-103): `if [ -x tools/kai-pkg/kai-pkg ]` guards arm 7; the helper is necessarily built by the dependency resolution in arms 2-6, and if it were missing the arm would be skipped silently.
  - Evidence: cli_pkg.kai ensure_kaipkg builds tools/kai-pkg/kai-pkg on first use in a checkout, which the consumer `kai test`/`install` above triggers.
  - Defence: path_flags calls ensure_kaipkg unconditionally on package builds (cli_pkg.kai:222), so arms 2-6 build the helper in a checkout. If it were missing, arm 7 would be skipped silently. Only the if and fi lines go.
- **Second judge** (remove, net 2, risk low): Every package build goes through path_flags, which calls ensure_kaipkg and builds tools/kai-pkg/kai-pkg in a checkout, so arms 1-6 already create it. Without the guard a missing helper fails arm 7 instead of skipping it silently.

## `examples/perceus/balance_sibling_param_move_1104.kai`

### 1-100  net 100, risk low, redundant-fixture
- **Claim** (P10-14, X1-duplicate, 1-100): Three fixtures hold the same program: balance_sibling_param_move_1104, balance_token_donation_1104 and nested_rotation_reuse_1053. Only comments differ. The gate at Makefile:8495 can point at the token-donation fixture.
  - Evidence: `grep -v '^#' | grep . | md5` is 8ff3c44d9b2dc995d99fa1002123c574 for all three. nested_rotation_reuse_1053.kai (95 lines) goes with P10-13. Its goldens and rc-leak baselines go too.
  - Copy that stays: examples/perceus/balance_token_donation_1104.kai:1
  - Defence: The three programs have the same stripped md5, golden md5 and pin 3:3. The sibling gate can point at the token-donation fixture. Removal needs the baselines dropped and tools/rc-detector-corpus.txt:39 (nested_rotation_reuse_1053) repointed, or that detector loses the program.
- **Claim** (P325-23, X1-duplicate, 1-100): Same program as balance_token_donation_1104.kai; only the header differs. Point the sibling-param gate (incref+decref bound) at the donation file and drop this .kai, its golden and its rc pin.
  - Evidence: diff of both files with comment lines removed is empty. stage2/Makefile test-perceus-1104-sibling-param-move builds it with the same flags as the donation gate and only greps different counters.
  - Copy that stays: examples/perceus/balance_token_donation_1104.kai:17
  - Defence: The file is 100 lines and its non-comment lines are identical to balance_token_donation_1104.kai. The Makefile gates use the same build commands. Removal also means retargeting the sibling gate, deleting its golden and tools/baselines/rc-leak/balance_sibling_param_move_1104 (pin equals the other, 3:3), or the orphan check fails.
- **Claim** (X-identical-fixtures-24, T4-redundant-test, 1-100): Second source copy of one rb-tree program; only the RC counters asserted by its Make target differ.
  - Evidence: Code identical after comments, same golden. Point test-perceus-1104-sibling-param-move (stage2/Makefile:8496) at the donation source, keep its counter bounds, and delete tools/baselines/rc-leak/balance_sibling_param_move_1104.
  - Copy that stays: examples/perceus/balance_token_donation_1104.kai:1
  - Defence: Code and golden identical; rc-leak baselines are both 3:3. Required: repoint the sibling-param target source and golden, keep its incref/decref bounds, delete its baseline and keep the lane explanation in the survivor or target comment. Memory-management gate.
- **Second judge** (remove, net 100, risk low): Non-comment source is identical to balance_token_donation_1104.kai and the goldens are byte-identical. test-perceus-1104-sibling-param-move keeps its own thresholds on the same C backend; repoint its src and golden to the donation file (the 1164 gate already reuses it). No other list outside docs names the sibling fixture. The header is prose only.
- **Second judge** (remove, net 100, risk low): The non-comment source of balance_sibling_param_move_1104 is byte-identical to balance_token_donation_1104, the goldens match and both rc-leak pins are 3:3. The surviving test is test-perceus-1104-sibling-param-move itself, pointed at the donation file: same C backend, same incref+decref < 600000 and alloc < 150000 bounds. test-perceus-1164-cross-call-donation already reuses that file. Delete the .kai, its .out.expected and tools/baselines/rc-leak/balance_sibling_param_move_1104. Do not extend this to nested_rotation_reuse_1053, which tools/rc-detector-corpus.txt names.
- **Second judge** (remove, net 103, risk low): Without comments, balance_sibling_param_move_1104.kai is byte-identical to balance_token_donation_1104.kai, and the rc-leak pins are both 3:3. The surviving gate is test-perceus-1104-sibling-param-move itself, repointed at the donation file: same C backend and same asserts (golden, alloc_total below 150000, incref+decref below 600000). Removes the 100-line .kai, its 2-line golden and its 1-line pin; the Makefile path edits are in place. nested_rotation_reuse_1053 stays, since rc-detector-corpus names it.

## `examples/perceus/nested_rotation_reuse_1053.kai`

### 1-95  net 95, risk medium, repeated-test-recipe
- **Claim** (X-identical-fixtures-25, T4-redundant-test, 1-95): Same rb-tree program; its native alloc_total<1000000 bound is implied by the 1164 target's <150000 on identical source and backend.
  - Evidence: test-perceus-1164-cross-call-donation (stage2/Makefile:8466) builds the same code natively, diffs the same golden and requires alloc_total<150000 and no reuse_freed. Also remove the 1053 target, registry row, rc-leak baseline, and repoint tools/rc-detector-corpus.txt:39.
  - Copy that stays: examples/perceus/balance_token_donation_1104.kai:1
  - Defence: The 1164 target builds identical code natively with a tighter alloc bound. Required: remove the 1053 target, registry row and baseline, and repoint tools/rc-detector-corpus.txt:39, or the ASan/strict detector loses this program.
- **Second judge** (remove, net 118, risk medium): Code is identical to balance_token_donation_1104 (only header comments differ). test-perceus-1164 builds it natively with a stricter alloc bound, in the same native-gates-2 pool. Also remove the 1053 target, registry line and .PHONY entry. In rc-detector-corpus.txt, swap the name to balance_token_donation_1104, or ASAN coverage of this shape is lost.
- **Second judge** (remove, net 115, risk low): The source is identical to balance_token_donation_1104.kai apart from comments, with the same expected output. test-perceus-1164-cross-call-donation builds it natively with KAI_THREADS=1 in the same native-gates-2 shard and asserts alloc_total < 150000 and no reuse_freed, which is stricter than < 1000000. Also remove the Make target, the .PHONY and registry entries, and the expected file. In tools/rc-detector-corpus.txt, swap the name for balance_token_donation_1104 rather than just deleting it.
- **Second judge** (remove, net 115, risk low): The code is byte-identical to balance_token_donation_1104.kai once comments are stripped. test-perceus-1164-cross-call-donation builds it natively with the same KAI_THREADS=1 and KAI_TRACE_RC, diffs the same output and requires alloc_total<150000 (stricter than <1000000) with no reuse_freed. Both are in native-gates-2 in test-registry.txt, so 1164 fails under any breakage 1053 would catch. Delete the fixture, .out.expected, the Makefile recipe, its .PHONY entry and the registry line.

## `examples/perceus/trmc_dead_drop_deep_ctor.kai`

### 1-23  net 23, risk low, repeated-test-recipe
- **Claim** (P339-10, T4-redundant-test, 1-23): Its sift, spine and walk path is contained in trmc_skip_branch_deep.kai, which runs a 1M spine through the same constructor filter.
  - Evidence: sift is the same code except `v % 10000` against `v % 3`, both with an unused String param and a bare self-call skip. Both are in TRMC_DEAD_DROP_FIXTURES and gate-variants.txt line 596 with identical flags. Removal also drops its golden and pin.
  - Defence: sift is the same shape as in trmc_skip_branch_deep (v % 10000 vs v % 3), in the same target with the same 8 MB stack and gate variant. That fixture still does about 667k rebuilds, enough to overflow if the rebuild recursed, and its bare-self-call skip was added later. I found no breakage only the ctor file catches. Removal also needs the Makefile list, gate-variants line, golden and pin.
- **Second judge** (remove, net 24, risk low): trmc_skip_branch_deep holds the same sift/spine/walk over 1M, with %3 instead of %10000, so the rebuild is still about 666k deep. It is in the same C list and native gate-variants row. Drop the name from both lists.

## `examples/perceus/vec_rec_raw_fusion_1135.kai`

### 1-40  net 40, risk medium, repeated-test-recipe
- **Claim** (P340-30, T4-redundant-test, 1-40): Every path (raw record push, fused field read, raw set on a unique vec, boxed read of a raw slot, shared-write copy, exact counters) is contained in vec_bare_words.kai.
  - Evidence: Both are in PERCEUS_1135_RAW_FIXTURES with the same C and native recipes (Makefile 6609-6645). The Point type, fill and sum_x are identical. Its counter assertions would be removed with it.
  - Copy that stays: examples/perceus/vec_bare_words.kai:24
  - Defence: Searched Makefiles, registry and docs: it is only in PERCEUS_1135_RAW_FIXTURES next to vec_bare_words, which has the same fill and sum_x, unique set, boxed read, shared-write copy and exact counters on both backends. The two Makefile counter greps and the .out.expected must go with it. Only lane-experience docs cite it otherwise.
- **Second judge** (remove, net 51, risk medium): vec_bare_words covers the raw push, fused reads, unique set, boxed read of a raw slot, shared-write copy and exact counters. It runs in the same C and native gates. Also remove the name from PERCEUS_1135_RAW_FIXTURES and its two counter grep blocks.

## `examples/pipes/pipe_apply_baseline.kai`

### 1-12  net 12, risk low, repeated-test-recipe
- **Claim** (P340-41, T4-redundant-test, 1-12): `42 |> show` (a bare named callee) is covered by the `bare` case of pipe_apply_callee_shapes.kai.
  - Evidence: pipe_apply_callee_shapes runs `5 |> inc` under the same examples/pipes FIXTURES runner (C backend) and diffs stdout.
  - Copy that stays: examples/pipes/pipe_apply_callee_shapes.kai:20
  - Defence: pipe_apply_callee_shapes covers a bare named callee (5 |> inc) in the same directory with a golden. The only other citation is a lane-experience doc table. The callee name `show` also matches a protocol op, but the fixture does not claim to test that. Remove the .out.expected too.
- **Claim** (P340-40, C2-history, 1-5): Issue number and lane narration.
  - Evidence: 'Issue #594 baseline ... this fixture pins that the convention-based dispatch lane left this path untouched.'
  - Defence: Issue and lane narration. Moot if P340-41 removes the file.
- **Second judge** (remove, net 13, risk low): The bare case of pipe_apply_callee_shapes (5 |> inc) exercises the same syntactic rewrite in the same pipes directory. The user fn named show is not a pipe-specific path. The narration header goes with the file.

## `examples/protocols/m12_8_phase2_show_real_unit.kai`

### 1-15  net 15, risk low, repeated-test-recipe
- **Claim** (P343-4, T4-redundant-test, 1-15): Interpolating a single-unit Real<USD> is already covered by the bare_and_unit fixture. Delete the file and its .out.expected. Its header is also false (says the suffix is omitted).
  - Evidence: m12_8_phase2_show_real_bare_and_unit.kai:14,16 interpolates Real<USD> under the same FIXTURES directory (backends: c); y_show_real_unit.kai:14,16 does too. Golden 'price = 199.95 USD' contradicts lines 3-7.
  - Defence: Single-unit Real<USD> interpolation is also run by bare_and_unit and y_show_real_unit, same directory, backends: c. Searched Makefiles, tools and CI for the name: only an old lane doc mentions it. The .out.expected goes with it.
- **Second judge** (remove, net 16, risk low): m12_8_phase2_show_real_bare_and_unit interpolates a single-unit Real<USD> in the same protocols directory and backend. This header also claims the suffix is omitted, while the golden shows it.

## `examples/protocols/op_value_no_impl_ret_only_self.kai`

### 1-16  net 16, risk medium, repeated-test-recipe
- **Claim** (P343-22, T4-redundant-test, 1-16): An unannotated `from(x)` bound by let, the same rejection as proto_pa_self_inference.kai; despite the name no op is used as a value.
  - Evidence: 'let f = from(Usd {..})' vs 'let t = from(s)', both expecting 'no impl of `From` for type <source>'. Delete with its .err.expected.
  - Defence: Added with proto_unresolved (4eb51d997) but it never reaches that check's message: it prints the same 'no impl of From' as proto_pa_self_inference. Ran a variant (protocol mk(Int): Self with impl for Int) that does reach 'receiver type is not known here', so rewriting it that way would be more useful than deleting. The only difference today is that no other error accompanies it.
- **Second judge** (remove, net 17, risk medium): proto_pa_self_inference rejects the same unannotated return-only from() with a receiver that has a head, through the same validate-resolved-decls message. The only difference is that the result here is unused, and that walk visits calls regardless of use.

## `examples/protocols/poly_impl_missing_bound.kai`

### 1-18  net 18, risk low, repeated-test-recipe
- **Claim** (P343-21, T4-redundant-test, 1-18): Same program as no_impl_under_list_names_stdlib_file.kai, which has a stricter golden. Delete the file and its .err.expected. Its header also says the error points inside the impl body.
  - Evidence: Both are type Box = Box(Int); let xs: [Box] = [Box(1)]; let _ = show(xs). The survivor pins the message, location 8:11 and 'required by impl Show for', in the same directory runner.
  - Defence: Same program as no_impl_under_list_names_stdlib_file.kai, same runner, and the survivor pins the same message plus location and note. No script or Makefile names the file.
- **Claim** (X-identical-fixtures-19, T4-redundant-test, 1-18): Same missing-Show program; this golden is one line of the other.
  - Evidence: Same code, same FIXTURES (c, fixed). The survivor asserts the same message, location :8:11 and the 'required by `impl Show for' note.
  - Copy that stays: examples/protocols/no_impl_under_list_names_stdlib_file.kai:1
  - Defence: Code identical, same FIXTURES. The survivor asserts the message, position and note. It lacks only the 'error: ' prefix, so it is not a strict superset; add the prefix to keep it.
- **Second judge** (remove, net 19, risk low): Same program as no_impl_under_list_names_stdlib_file. That golden pins the same message plus location and the required-by note, in the same directory and backend.

## `examples/protocols/proto_pa_basic.kai`

### 1-24  net 24, risk low, repeated-test-recipe
- **Claim** (P343-23, T4-redundant-test, 1-24): Fully contained in proto_pa_currency.kai.
  - Evidence: currency declares the same protocol From[a], record impls and annotation-driven `let e: Eur = from(u)` with field print, same runner.
  - Defence: proto_pa_currency declares the same protocol, record impls and annotation-pinned let with more candidates. The sole difference is a single-impl candidate set, and no separate path for it was found. Referenced only in old lane docs.
- **Second judge** (remove, net 25, risk low): proto_pa_currency declares the same From protocol and resolves Self from let annotations across three impls, in the same directory and backend.

## `examples/protocols/rem_user_record.kai`

### 1-26  net 26, risk low, repeated-test-recipe
- **Claim** (P343-24, T4-redundant-test, 1-26): Second `impl Rem` for a user record reaching the same operator rewrite as rem_basic.kai; only the ordinary body arithmetic differs.
  - Evidence: rem_basic.kai:9-12,22 covers record `%` through impl Rem under the same directory runner.
  - Defence: Same Rem operator rewrite as rem_basic; the if, block body and negative operand are ordinary language. Negative % semantics is pinned elsewhere (native/raw_scalar_divmod.kai, stdlib/real_rem_basic).
- **Second judge** (remove, net 28, risk low): rem_basic drives % on a user record through the same impl Rem rewrite. The extra normalisation logic here is ordinary Int arithmetic.

## `examples/records/record_positional_call_arity.kai`

### 1-8  net 8, risk low, repeated-test-recipe
- **Claim** (P343-25, T4-redundant-test, 1-8): Positional call on a record type with another arity hits the same single diagnostic as record_positional_call.kai.
  - Evidence: try_record_type_call (stage2/compiler/infer_tparam_escape.kai:560-590) rejects on the callee name without inspecting args_.
  - Defence: try_record_type_call rejects on the callee name and never inspects args_, so arity takes the same path as record_positional_call, whose golden is stricter.
- **Second judge** (remove, net 9, risk low): try_record_type_call rejects on the callee alone and never consults the arguments. record_positional_call fails if the rejection breaks, and its golden is stricter.

## `examples/records/record_positional_call_swapped.kai`

### 1-9  net 9, risk low, repeated-test-recipe
- **Claim** (P343-26, T4-redundant-test, 1-9): Swapped argument types on a positional record call; arguments are never consulted before the rejection.
  - Evidence: Same code path as record_positional_call.kai (infer_tparam_escape.kai:586), and the golden is its first line only.
  - Defence: Same path: arguments are not consulted before rejecting; record_positional_call pins both diagnostic lines.
- **Second judge** (remove, net 10, risk low): Arguments are never consulted before the record-call rejection. record_positional_call covers it with a stricter golden.

## `examples/refinements/alias_function_call.kai`

### 1-16  net 16, risk low, repeated-test-recipe
- **Claim** (P343-28, T4-redundant-test, 1-16): A Probabilidad value passed to a Real parameter is already covered by alias_passed_to_base.kai.
  - Evidence: alias_passed_to_base.kai:13,16-17 binds `let p: Probabilidad` and passes a Probabilidad into scale(r: Real), then real_to_string.
  - Defence: alias_passed_to_base passes a Probabilidad to a Real parameter. The direct builtin-argument case is still covered by alias_arithmetic's int_to_string(double(16)), where a NonNeg reaches a base-typed builtin.
- **Second judge** (remove, net 17, risk low): alias_passed_to_base passes a Probabilidad to a Real parameter and uses the same unifier subtyping arm. Both run under test-violations.

## `examples/refinements/alias_literal_assignment.kai`

### 1-16  net 16, risk low, repeated-test-recipe
- **Claim** (P343-27, T4-redundant-test, 1-16): An Int literal passed to a NonNeg parameter is already covered by alias_arithmetic.kai.
  - Evidence: alias_arithmetic.kai:15,18 calls double(16) with n: NonNeg returning NonNeg, run by the same test-violations loop.
  - Defence: alias_arithmetic passes the literal 16 to a NonNeg parameter with a NonNeg return and hands the result to int_to_string, under the same test-violations loop.
- **Second judge** (remove, net 17, risk low): alias_arithmetic passes the literal 16 to a NonNeg parameter and also returns NonNeg, under the same gate.

## `examples/refinements/requires_help_narrow_int.kai`

### 1-20  net 20, risk low, repeated-test-recipe
- **Claim** (P346-4, T4-redundant-test, 1-20): Covers an Int parameter with `!= 0` producing 'help: narrow to Int where != 0', which requires_violation_diagnostic already pins exactly. Delete it with its .run.err.expected.
  - Evidence: requires_violation_diagnostic.run.err.expected has 'required: b != 0', 'help: narrow `b` to `Int where != 0`' and 'argument b was: 0', the same shape as this golden with n for b. Both use a local zero passed to an Int parameter in the same gate.
  - Copy that stays: examples/refinements/requires_violation_diagnostic.kai:14
  - Defence: requires_violation_diagnostic has a declared Int parameter with != 0, and its golden pins `Int where != 0` byte for byte, so guessing the base type wrongly or dropping the help fails there too. requires_value_reused_binding pins the same help shape. Only names differ. Delete the .run.err.expected too.
- **Second judge** (remove, net 25, risk low): requires_violation_diagnostic pins the Int parameter != 0 panic, including 'help: narrow to Int where != 0', byte for byte under test-violations. Also trim the reference to it in the requires_help_narrow header.

## `examples/refinements/requires_pipe.kai`

### 1-11  net 11, risk low, repeated-test-recipe
- **Claim** (P346-2, T4-redundant-test, 1-11): Same program as requires_pipe_literal (a direct call and a piped call with literal 0 against `requires b != 0`); only the function name differs (mydiv vs div). Delete it with its .err.expected.
  - Evidence: requires_pipe.kai:9-10 are `mydiv(10, 0)` and `10 |> mydiv(0)`; requires_pipe_literal.kai:10-11 are `div(10, 0)` and `10 |> div(0)`. Same test-violations loop and flags. It was originally a method-call fixture, converted by 432c4f0d5.
  - Copy that stays: examples/refinements/requires_pipe_literal.kai:1
  - Defence: Same program as requires_pipe_literal apart from the name mydiv/div and the header: direct and piped literal 0 against b != 0, in the same test-violations loop with the same flags. The only `fn div` definitions in stdlib are in non-core modules (decimal, rational, math), so the name does not change resolution. No name reference found outside its own golden. Delete the .err.expected too.
- **Second judge** (remove, net 15, risk low): requires_pipe_literal has the same direct and piped literal-0 violations with the same two diagnostics, differing only in the function name, under the same gate.

## `examples/refinements/requires_violation_real.kai`

### 1-22  net 22, risk low, repeated-test-recipe
- **Claim** (X-identical-fixtures-20, T4-redundant-test, 1-22): Same program and same runtime panic apart from the declaration line number.
  - Evidence: Identical code; test-violations diffs both .run.err.expected exactly and they differ only in line 14 vs 23. Comments in requires_help_narrow.kai and requires_value_boxed_real.kai name it.
  - Copy that stays: examples/refinements/requires_help_narrow.kai:1
  - Defence: Code identical, so the survivor exercises the same raw Real path under test-violations and parity. Update the comments in requires_help_narrow.kai and requires_value_boxed_real.kai that name it.
- **Claim** (P346-8, C4-false-comment, 1-11): Describes an `expr_show_pred` EReal arm using real_to_string and says the golden reads `required: b != 0`. Both are false, and the rest is version history with an issue number.
  - Evidence: grep finds no expr_show_pred in stage2. Commit 4dba6530d moved printing to fmt_expr_text, and the .run.err.expected reads 'required: b != 0.0'.
  - Defence: expr_show_pred is absent from stage2 code, and the golden reads `b != 0.0`, not `b != 0` as claimed. The rest is version history. The durable point, that this is the raw-unboxed Real path (cited by requires_value_boxed_real), fits in one line. Update `declared at line 14` in the golden.
- **Second judge** (remove, net 27, risk low): Same program and panic as requires_help_narrow, which stays (K2290), so the false header goes with it. Fix the comments naming this fixture in requires_help_narrow.kai and requires_value_boxed_real.kai.

## `examples/runtime/issue_678_stdout_line_buffered.kai`

### 1-10  net 10, risk low, test-cannot-fail
- **Claim** (P388-10, T1-cant-fail, 1-10): Three prints followed by a normal exit, diffed against stdout. It passes whatever the buffering mode is, and stdout off a TTY is now block-buffered, so the name is false too. Remove the fixture, its expected file and the Make target.
  - Evidence: stage2/Makefile comment above test-issue-678-stdout-buffered says a normal exit flushes anyway and the golden 'also passes pre-fix'. It promises an inline kill -TERM step that the recipe does not contain. stage2/runtime/core_ops_io.h:429-431 only line-buffers on a TTY. The real guarantee (output reaches the pipe before a wait and survives SIGTERM) is tested by stdout_before_sleep in tools/test-runtime-io.sh.
  - Copy that stays: tools/test-runtime-io.sh:24
  - Defence: 'Cannot fail' is overstated, since it would fail if the normal-exit flush broke, but that is redundant. test-issue-1588-main-exit-status redirects stdout and diffs it (stage2/Makefile 9255-9262), and test-runtime-io stdout_before_sleep covers the wait and SIGTERM guarantee. Line buffering off a TTY no longer exists. The .out.expected, target, .PHONY and test-fast entries, test-registry.txt and tier1-light-costs.txt lines must go together.
- **Second judge** (remove, net 36, risk low): The Makefile comment admits this golden passes before the fix. A lost flush at normal exit also fails test-runtime-io (light, C and native): stdout_many_lines counts all 200000 lines, and many redirected fixtures would fail too. Net covers fixture, golden, the target with its comment, and the registry, cost and list entries.

## `examples/shadowing/name_index_deep_collisions.kai`

### 1-28  net 28, risk low, repeated-test-recipe
- **Claim** (P415-7, T4-redundant-test, 1-28): Its only real shadowing check, a root `length(String)` returning 42 over the stdlib export, is contained in user_shadows_stdlib_list_fns.kai. The *_marker and sum4 functions collide with no stdlib name, and there is no qualified call despite the header claiming qualified and bare resolutions coexist.
  - Evidence: user_shadows_stdlib_list_fns.kai defines `fn length(s: String) : Int { 42 }` and calls length("ignored"), plus four more shadowed names. Both are run by tools/fixture-dir.sh on examples/shadowing (backends: c) with stdout diffed. The only other mention of name_index_deep_collisions is docs/lane-experience-issue-914.md.
  - Defence: Added with the TyEnv name index (4c79e863b; docs/lane-experience-issue-914.md). Its only shadowing check, a root length(String) returning 42, is the same in user_shadows_stdlib_list_fns.kai, which also runs in the modular-build list. The *_marker and sum4 names are not found in stdlib, so they share no name bucket with anything, and there is no qualified call despite the header. Qualified-plus-bare is covered by user_shadows_and_qualified_coexist.kai. I found no breakage that only this fixture would catch. Its .out.expected goes with it. Nothing else names it apart from that historical doc. Checked by reading, not by running.
- **Second judge** (remove, net 29, risk low): The only shadowing check, a root length(String) returning 42, is identical in user_shadows_stdlib_list_fns (same directory glob and gate). The marker names and sum4 collide with nothing, and there is no scale or qualified call.

## `examples/shadowing/user_redeclares_private_recursive_type.kai`

### 1-48  net 48, risk low, repeated-test-recipe
- **Claim** (P418-4, T1-cant-fail, 1-48): Same vacuous premise as the other Tree fixture: collections.map is not imported, so there is no prelude Tree[k,v] to leak.
  - Evidence: No import in the file; map.kai is not a core module (modules_paths.kai:78-107). What remains is an ordinary recursive sum type. Alternative fix: add `import collections.map`.
  - Defence: Same missing import: core_module_files() lacks collections/map.kai and no core module imports it, so no prelude Tree is in scope. What is left is an ordinary recursive sum. Once P418-3 gets the import, a second copy adds nothing. Only docs/lane-experience files mention it.
- **Second judge** (remove, net 49, risk low): No core module imports anything, so collections.map Tree is never loaded here. The same user type and shape-aware folds remain in user_tree_does_not_collide_with_private_stdlib_tree, and the private-type audit covers the leak. Conditional on that sibling being kept.

## `examples/shadowing/user_redeclares_same_arity_private_splitn.kai`

### 1-45  net 45, risk low, test-cannot-fail
- **Claim** (P418-2, T1-cant-fail, 1-45): The collision it tests no longer exists: stdlib has no private SplitN, SplitOk, SplitShort or sha_take_n_loop. Delete the fixture and its golden.
  - Evidence: grep -rn 'SplitN|SplitOk|SplitShort|sha_take_n' stdlib/ returns nothing; git log -S shows ee8754686 removed them. crypto/hash.kai private types are ShaInput, Sha256State and Sha512State. The sha256([]) head byte is covered by crypto_hash_basic and crypto_hash_kat.
  - Defence: grep of stdlib and stage2/compiler finds no SplitN, SplitOk, SplitShort or sha_take_n (only a comment naming `crypto.hash::SplitN`). The colliding type is gone. The only references to the fixture are in docs/lane-experience files. Delete the golden with it. The FIXTURES manifest walks the directory, so there is no list to edit.
- **Second judge** (remove, net 46, risk low): SplitN, SplitOk and sha_take_n_loop no longer exist in stdlib, so the collision cannot occur. sha256([]) is still asserted by crypto_hash_basic.

## `examples/shadowing/user_response_qualified_works.kai`

### 1-26  net 26, risk low, repeated-test-recipe
- **Claim** (P418-9, T4-redundant-test, 1-26): Return-type-driven `Ok`/`NotFound` disambiguation on a user Response, fully contained in user_response_match_arm_disambig. It uses no qualified syntax despite its name.
  - Evidence: match_arm_disambig has `ok_resp(s) : Response = Ok(s)`, `not_found() : Response = NotFound` and matches the same arms. Both run under the same shadowing FIXTURES manifest.
  - Defence: match_arm_disambig has the same annotation-driven `Ok`/`NotFound` construction and arms, under the same manifest. The one difference, a user `fn show(r: Response)`, also appears in user_response_with_ok. No qualified syntax is used. Only docs/lane-experience mentions it.
- **Second judge** (remove, net 28, risk low): Return-annotated Ok(s) and NotFound on a user Response, with the same matches, are a subset of user_response_match_arm_disambig. No qualified syntax is used.

## `examples/stdlib/binserialize_derive_char.kai`

### 1-19  net 19, risk low, repeated-test-recipe
- **Claim** (P419-1, T4-redundant-test, 1-19): A Char record field round-trip is contained in binserialize_derive_leaf_decode.
  - Evidence: leaf_decode's Leaves has `c: Char` with 'é', decodes it, prints pos, and also cuts and corrupts it. Both run under test-stdlib with the same flags.
  - Defence: leaf_decode round-trips a Char record field ('é'), plus cut and corrupt cases. Both are picked up by the STDLIB_FIXTURES wildcard. No other reference by name outside docs.
- **Second judge** (remove, net 22, risk low): binserialize_derive_leaf_decode round-trips a Char record field with a non-ASCII value and pins total encoded size, in the same test-stdlib gate.

## `examples/stdlib/binserialize_real.kai`

### 1-28  net 28, risk low, repeated-test-recipe
- **Claim** (P419-6, T4-redundant-test, 1-28): A record with a Real field round-trip is contained in binserialize_real_exact and leaf_decode.
  - Evidence: real_exact round-trips `Box { v: Real }` through the derived codec for 16 values including 0.0 and negatives, comparing bits. leaf_decode covers an Int plus Real record and prints pos.
  - Defence: real_exact round-trips a derived Real record bit-exactly, including 0.0 and negatives. leaf_decode has an Int plus Real record and prints pos. No Makefile or baseline names it.
- **Second judge** (remove, net 34, risk low): binserialize_real_exact round-trips Real through a derived codec bit for bit, including 1.5, zero and negatives. leaf_decode covers a multi-field record with Int and Real and checks the cursor.

## `examples/stdlib/binserialize_record.kai`

### 1-31  net 31, risk low, repeated-test-recipe
- **Claim** (P419-7, T4-redundant-test, 1-31): A two-Int record round-trip duplicates the Pt record round-trip in binserialize_list.
  - Evidence: binserialize_list derives `Pt = { x: Int, y: Int }`, decodes with pt_from_bytes and prints values and final pos; leaf_decode covers a negative Int field (-42). Same test-stdlib runner.
  - Defence: binserialize_list derives the same two-Int record, decodes it and prints the final pos. leaf_decode covers a negative Int. No by-name reference outside docs.
- **Second judge** (remove, net 34, risk low): binserialize_list round-trips a derived two-Int record and checks lengths and positions. leaf_decode covers a negative Int field.

## `examples/stdlib/binserialize_sum.kai`

### 1-40  net 40, risk low, repeated-test-recipe
- **Claim** (P419-10, T4-redundant-test, 1-40): Round-trip of a nullary-or-Int sum is contained in binserialize_nested.
  - Evidence: nested derives `MaybeInt = NoneI | SomeI(Int)`, wraps it in a second sum, round-trips None and Some(99) and prints pos (equal to the byte length that sum prints). Same runner.
  - Defence: nested round-trips a nullary-or-Int derived sum through an outer sum and prints pos. leaf_decode covers TNone and TInt(7) directly with pos/length.
- **Second judge** (remove, net 46, risk low): binserialize_nested round-trips nullary and Int-payload derived sums with positions; leaf_decode's TNone (1 byte) and TInt (9 bytes) pin the same sizes.

## `examples/stdlib/byte_nominal_check.kai`

### 1-26  net 26, risk low, repeated-test-recipe
- **Claim** (P419-13, T4-redundant-test, 1-26): It only runs accepting paths already covered by byte_basic and byte_arithmetic; the nominal rejection it names is tested by byte_int_mismatch.
  - Evidence: int_to_byte with a `Result[Byte, String]` annotation is in byte_basic, byte_add in byte_arithmetic, and the Int-where-Byte error in byte_int_mismatch.err.expected. Header also carries 'Lane 4 (#473)'.
  - Defence: Only accepting paths: int_to_byte results are in byte_basic, byte_add and Byte-returning fns in byte_arithmetic, and the rejection in byte_int_mismatch. No by-name reference elsewhere.
- **Second judge** (remove, net 28, risk low): Only accepting paths: int_to_byte is in byte_basic, byte_add and byte_to_string in byte_arithmetic. The nominal rejection is byte_int_mismatch.

## `examples/stdlib/complex_heterogeneous.kai`

### 1-24  net 24, risk low, repeated-test-recipe
- **Claim** (P420-1, T4-redundant-test, 1-24): Heterogeneous Real/Complex arithmetic fully contained in complex_mixed_operands.
  - Evidence: mixed_operands checks `2.0 + z`, `z + 2.0` and `z * 2.0` (plus -, /), printing re and im for each. Same test-stdlib runner. A comment in tools/native-parity-baseline.txt:134 names it but lists no entry.
  - Defence: complex_mixed_operands checks 2.0+z, z+2.0 and z*2.0, printing both parts, with the same import. The only other mention is a comment in native-parity-baseline.txt, not a list entry.
- **Second judge** (remove, net 30, risk low): complex_mixed_operands covers Real+Complex, Complex+Real and Complex*Real, plus more operators, in the same gate.

## `examples/stdlib/fs_basic.kai`

### 1-78  net 78, risk low, repeated-test-recipe
- **Claim** (P420-5, T4-redundant-test, 1-78): write, read, append, append-to-empty and overwrite are all covered by file_append. Removal also needs its line in tools/wasm-parity-baseline.txt dropped.
  - Evidence: file_append.kai creates by append, reads back, grows, rewrites with file.write then appends ('reset+tail' proves truncation) and appends to an emptied file. Both are in test-stdlib and both are in wasm-parity-baseline.
  - Defence: file_append covers append-creates, read-back, growth, write truncating after appends and append to an emptied file. Both files are in wasm-parity-baseline.txt, so line 54 (fs_basic) and the .out.expected must go too.
- **Second judge** (remove, net 84, risk low): file_append covers write and read, append, create-on-append, append to an empty file and truncating overwrite. Net includes the golden and the wasm baseline line.
- **Second judge** (remove, net 84, risk low): file_append.kai covers write then read, truncating overwrite, append to existing, empty and missing files, and newline content, on the same stdlib and parity gates. Count: 78 lines, 5 expected-output lines and 1 wasm baseline line. The acceptance mention in docs/stdlib-roadmap.md:184 should be repointed.
- **Second judge** (remove, net 84, risk low): file_append.kai asserts append to an existing and a missing file, truncating write (`reset+tail` after longer content), append onto an empty file and read-back. Both are picked up by the same wildcard test-stdlib target and parity corpus. Net is 78 source, 5 expected and 1 wasm-parity-baseline line. docs/stdlib-roadmap.md:184 cites fs_basic.kai and should be repointed.

## `examples/stdlib/fs_file_bytes_llvm.kai`

### 1-71  net 71, risk low, repeated-test-recipe
- **Claim** (P421-12, T4-redundant-test, 1-71): Same write_bytes, read_bytes, show_array, delete program as fs_file_bytes_roundtrip, with slightly different byte values. The header says it stays on the flat file_read_bytes surface and that the qualified form still hits an LLVM bug; both are false.
  - Evidence: Lines 49 and 56 call file.write_bytes and file.read_bytes, and fs_file_bytes_qualified.kai documents the collision as fixed. The roundtrip fixture covers 0, 255, 65 and 10 plus element equality; only byte 127 is unique. tools/wasm-parity-baseline.txt:60 lists the file.
  - Copy that stays: examples/stdlib/fs_file_bytes_roundtrip.kai:55
  - Defence: Same qualified write_bytes, read_bytes and delete path as the roundtrip fixture, differing in byte values. The header is stale. tools/test-llvm-driver.sh, which once listed it, no longer exists and no Makefile rule names it. Remove the golden and wasm-parity-baseline.txt:60.
- **Second judge** (remove, net 74, risk low): It already uses the qualified file.write_bytes and read_bytes, so its header is false. fs_file_bytes_roundtrip runs the same operations, including 0 and 255, in the same gate. Net includes the baseline line.
- **Second judge** (remove, net 74, risk low): fs_file_bytes_roundtrip.kai makes the same qualified write_bytes, read_bytes and delete calls with bytes that include 0 and 255, and also compares the arrays. It runs on the same gates, so a missing native or LLVM declaration fails it too. Only 127 against 65 differs. Count: 71 lines, 2 expected-output lines and 1 wasm baseline line.
- **Second judge** (remove, net 74, risk low): fs_file_bytes_roundtrip runs the same qualified write_bytes, read_bytes and delete on the same backends and gates, includes 0x00, 0xFF and newline, and also asserts equality. The header is false: the program uses the qualified form, not the flat builtins, so no flat-surface coverage is lost. Net is 71 source, 2 expected and 1 wasm-baseline line.

## `examples/stdlib/fs_file_bytes_missing.kai`

### 1-18  net 18, risk low, repeated-test-recipe
- **Claim** (P421-13, T4-redundant-test, 1-18): Identical to fs_file_bytes_qualified: file.read_bytes on a missing path, print 'err', exit 0.
  - Evidence: Bodies differ only in the path literal and the effect annotation; both goldens are 'err' and both run in test-stdlib.
  - Copy that stays: examples/stdlib/fs_file_bytes_qualified.kai:16
  - Defence: Same file.read_bytes on a missing path with the same golden as fs_file_bytes_qualified. The only difference is that main has no effect row, which the roundtrip fixture also has. No target names it.
- **Second judge** (remove, net 19, risk low): fs_file_bytes_qualified does the same file.read_bytes on a missing path with the same output in the same gate; only the annotation on main differs.

## `examples/stdlib/fs_module_form.kai`

### 1-68  net 68, risk low, repeated-test-recipe
- **Claim** (P421-11, T4-redundant-test, 1-68): exists, write, rename and delete through fs.file are all covered by fs_exists, fs_rename and fs_delete. The header says those fixtures cover the bare builtins and this one the qualified form, but all of them use the qualified form.
  - Evidence: fs_exists.kai, fs_rename.kai and fs_delete.kai all `import fs.file` and call file.exists/rename/delete/write. All run in test-stdlib. tools/wasm-parity-baseline.txt:62 lists the file and needs removal.
  - Copy that stays: examples/stdlib/fs_rename.kai:29
  - Defence: Read all four: fs_exists, fs_rename and fs_delete use the same qualified file.* calls and assert missing, present, rename ok, source gone, destination present, delete ok and gone. All run in test-stdlib. Also remove the golden and the tools/wasm-parity-baseline.txt:62 entry.
- **Second judge** (remove, net 77, risk low): fs_exists, fs_rename and fs_delete already exercise the qualified file.exists, write, rename and delete with the same checks. Net includes the golden and the baseline line.
- **Second judge** (remove, net 77, risk low): Every step (exists before and after write, rename, source gone, destination present, delete, gone) is asserted by fs_exists, fs_rename and fs_delete. All three already use the qualified file.* form and run on the same gates. Count: 68 lines, 8 expected-output lines and 1 wasm baseline line.
- **Second judge** (remove, net 77, risk low): fs_exists, fs_rename and fs_delete all use the qualified file.* surface. Together they assert exists before and after, write, rename with source gone and destination present, delete and gone, so the same resolver or runtime breakage fails them on the same gates. Net is 68 source, 8 expected and 1 wasm-baseline line.

## `examples/stdlib/http_redirect_follow_basic.kai`

### 49-91  net 12, risk low, test-cannot-fail
- **Claim** (P421-4, T1-cant-fail, 49-91): surface_typed prints '<label> ok' unconditionally, five times. The only check is that the `let _x = http.*` lines type-check; the comment calls the prints an assertion.
  - Evidence: surface_typed (58-59) is a single Stdout.print of the label plus ' ok'; lines 87-91 do not use the bound values.
  - Defence: The prints are unconditional. The let bindings are a compile-time check, but http_loopback_test.kai:383-408 calls get/post/put/delete_follow and follow and asserts the wire requests. Keep the default and custom policy part and update the golden.
- **Second judge** (remove, net 13, risk low): Partial: remove only surface_typed, its five calls and the five golden lines, which print unconditionally. The `let _x = http.*` bindings are the real type check and must stay.

## `examples/stdlib/http_redirect_policy_custom.kai`

### 1-82  net 82, risk low, repeated-test-recipe
- **Claim** (P421-2, T4-redundant-test, 1-82): Builds three RedirectPolicy literals, reads the fields back and prints unconditional 'typed ok' lines. follow never runs with any of them.
  - Evidence: http_redirect_follow_basic.kai already constructs a custom RedirectPolicy with all three fields, reads them and references http.follow. Both run under test-stdlib with the same flags, so a field rename or type change fails there too.
  - Copy that stays: examples/stdlib/http_redirect_follow_basic.kai:70
  - Defence: http_loopback_test.kai:286-330 builds RedirectPolicy with all three fields and checks their behaviour, so a field rename or type change fails there. follow_basic also constructs a custom policy. No other references outside lane docs.
- **Second judge** (remove, net 96, risk low): It never calls follow. http_redirect_follow_basic already builds a RedirectPolicy with all three fields, reads them back and binds http.follow, so a field rename still breaks a fixture.
- **Second judge** (remove, net 96, risk low): follow never runs: the program builds literals, reads fields back and prints unconditional lines. http_redirect_follow_basic.kai builds a custom RedirectPolicy literal, reads all three fields and references http.follow, so a field rename or type change breaks it on the same gates. Count: 82 lines plus 14 expected-output lines.
- **Second judge** (remove, net 96, risk low): It only reads back fields of literals and prints unconditional 'typed ok' lines. A field rename or type change still breaks http_redirect_follow_basic's custom literal. tests/stdlib/http_loopback_test.kai runs follow with custom policies on C and native. Net is 82 source and 14 expected lines.

## `examples/stdlib/http_redirect_too_many.kai`

### 1-98  net 98, risk low, test-cannot-fail
- **Claim** (P421-1, T1-cant-fail, 1-98): Claims to pin follow's two Err messages, but check_too_many and check_missing_loc build the string locally and compare it with a literal. http.follow is never called. The rest is a record field read and a `let _follow_ref = http.follow`, both already in http_redirect_follow_basic. The header is also wrong: docs/m8x-followup.md does not exist, and with max=10 the loop issues 11 requests, not 10.
  - Evidence: Lines 29-54 use only string_concat_all and ==; line 93 only references http.follow. stdlib/net/http.kai http_follow_loop tests n_redirects > max_redirects with n starting at 0. Changing either Err message in the stdlib leaves the golden green. ls docs/m8x-followup.md fails.
  - Defence: Read: both checks compare a locally built string with a literal and follow is never called. tests/stdlib/http_loopback_test.kai:304-330 asserts both real Err messages over a socket, including max 0, and runs in test-stdlib-values (tier1 and tier1-native). Remove the .out.expected too. Only docs/lane-experience-issue-357 mentions the file.
- **Second judge** (remove, net 110, risk low): Both message checks compare locally built strings with literals. tests/stdlib/http_loopback_test.kai (lines 309-326) asserts the real Err messages from follow, and follow_basic binds http.follow.
- **Second judge** (remove, net 110, risk low): The two Err strings are built locally and compared with literals, so changing the messages in stdlib/net/http.kai cannot fail it. What remains (a RedirectPolicy literal, a field read, a reference to http.follow) is also in http_redirect_follow_basic. tests/http_redirects.py exercises follow on the wire but not these errors, so removal loses no coverage. Count: 98 lines plus 12 expected-output lines.
- **Second judge** (remove, net 110, risk low): The Err strings are built and compared locally, and follow is never called. The real messages are asserted over sockets in tests/stdlib/http_loopback_test.kai (missing Location at 302, max 2 and max 0), run by test-stdlib-values on C and native. follow_basic already references http.follow. Net is 98 source and 12 expected lines.

## `examples/stdlib/math_real_basic.kai`

### 39-39  net 1, risk low, test-cannot-fail
- **Claim** (P421-45, T2-weak-oracle, 39-39): 'tau == 2*pi' checks a signed difference without absolute value, so any too-small tau passes; line 38 already pins tau.
  - Evidence: `REAL_TAU - 2.0 * REAL_PI < 0.0001` is true for REAL_TAU = 0.0.
  - Defence: One-sided difference passes for any small tau; line 38 already pins REAL_TAU with check_close and pi is pinned too. Remove its golden line as well.
- **Second judge** (remove, net 2, risk low): The signed difference accepts any tau that is too small. check_close uses an absolute difference under 0.0001 and already pins REAL_PI and REAL_TAU. Net is the source line and its golden line.

## `examples/stdlib/option_and_then_in_lambda.kai`

### 20-21  net 2, risk low, repeated-test-recipe
- **Claim** (P421-37, T4-redundant-test, 20-21): bump duplicates bump_section from lambda_param_from_earlier_arg.
  - Evidence: Both are `oo || (o => (o || (n => Some(n + 1))))` over Option[Option[Int]], run by test-stdlib.
  - Copy that stays: examples/stdlib/lambda_param_from_earlier_arg.kai:8
  - Defence: Originally oo.and_then(...), converted by the same sweep into the exact body of bump_section, which runs in test-stdlib. Also edit main line 26 and the golden.
- **Second judge** (remove, net 5, risk low): bump is character-for-character bump_section in lambda_param_from_earlier_arg.kai; same stdlib gate and backends. Delete the comment, fn, blank line, its println and its expected line.

## `examples/string/interp_spec_bad_hex.kai`

### 1-4  net 4, risk low, repeated-test-recipe
- **Claim** (P424-39, T4-redundant-test, 1-4): `x5` and `x` take the same spec_unknown branch.
  - Evidence: parse_fmt_spec: wend == 0 and s[0] != '.' leads to spec_unknown for both. interp_spec_bad_unknown_letter survives in the same runner. Delete the .err.expected too.
  - Defence: parse_fmt_spec sends `x5` and `x` to the same spec_unknown branch; unknown_letter remains. Also delete the .err.expected and the entry in tests/fmt_tree_exempt.txt, or that gate fails with MISSING.
- **Second judge** (remove, net 6, risk low): `x5` and `x` both fail at the first spec_unknown call in parse_fmt_spec; interp_spec_bad_unknown_letter survives under test-dir-string. Also delete the line in tests/fmt_tree_exempt.txt.

## `examples/sugars/complex_literal_ident_i.kai`

### 13-14  net 2, risk low, repeated-test-recipe
- **Claim** (P424-11, T4-redundant-test, 13-14): The third case is identical to lines 11-12. It was `3+i`, and fmt respaced it.
  - Evidence: git e4b705070: `-let c = 3+i` / `+let c = 3 + i`. Either delete (with the matching golden line) or restore the unspaced form. Nothing writes `3 i`, so the 'only attaches when adjacent' claim in the header is also untested.
  - Defence: Identical to lines 11-12 since fmt respaced `3+i`. Remove the matching golden line too, or restore the unspaced form with a fmt exemption.
- **Second judge** (remove, net 3, risk low): Lines 13-14 repeat `let c = 3 + i` and its print, identical to `b` at lines 11-12, which survives. Drop the matching expected line too.

## `examples/sugars/if_cond_int_rhs.kai`

### 1-10  net 10, risk low, repeated-test-recipe
- **Claim** (P424-40, T4-redundant-test, 1-10): `if x == 0 {` with an Int RHS is a shape that could never be ambiguous and is covered elsewhere.
  - Evidence: if_no_else_then_next.kai (`if n > 0 {`, `if n < 0 {`) goes through the same parse_if path under the same runner. Delete the .out.expected too.
  - Defence: An Int before `{` cannot be a record literal; if_no_else_then_next and ordinary code exercise the same parse path. No named references found. Delete the golden too.
- **Second judge** (remove, net 11, risk low): `if n == 0 {` with an Int RHS compiles and runs in sugars/m7d_1_todo_basic.kai under the same test-dir-sugars gate.

## `examples/sugars/import_hole_no_match.kai`

### 1-10  net 10, risk low, repeated-test-recipe
- **Claim** (X-identical-fixtures-10, T4-redundant-test, 1-10): Duplicate unmatched import-hole rejection with a weaker golden.
  - Evidence: Same code. The survivor asserts the same message plus line:col; fixture-dir only adds --path ../stdlib.
  - Copy that stays: examples/negative/modules/import_hole_no_match.kai:1
  - Defence: Code identical; the survivor asserts the same message plus position. No other reference found.
- **Claim** (P424-38, C4-false-comment, 1-6): Says it runs without `--path stdlib`, so even the stdlib scan finds nothing.
  - Evidence: tools/fixture-dir.sh always passes `--path ../stdlib` unless the file has `# fixture: no-stdlib`, and this one does not.
  - Defence: tools/fixture-dir.sh passes --path ../stdlib (no no-stdlib mark), and no other target runs this file. Keep what the v1 index scans.
- **Second judge** (remove, net 11, risk low): negative/modules/import_hole_no_match has the same source, and its .diag.expected pins the message plus position (test-negative and check-parity). The sugars copy's header about running without --path is also false, since fixture-dir passes it.

## `examples/sugars/issue_269_const_int_no_dispatch.kai`

### 1-12  net 12, risk low, test-cannot-fail
- **Claim** (P424-9, T1-cant-fail, 1-12): The repro relies on `const x` colliding with stdlib's `repeat(x:)`. It now declares `const X`, which collides with nothing.
  - Evidence: git b2e1302df respelling; main is `()` and the .out.expected is empty. Delete the .out.expected too.
  - Defence: Same as P424-8: `const X` cannot shadow param `x`, main is `()`. No named references in Makefiles, tools or tests. Delete the golden too.
- **Second judge** (remove, net 12, risk low): `const X` collides with no binder, and lowercase const names are now rejected (naming/lower_const), so the #269 repro cannot be expressed. The program is just a const and an empty main.

## `examples/sugars/issue_269_const_shadow.kai`

### 1-39  net 39, risk low, test-cannot-fail
- **Claim** (P424-8, T1-cant-fail, 1-39): The const-shadowing regression has no collision: the const is `X` while every binder is `x`. The scenario is no longer expressible.
  - Evidence: git b2e1302df respelled `const x` to `const X`. parse_naming.kai requires UPPER_SNAKE consts and lowercase params and binders. `desugar_const_refs_decls`, named in the header, has no hit in stage2/compiler. Basic const reads are covered by m12_6_const_basic. Delete the .out.expected too.
  - Defence: parse_naming requires UPPER_SNAKE consts and lowercase binders; the legacy relaxation applies only to `kai migrate`. No collision is expressible. No registry or baseline names the file, and m12_6_const_basic covers const reads. Delete the golden too.
- **Second judge** (remove, net 44, risk low): The const is `X` and every binder is `x`, so no shadowing occurs and a scope-blind rewrite of X would not touch them. Top-level const use is covered by m12_6_const_basic.

## `examples/sugars/kinds_closed_habitant_decl_err.kai`

### 1-5  net 5, risk low, repeated-test-recipe
- **Claim** (X-identical-fixtures-9, T4-redundant-test, 1-5): Duplicate closed-kind rejection with a weaker golden.
  - Evidence: Same code. The survivor .diag.expected has the longer message plus line:col; both directories are in test-check-parity; the sugars FIXTURES run is C only.
  - Copy that stays: examples/negative/kinds/closed_kind_habitant_decl.kai:1
  - Defence: Code identical; the survivor asserts a longer message plus position in test-negative and check-parity. The sugars run is C only and adds nothing.
- **Second judge** (remove, net 6, risk low): negative/kinds/closed_kind_habitant_decl has the same `layout xyz` program, with a stricter .diag.expected covering the full message and position.

## `examples/sugars/kinds_qualified.kai`

### 1-14  net 14, risk low, repeated-test-recipe
- **Claim** (P427-32, T4-redundant-test, 1-14): `<Currency.USD>` disambiguation with both `unit USD` and `cur USD`; kinds_introducer_qualified declares the same and uses `10.0<Currency.USD>` plus the introducer spelling.
  - Evidence: kinds_introducer_qualified.kai:5-14, same runner.
  - Defence: kinds_introducer_qualified declares the same kind, unit and cur, and uses `Currency.USD` in a type position and a literal. No references to kinds_qualified found by git grep.
- **Second judge** (remove, net 15, risk low): kinds_introducer_qualified declares the same unit USD and cur USD and uses `<Currency.USD>` in both a type and a literal, in the same directory gate.

## `examples/sugars/m12_6_pred_pure_ok.kai`

### 1-22  net 22, risk low, repeated-test-recipe
- **Claim** (P427-26, T4-redundant-test, 1-22): Contracts using only builtin operators, parameters and `result`, already covered by m12_6_contract_result and m12_6_contract_const_fold. Its header is also false: it cites a nonexistent `m12_6_pred_impure_neg` and a prelude-less runner.
  - Evidence: Same desugar path (wrap_with_contracts) and same directory runner. find returns no m12_6_pred_impure_neg.
  - Defence: Operators, params and `result` in contracts are covered by contract_result, contract_const_fold and contract_basic on the same runner and corpus. No name references elsewhere; the cited pred_impure_neg does not exist.
- **Second judge** (remove, net 24, risk low): m12_6_contract_result runs requires and ensures over operators, parameters and result on the same gate. The header cites a fixture that the surviving pred_pure_user_fn says was replaced.

## `examples/sugars/m12_6_pure_attr_no_collision.kai`

### 1-20  net 20, risk low, repeated-test-recipe
- **Claim** (P427-28, T4-redundant-test, 1-20): Guarded a `[<` parse ambiguity with an attribute that no longer exists. What remains is one more pure-fn `requires`.
  - Evidence: Header L1-4 says there is no `[<` disambiguation left. m12_6_pred_pure_user_fn covers the rest.
  - Defence: parse_types.kai type_tail still has a `[<` guard, but `Box[Int]` takes the ordinary generic path, so this fixture does not exercise the guard. The pure-requires part is covered by pred_pure_user_fn.
- **Second judge** (remove, net 22, risk low): The `[<` attribute it guarded is gone; a pure user fn in requires is covered by m12_6_pred_pure_user_fn on the same gate.

## `examples/sugars/m12_6_pure_attr_ok.kai`

### 1-16  net 16, risk low, repeated-test-recipe
- **Claim** (P427-27, T4-redundant-test, 1-16): A pure user fn in `requires`, fully contained in m12_6_pred_pure_user_fn (requires and ensures) and m12_6_pure_attr_inline (transitive).
  - Evidence: All three are admitted through the same empty-effect-row rule and run by the same runner with stdout goldens.
  - Defence: pred_pure_user_fn (kept) calls a pure user fn in requires and ensures, pure_attr_inline transitively. Only a historical lane doc names this file.
- **Second judge** (remove, net 18, risk low): A pure user fn in requires is covered by m12_6_pred_pure_user_fn, and transitively by m12_6_pure_attr_inline.

## `examples/sugars/m7b_16_var_specialised.kai`

### 1-20  net 20, risk low, repeated-test-recipe
- **Claim** (P427-8, T4-redundant-test, 1-20): Same program as m7b_4_at_state: a var, three increments, assert 3. Its claim about stack-slot lowering is never inspected, and the emitted-C greps in test-issue-1179-var-slot-loop cover that. The names it cites (`kai_prelude_array_*`, 1-element array slot) describe the old lowering.
  - Evidence: Lines 13-20 match m7b_4_at_state.kai:8-15, on the same runner and backend. naked_cell_read.kai also covers `counter := counter + 1` with naked reads.
  - Defence: Body matches m7b_4_at_state, and naked_cell_read covers var, increment and assert on the same runner and corpus. The slot lowering is never inspected. One live reference: docs/effects-impl.md:1940 cites this fixture as verifying specialisation and needs an edit.
- **Second judge** (remove, net 20, risk low): It only asserts a counter; the lowering it describes is never checked here. Since K3095 also goes, the surviving test is naked_cell_read, and test-issue-1179-var-slot-loop checks the lowering. Update the mention in docs/effects-impl.md.

## `examples/sugars/m7b_4_at_state.kai`

### 1-15  net 15, risk low, repeated-test-recipe
- **Claim** (P427-9, T4-redundant-test, 1-15): Named and documented as testing `@cap` reads of a State capability, but never uses `@`. The body is a plain naked-cell increment test already covered by naked_cell_read.
  - Evidence: L13 `assert counter == 3`. `@counter` on a var is now a compile error ('`@` dereferences a first-class `Ref[T]`', verified on kai 0.210.2).
  - Defence: Never uses `@`, and `@` on a var is rejected (run). naked_cell_read covers the body by itself, so it stays valid even with m7b_16_var_specialised also removed. Only historical lane docs name it.
- **Second judge** (remove, net 15, risk low): It never uses `@` (now rejected on cells, see at_cell_rejected); the var increment and assert program is covered by naked_cell_read.

## `examples/sugars/m7b_5b_var_basic.kai`

### 1-16  net 16, risk low, repeated-test-recipe
- **Claim** (P427-30, T4-redundant-test, 1-16): Unannotated var with `.get()`/`.set()`, covered by m7b_5b_var_landed and m7b_5b_var_pure_row.
  - Evidence: Same desugar and runner; pure_row.kai does `total.set(total.get() + 2)`.
  - Defence: get/set on an unannotated var is covered by var_landed and var_pure_row. Reading the initial value before a write is still covered by naked_cell_read.
- **Second judge** (remove, net 16, risk low): Unannotated var with get and set, including set(get()+n), is covered by m7b_5b_var_pure_row and m7b_5b_var_landed.

## `examples/sugars/m7b_5b_var_nested.kai`

### 1-24  net 23, risk low, repeated-test-recipe
- **Claim** (P427-31, T4-redundant-test, 1-24): Outer var plus an inner var in a sub-block, then the outer is touched again. m7b_5b_var_landed has the same shape.
  - Evidence: m7b_5b_var_landed.kai:11-21.
  - Defence: var_landed has the same outer var, inner-block var, outer touched again shape (read rather than write afterwards; both State[Int]). Edit the dangling pointer to this file at m7b_5b_var_landed.kai:7.
- **Second judge** (remove, net 23, risk low): m7b_5b_var_landed has an outer var, an inner var in a sub-block, then touches the outer again. Its header refers to this file, so that sentence must be edited.

## `examples/sugars/m7b_5b_var_typed.kai`

### 1-12  net 12, risk low, repeated-test-recipe
- **Claim** (P427-29, T4-redundant-test, 1-12): Annotated `var x: Int := v` with set and get is already in m7b_5b_var_landed.
  - Evidence: m7b_5b_var_landed.kai:15-20 uses `var typed_counter: Int := 0` with set and get.
  - Defence: var_landed has `var typed_counter: Int := 0` with set and get; var_pure_row does read-modify-write. No tool or Makefile references the name.
- **Second judge** (remove, net 12, risk low): An annotated `var: Int` with set and get is covered by typed_counter in m7b_5b_var_landed.

## `examples/sugars/naked_cell_read.kai`

### 13-13  net 1, risk low, repeated-test-recipe
- **Claim** (P427-42, T4-redundant-test, 13-13): `assert r == 2` is repeated; it already appears on line 11.
  - Evidence: Lines 11 and 13 are identical and `r` is immutable.
  - Defence: L13 repeats L11 with no write between them and `r` is an immutable Int.
- **Second judge** (remove, net 1, risk low): `assert r == 2` repeats line 11 with no intervening mutation.

## `examples/sugars/placeholder_lt.kai`

### 1-14  net 14, risk low, repeated-test-recipe
- **Claim** (P427-35, T4-redundant-test, 1-14): The `.` placeholder under a binary operator in argument position; differs from placeholder_eq only in the operator.
  - Evidence: placeholder_eq.kai covers the same rewrite; placeholder_two_uses covers arithmetic.
  - Defence: placeholder_eq covers the same comparison predicate in argument position, and the rewrite is operator-agnostic. `. <` appears elsewhere only in fmt and pipe-stage fixtures; no `<`-specific parse ambiguity applies before a literal.
- **Claim** (P427-25, C4-false-comment, 4-5): Says the fixture must be self-contained because a stage2 `test-sugars` target compiles without preludes. The directory runner passes the stdlib path and there is no such target.
  - Evidence: tools/fixture-dir.sh sets `--path ../stdlib` unless `# fixture: no-stdlib`; grep finds no `test-sugars:` target. The same line is in placeholder_eq.kai:4, placeholder_mul.kai:4 and placeholder_two_uses.kai:6.
  - Defence: No `test-sugars:` target in stage2/Makefile and fixture-dir.sh passes --path ../stdlib. Overlap: placeholder_lt and placeholder_mul are deleted whole by P427-35/36, so do not count these lines twice; the net gain is then only the matching line in placeholder_eq and two_uses.
- **Second judge** (remove, net 16, risk low): placeholder_eq exercises the same argument-position `.` rewrite with a binary comparison on the same gate; only the operator differs. The header also names a test-sugars target that does not exist.

## `examples/sugars/placeholder_mul.kai`

### 1-13  net 13, risk low, repeated-test-recipe
- **Claim** (P427-36, T4-redundant-test, 1-13): Same placeholder rewrite with `*`, covered by placeholder_two_uses (`. + .`) and placeholder_eq.
  - Evidence: Same parser path and runner.
  - Defence: placeholder_two_uses (arithmetic) and placeholder_eq (binary op with literal) cover the path; `. * 10` also appears in pipe-stage fixtures. Name not referenced by any gate.
- **Second judge** (remove, net 15, risk low): placeholder_two_uses (arithmetic) and placeholder_eq (literal right operand) exercise the same rewrite on the same gate.

## `examples/sugars/record_punning.kai`

### 1-22  net 22, risk low, repeated-test-recipe
- **Claim** (P427-37, T4-redundant-test, 1-22): Literal punning is covered by m7d_10_record_pun_basic and let-destructure punning by let_destructure_punning. Its header promises three forms and LLVM coverage, and cites a missing record_punning_match.kai.
  - Evidence: examples/sugars/FIXTURES is `backends: c`; no Makefile reference to record_punning; find returns no record_punning_match.
  - Defence: m7d_10_record_pun_basic and let_destructure_punning cover both forms, and as top-level sugars files they are in the same backend-parity corpus (tools/lib/corpus.sh). The promised record_punning_match.kai does not exist.
- **Claim** (X-comments-history-55, C4-false-comment, 5-7): Says LLVM lacks record match patterns, exercised in record_punning_match.kai (C-only)
  - Evidence: no such file
  - Defence: record_punning_match.kai does not exist; the only hit is this comment, and .out.expected is runtime output.
- **Second judge** (remove, net 23, risk low): Literal punning is in m7d_10_record_pun_basic and let-destructure punning in let_destructure_punning. The record_punning_match.kai it cites does not exist.

## `examples/sugars/ref_field_assign.kai`

### 1-13  net 13, risk low, repeated-test-recipe
- **Claim** (P427-33, T4-redundant-test, 1-13): `record.field := v` and `@record.field` are both exercised by ref_deref_field.
  - Evidence: ref_deref_field.kai:11-14 writes `p.left := 10` and reads through `@p.left`.
  - Defence: ref_deref_field writes `p.left := 10` and reads `@p.left`; the only difference is parentheses and param versus local binding, which the syntactic sugar does not distinguish. ref_field_assign_non_ref covers the negative.
- **Second judge** (remove, net 15, risk low): ref_deref_field does `p.left := 10` and `@p.left` on Ref fields under the same gate; the non-Ref negative fixture stays.

## `examples/sugars/ref_sugar_basic.kai`

### 1-12  net 12, risk low, repeated-test-recipe
- **Claim** (P427-34, T4-redundant-test, 1-12): `ref_make`, `@c` and `c := v` on a local are contained in ref_sugar_cross_fn and ref_sugar_mixed_with_var.
  - Evidence: Same `@`/`:=` desugar and runner.
  - Defence: ref_make, `@c` and `c := v` on locals and params are in ref_sugar_cross_fn and ref_sugar_mixed_with_var. Only lane docs name the file.
- **Second judge** (remove, net 14, risk low): ref_make, `@c` and `c := v` are all run by ref_sugar_mixed_with_var and ref_sugar_cross_fn, both with goldens.

## `examples/sugars/shape_kind_arity_err.kai`

### 1-6  net 6, risk low, repeated-test-recipe
- **Claim** (X-identical-fixtures-12, T4-redundant-test, 1-6): Duplicate shape-arity rejection with identical golden.
  - Evidence: Same code and identical .err.expected; test-negative and test-check-parity cover the survivor.
  - Copy that stays: examples/negative/units/shape_arity.kai:1
  - Defence: Code and .err.expected identical; the survivor runs in test-negative and check-parity.
- **Second judge** (remove, net 7, risk low): negative/units/shape_arity has the same source and the same expected line, run by test-negative.

## `examples/sugars/shape_kind_composition_err.kai`

### 1-7  net 7, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-13, T4-redundant-test, 1-7): Duplicate shape-composition rejection with identical golden.
  - Evidence: Same code and identical .err.expected; test-negative and test-check-parity cover the survivor.
  - Copy that stays: examples/negative/units/shape_composition.kai:1
  - Defence: Code and .err.expected identical; the survivor runs in test-negative and check-parity.
- **Second judge** (remove, net 8, risk low): Same program and same golden ('shape composition') as examples/negative/units/shape_composition.kai, which test-negative and test-check-parity run. Delete the .kai and the .err.expected.

## `examples/tco/main.kai`

### 1-21  net 21, risk low, redundant-fixture
- **Claim** (P430-1, T4-redundant-test, 1-21): test-tco's 50M self-tail countdown is covered more strictly by tco/mutual_self_tail_control.kai. test-tco only diffs stdout at -O2, where cc removes the self recursion on its own.
  - Evidence: stage2/Makefile:2 CFLAGS has -O2; test-tco (6017-6024) only diffs the output and never inspects the C. mutual_self_tail_control runs a 10M self-tail call on c and native at opt: 0 with an 8 MiB stack (tco/FIXTURES). The -O2 claim was not reproduced by a mutation. The header also names a `goto _kai_<sym>_entry` label, but the emitter writes L_entry. The test-tco target goes with the file.
  - Defence: Searched the Makefile, test-registry, costs files, workflows and docs. Only test-tco uses main.kai (lane docs mention it), and it only diffs stdout at -O2. mutual_self_tail_control runs a 10M self-tail at -O0 with an 8 MiB stack on c and native via fixture-dir.sh. test-tco-309, rule3 and perceus-wrap also grep the goto. No mutation was run. Removal also drops the target, registry line, cost row and prerequisite names, and the mention in issue_309_countdown's header.
- **Second judge** (remove, net 41, risk low): test-dir-tco runs mutual_self_tail_control at -O0 on an 8 MiB stack with 10M frames on C and native, so it fails if the self-tail loop goes away. Delete main.kai, its golden, the test-tco target, and its .PHONY, test-fast and registry entries. Survivor differs only in returning Bool instead of Int.

## `examples/tco/tail_protocol_mutual.kai`

### 1-15  net 15, risk low, redundant-fixture
- **Claim** (P430-11, T4-redundant-test, 1-15): A shallow (10000) protocol-method cycle already covered at 50M by tail_jump_protocol on the same backends. Its header says the C backend cannot tail call across dispatch, which is false.
  - Evidence: tail_jump_protocol.kai runs the same impl on c at opt 0 with 50M hops and requires constant stack. Removal also drops the name from the tco/FIXTURES only: list.
  - Defence: 10000 hops against the same impl at 50M in tail_jump_protocol on the same backends. The header claim that C cannot tail call across dispatch contradicts that fixture. Also remove the name from the FIXTURES only: list.
- **Claim** (X-identical-fixtures-22, T4-redundant-test, 1-15): 10000-deep copy of the 50,000,000-deep protocol cycle; its header also says C cannot tail call across dispatch, which the survivor disproves.
  - Evidence: Same code except depth, same FIXTURES (c native, opt: 0). Drop it from the only: list in examples/tco/FIXTURES.
  - Copy that stays: examples/tco/tail_jump_protocol.kai:1
  - Defence: Same code at smaller depth, same FIXTURES (c native, opt 0); the 50,000,000 copy fails under any breakage this one would catch. Remove it from the only: list.
- **Second judge** (remove, net 16, risk low): Same protocol and impl as tco/tail_jump_protocol, which runs 50M deep in the same directory, backends and opt 0. Also drop the name from the FIXTURES only: list.

## `examples/tco_native/FIXTURES`

### 1-3  net 3, risk low, redundant-fixture
- **Claim** (P430-10, T4-redundant-test, 1-3): This manifest serves only the redundant tail_protocol_mutual fixture, so the directory goes with it.
  - Evidence: examples/tco_native holds one .kai. Its cost rows in tools/native-wrapper-costs.txt:60 go too.
  - Defence: examples/tco_native holds only that fixture. The only other reference is the row in tools/native-wrapper-costs.txt. Goes together with P430-9.
- **Second judge** (remove, net 3, risk low): The manifest serves only tco_native/tail_protocol_mutual, so it goes with K2973. Also drop the test-dir-native-tco_native cost row.

## `examples/tco_native/tail_protocol_mutual.kai`

### 1-15  net 15, risk low, redundant-fixture
- **Claim** (P430-9, T4-redundant-test, 1-15): The native-only protocol-method tail cycle (1M hops) is a strict subset of tco/tail_jump_protocol.kai (same Hop impl, 50M hops, c and native, opt 0).
  - Evidence: Same hop_even/hop_odd bodies; tco/FIXTURES declares backends c native and opt 0 and lists tail_jump_protocol. tail_jump_protocol was added later (f9b588eae). The .out.expected goes too.
  - Defence: Same impl as tco/tail_jump_protocol, which runs 50M hops on c and native at opt 0. fixture-dir --list-native includes both tco and tco_native. The .out.expected goes too.
- **Claim** (X-identical-fixtures-23, T4-redundant-test, 1-15): Native-only 1,000,000-deep copy of a fixture that already runs 50,000,000 deep on native.
  - Evidence: examples/tco FIXTURES has c native and opt: 0 (same -O0 and 8 MiB stack) and lists tail_jump_protocol. This is the only fixture in tco_native, so the directory and FIXTURES go too.
  - Copy that stays: examples/tco/tail_jump_protocol.kai:1
  - Defence: The tco copy runs native at opt 0 at a greater depth. Remove the directory and its FIXTURES, plus the test-dir-native-tco_native row at tools/native-wrapper-costs.txt:60, which the claim missed.
- **Second judge** (remove, net 16, risk low): test-dir-native-tco runs tail_jump_protocol (identical impl) 50M deep on native at opt 0.

## `examples/test-runner/assert_releases_pending.kai`

### 20-285  net 266, risk low, repeated-test-recipe
- **Claim** (P430-12, T4-redundant-test, 20-285): 40 test blocks differ only in literals and take the same failed-assert unwind path. Two would exercise it.
  - Evidence: test-trap-pads-native requires exactly 40 FAIL lines and leaked=0. An exact zero is broken by one leaking block. The count in stage2/Makefile would change with it.
  - Defence: The blocks differ only in literals. Commit c0c1e841d and the docs give no reason for 40, and the gate requires leaked=0, which one leaking block breaks. Keep two blocks and change the 40 count and messages in stage2/Makefile.
- **Second judge** (unsure, net 0, risk medium): The 40 blocks differ only in literals, but test-trap-pads-native pins exactly 40 failures with leaked=0. Neither the file, the Makefile nor the introducing commit says whether repeating the failed-assert unwind is intended. Could be generated.
- **Second judge** (remove, net 266, risk low): The 40 blocks differ only in literals. The gate (test-trap-pads-native) asserts leaked=0 and the FAIL count, so one failure catches a missing release and a second catches state carried into the next test. Nothing shows the count is a capacity or depth stress. Keep two blocks and change `-eq 40` and the echo text in stage2/Makefile in place.
- **Second judge** (remove, net 266, risk low): Keep two blocks. The only gate is test-trap-pads-native, which requires exactly leaked=0, so one unreleased reference fails it; two tests still exercise re-entry after a failed assert. Nothing ties 40 to a capacity or depth limit. The count check `-eq 40` and its echo text in stage2/Makefile (about 9921 and the final OK line) must be updated in place.

## `examples/types/sum_two_members_no_bar.kai`

### 1-18  net 18, risk low, redundant-fixture
- **Claim** (P431-14, T4-redundant-test, 1-18): A two-member no-bar sum with a match, the same parser and typer path as unions/simple_union.kai.
  - Evidence: `type Color = Red | Green`, match and print; simple_union does it with three variants on the same C backend.
  - Defence: No-bar multi-member sums with matches are covered by simple_union (3 members) and by 2-member IdentityError in narrow_canonical. Nothing references the file by name; test-aliases only globs. The golden goes too.
- **Second judge** (remove, net 20, risk low): A no-bar multi-member sum with a match. unions/simple_union (test-dir-unions, stdlib path) takes the same parse and typing path, with three members instead of two.

## `examples/types/union_two_components_unchanged.kai`

### 1-27  net 27, risk low, redundant-fixture
- **Claim** (P431-13, T4-redundant-test, 1-27): Same program as unions/simple_union.kai (Color = Red|Green|Blue, a match function, three prints) with the same C build and stdlib path.
  - Evidence: Bodies differ only in the function name show/name_of. simple_union runs under test-dir-unions. The stage2/Makefile:10640 comment naming this file and its golden go too.
  - Defence: Same program as unions/simple_union apart from the function name. Both compile on C with --path ../stdlib, and test-dir-unions runs in the test lists. Only the Makefile comment names this file. The golden and that sentence go too.
- **Second judge** (remove, net 29, risk low): Same Color = Red|Green|Blue program, match and output as unions/simple_union. Update the test-aliases comment that names this fixture as its regression guard.

## `examples/union_dispatch/b_union_impl_component_typed.kai`

### 1-11  net 11, risk low, redundant-fixture
- **Claim** (P431-15, T4-redundant-test, 1-11): The diagnostic comes from the impl declaration, not the call, so this repeats a_union_impl_only with a weaker golden.
  - Evidence: infer_union_dispatch.kai union_impl_diags walks decls regardless of uses. a_union_impl_only expects 'is a union of types' plus the implement-each hint; this expects only the first line.
  - Defence: union_impl_diags walks declarations regardless of uses. a_union_impl_only has the same impl and a stricter golden. No name references elsewhere.
- **Second judge** (remove, net 12, risk low): Same types and union impl as a_union_impl_only, on the same backends. The diagnostic comes from the impl declaration, and the survivor's golden is a superset.

## `examples/unions/d2_collision.kai`

### 1-16  net 16, risk low, redundant-fixture
- **Claim** (X-identical-fixtures-11, T4-redundant-test, 1-16): Same union variant collision program in two suites.
  - Evidence: Same code, C on both sides. Add the line the survivor lacks ("and 'type B = ...'") to its .diag.expected. d2_no_collision.kai:5 names the removed file.
  - Copy that stays: examples/negative/type_name_collision/union_variant_claimed_twice.kai:1
  - Defence: Code identical. Add the "and 'type B = ...'" line to the survivor .diag.expected (all lines are checked) and fix the file reference in d2_no_collision.kai:5.
- **Second judge** (remove, net 18, risk low): Same program as negative/type_name_collision/union_variant_claimed_twice (test-negative). Add the line "and 'type B = ...'" to the survivor's .diag.expected, which does not check it today. Fix the reference in d2_no_collision.kai.

## `examples/unions/match_variant_basic.kai`

### 1-21  net 21, risk low, redundant-fixture
- **Claim** (P431-16, T4-redundant-test, 1-21): Identical program to unions/simple_union.kai in the same directory and runner. Only the comments differ.
  - Evidence: Both declare `type Color = Red | Green | Blue`, the same fn show and the same main.
  - Defence: Code is identical to simple_union in the same directory and runner. Nothing else names it.
- **Second judge** (remove, net 24, risk low): Code and golden are identical to unions/simple_union in the same directory and runner; only the comments differ.

## `examples/unions/upcast_construction.kai`

### 1-27  net 27, risk low, redundant-fixture
- **Claim** (P432-1, T4-redundant-test, 1-27): Component values passed where QueryErr is expected are already exercised by narrow_canonical.kai, with stronger narrowed handlers.
  - Evidence: narrow_canonical calls classify(AccountNotFound/InsufficientBalance) through the same D3 upcast. union_dispatch/same_value_both_views also covers an annotated component value widening to QueryErr.
  - Defence: narrow_canonical passes component constructors to a QueryErr parameter. dual_rep_no_shadow passes an annotated component variable (let c: Color; describe(c)) to a union parameter. Both paths of this fixture are covered.
- **Second judge** (remove, net 29, risk low): narrow_canonical, in the same directory, passes component-typed constructors where QueryErr is expected, hitting the same type-based upcast with both components. The only extra in this file is a let-annotated binding.

## `examples/units/m12_5_basic_decl.kai`

### 1-8  net 8, risk low, redundant-fixture
- **Claim** (P432-32, T4-redundant-test, 1-8): A unit declaration plus an annotated literal is fully contained in m12_5_arith_ok.kai.
  - Evidence: arith_ok declares USD and binds annotated <USD> literals. Both are compile-only under test-units.
  - Defence: m12_5_arith_ok declares USD and annotates USD literals. Both are compile-only, with no golden and no name references.
- **Second judge** (remove, net 8, risk low): test-units only compiles positives. m12_5_arith_ok declares unit USD and annotates Real<USD> literals, so it covers this.
