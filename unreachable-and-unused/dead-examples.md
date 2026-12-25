# dead: examples

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `examples/ffi/v2_shim.c`

### 14-28  net 15, risk low, dead-code
- **Claim** (P298-1, G1-dead, 14-28): The struct-by-value half (Color and Vector2 typedefs, color_brightness, make_gray, vec_add) is never called. Only the Counter functions are used.
  - Evidence: A grep of the Makefiles shows v2_shim.c linked only with v2_opaque_handle.kai (stage2/Makefile:1441 and 1446), which declares no struct externs. The struct fixtures link v2_struct_shim.c (1415) and v2_struct_native_shim.c (1488).
  - Defence: git grep for v2_shim and the three symbols finds only stage2/Makefile:1441 and 1446 (opaque fixture, which declares only the counter_* externs) plus lane docs. The struct fixtures link v2_struct_shim.c, v2_struct_native_shim.c or the mismatch shim. tests/ffi_header.sh copies v2_struct_shim.c. No .env or CFLAGS use of v2_shim.c.
- **Second judge** (remove, net 15, risk low): v2_shim.c is linked only by test-ffi-v2-opaque (stage2/Makefile 1441, 1446), which uses counter_*. The struct test links v2_struct_shim.c. Fix the shim header and the stale 'Linked against v2_shim.c' comment in v2_struct_by_value.kai.

## `examples/ffi_userdata/opaque_param.kai`

### 5-6  net 2, risk low, dead-code
- **Claim** (P299-2, G1-dead, 5-6): type Cache is declared and never used in the positive fixture.
  - Evidence: Only Db appears in `same`. Cache is needed only in opaque_param_mismatch.kai.
  - Defence: Cache is unused in opaque_param.kai. opaque_param_mismatch.kai declares its own Cache.
- **Second judge** (remove, net 2, risk low): Cache is unused in opaque_param.kai. The mismatch fixture declares its own copy, and the positive golden is just 'ok'.

## `examples/modules/pub_enforced_negative_prelude/lib.kai`

### 1-8  net 8, risk low, dead-code
- **Claim** (P307-2, G1-dead, 1-8): Companion library of the dead --prelude fixture (P307-1).
  - Evidence: Same as P307-1.
  - Defence: Companion of P307-1. Nothing else loads this lib.kai.
- **Second judge** (remove, net 8, risk low): Library of a --prelude fixture that no Makefile target or script names. Stage2 has no --prelude flag; only stage1 still parses one.

## `examples/modules/pub_enforced_negative_prelude/main.kai`

### 1-4  net 4, risk low, dead-code
- **Claim** (P307-1, G1-dead, 1-4): Fixture for a `--prelude` flag that the stage2 compiler no longer has. No target runs it, and its main.kai imports nothing, so it cannot produce the privacy diagnostic it expects. The whole directory, including main.err.expected, can go.
  - Evidence: `--prelude` is parsed only in stage1/compiler.kai; grep of stage2/main.kai and stage2/compiler finds no such flag. grep -w pub_enforced_negative_prelude over Makefile, stage2/Makefile, tools, tests and .github finds nothing; the only mentions are in docs/lane-experience-*.
  - Defence: Searched stage2 compiler and driver, Makefiles, tools, tests and CI. stage2 has no --prelude flag, stage1 has the flag but no privacy diagnostic, and no runner names the dir. It has no .out.expected, so corpus gates do not build it; only generic fmt walks see it. main.err.expected is orphaned and goes too.
- **Claim** (X-unwired-fixtures-1-3, H2-unrun-or-rerun, 1-4): Fixture for a `--prelude` flag that the compiler no longer mentions, and no gate runs it. Delete the directory (13 lines in all).
  - Evidence: lib.kai says the harness passes it as a --prelude file. No harness names it, and a grep for --prelude in stage2/compiler finds nothing. main.kai does not import lib, so without the flag it cannot produce its golden diagnostic.
  - Defence: Dead and broken. The --prelude flag was retired (stage2/Makefile:3275 cites the commit), and no runner passes it. Ran it with kai 0.210.2: it reports 'cannot find `lib_public` in this scope', not the golden's 'is private to module'. Only old lane docs mention it. Whole directory is 13 lines.
- **Second judge** (remove, net 5, risk low): No gate runs this directory and main.kai imports nothing. Delete main.kai and main.err.expected (5 lines); lib.kai is counted under K2376.

## `examples/namespace-collisions/ctor_generic_same_arity/main.err.expected`

### 1-4  net 4, risk low, dead-code
- **Claim** (P307-42, G1-dead, 1-4): Stale error golden beside the passing main.out.expected. It says the fixture 'Today' passes only with one call site and panics with two specialisations.
  - Evidence: tests/namespace_matrix.tsv:196 runs this fixture only on c and native, which read main.out.expected. No neg axis reads this file.
  - Defence: The matrix runs this fixture only on c and native, which read main.out.expected, and no other reader was found. The stale file also makes kai_corpus_is_skipped drop the fixture from the prune corpus walk, so removing it re-includes it.
- **Claim** (X-unwired-fixtures-2-9, H2-unrun-or-rerun, 1-4): Unread golden in a positive fixture, describing a past failure. Delete it.
  - Evidence: Matrix axes are c,native, which read main.out.expected. main.err.expected is read only on neg* axes. namespace_matrix_status.sh prefers main.out.expected when both exist.
  - Defence: Axes c,native never read it, and namespace_matrix_status.sh prefers main.out.expected. The one defence, its comment that main.err.expected classifies the fixture for the fmt sweep, does not apply: every .kai here passes kaic2 --ast, so fmt_property never reaches the golden branch.
- **Second judge** (remove, net 4, risk low): The matrix runs this fixture on the c,native axes only, which read main.out.expected; .out also wins in namespace_matrix_status. test-negative picks up this corpus only via .user-cache, which is absent.

## `examples/namespace-collisions/impl_qualified/main.err.expected`

### 1-1  net 1, risk low, dead-code
- **Claim** (P310-38, G1-dead, 1-1): Leftover 'duplicate impl' golden beside a fixture that now builds and runs.
  - Evidence: impl_qualified is on c,native only and checks main.out.expected at baseline 0. No neg axis reads the err file.
  - Defence: impl_qualified builds and matches its out golden; no neg axis lists it. Removal only adds it to the prune-differential corpus.
- **Claim** (X-unwired-fixtures-2-13, H2-unrun-or-rerun, 1-1): Unread golden ('duplicate impl') in a fixture that must compile and run. Delete it.
  - Evidence: Matrix axes c,native only; no neg axis claims impl_qualified.
  - Defence: Axes c,native only, and no other harness reads it for this directory. Every .kai passes --ast, so fmt_property does not depend on it.
- **Second judge** (remove, net 1, risk low): impl_qualified runs on the c,native positive axes only, so the 'duplicate impl' golden is never compared.

## `examples/namespace-collisions/neg_alias_same_basename_not_opened/src/b/settings.kai`

### 1-3  net 3, risk low, dead-code
- **Claim** (P310-39, G1-dead, 1-3): Module that the fixture never imports.
  - Evidence: main.kai imports only src.a.settings and `src.c.thing as settings`, and neither imports src.b. The src.b.settings imports found by grep are in the pick_same_basename* directories, which have their own src trees.
  - Defence: Removed src/b in a scratch copy: the same '`hidden` is not imported' diagnostic appears. No import or harness references this fixture's src.b.
- **Second judge** (remove, net 3, risk low): main.kai imports src.a.settings and src.c.thing only. The neg axes compile main.kai, and nothing else names src/b/settings.kai.

## `examples/namespace-collisions/perm_homonym_module_scoped/main.err.expected`

### 1-3  net 3, risk low, dead-code
- **Claim** (P314-3, G1-dead, 1-3): Stale negative golden in a positive fixture. It also claims that fs.kai currently fails, which is no longer true.
  - Evidence: tests/namespace_matrix.tsv:305 runs this fixture only on c,native,modular, which read main.out.expected. main.err.expected is read only by the neg* axes. The c baseline is 0 failures (tools/baselines/nscol/c), so the program builds and prints the .out golden, contrary to 'Today the habitant table is program-wide, so fs.kai fails'. git grep finds no other consumer of this fixture.
  - Defence: nscol-run runs only c,native,modular, and namespace_matrix_status prefers .out over .err. fmt_property reads a sibling .err.expected only when a file fails to parse; acl, fs and main each pass 'kai fmt --check' standalone. corpus.sh default dirs do not include namespace-collisions. The installed kai prints 'acl-read ro-handle', so the 'today fails' prose is stale.
- **Claim** (X-unwired-fixtures-2-14, H2-unrun-or-rerun, 1-3): Unread stale golden in a positive fixture. Delete it.
  - Evidence: Axes c,native,modular never read main.err.expected; main.out.expected is the asserted result.
  - Defence: Axes c,native,modular never read it, and every .kai in the directory passes --ast, so the fmt_property negative classification is not used.
- **Second judge** (remove, net 3, risk low): Positive-only axes (c, native, modular) read main.out.expected, so this stale negative golden is never compared.

## `examples/namespace-collisions/protocol_laws_cross_exempt/lp.kai`

### 1-3  net 3, risk low, dead-code
- **Claim** (P314-15, G1-dead, 1-3): Orphan module: `protocol Joinable` is imported by nothing.
  - Evidence: main.kai imports only `la`, and la.kai imports nothing. All axes of this fixture (c,native,check,modular) start from main.kai. git grep finds no other reference to lp.kai or Joinable in this fixture.
  - Defence: History shows lp.kai was imported by the original version (f264cc6e9) and orphaned when 7f2b7e853 rewrote the fixture. Nothing imports lp or Joinable now. core-homonym-gate copies *.kai only for its own fixture list, which excludes this one.
- **Second judge** (remove, net 3, risk low): main.kai imports only la, la imports nothing, and no script names lp.kai or Joinable. Only whole-tree syntax walks see it.

## `examples/negative/effects/resume_in_loop.flags`

### 1-1  net 1, risk low, dead-code
- **Claim** (X-unwired-fixtures-2-5, H2-unrun-or-rerun, 1-1): Orphan flags file with no .kai and no golden beside it. Delete it.
  - Evidence: test-negative.sh only iterates *.err.expected and *.diag.expected, so this file is never read. The live resume_in_loop fixture is in examples/segments/.
  - Defence: The only .flags readers (test-negative.sh, test-check-parity.sh) derive the name from a sibling golden, and negative/effects has no resume_in_loop golden or .kai. The live fixture is in examples/segments.
- **Second judge** (remove, net 1, risk low): No resume_in_loop.kai or golden exists, and runners start from goldens, so this .flags file is never read.

## `examples/negative/effects_phase2/default_partial_root_in_default_body.kai`

### 9-9  net 1, risk low, dead-code
- **Claim** (P318-34, G1-dead, 9-9): Unused helper `apply`.
  - Evidence: Only `X.x()` and `Tool.b()` are used.
  - Defence: apply unused; same diagnostic after removal (run).
- **Second judge** (remove, net 2, risk low): apply is unused. With it and its blank line removed, installed kai 0.210.2 gives the same error and note.

## `examples/negative/effects_phase2/default_partial_root_map_lambda.kai`

### 9-9  net 1, risk low, dead-code
- **Claim** (P318-35, G1-dead, 9-9): Unused helper `apply`.
  - Evidence: main uses `map`, not `apply`.
  - Defence: apply unused; same diagnostic after removal (run).
- **Second judge** (remove, net 2, risk low): apply is unused (map is the higher-order function here). The diagnostic was unchanged after removal on kai 0.210.2.

## `examples/negative/effects_phase2/default_partial_root_named_call.kai`

### 9-9  net 1, risk low, dead-code
- **Claim** (P318-32, G1-dead, 9-9): Unused helper `apply`.
  - Evidence: main calls `hb()` only.
  - Defence: apply unused; same diagnostic after removal (run).
- **Second judge** (remove, net 2, risk low): apply is unused; hb is used and stays. The diagnostic was unchanged after removal on kai 0.210.2.

## `examples/negative/effects_phase2/default_partial_root_named_direct.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P318-31, G1-dead, 9-11): Unused helpers `apply` and `hb` copied from a sibling.
  - Evidence: main uses only `t.a()` and `Tool.b()`. Removal shifts later line numbers; the golden pins none.
  - Defence: apply and hb are unused; with them removed, kai gives the same error and note. No golden pins a line.
- **Second judge** (remove, net 4, risk low): Neither apply nor hb is referenced. The diagnostic was unchanged after removing both on kai 0.210.2, so it comes from the direct Tool.b() in the handle body.

## `examples/negative/effects_phase2/default_partial_root_named_lambda.kai`

### 11-11  net 1, risk low, dead-code
- **Claim** (P318-33, G1-dead, 11-11): Unused helper `hb`.
  - Evidence: main calls `apply(() => Tool.b())`.
  - Defence: hb unused; same diagnostic after removal (run).
- **Second judge** (remove, net 2, risk low): hb is unused; apply is used and stays. The diagnostic was unchanged after removal on kai 0.210.2.

## `examples/negative/effects_phase2/parse_row_unknown_effect.err.expected`

### 2-7  net 6, risk low, dead-code
- **Claim** (P318-13, T3-frozen-output, 2-7): Stale pasted diagnostic body that is never compared: it shows the function on one line, unlike the current source.
  - Evidence: Golden line `8 | fn f() : Int / Unknown { 0 }` versus a three-line fn in the .kai; only line 1 is read. The other long .err.expected files here (op_call_*, m7b_*, handle_unknown_clause) have unchecked bodies too.
  - Defence: Only line 1 is read by test-negative and nothing else compares the body; the body shows a one-line fn that differs from the source.
- **Second judge** (remove, net 6, risk low): test-negative reads only line 1 of .err.expected, and check-parity compares build stderr with check stderr, not with this text. Lines 2-7 are stale and never compared.

## `examples/negative/subsumption/row_mismatch_higher_order.err.expected`

### 1-9  net 8, risk low, dead-code
- **Claim** (P322-3, T2-weak-oracle, 1-9): Only the generic first line `error: type mismatch in function call` is checked, so the row-mismatch claim is unpinned. Lines 2-9 are never read and are stale: they show 17:25 and a one-line main, while use_io(fails) is on line 27. Convert to .diag.expected with the row lines, or drop the dead lines.
  - Evidence: test-negative.sh reads `head -1` only. The fixture header promises a {Fail} vs {Io} row partition, and any other mismatch at a call would pass.
  - Defence: Lines 2-9 are never read (head -1; check-parity compares the two modes, not the golden). They are also wrong: the call is at 27:9 and the row now prints Fail + ?e2. Keep line 1, or convert to .diag.expected to pin the row.
- **Second judge** (remove, net 8, risk low): test-negative reads only head -1 of .err.expected, and check-parity uses the file only for discovery. Lines 2-9 are never compared and show a stale line number. Converting to .diag.expected would instead strengthen the fixture.

## `examples/packages/spawn_in_fiber/handled/app/main.kai`

### 9-14  net 6, risk low, dead-code
- **Claim** (P325-9, G1-dead, 9-14): Six trailing filler comments '# t1' .. '# t6' with no meaning.
  - Evidence: Added with the fixture in d625ec3c4; only handled/app has them, the sibling variants do not, and trailing comments shift no declaration position. check.sh reads nothing from them.
  - Defence: Trailing comments shift no declaration position. check.sh reads only the output and the first line of err.expected, none of which depends on them. They came with d625ec3c4, whose message gives no reason for them.
- **Second judge** (remove, net 6, risk low): Lines 9-14 are bare '# t1'..'# t6' comments after main. check.sh only copies the file and builds or runs it; neither it nor main.out.expected depends on them.

## `examples/perceus/beta_dce_dead_alias.kai`

### 11-31  net 21, risk low, dead-code
- **Claim** (P325-30, G1-dead, 11-31): h_bool, h_list, h_rec and h_sum are never reached from main (generator residue).
  - Evidence: grep in the file: h_* are referenced only by each other; main calls none. rc-leak pins may need re-measuring, and the repro should be confirmed after removal.
  - Defence: main never reaches h_bool, h_list, h_rec or h_sum. Run with installed kai 0.210.2 (native): without them, stdout and alloc/free/leaked are identical, so the 0:0 pin holds. Not checked: that the fixture still fails with the original fix reverted, which needs a compiler rebuild.
- **Second judge** (remove, net 21, risk low): h_bool, h_list, h_rec and h_sum only call each other; main and f1 never reach them. I dumped KIR with kai 0.210.2 before and after trimming: main and f1 match apart from lambda names (line numbers), ctor tag hashes and one name collision in a specialised stdlib loop. So the reducer gets the same input for the regression under test.

## `examples/perceus/beta_dce_rebound_register.kai`

### 13-21  net 9, risk low, dead-code
- **Claim** (P325-31, G1-dead, 13-21): h_bool, h_list and h_sum are never reached from main.
  - Evidence: Only self-references in lines 13-21; main uses f0 and f2 only.
  - Defence: h_bool, h_list and h_sum are unreachable from main. Same run: stdout and RC ledger identical without them (0:0 pin holds). Not checked against a compiler with the fix reverted.
- **Second judge** (remove, net 9, risk low): h_bool, h_list and h_sum are unreachable from main. In the KIR dumps before and after trimming, main, f0 and f2 differ only in line-numbered lambda names and ctor tag hashes, so the sibling-scope register reuse under test is preserved.

## `examples/perceus/rb_tree.kai`

### 110-123  net 14, risk low, dead-code
- **Claim** (P334-41, G1-dead, 110-123): rb_get is never called; its comment says the benchmark counts hits, but the benchmark does no lookups.
  - Evidence: grep for rb_get (excluding native-perf copies) finds only its own recursion here and a separate copy in benchmarks/ghc/rb_tree.kai. rb_tree_bench.kai calls only rb_insert, rb_size, rb_height.
  - Defence: Searched .kai, .sh, .h, .c and Makefiles: no caller. Only recursion here and in separate copies under tools/native-perf/benches and benchmarks/ghc. rb_tree_bench.kai and rbtree_corpus do not call it. It is pub in an example, not stdlib API.
- **Second judge** (remove, net 14, risk low): Nothing in examples/ calls rb_get: rb_tree_bench does no lookups and the cgen gate inspects insert_loop. tools/native-perf has its own copy, and the docs only mention it in a past measurement. The 'counts hits' comment is false for the current bench.

## `examples/runtime/timer_sleepers.out.expected`

### 1-1  net 1, risk low, dead-code
- **Claim** (P415-1, G1-dead, 1-1): Golden that no runner reads. tools/test-timer-heap.sh, the only consumer of timer_sleepers.kai, compares stdout with the inline string "done tasks=$n".
  - Evidence: grep for timer_sleepers across the tree hits only tools/test-timer-heap.sh:12 (the .kai). No Makefile or script globs examples/runtime/*.out.expected, and examples/runtime/FIXTURES is restricted to 'only: list_nan_eq_identity'. File content is 'done tasks=10000'.
  - Defence: Grepping the whole tree (excluding .git) for timer_sleepers hits only tools/test-timer-heap.sh:12, which reads the .kai and compares stdout with the inline string 'done tasks=$n'. teardown-gate.sh diffs $src.out.expected only for its explicit fixture list, which does not include it. The corpus.sh default dirs omit examples/runtime, and examples/runtime/FIXTURES is 'only: list_nan_eq_identity'. The golden was added with the heap fix (e6829bf66) and nothing reads it.
- **Second judge** (remove, net 1, risk low): Only tools/test-timer-heap.sh uses timer_sleepers, and it compares with an inline string. examples/runtime is not in the corpus default dirs, and no Makefile name list includes this fixture.

## `examples/stdlib/codecs_io_edges.kai`

### 12-14  net 3, risk low, dead-code
- **Claim** (P419-17, G1-dead, 12-14): `fn chunks` is never called in this fixture.
  - Evidence: main at lines 23-44 calls bytes and drained only. The `chunks` that is used is the separate definition in codecs_io_scaling.kai.
  - Defence: main never calls `chunks`, and the fixture is a program, so nothing outside can call it. The golden does not depend on it.
- **Second judge** (remove, net 4, risk low): chunks is defined and never called in the fixture (the dechunk cases use literals). The expected output does not change. Count includes the blank line.

## `examples/stdlib/regex_predicate_basic.kai`

### 24-25  net 2, risk low, dead-code
- **Claim** (P424-33, G1-dead, 24-25): The bare `import regexp` appears redundant beside the selective import.
  - Evidence: regex_anchors_repetition and regex_subsume_* use refinements with only `import regexp.{matches}`. Not verified by compiling.
  - Defence: Verified with installed kai: without the bare `import regexp` the fixture builds and matches the golden. Sibling regex fixtures use only the selective import. I did not run the in-repo kaic2 or its ASan variant.
- **Second judge** (remove, net 2, risk low): I built the fixture without the bare `import regexp` using kai 0.210.2; it compiled and matched the golden, so the selective import is enough for the synthesised regexp.compile_or_panic call.

## `examples/sugars/coll_literal_map.kai`

### 2-2  net 1, risk low, dead-code
- **Claim** (P424-41, G1-dead, 2-2): `import core.io` is unneeded; core modules load automatically.
  - Evidence: coll_literal_after_if_no_else.kai calls println without it.
  - Defence: Built a copy without `import core.io` using installed kai; output matches the golden.
- **Second judge** (remove, net 1, risk low): Core modules load automatically. Built without `import core.io`, the fixture matches its golden.

## `examples/sugars/coll_literal_set.kai`

### 2-2  net 1, risk low, dead-code
- **Claim** (P424-42, G1-dead, 2-2): Unneeded `import core.io`.
  - Evidence: println is available without it in other sugars fixtures.
  - Defence: Built without the import; output matches the golden.
- **Second judge** (remove, net 1, risk low): Built without `import core.io`, the fixture matches its golden.

## `examples/sugars/coll_literal_spread.kai`

### 3-3  net 1, risk low, dead-code
- **Claim** (P424-43, G1-dead, 3-3): Unneeded `import core.io`.
  - Evidence: println is available without it in other sugars fixtures.
  - Defence: Built without the import; output matches the golden.
- **Second judge** (remove, net 1, risk low): Built without `import core.io`, the fixture matches its golden.

## `examples/sugars/lambda_block_expr.kai`

### 14-15  net 2, risk low, dead-code
- **Claim** (P427-41, G1-dead, 14-15): `pipe_demo` is defined and never called.
  - Evidence: The only occurrence of `pipe_demo` in the file is its definition.
  - Defence: `pipe_demo` occurs only at its definition; the `|>` form the header mentions is exercised on L24 with a lambda block. No golden depends on it.
- **Second judge** (remove, net 2, risk low): pipe_demo has no caller; the apply-pipe case on line 24 uses a lambda block directly. Built without it, the output matches the golden.
