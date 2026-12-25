# tests-to-strengthen

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. These save no lines; confirmed by the reader and one defender.

## `.github/workflows/daily.yml`

- **89-90** (P265-6, H2-unrun-or-rerun): The daily matrix runs the whole Perceus RC leak ledger twice: halves in tier1-shard-4 and shard-5, then the full ledger in tier1-unsharded.
  - Evidence: Makefile:748 `KAI_LEAK_SHARD=1/2 $(MAKE) rc-leak-gate`, :758 `2/2`, and :1634 tier1-unsharded lists rc-leak-gate with no shard. tools/rc-leak-gate.sh:296 defaults to 1/1, the whole ledger. Same runner and toolchain. The fix is in the Makefile's tier1-unsharded.
  - Defence: Confirmed: shards 4 and 5 run halves and tier1-unsharded runs the whole ledger; the script defaults to 1/1, and only daily.yml uses tier1-unsharded in CI. The one difference is that shard targets export KAI_C_OPT=0 and unsharded leaves the C backend at -O2. I found nothing saying the ledger is meant to be measured at both levels. The fix is in the Makefile; the matrix lines stay.

## `.github/workflows/linux-aarch64.yml`

- **168-173** (P265-14, H1-masked-gate): The 64 KiB page alignment check passes vacuously if readelf fails or prints no LOAD line.
  - Evidence: `for align in $(readelf -lW ... | awk '$1 == "LOAD"')` under `set -eu` without pipefail. An empty substitution runs zero iterations and the step exits 0. Nothing asserts that at least one segment was checked.
  - Defence: The gate is needed but can pass empty. A shell snippet with `set -eu` and `for a in $(failing pipeline)` ran zero iterations and exited 0. Nothing counts the LOAD segments checked. Fix, do not remove.

## `.github/workflows/main-cache-prune.yml`

- **57-74** (X-gates-ci-9, H1-masked-gate): A failing cache-list call in the prune job is lost. The job goes green and reports '0 cache(s) deleted'. The sibling closed-prs job captures the list into a variable first, which does fail.
  - Evidence: The loop reads `done < <(gh api ...)`. The exit status of a process substitution is not seen by `set -e` or pipefail.
  - Defence: Finding stands, run in bash with set -euo pipefail: a failing process substitution does not stop the script. No other guard exists. The effect is only a silently skipped prune, and the next run retries.

- **58-74** (P265-17, E1-swallowed): A failed cache listing in the prune job looks like '0 cache(s) deleted' and success.
  - Evidence: `done < <(gh api ...)` discards the exit status even under `set -euo pipefail`. The sibling closed-prs job captures with `caches=$(gh api ...)`, which does fail.
  - Defence: Confirmed with a shell snippet: under `set -euo pipefail`, a failing command in `< <(...)` is ignored. The closed-prs job captures into a variable first. Fix by doing the same; the loop stays.

## `.github/workflows/pkg-cost-ab-noise.yml`

- **122-122** (P265-18, H1-masked-gate): The exit status of the cost measurement (--fail-above 3) is replaced by sed's.
  - Evidence: `python3 ... | sed ...` in a run step with no `shell: bash` and no pipefail; the default shell is `bash -e`, so a noise failure or a python crash leaves the job green.
  - Defence: The run step sets no shell and no pipefail, and `bash -e -c 'false | sed ...'` carried on successfully. The line is needed but its --fail-above verdict is lost. Fix with `set -o pipefail`.

## `.github/workflows/release.yml`

- **284-297** (P265-25, H1-masked-gate): The cross-platform seed agreement gate passes with a single platform's seed. Its 'no seed artifact' guard also cannot fire.
  - Evidence: With one directory under seeds/ the loop compares nothing and succeeds, reachable through seed_run_id from a partly failed run. With none, the unmatched `seeds/*` stays literal, so `first` is non-empty (it fails only later at sha256sum). No count of the three platforms is checked.
  - Defence: One directory compares nothing and passes, and an unmatched `seeds/*` stays literal so the 'no seed artifact' guard cannot fire. On a tag push `needs.build` success guarantees all three, so the hole is only the manual seed_run_id path. The gate is needed; add a count.

- **417-439** (P265-24, E1-swallowed): If the sed patterns stop matching the formula, the tap stays stale and the job succeeds.
  - Evidence: `sed -i` returns 0 with no match, the grep on 'version |url |sha256 ' matches the old lines, and `git diff --quiet` prints 'no changes to formula' and exits 0. Nothing checks that the formula now carries the new version and sha.
  - Defence: Read the job: `sed -i` succeeds with no match, the grep matches the old lines, and an unchanged tree exits 0. No step asserts the new version or sha. A rerun legitimately has no diff, so the fix is to assert the formula contents, not to fail on an empty diff.

- **417-438** (X-gates-ci-8, H1-masked-gate): update-tap never asserts that the formula ended up with the new version and sha. If the sed patterns stop matching the external formula, the job prints 'no changes to formula' and succeeds. A grep for the new version and sha would close this.
  - Evidence: `sed -i` exits 0 on zero matches. The next step exits 0 when `git diff --quiet` holds. The only grep prints any version, url or sha256 line, old values included.
  - Defence: Finding stands. sed exits 0 on no match, the grep also matches old values, and a clean diff exits 0. The no-diff path is legitimate on a re-dispatch, so the fix is to assert the new version and sha, not to remove the early exit.

## `.github/workflows/tier1.yml`

- **111-117** (X-gates-ci-13, H2-unrun-or-rerun): A PR that only deletes or edits docs/info/*.md counts as doc-only, which skips tier1-shard-5 and its test-info. That is the gate meant to catch a deleted info page.
  - Evidence: NON_DOC filters out everything under `docs/`, and shard-5 requires doc-only != 'true'. Makefile:813-815 says test-info guards against deleted .md files. The daily run would catch it only after merge.
  - Defence: Finding stands but is narrower than claimed. Doc-only PRs run doc-blocks (code fences only) and not test-info, so a lost H1, broken JSON output or a dropped lint-rule description merges until daily. Deleting a page is mostly not caught by test-info either, because its list is derived from the same directory; only the syntax and lint pages would trip it.

- **558-567** (P268-2, H2-unrun-or-rerun): The runtime-preprocess diff step runs in both tier0 matrix legs (a and b) with identical commands. Restrict it to one leg.
  - Evidence: tier0 has matrix include group a and group b. The step's only condition is github.event_name == 'pull_request', with no matrix.group test, so the labelled gcc and clang diff runs twice.
  - Defence: Neither matrix leg changes the inputs: same checkout, both gcc and clang. The comment, docs/build-system.md:439 and tools/runtime-preprocess-diff.sh ask only for both compilers, not both legs. Commit ce312ac74 folded tier0 into two groups; I found nothing that needs the step twice. Fix with a matrix.group condition.

- **558-567** (X-gates-ci-3, H2-unrun-or-rerun): The `runtime-text-identical` preprocess check runs in both tier0 matrix groups, so a labelled PR does the same gcc and clang comparison twice. It needs a `matrix.group` condition.
  - Evidence: tier0 has matrix groups a and b, and the step's only condition is `if: github.event_name == 'pull_request'`.
  - Defence: Finding stands. The step's only condition is the pull_request event, so it runs in both tier0 matrix groups. I found no comment or reason for running it twice. It costs little unless the PR is labelled.

## `Makefile`

- **60-68** (P271-16, T2-weak-oracle): test-demos captures each phase4 demo's `kai run` output and never compares it.
  - Evidence: Output goes to /tmp/kaikai-$name.out and is not read. examples/phase4 has no expected files, so wrong printed values pass.
  - Defence: The `kai run` output is never read and examples/phase4 has no expected files. No other harness pins these values (fmt_fixtures only formats them). The run still catches nonzero exits under set -e, so keep it and add goldens.

- **61-68** (P340-50, T2-weak-oracle): test-demos runs each examples/phase4 program but never compares its stdout, so the deterministic results printed by collatz, euler1, factorials and hello are unchecked.
  - Evidence: `./bin/kai run $$f > /tmp/kaikai-$$name.out` with no diff, and examples/phase4 has no .expected files. A wrong printed value passes.
  - Defence: Finding holds: test-demos redirects stdout and never diffs it, there are no goldens, and tests/fmt_fixtures.sh only round-trips these files through the formatter. Partly mitigated: kai test asserts the collatz, euler1 and factorial functions. Add goldens; remove nothing.

- **626-631** (X-gates-ci-1, H2-unrun-or-rerun): No pull request job runs several tier1 prerequisites: test-stage0, test-stage1, test-demos, test-multi-module, test-import-stdlib, test-import-prelude-dedup, test-import-qualified-record and test-migrate. Only tier1-unsharded runs them, from daily.yml. The comment says every phase of tier1 is in exactly one shard. The later coverage invariant (lines 667-689) also claims to cover all of tier1's prerequisites.
  - Evidence: tier1-unsharded (Makefile:1634) lists these targets. A grep over Makefile, stage2/Makefile, test-registry.txt and the workflows finds no other caller besides `tier1` and `test`. TIER1_CLI_TAIL (line 701) has no test-migrate. tier1.yml never invokes tier1-unsharded. A broken `kai migrate` or multi-module fixture passes the required `tier1` check.
  - Defence: Finding stands (the defect is real, nothing to delete). I searched Makefile, stage2/Makefile, FAST_GATES, KAIC2_GATES_REST, tier0 matrix targets, test-registry.txt, tools/*.sh and the workflows. test-stage0, test-stage1, test-demos, the four multi-module/import probes and test-migrate are reached only by tier1, test and tier1-unsharded (daily.yml). test-migrate-paths is a different script. The split of unsharded to daily looks deliberate (commit 9ca38f0d0, and the comment above tier1-unsharded), but the 'every phase of tier1 is in exactly one shard' text and the coverage invariant are false.

- **898-900** (P271-3, T2-weak-oracle): The 'make -n prints the boot, never runs it' check ignores make's exit status and never asserts that the boot command was printed.
  - Evidence: Only a case match for 'kaic-boot: ' fails it. A make error, or a dry run that prints nothing about the boot, still echoes ok. The hop checks that follow cover other recipes.
  - Defence: Only a 'kaic-boot: ' match fails the check; the exit status is ignored and nothing asserts the boot line is printed. Partial cover: the third hop check greps the kaic-link line from the same `make -n kaic2`, so an outright make error would be caught. tools/test-kaic-boot.sh tests the script, not the dry run. Keep the check itself, since it detects a boot that runs under -n.

- **935-936** (P271-1, H1-masked-gate): test-canonical-aliases pipes the audit into `tail -6`, so the recipe returns tail's status and the gate (part of FAST_GATES) cannot fail.
  - Evidence: tools/audit-canonical-aliases.sh ends with `[ "$total_legacy" -eq 0 ]` to fail the build. No SHELL or pipefail override in Makefile or mk/*.mk. `sh -c 'false | tail -6'` exits 0. The script currently reports LEGACY 0.
  - Defence: Finding holds; the defect needs a fix, not a deletion. I ran a scratch copy with a legacy-only `set_zzz` added to set.kai: the script exited 1 and the `| tail -6` recipe exited 0. No SHELL or pipefail override, no other caller of the script, and the target is in FAST_GATES. The trimming intent of tail does not justify losing the status.

- **935-936** (X-gates-shell-8, H1-masked-gate): test-canonical-aliases pipes the audit into `tail -6`, so the script's `[ "$total_legacy" -eq 0 ]` verdict is lost. The target is in FAST_GATES and can never fail.
  - Evidence: In a scratch copy with `pub fn array_zzz` added to stdlib/array.kai, the script exits 1 but `sh -c './tools/audit-canonical-aliases.sh | tail -6'` exits 0. The Makefile sets no SHELL or pipefail. It passes cleanly on the current tree (LEGACY 0), so fixing it is safe.
  - Defence: The pipe to tail discards the script's final '[ total_legacy -eq 0 ]'. The script came in as a progress gate (ee6b028cc) and the Makefile comment speaks of a later 'gate flip', so it is meant to fail. It is in FAST_GATES. No reason for the pipe beyond shortening output.

- **936-936** (P493-1, H1-masked-gate): test-canonical-aliases pipes audit-canonical-aliases.sh into `tail -6`, so the script's final `[ "$total_legacy" -eq 0 ]` status is discarded.
  - Evidence: Makefile:936 `@./tools/audit-canonical-aliases.sh | tail -6`; no SHELL or pipefail setting in the Makefile. The script gates only through its last line (tools/audit-canonical-aliases.sh:131). The target is listed in FAST_GATES (Makefile:236). A reintroduced `<prefix>_<op>` export with no canonical sibling would still pass.
  - Defence: Defect confirmed; the gate itself must stay. The recipe is `audit | tail -6`, no SHELL or pipefail appears in Makefile or mk/*.mk, and the script gates only through its last test. Run directly it exits 0 today with LEGACY 0, so dropping the pipe should keep it green.

- **1182-1192** (P271-15, T2-weak-oracle): test-bench claims to verify that KAI_BENCH_WARMUP reaches the runtime, but nothing observes the warmup value.
  - Evidence: The comment at 1148-1149 names both paths. The only check greps '128 iter', which proves KAI_BENCH_ITERS only. Ignoring WARMUP stays green.
  - Defence: Finding holds: only the '128 iter' line is checked. A repo-wide grep for KAI_BENCH_WARMUP finds no other test, only the runtime, help text and fixture comments. The env run itself is needed for KAI_BENCH_ITERS.

- **1634-1634** (P271-20, H2-unrun-or-rerun): tier1-unsharded runs the full rc-leak-gate again although shards 4 and 5 already run both halves in the same daily matrix (drop the prerequisite).
  - Evidence: Lines 748 and 758 run KAI_LEAK_SHARD=1/2 and 2/2. daily.yml runs all shards plus tier1-unsharded. The comment at 1633 says these are prerequisites that no shard runs.
  - Defence: daily.yml runs shards 4 and 5 (both ledger halves) beside tier1-unsharded. One difference: shards export KAI_C_OPT=0 while unsharded builds at the default -O2. The ledger counts RC cells, and no comment or commit (71b490817) says an -O2 pass is wanted. The local `make daily` still gets rc-leak-gate through tier1.

- **1641-1653** (P271-18, T2-weak-oracle): stress-fixtures checks only the exit status of programs with deterministic output.
  - Evidence: interp_recursive_walk prints a formatted tree and returns 0, and /tmp/stress-*.out is shown only on failure. Wrong printed content passes.
  - Defence: Finding holds: exit status only. No .out.expected exists for either file and a grep of stage2, tools, tests and workflows finds no other output check of interp_recursive_walk. The gate itself is needed because that fixture runs nowhere else by name.

- **1675-1688** (P271-2, H1-masked-gate): test-binserialize-budget passes when the benchmark binary crashes: wall_s stays empty, wall_ms becomes 0 and is under the ceiling.
  - Evidence: `wall_s=$(/usr/bin/time ... && awk ...); wall_ms=...` discards the status with `;`. Simulating with `false` in place of the benchmark gives 'OK ms=0' against ceiling 6000.
  - Defence: Finding holds. A make recipe with the same shell shape, run with `false` as the benchmark, printed 'OK ms=0' and exited 0. Only the build step is guarded.

## `demos/net_tcp_localhost/main.kai`

- **45-61** (P274-16, T2-weak-oracle): check_payload compares only length and first byte, so PING and PONG cannot be told apart.
  - Evidence: PING is [80,73,78,71] and PONG is [80,79,78,71]. If the client received PING back, 'client.recv PONG ok' would still print, although the comment says this keeps the test honest. Compare the whole list.
  - Defence: The weakness is real: PING and PONG share first byte 80 and length 4, so an echoed PING passes the client check. The golden only sees the ok lines, and I found nothing else checking this demo's payload. Strengthen it rather than delete.

## `demos/stdin_concurrent/main.kai`

- **1-22** (P277-14, T2-weak-oracle): Header says a reader that blocks the OS thread now fails as a hang, but the harness gives the program an empty stdin, so read_line returns None at once and a blocking implementation passes too.
  - Evidence: demos/Makefile runs the binary with `< /dev/null`; lines 17-22 admit EOF on the first iteration, contradicting lines 6-8. The header also carries issue #620 and phase labels.
  - Defence: demos/Makefile redirects stdin from /dev/null, so 'now fails as a hang' is false for this demo. The real gate is tools/test-runtime-io.sh with stdin_read_parks_fiber and a held-open pipe. Only the header needs correcting.

## `demos/vs/Makefile`

- **54-62** (P277-21, T2-weak-oracle): A demo without main.out.expected is reported PASS with no output comparison. Only demos/vs/python has a golden, although the others print deterministic output.
  - Evidence: ls demos/vs/*: only python/main.out.expected. go, java, ruby and scala have no assert either, so wrong output passes.
  - Defence: The branch itself is needed and labels the result 'PASS (no golden)'. The gap is real: demos/STATUS.md asks for a golden when output is deterministic, and the backend parity walk only compares C with native. The fix is to add goldens.

## `docs/formal/PerceusBinders.lean`

- **413-420** (P277-3, T2-weak-oracle): tail_site_is_reachable is documented as showing that removing the tail payer leaks the binder, but it only shows that some reachable config has payer exit with inTail.
  - Evidence: Lines 413-415 say 'Removing that payer leaks it'. The statement (416-419) is just a non-empty filter; letReleases is never consulted.
  - Defence: The theorem is useful as a non-vacuity check and should stay. Its comment 'Removing that payer leaks it' is not proved, because letReleases is never consulted.

## `docs/formal/PerceusFour.lean`

- **331-341** (P277-1, T1-cant-fail): skip_test_is_load_bearing passes with or without the skip test, so it does not show what its name and comment claim. Its filter drops skipImpliesEveryPath and notBothSkipAndForced, so unrelated violating configurations keep the list non-empty.
  - Evidence: Mutation in scratch copy (audit/tmp/p277/M.lean): replaced releasesIgnoringSkip with the real releases, keeping the same filter; lean exits 0, as does the original. Witness: lu=at 0, skip=true, forced=false, owned=false, uses=1, everyPath=false gives 0 releases on arm 1 under both. Side effect to report: running lean made elan download and install toolchain v4.37.1 into ~/.elan, outside the audit folder; it was left in place.
  - Defence: Reproduced in scratch: with releases substituted for releasesIgnoringSkip and the same filter, lean exits 0, like the original. The theorem therefore does not isolate the skip test. The fix is to tighten the filter, not to delete. No CI or Makefile reference to the Lean files found.

## `examples/actors/dual_actor_receive_only.kai`

- **27-32** (P277-31, T2-weak-oracle): The fixture claims to check receive-side typing for two Actor instantiations, but has only one receive (Request); Actor[Reply] is just an unused row label.
  - Evidence: The header (lines 1-5) describes the failure on the second `receive`; read_either has a single Actor.receive(). A typer that mistypes a Reply receive still passes.
  - Defence: The fixture has one receive, while the header describes a second. That case is covered by examples/effects/actor_receive_outer_mailbox.kai, which has Request and Reply receives under a two-instance row. The fixture itself still guards the nested-mailbox row absorption (f4d3ad84b) and is run by stage2/Makefile, so only the header needs correcting.

## `examples/aspirational/pipeline_reorder_smoke/pipeline_reorder_smoke.kai`

- **39-42** (P280-11, T2-weak-oracle): The fixture claims to guard TCO and no per-iteration leak after the perceus/tcrec reorder, but runs 1000 elements and only diffs stdout.
  - Evidence: The header (lines 17-19) says a `1M-iter run` under KAI_TRACE_RC=1 with O(1) live count. build(1000) does not overflow without TCO, and test-aspirational (stage2/Makefile:5750-5767) never sets KAI_TRACE_RC.
  - Defence: test-aspirational is the only gate I found for this file (Makefile, registry, tools walks). It compiles, runs and diffs stdout, with 1000 elements and no KAI_TRACE_RC, so the claimed TCO and leak properties are not checked here. The stdout smoke itself is still useful.

## `examples/build-modes/check.sh`

- **61-61** (P280-9, H1-masked-gate): The release binary `must still run`, but its result is discarded entirely (`>/dev/null 2>&1 || true`). A release build that segfaults on start passes.
  - Evidence: No later line inspects the output of $WORK/rel. Lines 53-54 check the default binary's output and lines 107-114 check the debug binary's exit code; the release binary has neither.
  - Defence: By reading: the output and status of $WORK/rel are never used, and rel_w and rel2 are only size-checked. A release binary that crashes on start passes. Asserting exit status 1 would fix it.

## `examples/cache/corec_corrupt_blob.sh`

- **26-48** (P280-1, T1-cant-fail): The second `kai run` is served by the binary memo, so no compiler starts and the truncated core blob is never read. The fix is KAI_BIN_MEMO=0 on both runs, plus a check that the blob was republished.
  - Evidence: Reproduced with installed kai 0.210.2 (same as VERSION) in a scratch dir: the blob went from 169060 bytes to 100 by truncation and was still 100 after the second run, which printed 15. With KAI_BIN_MEMO=0 it was rewritten to 169060. tools/kai/cli_compile.kai memoised() routes run/build/test through cli_bin_memo.built. No Makefile or workflow sets KAI_BIN_MEMO for test-core-cache.
  - Defence: Claim holds; reproduced with installed kai 0.210.2. The blob was truncated from 169060 to 100 bytes, stayed at 100 after the second run (which printed 15), and was rewritten only with KAI_BIN_MEMO=0. Neither stage2/Makefile nor CI sets it for test-core-cache. The fixture should be repaired, not deleted.

## `examples/cache/corec_version_bump.sh`

- **43-53** (P280-2, T1-cant-fail): The version-mismatch gate cannot turn red. The second run hits the binary memo. Even with the memo off, flipping header byte 8 leaves the payload valid, so a compiler that ignored the version would still print 15.
  - Evidence: The only check is out2 == 15. cache_read_header (stage2/compiler/cache.kai) checksums only the payload, so with the version test removed the blob decodes correctly. Strengthen with KAI_BIN_MEMO=0 and assert a parse-layer miss or a republished blob, as corec_format_version_bump.sh does.
  - Defence: By reading: the second run is memoised. Also, cache_read_header checksums only the payload, so without the version test the blob still decodes and prints 15. corec_format_version_bump covers offset 4 (format_version), not offset 8. Repair, do not delete.

## `examples/cache/emitc_cold_warm_identical.sh`

- **118-121** (P280-8, H1-masked-gate): The comment says a test-shaped build compiles under the cache flags, but its exit status is discarded with `|| true`. Only the string `internal error` fails it.
  - Evidence: A crash, a panic or a type error in the `--test --emit=c-modular` build reaches the final OK line.
  - Defence: The status is discarded and only 'internal error' fails. Running the same --test --emit=c-modular command with the installed kaic2 exited 0, so I found no legitimate non-zero exit that '|| true' would be tolerating.

## `examples/cache/nmodular_runtime_cc_identity.sh`

- **63-64** (P280-6, T2-weak-oracle): The `same compiler hits the runtime cache` assertion is met by the binary memo: the second `build one` never looks at the runtime object cache.
  - Evidence: Identical command, output and environment as the first build, with no KAI_BIN_MEMO=0 at lines 52-53. A runtime key that missed every time would still leave the object count unchanged.
  - Defence: Run: after deleting the runtime object and rewriting an identical fake cc, the second build made 0 cc calls and recreated no object, so it was a memo hit. nmodular_readonly_cache does reach the runtime cache on a second build (its lock forces a memo miss), but this line's assertion cannot fail.

## `examples/cache/nmodular_shared_test_roots.sh`

- **60-65** (P280-4, T2-weak-oracle): The `unchanged rerun emitted 0 objects` and `editing b_test re-emitted nothing for a_test` checks are satisfied by the binary memo without the partition cache being consulted.
  - Evidence: `kai test` is memoised (cli_bin_memo.memoised_verb). Replayed: after `rm -rf` of the object cache, the same `kai test tests/a_test.kai` passed and added 0 objects. The script exports no KAI_BIN_MEMO=0 (line 43).
  - Defence: By reading: kai test is memoised (memoised_verb), the cache is writable, and a_test's inputs do not change in these two steps, so both zero counts are memo hits. Other assertions in the script (b_test adds 2, editing lib.x emits 1) still exercise the partition cache. Fix with KAI_BIN_MEMO=0.

## `examples/cache/nmodular_toolchain_bump.sh`

- **79-84** (P280-5, T2-weak-oracle): The `warm build rewrote no objects` check holds because the warm build is a binary-memo hit that never starts kaic2, so a partition cache that always missed would pass. File lines 79-84.
  - Evidence: build() (file lines 64-71) repeats an identical `kai build` without KAI_BIN_MEMO=0. The same memo behaviour was reproduced for the read-only-cache scenario. The start/end here are page offsets; the real range in the file is 79-84.
  - Defence: By reading, plus the same memo behaviour run on an identical repeated build: the warm build is an identical command with a writable cache, so kaic2 never starts and 'rewrote 0 objects' is automatic. The dirs2 check is equally automatic. The bumped-build assertions remain real.

## `examples/cache/typedc_cut_bare_call_hits.sh`

- **61-61** (P280-7, H1-masked-gate): `ls -lT` is BSD syntax. With GNU ls, -T is --tabsize and consumes the first blob path as its value, so ls errors (hidden by 2>/dev/null). Both stamps come out empty, cmp succeeds, and the only gate of this fixture passes vacuously on Linux.
  - Evidence: test-user-cache globs typedc_*.sh and runs on ubuntu-latest (.github/workflows/tier1-native.yml:459). Lines 90-94 compare only stamp_cold with stamp_warm. Based on GNU ls option syntax; not run, because no GNU ls is installed here.
  - Defence: By reading: GNU ls -T takes an argument, so in '-lT <path>' the first blob path is read as the tab size and ls errors with stderr hidden. Both stamps are empty. test-user-cache runs on ubuntu-latest. Not run on Linux. The line needs a portable replacement.

## `examples/cache/typedc_cut_shared_core_dir.sh`

- **188-193** (P280-10, T2-weak-oracle): The cross-project collision check only requires that the blob count grow. A key collision on module `a` alone would still pass, because p2's other modules publish new blobs.
  - Evidence: The header (point 4) says two projects with the same module name must not serve each other's blob. p2 changes both a.kai and b.kai, so a count increase does not show that each got its own key.
  - Defence: The only assertion is that the blob count grows. p2 changes both a and b, so a collision on one of them still passes. The p2_plain cmp only shows the programs differ. Weak oracle; strengthen with an exact expected increase.

## `examples/cache/userb_cold_warm_identical.sh`

- **79-84** (P283-8, T2-weak-oracle): The comment says it checks that the warm run actually read a blob, but it only counts blobs on disk.
  - Evidence: A cache that always misses and rewrites leaves n>0 and byte-identical C, so the script passes. userb_import_scan_cache.sh shows that --core-cache-stats hit/miss lines can be asserted.
  - Defence: Finding upheld: counting blobs cannot show a hit. The guard against zero blobs is still useful, so keep it. I found no user-parse-cache stats line (only core-parse-cache and import-scan-cache), so asserting a hit needs another means.

## `examples/cache/userb_kind_decl_module.sh`

- **64-69** (P283-9, T2-weak-oracle): Claims the warm run read a blob (so DKind/DUseKind round-tripped), but only checks that .kab files exist.
  - Evidence: If the module blob failed to decode (a miss), the warm C still equals the oracle and the blob count is still non-zero. That is the failure named in lines 9-11.
  - Defence: Finding upheld: a DKind decode failure would be a miss, giving identical C and a non-zero blob count. The cold and warm comparisons stay needed; only the hit claim is unverified.

## `examples/cache/userb_version_bump.sh`

- **32-58** (P283-2, T1-cant-fail): The version-mismatch test only checks that the program still prints 7. The rewritten blob keeps an intact payload, so accepting it also prints 7.
  - Evidence: Line 48 rewrites header byte 8 only. stage2/compiler/cache.kai cache_read_header checks the version separately, and its checksum covers only bytes from offset 92, so deleting the version check decodes the same decls. The blob is also just the first from 'ls | head -1', which need not be dep's. Assert a miss through stats or a rewritten blob.
  - Defence: Finding upheld by reading cache_read_header: the checksum covers only the payload, so with the version check deleted the blob is accepted and still prints 7. Keep and strengthen the file; it still smoke-checks that a mismatched blob is not fatal. corec_version_bump.sh has the same weakness.

## `examples/cache/wrapper_build_determinism.sh`

- **58-60** (P284-4, H1-masked-gate): Any failure of the native build is read as 'native unavailable', so the native determinism and switches-off checks are skipped and the script exits 0.
  - Evidence: 'kai build --backend=native ... > probe.log 2>&1) || NATIVE=0'; line 42 then prints SKIP and line 68 skips the last block. tools/kaic2-native-capable.sh would separate capability from a build regression.
  - Defence: Defect upheld by reading: any native build failure sets NATIVE=0 with no capability check. The determinism script must stay; fix the probe (sentinel-based, not any-failure).

## `examples/capability-escape/cap_param_escape_list.err.expected`

- **1-1** (P284-7, T2-weak-oracle): The golden is just 'type mismatch' for a fixture that claims a capability closure cannot escape inside a list.
  - Evidence: Any unrelated type error in cap_param_escape_list.kai satisfies fixture-dir.sh (grep -qF per line, any non-zero exit). Siblings name the site, for example 'type mismatch in record field'.
  - Defence: Weak but not useless: it still fails if the escape is accepted. Installed kai prints 'type mismatch in list element' and 'found: ... / Cell', so the golden can be tightened. Keep the file.

## `examples/capability-escape/cap_param_escape_via_array.err.expected`

- **1-1** (P284-8, T2-weak-oracle): 'type mismatch in function call' does not tie the rejection to the laundered capture. The via_hof, via_send and via_spawn goldens are the same line.
  - Evidence: A wrong argument type anywhere in the fixture would satisfy it; neither the capability effect (Cell) nor the location is checked.
  - Defence: Still fails if the capture is accepted. The diagnostic includes '/ Cell' in the found type (checked for via_array and via_hof), so a second golden line would tie it to the capture. Keep and tighten.

## `examples/editions/edition_cache_invalidation/check.sh`

- **117-123** (P284-5, H1-masked-gate): A failing native build is reported as SKIP, so the only cache-entry isolation leg can disappear while the script passes.
  - Evidence: Line 118 runs 'kai build --backend=native ... >/dev/null 2>&1' as the capability probe; a native regression on a capable kaic2 takes the else branch and exits 0.
  - Defence: Defect upheld: the build is the probe and its output is discarded. The script comment says this is meant for C-only kaic2, but it cannot tell that case from a regression. Fix, do not delete.

## `examples/editions/edition_missing_field/main.kai`

- **5-16** (P284-9, T2-weak-oracle): Claims a manifest without edition falls back to the repo EDITION, but the list-pipe program behaves the same under every edition.
  - Evidence: edition_tongariki_pipe and the hanga-roa default both run list pipes; a fallback to the wrong edition still prints 15, 25, 35.
  - Defence: The fixture is needed to show a manifest without edition is accepted, but its output cannot tell which edition was chosen, and I found no other test of the fallback in tools or stage2/Makefile. Strengthen it or narrow the claim.

## `examples/effects/actor_cross_spawn_send.kai`

- **1-17** (P283-1, H2-unrun-or-rerun): The negative actor_cross_spawn_* fixtures (.kai plus .err.expected) are run by no gate. This covers send, receive, leftover, actor_body, higher_order and generic_second on these pages, and by the same pattern two_vars and user_spawner. They need wiring, not deletion.
  - Evidence: grep for 'actor_cross' and 'cross_spawn' outside the fixtures finds nothing in Makefiles, tools or CI. tools/test-effects-goldens.sh walks only *.out.expected and *.out.sorted.expected. tools/test-check-parity.sh:158 takes only negative/, sugars/, one namespace dir and m8x_8. tools/audit-test-wiring.sh checks directories only. Added in c186367b6 with no runner change, so re-allowing an Actor instance across spawn would stay green through these files.
  - Defence: Finding upheld; DO NOT delete, wire them. I searched Makefiles, gate-variants, registry, tools and CI and found no runner for actor_cross_*. tools/lib/corpus.sh skips any fixture with .err.expected and leaves it to an owner, and none exists. audit-golden-wiring passes them only through its proximity heuristic. With installed kai 0.210.2 all eight reject and match their goldens, so wiring should go green.

## `examples/effects/actor_cross_spawn_two_vars.kai`

- **1-17** (P286-1, H2-unrun-or-rerun): Negative fixture that no gate runs. Its .err.expected is never compared. Wire it up rather than delete it.
  - Evidence: tools/lib/corpus.sh skips any fixture with a sibling .err.expected; tools/test-negative.sh walks only examples/negative and namespace-collisions; rc-leak-gate.sh:286 skips it; test-effects-goldens.sh reads only .out*.expected; test-check-parity.sh names one other effects file; no Makefile target or glob matches this name.
  - Defence: Claim stands; keep the file and wire it up. 'slop' here means unguarded, not deletable. No gate names it or compares its .err.expected (searched Makefiles, tools, registries, CI). symid-pipeline-gate walks it only for site-id lines. It passes today on kai 0.210.2 check.

## `examples/effects/actor_cross_spawn_user_spawner.kai`

- **1-25** (P286-2, H2-unrun-or-rerun): Negative fixture that no gate runs. The expected 'effect not handled in spawned fiber: Actor[Job]' is never checked.
  - Evidence: Same runner trace as P286-1: skipped by corpus.sh for its .err.expected and named by no Makefile target, glob or tools script.
  - Defence: Claim stands; keep and wire up, do not delete. No runner found. kai check still prints the expected 'effect not handled in spawned fiber: Actor[Job]'.

## `examples/effects/actor_two_instance_mailbox_uncovered.kai`

- **1-23** (P286-3, H2-unrun-or-rerun): Negative fixture that no gate runs.
  - Evidence: Same runner trace as P286-1; grep for 'two_instance_' in Makefile, stage2/Makefile, tools and .github finds nothing.
  - Defence: Claim stands; keep and wire up. No runner found; the expected diagnostic is still produced by kai check.

## `examples/effects/actor_two_instance_unpinned.kai`

- **1-20** (P286-4, H2-unrun-or-rerun): Negative fixture that no gate runs. The 'ambiguous effect instance' diagnostic it pins is never checked.
  - Evidence: Same runner trace as P286-1; grep for 'two_instance_' finds no runner.
  - Defence: Claim stands; keep and wire up. 'Never checked' is slightly overstated: examples/negative/effects/ambiguous_effect_instance pins the same message for Box[_] in a row, but not this Actor-at-spawn path. Passes today.

## `examples/effects/cancel_discard_minimal.kai`

- **1-21** (P286-8, T2-weak-oracle): The header says both backends must print 42, but there is no .out.expected. Add one.
  - Evidence: Only backend parity (differential) and native-runtime-decl-gate.sh use it. Both backends printing 99 would pass parity.
  - Defence: Claim stands; add a golden, keep the file. native-runtime-decl-gate only compares runtime declaration signatures and parity only compares backends.

## `examples/effects/cancel_discard_nested.kai`

- **1-50** (P286-9, T2-weak-oracle): The exact unwind output is deterministic and claimed in the header, but there is no golden. Add one.
  - Evidence: No .out.expected and no target names it; backend parity alone cannot catch a defect shared by both backends, such as 'never reached' lines printing on each.
  - Defence: Claim stands; add a golden, keep the file. No target names it apart from a comment in backend-parity-skips; no .out.expected.

## `examples/effects/cell_in_handler_clause_spawn_rejected.kai`

- **1-21** (P286-5, H2-unrun-or-rerun): Negative fixture that no gate runs. The mutable-cell escape rejection through a handler clause inside spawn is unguarded by it.
  - Evidence: Same runner trace as P286-1; grep for 'clause_spawn' in Makefiles, tools and .github finds nothing.
  - Defence: Claim stands; keep and wire up. No runner found for this handler-clause-inside-spawn shape; kai check still rejects it as expected.

## `examples/effects/interp_recursive_walk.kai`

- **42-48** (P289-12, T2-weak-oracle): Deterministic output is printed but only the exit status is checked. Add a .out.expected.
  - Evidence: stress-fixtures redirects to /tmp and checks rc only; a wrong sum or sketch string from both backends passes.
  - Defence: No golden; stress checks exit status only, which catches the crash/UAF but not a wrong sum or string. Adding .out.expected also enables the test block under prune-differential.

## `examples/effects/issue_1542_row_kind_slot_non_effect.kai`

- **1-16** (P289-11, T2-weak-oracle): Same OR-grep: the `found: (Box[Int])` line is not required.
  - Evidence: Same recipe as P289-10; .err.expected has 2 lines.
  - Defence: Worse than claimed: installed kai 0.210.2 prints 'found:    (Box[]) -> ?t0', not '(Box[Int])', and the gate still passes on line 1 alone. A per-line check will fail until the diagnostic or the golden is fixed.

## `examples/effects/issue_1542_row_kind_slot_wrong_effect.kai`

- **1-30** (P289-10, T2-weak-oracle): The two-line .err.expected passes if either line appears. The discriminating `found: (Box[Beep])` line is not required.
  - Evidence: stage2/Makefile ~2874 runs grep -qF "$(cat file)"; a newline in the pattern means OR. Line 1 `expected: (Box[Log]) -> Unit / Log` alone satisfies it.
  - Defence: Confirmed: grep -F with a two-line pattern is an OR (ran it). No other harness requires the 'found:' line. Today the compiler does print both lines for this one. Fix the recipe.

## `examples/effects/lambda_tail_captured_closure.kai`

- **1-26** (P289-2, H2-unrun-or-rerun): Unrun negative fixture (.err.expected never compared).
  - Evidence: Same runner analysis as P289-1.
  - Defence: Unrun negative, same search as P289-1. Only coverage of this shape; diagnostic matches today. Wire it, keep the files.

## `examples/effects/lambda_tail_captured_row_kept.kai`

- **1-18** (P289-3, H2-unrun-or-rerun): Unrun negative fixture (.err.expected never compared).
  - Evidence: Same runner analysis as P289-1.
  - Defence: Unrun negative, same search as P289-1. Diagnostic 'effect not handled: Tick' matches today. Wire it.

## `examples/effects/lambda_tail_record_field_captured_row_kept.kai`

- **1-24** (P289-4, H2-unrun-or-rerun): Unrun negative fixture (.err.expected never compared).
  - Evidence: Same runner analysis as P289-1.
  - Defence: Unrun negative, same search as P289-1. Diagnostic matches today. Wire it.

## `examples/effects/lambda_tail_record_field_unhandled.kai`

- **1-25** (P289-5, H2-unrun-or-rerun): Unrun negative fixture (.err.expected never compared).
  - Evidence: Same runner analysis as P289-1.
  - Defence: Unrun negative, same search as P289-1. Diagnostic matches today. Wire it.

## `examples/effects/lambda_tail_tuple_param_unhandled.kai`

- **1-24** (P289-6, H2-unrun-or-rerun): Unrun negative fixture (.err.expected never compared).
  - Evidence: Same runner analysis as P289-1.
  - Defence: Unrun negative, same search as P289-1. Diagnostic matches today. Wire it.

## `examples/effects/lambda_tail_unhandled_effect.kai`

- **1-25** (P289-1, H2-unrun-or-rerun): Negative fixture with .err.expected that no harness asserts. Wire it into a gate.
  - Evidence: grep for lambda_tail in Makefiles, tools and .github finds nothing. test-effects-goldens walks only .out.expected; test-negative.sh covers only examples/negative and namespace-collisions; corpus walks skip fixtures with .err.expected.
  - Defence: Finding holds: wire it, do not delete. I searched Makefiles, tools (test-negative, check-parity, fixture-dir, corpus), registry and CI and found no harness that compares this .err.expected. This is the only negative for this shape. Installed kai 0.210.2 currently emits the expected lines. audit-golden-wiring's textual window probably counts it as read, so it will not flag it.

## `examples/effects/m12_8_phase4b_mixed_console_stdout.kai`

- **1-13** (P289-14, T2-weak-oracle): No golden: the stdout/stderr routing of the alias ops is never compared with an expected value.
  - Evidence: No .out.expected or target; only backend parity. Both share the typer's alias rewrite.
  - Defence: Gap holds: only this and P289-15 use Console.eprint/Io.eprint, neither has a golden, and both backends share the alias rewrite. A stdout golden would catch misrouting.

## `examples/effects/m12_8_phase4b_mixed_io_atomic.kai`

- **1-15** (P289-15, T2-weak-oracle): No golden for alias op resolution output.
  - Evidence: Only backend parity runs it; a wrong alias-to-stream mapping in the shared front end passes.
  - Defence: Gap holds: no golden covers Io alias op resolution; only parity runs it.

## `examples/effects/m7a_7_default_file.kai`

- **7-20** (P289-23, T2-weak-oracle): The write/read roundtrip uses a fixed /tmp path, so a broken write passes on a file left by an earlier run.
  - Evidence: Write failure only prints to stderr and main returns 0; test-effects-m7a_7_default_file greps the combined output for `hello from kaikai` and never removes the file.
  - Defence: Gap holds: fixed /tmp path, never removed, write failure still exits 0, and no other effects/stdlib fixture does a File.write_file roundtrip.

## `examples/effects/m7b_12_row_var_compose.kai`

- **18-21** (P289-20, T2-weak-oracle): Composition claim checked by exit status only; a dropped second `say` call passes.
  - Evidence: test-effects-m7b_12_row_var_pure_body runs the binary with > /dev/null.
  - Defence: Target runs the binary to /dev/null and no golden exists; a dropped second say passes. No other test found with this composition's output.

## `examples/effects/m7b_12_row_var_concrete_plus_var.kai`

- **11-20** (P289-21, T2-weak-oracle): The before/body/after output is never compared.
  - Evidence: Same recipe, output to /dev/null, no .out.expected.
  - Defence: Same recipe, output discarded; before/body/after order is never compared. No duplicate with a golden found.

## `examples/effects/m8_2_yield_noop.kai`

- **14-19** (P292-5, T2-weak-oracle): The header says both lines print in order, but the gate only greps each line independently. Add a .out.expected.
  - Evidence: test-effects-m8_2_yield_noop uses two separate `grep -q`; there is no golden. Reversed output would pass.
  - Defence: No golden exists and the Make recipe for this case is the only check, so the order claim is unasserted. Adding .out.expected is a valid fix.

## `examples/effects/m8_7_actor_self_send.kai`

- **14-22** (P292-6, T2-weak-oracle): The fixture claims FIFO order, but the gate greps 'hello' and 'world' independently and there is no golden.
  - Evidence: test-effects-m8_7_actor_self_send: `grep -q ^hello$ && grep -q ^world$`. A LIFO mailbox would pass.
  - Defence: No .out.expected, only the per-case Make target. Shared-runtime reordering would pass parity too.

## `examples/effects/m8_8_mailbox_drop_newest.kai`

- **7-16** (P292-7, T2-weak-oracle): The claim 'receives produce a, b' is checked without order. Add a .out.expected.
  - Evidence: The gate greps ^a$ and ^b$ and the absence of ^c$. Output b,a would pass.
  - Defence: No golden; only the dedicated Make target and backend parity see this fixture, and neither pins the a,b order.

## `examples/effects/m8_8_mailbox_drop_oldest.kai`

- **8-17** (P292-8, T2-weak-oracle): The claim 'received in order b, c' is checked without order. Add a .out.expected.
  - Evidence: The gate greps ^b$ and ^c$ and the absence of ^a$. Output c,b would pass.
  - Defence: Same as P292-7: no golden, order b,c is unasserted.

## `examples/effects/m8x_10_nursery_cancel_on_fail.kai`

- **32-41** (P292-9, T2-weak-oracle): The header promises a non-zero exit, but the gate discards the status. Assert it.
  - Evidence: Recipe: `./build/s2-$$name > ... 2> ... || true`, then only stdout and stderr greps. Exit 0 with the banner would pass.
  - Defence: The recipe ends the run with `|| true` and no .status.expected or golden exists, so goldens and mn-corpus do not walk it. The 'no survivors' stderr grep does not check the exit status.

## `examples/effects/m8x_8_brand_through_match.kai`

- **1-27** (P292-10, T2-weak-oracle): The name and header claim brand propagation through a match-arm rebind, but the program has no match expression. Only the let-alias path is exercised.
  - Evidence: The body is `let f = n.spawn(t1); let g = f; let h = n.spawn(t2); n.await(g) + n.await(h)`. No match anywhere in the file.
  - Defence: The file has no match expression, only the let alias. The fixture itself must stay (wired in the Makefile and cited in docs/structured-concurrency.md); fix the header or add a match rebind.

## `examples/effects/match_list_head_in_list.kai`

- **40-59** (P293-1, T2-weak-oracle): No .out.expected: the expected values live only in comments. Add a golden.
  - Evidence: No Make target names it and test-effects-goldens only walks fixtures with goldens. Only native-versus-C parity compares it, so a wrong lowering shared by both passes.
  - Defence: No golden. I found no Make target or script naming it, and goldens only walks fixtures that have one. Only backend parity sees it, so the expected values are unasserted.

## `examples/effects/match_list_in_variant_slot.kai`

- **32-44** (P293-2, T2-weak-oracle): No .out.expected although every probe has a documented expected value.
  - Evidence: ls shows only the .kai. No Make target or script runs it against a value.
  - Defence: No golden; only a comment in native-parity-baseline mentions it.

## `examples/effects/match_literal_list_head.kai`

- **26-36** (P293-3, T2-weak-oracle): No .out.expected although the output is deterministic and documented in comments.
  - Evidence: ls shows only the .kai. Only backend parity covers it.
  - Defence: No golden; no gate compares its output to a value.

## `examples/effects/match_lone_variant_arm_subtest.kai`

- **35-42** (P293-4, T2-weak-oracle): No .out.expected although the header says each probe must pick the second arm.
  - Evidence: ls shows only the .kai. If both backends took the first arm, parity would stay green.
  - Defence: No golden. The original bug was native-only and parity would catch that, but a shared wrong lowering passes.

## `examples/effects/mn_cross_thread_block_sender.kai`

- **31-40** (P293-5, T2-weak-oracle): The total is computable (1275) but not pinned. Add a golden.
  - Evidence: tools/run-mn-determinism.sh compares runs against its own N=1 run, so a uniformly wrong sum passes.
  - Defence: determinism gate compares against its own N=1 run and no golden exists. A hang is caught, a uniformly wrong sum is not.

## `examples/effects/mn_cross_thread_copy_stress.kai`

- **36-44** (P293-6, T2-weak-oracle): The total is computable (1000) but not pinned by a golden.
  - Evidence: No .out.expected. The determinism gate is self-referential against N=1.
  - Defence: Listed in the determinism, native and C-clang soundness and TSAN scripts, all judged against a reference run or TSAN; none pins 1000.

## `examples/effects/mn_deep_stack_migration.kai`

- **37-45** (P293-7, T2-weak-oracle): The total is computable (11520) but not pinned by a golden.
  - Evidence: No .out.expected. It is compared only against its own N=1 run in run-mn-determinism.sh and run under TSAN.
  - Defence: Only the determinism and TSAN scripts list it; 11520 is pinned nowhere.

## `examples/effects/multi_var_state_index.kai`

- **30-35** (P294-2, T2-weak-oracle): A test of aliased @var reads inside index arithmetic prints only grid[0]. Print the whole grid or a checksum.
  - Evidence: grid[0] is written first with n=1. A wrong read of another cell that stays in bounds still prints 1.
  - Defence: Only grid[0] is printed. The original out-of-bounds failure would still panic, and some misreads would leave grid[0] zero, but in-bounds wrong reads elsewhere pass. No other gate checks the grid.

## `examples/effects/net_tcp_localhost.kai`

- **40-61** (P294-3, T2-weak-oracle): check_payload compares only the length and first byte. PING and PONG share both, so the client receiving its own PING back passes. Compare the whole list.
  - Evidence: ping_bytes = [80,73,78,71], pong_bytes = [80,79,78,71], and both checks call check_payload(..., 80, 4).
  - Defence: PING and PONG share length and first byte, so an echoed PING passes. The demos copy does not change this fixture's oracle.

## `examples/effects/obligations_aliased_vs_bare.kai`

- **1-9** (P295-3, T2-weak-oracle): The header claims the obligations dump keeps State@a and State@b distinct, but no gate dumps it. Only the runtime golden is compared.
  - Evidence: grep for 'evidence-obligations' in Makefile, stage2/Makefile, tools and .github finds nothing, although stage2/compiler/driver_args.kai:43 offers --dump=evidence-obligations. The claimed analysis could fuse the two instances while the program still prints 3. The comment also carries '#820 L1' and 'lane' narration (C2).
  - Defence: The gap is real. No Makefile, tools or CI entry runs --dump=evidence-obligations on this fixture; evidence-frame-gate.sh checks only two_instances_through_call. evidence.kai calls itself analysis-only. evidence_inject consumes it for parameters, but main has lexical handles only, so the runtime golden (ran it: prints 3) does not show the dump's distinctness. The golden still guards runtime resolution, so the fixture stays. '#820 L1' and 'lane' are C2.

## `examples/effects/random_shuffle.kai`

- **8-20** (P296-4, T2-weak-oracle): No .out.expected and no Make target. The only check is the corpus parity walk, which compares backends with each other, so a shuffle that drops elements on both prints FAIL and still passes.
  - Evidence: ls shows only the .kai. grep for random_shuffle in Makefile, stage2/Makefile, the registries, tools and .github is empty. test-effects-goldens.sh walks only files with goldens. The output 'shuffle ok' is deterministic, so a golden is possible.
  - Defence: The gap is real. There is no golden or Make target (grep of Makefiles, registries, tools, .github is empty). test-backend-parity compares only exit code and output between backends, so a shared FAIL with exit 1 passes. Demos using shuffle are random and do not check preservation. The fixture stays; add a golden.

## `examples/effects/unit_name_interp.kai`

- **17-28** (P297-10, T2-weak-oracle): The expected lines are written in comments but there is no .out.expected, so the output is only compared between backends.
  - Evidence: No golden and no Make target; the goldens gate walks only files with goldens. If unit_name returned an empty string on both backends, parity would still pass.
  - Defence: The gap is real. There is no golden, and parity only compares backends. test-units only compiles (no output diff), and the m12_8 protocols fixtures appear unwired. The only output check found is the demos/free_fall golden, under demos-no-regression, which is a pass-count floor (37 of 39 demos) and so not a hard per-demo gate. The fixture stays; add a golden.

## `examples/fiber-escape/fiber_in_record_wide_ok.kai`

- **1-512** (P299-3, T2-weak-oracle): A 512-line generated type ladder added for a typer performance fix has no header saying so and no time bound, so a moderate slowdown of the crossing check still passes.
  - Evidence: Added by 95050ceb8 'perf(typer): answer the Cont and Seq crossing checks from the per-program carrier table'. The test-dir-% recipe (stage2/Makefile:11282-11285) and tools/fixture-dir.sh apply no timeout. The golden is one output line.
  - Defence: The finding holds: no header, and tools/fixture-dir.sh has no timeout, bound or budget, so only a hang caught by CI would show a slowdown. The fixture itself stays (positive acceptance of a wide carrier table); nothing is deleted.

## `examples/fiber-stack/nesting_depth_boundary.kai`

- **37-48** (P300-2, T2-weak-oracle): The TOML round-trip result (encode(w) == text, or 'none') is folded into a length/hash digest, so the golden cannot show for review whether the round trip succeeded.
  - Evidence: tm() returns "#{text}|#{bool}" and digest() prints only string_length/string_hash. A golden recorded with false or none would look the same as a correct one.
  - Defence: The finding holds and matters. Ran a scratch copy: the round trip is true only at depth 1 and is 'none' at depths 11, 12, 13, 26 and 40, and the digest hides this. The decoder rejects an inline table holding an array, which encode emits. The golden still catches changes, but it never exercises a successful deep decode. The fixture stays.

## `examples/fmt/and_or_parens.input.kai`

- **4-8** (P300-7, T2-weak-oracle): Adding clarifying parentheses to mixed and/or, and dropping redundant ones, is no longer exercised.
  - Evidence: e4b705070 changed `a and b or c` to `(a and b) or c` and `(a and b) and c` to `a and b and c` in the input.
  - Defence: The diff confirms both the added and the redundant parentheses were applied to the input. Fixture stays.

## `examples/fmt/blank_lines_block.input.kai`

- **1-16** (P300-3, T1-cant-fail): The header promises that blank runs collapse and that opening and closing blanks are removed, but the input no longer has either.
  - Evidence: git show e4b705070 removed all five offending blank lines from the input. Input now equals expected, so a writer that preserved blank lines would pass. Restoring needs an entry in tests/fmt_tree_exempt.txt.
  - Defence: Collapsing runs and dropping opening or closing blanks is no longer exercised. The T1 label overstates it: a writer that drops the remaining single blanks still fails the pair. Restore the input; do not delete.

## `examples/fmt/effect_decl.input.kai`

- **14-14** (P300-16, T2-weak-oracle): Collapsing an empty effect body is no longer tested.
  - Evidence: e4b705070 replaced the two-line `effect Group {\n}` with `effect Group {}` in the input.
  - Defence: The two-line empty effect became effect Group {} in the input. Fixture stays.

## `examples/fmt/fn_simple.input.kai`

- **1-5** (P300-8, T2-weak-oracle): The basic normalisation fixture now feeds already-canonical code.
  - Evidence: e4b705070 replaced `fn add(a:Int,b:Int):Int=a+b` and four-space indentation with the formatted text.
  - Defence: The input is now canonical. package-check-dirty in fmt_fixtures.sh only partly covers spacing normalisation and not this shape. Restore the input.

## `examples/fmt/fn_type_row_parens.input.kai`

- **9-46** (P300-9, T2-weak-oracle): Removal of redundant parentheses around function types and spacing of rows are no longer tested.
  - Evidence: e4b705070 changed `((Int) -> Int)` to `(Int) -> Int` and `(Int)->((Int)->Int)/Log` to the spaced form in the input.
  - Defence: The diff shows the redundant function-type parentheses and tight rows removed from the input. Fixture stays.

## `examples/fmt/if_inline.input.kai`

- **27-40** (P300-10, T2-weak-oracle): The hand-broken `if` shapes that the writer had to reshape are now given in the output layout.
  - Evidence: e4b705070 rewrote abs_else_below and abs_logged in the input (10 insertions, 4 deletions).
  - Defence: abs_else_below and abs_logged are given in the output layout, confirmed in the diff. Fixture stays.

## `examples/fmt/if_inline_overflow.input.kai`

- **1-19** (P300-4, T2-weak-oracle): The overflow-breaking behaviour is no longer triggered: all three functions arrive already broken.
  - Evidence: e4b705070 replaced the three one-line inputs with their formatted form. An `if` the author broke is preserved regardless of width. Needs a fmt_tree exemption to restore.
  - Defence: The diff of e4b705070 shows all three inputs now arrive broken. The pair still pins the layout as stable, so restore the input rather than delete.

## `examples/fmt/kinds_qualified.input.kai`

- **7-9** (P300-15, T2-weak-oracle): Spacing normalisation around qualified kinds is no longer tested.
  - Evidence: e4b705070 replaced `hold( x : Real<Currency.USD> )` with the canonical spelling in the input.
  - Defence: Spacing around qualified kinds was canonicalised in the input. Fixture stays.

## `examples/fmt/lambda_pipe_body.input.kai`

- **5-7** (P300-11, T2-weak-oracle): The `(x) => ...` input spelling whose pipe body had to be re-parenthesised is gone.
  - Evidence: e4b705070 changed `xs | (x) => ([x] | (y) => one(y))` to `xs | (x => ([x] | (y => one(y))))` in the input.
  - Defence: The input now carries the re-parenthesised form. Fixture stays.

## `examples/fmt/lambdas.input.kai`

- **1-10** (P300-12, T2-weak-oracle): The single-parameter `(x) =>` normalisation is no longer exercised.
  - Evidence: e4b705070 changed `(x) => x + n` to `x => x + n` in the input.
  - Defence: (x) => x + n became x => x + n in the input; the other fmt inputs are canonical too. Fixture stays.

## `examples/fmt/lazy_seq.input.kai`

- **3-15** (P300-13, T2-weak-oracle): The irregular spacing of lazy lists and ranges that the fixture fed the writer was normalised in the input.
  - Evidence: e4b705070 changed `lazy [ 0 .. ]` and `lazy [1,3 .. 9]` and five other lines to canonical text.
  - Defence: Irregular lazy-list and range spacing was normalised in the input, confirmed in the diff. Fixture stays.

## `examples/fmt/neg_bigint_literal.input.kai`

- **6-7** (P300-6, T2-weak-oracle): The parenthesised form the header is about is gone, leaving two identical lines.
  - Evidence: e4b705070 rewrote `bigint.to_string(-(128n))` to `-128n`. Removing the redundant parentheses is no longer tested by this pair.
  - Defence: -(128n) became -128n. It still checks that no parentheses are added, but not that redundant ones are removed. Restore the input.

## `examples/fmt/nested_arm_match.input.kai`

- **1-52** (P300-14, T2-weak-oracle): The one-line deeply nested match that had to be laid out is now supplied already laid out.
  - Evidence: e4b705070 expanded the single line (49 insertions, 1 deletion). The inline deep-match-255 check in tests/fmt_fixtures.sh covers termination and idempotency, not the layout.
  - Defence: The one-line match is supplied laid out. deep-match-255 checks only termination and idempotency. Fixture stays.

## `examples/fmt/op_signature.input.kai`

- **1-52** (P300-5, T2-weak-oracle): The header claims signatures, aliases and return types break on width, but the input is already broken.
  - Evidence: e4b705070 replaced the long one-line signatures with the broken layout. A writer that never broke on width would pass this pair. Needs a fmt_tree exemption to restore.
  - Defence: The long signatures, aliases and return types are pre-broken in the input, confirmed in the diff. The width corpus inputs are also identical to their goldens. Fixture stays.

## `examples/holes_panic/run.sh`

- **17-17** (P301-16, T2-weak-oracle): The exit status of the panicking binary is discarded with `|| true` and never asserted. A panic that prints the right text but exits 0 passes. Require a non-zero status.
  - Evidence: Lines 17-19: `... 2>file || true` followed only by a diff of stderr.
  - Defence: Line 17 discards the status and only stderr is diffed. test-holes also never requires a non-zero status, and todo! does not execute there. The line stays in some form (set -e would abort), but it should capture and assert the status.

## `examples/intervals/alpha_equiv.kai`

- **1-13** (P301-1, T1-cant-fail): The fixture claims that alpha-equivalent refinements discharge the contract. It has no call sites, and its golden is empty. Strengthen it by adding callers, then regenerate the golden.
  - Evidence: test-call-elision diffs --dump-call-elision against alpha_equiv.out.expected, which is 0 bytes. analyze_program_calls (stage2/compiler/call_site_check.kai) reports only calls to contracted callees, and alpha_match, alpha_gt and alpha_ge bodies are just a parameter. Breaking entailment or canonicalisation leaves the output empty; only a compile error turns it red. No other target names the file.
  - Defence: Defect is real; the file stays and needs callers. The golden is empty, the fixture has no calls, and analyze_program_calls only reports calls found in DFn bodies. A grep of stage2/tests and examples/intervals found no direct test of pred_canon or alpha matching.

## `examples/intervals/operator_flip.kai`

- **1-12** (P301-2, T1-cant-fail): Claims that the flipped comparators (0 < x, 0 <= x, 0 == x) all fold away after canonicalisation. No function is ever called, so nothing about pred_canon is observed. Add call sites.
  - Evidence: operator_flip.out.expected is empty and test-call-elision is the only runner. --dump-call-elision prints one line per call site and there is none.
  - Defence: Same as P301-1. No call sites, empty golden, and test-call-elision is the only runner found, so canonicalisation is not observed. Strengthen the file; do not delete it.

## `examples/literals/real_long_literal.kai`

- **1-7** (P304-19, T2-weak-oracle): The header claims rounding to the nearest Real, but the check is only a wide interval. real_bits would pin the exact value.
  - Evidence: print(x > 1.2e63 and x < 1.3e63) passes for any badly rounded value in that range. real_exact.kai already uses real_bits for this.
  - Defence: The wide interval does not check nearest rounding. real_exact.kai uses other literals, so it does not cover this one. Strengthen with real_bits, do not delete.

## `examples/lsp/diagnostics_push.lsp.py`

- **57-61** (P304-21, T2-weak-oracle): The claim is that a type mismatch is published, but neither the message nor the range is checked.
  - Evidence: Asserts only len>=1, severity 1 and source 'kaikai'. A parse error or an unrelated compiler error on the bad source would pass.
  - Defence: Only count, severity and source are asserted, so any compiler error on the bad source passes. No other LSP driver checks the message or range. This is a test to tighten, not remove.

## `examples/lsp/hover_basic.lsp.py`

- **62-71** (P304-22, T2-weak-oracle): The docstring says hover matches the inferred types, but only substrings are checked.
  - Evidence: 'Int' in val1, and 'Int' and '->' in val2. A hover of (String) -> Int for add would pass.
  - Defence: Substring checks would accept a wrong signature containing Int and ->. Tighten only; the driver itself is needed.

## `examples/lsp/signature_help.lsp.py`

- **56-61** (P304-23, T2-weak-oracle): The signature label is checked only for the substrings add and Int, although it is deterministic.
  - Evidence: A label with the wrong parameters or return type containing Int would pass.
  - Defence: Label checked only for the substrings add and Int. Tighten only.

## `examples/modules-qualified/cspec_homonym_named_fns/main.kai`

- **1-13** (P304-1, H2-unrun-or-rerun): The fixture and its main.out.expected are never compiled or run by any gate. The fix is to add it to QUALIFIED_DIRS.
  - Evidence: stage2/Makefile QUALIFIED_DIRS and QUALIFIED_NEG_DIRS omit cspec_homonym_named_fns. modules-qualified has no FIXTURES manifest and is not in tools/lib/corpus.sh dirs. grep for cspec_homonym outside its directory and docs finds nothing. Only fmt-style tree walks would read it.
  - Defence: Confirmed unrun: no hit for cspec_homonym in the tree outside its own directory, and it is absent from QUALIFIED_DIRS. Do not delete it: it pins that specs keyed by id stay distinct (git 0c56519f4). It passes today with installed kai 0.210.2 (211 22), so wire it into QUALIFIED_DIRS.

## `examples/modules/pipe_user_collection/main.kai`

- **1-10** (P307-11, H2-unrun-or-rerun): The only fixture here that uses `|?` and `|!` on a user-module collection, and no gate compares its golden. Wire it in rather than delete it.
  - Evidence: grep -rw pipe_user_collection over Makefiles, tools, tests and .github finds nothing. Only the nightly prune differential builds it, without reading main.out.expected.
  - Defence: Claim holds; file stays and should be wired in. No gate compares its golden, and it is the only fixture found that runs |? and |! on a user-module head. Ran it with installed kai 0.210.2: output matches the golden.

## `examples/modules/pub_enforced_constructor/main.kai`

- **1-1** (P1-6, H2-unrun-or-rerun): The module fixtures pub_enforced_constructor, pub_enforced_negative_import, pub_enforced_negative_prelude, pub_enforced_positive, pub_type_pub_ctors and pipe_user_collection are named by no runner. The three negative ones never run, and the other three goldens are never compared.
  - Evidence: grep over Makefile, stage2/Makefile, tools, scripts, .github and examples/modules/FIXTURES finds none of them (only docs). The explicit lists in the stage2 module targets omit them, and FIXTURES has `only: runtime_binder_names runtime_helper_names`. audit-test-wiring checks only examples/ level-1 directories.
  - Defence: Finding holds: no runner or FIXTURES entry names these six, since FIXTURES has 'only:' for two other files. Wire five: with the installed kai the three positives match their goldens, and pub_enforced_constructor and negative_import print the expected needle. pub_enforced_negative_prelude was designed for --prelude, which driver_args.kai no longer accepts, so it cannot run as designed.

## `examples/multi-module/bound_imported_fn_impl_other_module/main.kai`

- **1-6** (P307-12, H2-unrun-or-rerun): Positive bound-satisfaction fixture missing from the hand-written test-multi-module case list and from every other target.
  - Evidence: The root Makefile test-multi-module loop lists bound_impl_other_module and orphan_protocol_arg_local but not this dir. grep finds the name in no runner.
  - Defence: Claim holds; file stays. It is absent from the test-multi-module list and every other runner. Makefile:1261 and 1266 name different fixtures. Ran it: matches the golden.

## `examples/multi-module/builtin-named-module/main.kai`

- **1-12** (P307-13, H2-unrun-or-rerun): Fixture for module fns named after builtins that no target runs.
  - Evidence: grep -rn builtin-named outside examples/ finds nothing in Makefiles, tools, tests or .github.
  - Defence: Claim holds; file stays. No target names builtin-named-module (only the nightly prune walk builds it, golden unread). Ran it: matches the golden.

## `examples/multi-module/home-tu-partition/main.kai`

- **1-8** (P307-15, T2-weak-oracle): The header says one program covers every decl-to-TU case, but test-home-tu-partition asserts only the three root symbols. The imported pub fn and cross-module spec placements are never checked.
  - Evidence: stage2/Makefile test-home-tu-partition has only the assert_tu calls 'root pub fn', 'root private fn' and 'fn main'. Commit efcfb2aab had assert_tu 'imported pub fn' and 'cross-module spec', which are gone. Homing widget.label in the root TU would still pass.
  - Defence: Claim holds; file stays. The recipe asserts only three root symbols. In a 0.210.2 c-modular emit, widget.label and widget.wrap are inlined and no lib_widget TU appears, so restoring the old assertions would need non-inlinable bodies. git log -S shows 'imported pub fn' changed in b904d4687 (KIR C backend), not only efcfb2aab.

## `examples/multi-module/pipe_custom_type/main.kai`

- **9-14** (P307-38, T2-weak-oracle): The headers say the head type takes part in `|`, `||` and `|?`, but main never uses `|?`, so `filter` is never exercised. pipe_two_types_same_pkg likewise never calls either `filter`.
  - Evidence: main uses only `|` and `||`. mybox.kai says 'participates in `|`, `||`, `|?`'. A broken head-owner `|?` dispatch would pass; the one fixture using `|?`, modules/pipe_user_collection, is unrun.
  - Defence: Claim holds; file stays. main uses only | and ||, and filter in mybox returns the box in both branches. pipe_two_types_same_pkg calls neither filter. The only user-head |? fixture found is the unrun pipe_user_collection.

## `examples/mutate/operators.kai`

- **1-28** (P307-14, H2-unrun-or-rerun): The mutation-operator catalogue fixture and operators.sites.expected have no runner, although examples/mutate/README.md says the golden is the catalogue it must produce.
  - Evidence: grep -rE 'operators\.(kai|sites)|mutate/operators' outside examples/mutate finds nothing. stage2/Makefile has MUTATE_*_FIXTURE only for negate_shapes, return_shapes, site_data and receiver_shapes; tools/test-kai-cli.sh uses only no_sites.
  - Defence: Claim holds; file stays and should be wired in. No Makefile or script runs operators.kai, while the README calls the golden the required catalogue. Installed kaic2 --mutate-list currently matches it, so wiring it in is cheap.

## `examples/namespace-collisions/adv_orphan_impl_two_modules/main.err.expected`

- **1-1** (P307-43, T2-weak-oracle): The expected substring is just `orphan`, which also appears in the fixture's own directory name, so any diagnostic that prints the path satisfies it.
  - Evidence: tools/nscol-run.sh compiles $CORPUS/adv_orphan_impl_two_modules/... and needle_in does grep -qF of line 1 over stderr. An unrelated parse or type error located in this dir would pass. i1.kai also contains the string "orphan" in the offending source.
  - Defence: Claim holds; file stays and the needle should be tightened (for example 'orphan rule'). Ran kai build: the diagnostic prints the full path, which contains 'orphan', and needle_in does a plain grep -qF over stderr.

## `examples/namespace-collisions/diag_no_raw_c_handled/main.kai`

- **1-15** (P310-41, T2-weak-oracle): Apart from 'effect not handled', the needle meant to name the unhandled effect's home is the two letters 'ra'.
  - Evidence: DIAG.expected is `effect not handled` and `ra`. 'ra' matches inside many words and paths, so reporting the wrong home rb.Log would likely still pass. Pin the full effect name as printed.
  - Defence: Ran it: stderr always also carries the warning 'multiple modules: ra, rb' and 'ra.Log, rb.Log', so the needle 'ra' cannot tell the homes apart. Pin 'effect not handled: ra.Log'. DIAG.forbidden still does the raw-C check, so the fixture stays.

## `examples/namespace-collisions/dot_module_named_like_effect/main.kai`

- **1-7** (P310-1, T1-cant-fail): The fixture is named for a module spelled like an effect, but the effect is `Emit2` while the module is `Emit`, so the two names never collide.
  - Evidence: main.kai does `import Emit` and `effect Emit2 {...}`, and Emit2 is never used. It was born this way (6ded75c3a). Matrix row 'effect/vs-module/dot' counts it, on axes c,native. Breaking module-versus-effect disambiguation cannot turn it red. Rename the effect to Emit.
  - Defence: Claim holds. `Emit` is not visible without importing stdlib stream (checked with kai check), so module Emit collides with no effect; the local effect is Emit2 and unused. Renaming it to Emit still builds and prints module-fn on the C backend (and native). The sibling dot_module_named_like_own_effect covers the real collision. This is a fix, not a deletion.

## `examples/namespace-collisions/neg_alias_same_basename_not_opened/main.kai`

- **1-7** (P310-40, T2-weak-oracle): The only needle is the word 'hidden', not the expected unbound-name diagnostic.
  - Evidence: main.err.expected is `hidden`, matched with grep -F against all stderr. A failure on `who()` whose source context shows line 6, or any message mentioning the name, would pass.
  - Defence: Weak oracle confirmed: the diagnostic echoes `hidden()` in the source context, so any error on that line matches. The real message is '`hidden` is not imported in this file', which can be pinned. The fixture itself stays.

## `examples/namespace-collisions/neg_ctor_wrong_arity/main.err.expected`

- **1-1** (P313-2, T2-weak-oracle): The needle is the single word `arguments`; it does not pin the arity diagnostic or the constructor `ta.Trip`.
  - Evidence: needle_in only checks that line 1 is a substring of stderr. Any other diagnostic containing 'arguments', or a wrong callee name, passes. The sibling neg_ctor_wrong_arity_homonym pins ``wrong number of arguments to `wa.Trip` ``.
  - Defence: The needle 'arguments' is loose and I found no reason for it. Correction to the claim: the installed kai prints 'wrong number of arguments to `Trip`' (not `ta.Trip`) for this single-home case, so pin that exact string. Requiring `ta.Trip` would break the test.

## `examples/namespace-collisions/neg_import_cycle/main.err.expected`

- **1-1** (P313-1, T2-weak-oracle): The needle is the bare word `cycle`, which also occurs in the fixture's directory name. Tighten it to `import cycle detected`.
  - Evidence: tools/nscol-run.sh compiles "$CORPUS/$1/main.kai" by absolute path (.../neg_import_cycle/main.kai), and needle_in does grep -qF over the whole stderr. Any diagnostic that prints the path, such as a parse or unrelated type error, passes. The real message is `import cycle detected: ...` (stage2/compiler/driver_imports.kai:132). Fixture: neg_import_cycle/main.kai, cya.kai, cyb.kai.
  - Defence: Tighten, do not delete. I searched nscol-run.sh and namespace_matrix_status.sh: both grep line 1 as a substring of stderr. An installed kai run prints 'import cycle detected: ...' with full paths that contain 'neg_import_cycle', so the bare word 'cycle' also matches any diagnostic that prints the path. I found no reason for the loose needle.

## `examples/namespace-collisions/neg_scope_sibling_fn/DIAG.expected`

- **1-2** (X-unwired-fixtures-2-8, H2-unrun-or-rerun): DIAG.expected is not checked by any CI axis, so its second needle (a.kai) is never enforced. Add the diag axis to the matrix row, or move the needle.
  - Evidence: The tests/namespace_matrix.tsv row has axes neg,neg-native,neg-modular. Those read only line 1 of main.err.expected (nscol-run.sh needle_in). DIAG.expected is read only by the diag axis and by the manual report namespace_matrix_status.sh.
  - Defence: Coverage gap upheld: keep it and add the diag axis or move the needle. The row has axes neg,neg-native,neg-modular, which read only line 1 of main.err.expected. Only the non-gating namespace_matrix_status.sh reads DIAG.expected here, so the a.kai needle is unenforced in CI.

## `examples/native/const_capture_equality.kai`

- **1-4** (P316-9, T2-weak-oracle): The header claims balanced refcounts and direct == captured. The runner compares only C against native stdout and exit code, with no RC trace and no golden. An RC leak, or both backends printing `int_ne`, would pass.
  - Evidence: tools/test-native-parity.sh compares `nout`/`nrc` with `cout`/`crc`; the file is not in the FIXTURES `only:` list and has no .out.expected. Add a golden.
  - Defence: Oracle gap confirmed: not in the examples/native/FIXTURES `only:` list, no golden, and not in the RC-leak (perceus, effects) or shared corpus directories. Only test-native-parity compares it, C against native. Fixture stays; add a golden.

## `examples/native/effect_alias.kai`

- **1-10** (P316-10, T2-weak-oracle): Claims the alias perform resolves by handler id rather than innermost effect name, but only one `Io` handler is installed, so name lookup gives the same result. The comment also names `log.print`/`Io.print` while the op is `emit`, and carries plan labels.
  - Evidence: Lines 16-22: a single `handle ... with Io as log`. Nest a second `Io` handler to make the claim observable.
  - Defence: A single Io handler is installed, so by-id and by-name lookup agree. Comment names `print` while the op is `emit`. Strengthen and reword; the fixture stays.

## `examples/negative/derive/derive_binserialize_sum_payload.err.expected`

- **1-1** (P317-21, T2-weak-oracle): The fixture requires the diagnostic to name the offending variant/type pair, but the golden stops at the type name `Tagged`.
  - Evidence: Golden: "cannot `#[derive(BinSerialize)]` for `Tagged`"; header lines 3-4 of the .kai.
  - Defence: Run with kai 0.210.2: the real message names variant `T payload #0` of type `Color`, and the golden pins neither. Strengthen the golden.

## `examples/negative/diagnostic_quality/caret_arith_operator.diag.expected`

- **1-5** (P317-24, T2-weak-oracle): Claims the caret lands on the right operand, but no column or caret line is pinned. A caret on the operator or left operand passes.
  - Evidence: Golden has `caret_arith_operator.kai:7` and the source line only; .kai lines 2-3 state the column claim and carry an issue number.
  - Defence: Stronger than claimed: run with kai, the caret is at 7:13, which is the `+`, while the header says it must be on the right operand. The golden pins only ':7', so the fixture passes with its contract violated. Fix the claim or the diagnostic. Keep line 7 stable.

## `examples/negative/diagnostic_quality/m7a_8_diag_effect_not_handled.diag.expected`

- **1-4** (P317-25, T2-weak-oracle): Claims the error points at the op call site rather than the function declaration, but no file:line:col is pinned.
  - Evidence: Golden holds only error, note and help text; .kai lines 1-5 (which also carry the `m7a #8` label).
  - Defence: Golden has no file:line:col although the header claims call-site anchoring (actual output is 13:14). Strengthen it.

## `examples/negative/effects_phase2/row_op_call_undeclared.err.expected`

- **2-9** (P319-1, T2-weak-oracle): The 9-line golden (location, caret, note) is never compared past line 1. Rename to .diag.expected or cut it to one line.
  - Evidence: tools/test-negative.sh uses needle=$(head -1 "$exp") for *.err.expected. Only *.diag.expected checks every line. A wrong location or a missing 'declared row' note still passes.
  - Defence: Confirmed: test-negative.sh reads only head -1 for .err.expected, check-parity never reads golden text, and no FIXTURES manifest covers the directory. The fix is to compare the lines, not delete them. A bare rename to .diag.expected would fail, because kaic2 is given an absolute path and the '--> examples/...' line would not be a substring.

## `examples/negative/parser_syntax/handle_bad_no_with.err.expected`

- **2-5** (P319-2, T2-weak-oracle): The path and caret lines of the golden are dead. Only the headline is checked.
  - Evidence: head -1 in tools/test-negative.sh. The fixture header promises the diagnostic 'at the next significant token', which is unchecked.
  - Defence: Path and caret lines are never compared. Installed kai still prints them at 6:16. A rename to .diag.expected needs the relative path line adjusted.

## `examples/negative/parser_syntax/parse_effect_bad_no_ret.err.expected`

- **2-5** (P319-3, T2-weak-oracle): The location and caret lines are never compared.
  - Evidence: head -1 in tools/test-negative.sh. The fixture header says the error lands at the closing brace, which is unchecked.
  - Defence: Only line 1 is compared; no other reader of this golden was found. Same path caveat on rename.

## `examples/negative/parser_syntax/region_called_as_fn.err.expected`

- **2-2** (P319-8, T2-weak-oracle): The help line `write region { ... }` is never compared.
  - Evidence: head -1 in tools/test-negative.sh. Dropping the help still passes.
  - Defence: Help line never compared, and no other test of 'block form, not a function' was found in examples, tools, stage2/Makefile or docs/info.

## `examples/negative/pipes/pipe_each_stage_not_unit.err.expected`

- **2-2** (P319-6, T2-weak-oracle): The line:column on line 2 is never compared.
  - Evidence: head -1 in tools/test-negative.sh. An error reported at the wrong position passes.
  - Defence: Line:column never compared. The current output is 7:13, so asserting it would pass.

## `examples/negative/pipes/pipe_each_then_pipe.err.expected`

- **2-2** (P319-7, T2-weak-oracle): The line:column on line 2 is never compared.
  - Evidence: head -1 in tools/test-negative.sh.
  - Defence: Line:column never compared. The current output is 4:32.

## `examples/negative/protocols/bound_forwarded.err.expected`

- **2-3** (P319-4, T2-weak-oracle): Only the `least` bound error is checked. The `pick` error, which is the forwarding case the fixture exists for, is ignored.
  - Evidence: Line 2 names `pick`. The runner greps head -1 only, so losing bound checking at the forwarding caller still passes.
  - Defence: Weak oracle is real. kai check emits all three errors today, but only the `least` one is asserted. Keep line 2 and make it checked (.diag.expected); do not delete it, it is the forwarding case.

## `examples/negative/protocols/bound_user_protocol.err.expected`

- **2-2** (P319-5, T2-weak-oracle): The second golden line is never compared.
  - Evidence: head -1 in tools/test-negative.sh.
  - Defence: Second line never compared (head -1). The compiler does emit it, so it can be asserted.

## `examples/negative/spawn_capture/capture_nested_spawn.kai`

- **1-4** (P322-4, T2-weak-oracle): The header promises the capture is reported once, from the inner spawn, not once per enclosing spawn. The check only tests that the message is present, and pins no position.
  - Evidence: capture_nested_spawn.err.expected is the single line "a spawned fiber cannot capture `Ref[Int]`" with no .forbidden or .diag. A double report or a report at the outer spawn passes test-negative.sh.
  - Defence: Finding stands: the only golden is a one-line substring with no .forbidden or .diag. Run today: 'cannot capture' appears exactly once, at the inner spawn (16:40), but neither count nor position is pinned.

## `examples/negative/subsumption/fn_value_cannot_lose_effects.kai`

- **1-3** (P322-5, T2-weak-oracle): The claim is that Stderr cannot be dropped from the row, but the golden is the generic `type mismatch in function call`.
  - Evidence: fn_value_cannot_lose_effects.err.expected has only that line. A wrong argument-type error, or rejection for another reason, passes. effectful_to_pure_rejected uses a .diag.expected that pins the argument.
  - Defence: Finding stands: the needle is only the generic mismatch line. Run today shows the Stderr row in argument 2, which a .diag.expected could pin.

## `examples/negative/unions/unresolved_arm_no_cascade.err.expected`

- **1-2** (P322-2, T2-weak-oracle): The second golden line, `non-exhaustive match on Shade: missing Mid`, is never checked. It is the half proving the unrelated match is still reported. Rename to .diag.expected.
  - Evidence: tools/test-negative.sh uses `needle=$(head -1 "$exp")` for .err.expected. Only .diag.expected checks every line. A compiler that suppressed all exhaustiveness errors after the unresolved arm would pass.
  - Defence: Finding stands: test-negative.sh reads only head -1 of .err.expected, and .forbidden only bans 'missing Red'. Installed kai emits the 'missing Mid' line today, so renaming to .diag.expected should pass and check it.

## `examples/numeric/FIXTURES`

- **3-3** (P322-1, H2-unrun-or-rerun): `only: real_int_conv_raw real_print_shortest` leaves fixtures that no Make list names either. No gate checks decimal_literal_forms, pattern_int_min, decimal_exponent_{overflow,range}.err or pattern_{int,neg_int,range_hi,hex}_overflow.err against their goldens. Wire them in; .err.kai names need a rename or a Makefile loop because fixture-dir.sh looks for <name>.err.expected.
  - Evidence: A grep of the whole tree for these names finds only tests/fmt_tree_exempt.txt. The stage2/Makefile numeric loops list other names. corpus.sh defaults omit examples/numeric and skips *.err.kai. Only the nightly prune-differential corpus reaches the two positives, and it compares pruned with whole-core, not with .out.expected.
  - Defence: Finding stands: wire these, do not delete them. The stage2/Makefile numeric loops use explicit name lists that omit these fixtures, corpus defaults omit examples/numeric, and audit-golden-wiring.py treats any golden beside a .kai in a FIXTURES dir as read, ignoring `only:`. fixture-dir.sh would look for X.err.err.expected.

## `examples/packages/add_failure/check.sh`

- **31-36** (P323-13, T2-weak-oracle): The clone-failure arm accepts any nonzero exit and checks no diagnostic.
  - Evidence: A `kai add` that crashed, or rejected its arguments before trying to clone, would leave kai.toml unchanged and print OK.
  - Defence: Finding stands: only a nonzero status is checked. fetch_failure asserts a diagnostic for `kai fetch`, not for `kai add`. Real kai prints 'add aborted, manifest unchanged', which could be asserted.

## `examples/packages/default_bench_check/check.sh`

- **1-29** (P323-14, H2-unrun-or-rerun): No harness runs this check script or its three test files. Add it to tools/test-packages.sh.
  - Evidence: tools/test-packages.sh lists fixtures by hand and omits default_bench_check. A grep of Makefile, stage2/Makefile, tools, .github and the registries finds no reference. The package has no main.kai, so the parity corpus skips it.
  - Defence: Finding stands: wire it, do not delete. A recursive search of tools, Makefiles and workflows finds no runner; the package has no main.kai, so corpus walks skip it.

- **1-15** (P529-16, H2-unrun-or-rerun): This driver check is run by nothing: the hand-kept list in tools/test-packages.sh omits it. Wire it in.
  - Evidence: A tree-wide grep for 'default_bench_check' outside its own directory returns nothing, and the dir has no main.kai for the parity walk. The audit meant to catch this is vacuous (see P529-B3).
  - Defence: git grep for the name outside its directory finds nothing, there is no main.kai for the corpus walk, and no check.sh glob runs it. Wire it in; delete nothing.

- **1-29** (X-unwired-fixtures-2-1, H2-unrun-or-rerun): No gate runs this fixture's check.sh or its tests/ files. Fix by adding run_check_script to tools/test-packages.sh.
  - Evidence: No Makefile, tools/, tests/, workflow or registry file mentions default_bench_check. test-packages.sh lists fixtures by hand. tools/lib/corpus.sh picks only main.kai below depth 1, and this fixture has none.
  - Defence: Coverage gap upheld: wire it, do not delete. A whole-tree grep finds no reference outside the fixture, test-packages.sh lists fixtures by hand, and there is no main.kai for the corpus walk.

## `examples/packages/default_inherit_cycle/check.sh`

- **1-24** (P323-15, H2-unrun-or-rerun): No harness runs this check script, so the inheritance-across-a-cycle test never executes.
  - Evidence: Same grep: there is no reference to default_inherit anywhere in the runners, and it is absent from tools/test-packages.sh.
  - Defence: Finding stands: wire it. No runner names default_inherit_cycle, and there is no glob over examples/packages/*/check.sh.

- **1-20** (P529-17, H2-unrun-or-rerun): Driver check run by no harness (omitted from tools/test-packages.sh).
  - Evidence: No reference to 'default_inherit_cycle' outside its own directory anywhere in the tree.
  - Defence: Unrun: not in the test-packages.sh list, no other reference, no main.kai for the parity walk. It guards effect-default inheritance, so keep and wire it in.

- **1-24** (X-unwired-fixtures-2-2, H2-unrun-or-rerun): No gate runs this fixture's check.sh or tests/inherit_test.kai. Wire it into tools/test-packages.sh.
  - Evidence: A repo-wide grep for default_inherit finds only the fixture's own files. There is no run_check_script line and no main.kai for the corpus walk.
  - Defence: Coverage gap upheld: wire it, do not delete. No Makefile, tools/, workflow or registry names default_inherit_cycle, and there is no main.kai for the corpus walk. I did not run the script itself.

## `examples/packages/default_inherit_lib/check.sh`

- **1-24** (P323-16, H2-unrun-or-rerun): No harness runs this check script either.
  - Evidence: Same grep; absent from tools/test-packages.sh.
  - Defence: Finding stands: wire it. Same search, no runner.

- **1-20** (P529-18, H2-unrun-or-rerun): Driver check run by no harness (omitted from tools/test-packages.sh).
  - Evidence: No reference to 'default_inherit_lib' outside its own directory anywhere in the tree.
  - Defence: Unrun for the same reasons as default_inherit_cycle. Keep and wire it in.

- **1-24** (X-unwired-fixtures-2-3, H2-unrun-or-rerun): No gate runs this fixture. The script is also mode 100644, so run_check_script would skip it even if listed. Wire it in and chmod +x.
  - Evidence: No harness mentions default_inherit_lib. git ls-files -s shows 100644, the only non-executable check.sh under examples/packages. run_check_script does `[ -x "$abs" ] || skip`.
  - Defence: Coverage gap upheld: wire it, do not delete. No harness names it. git ls-files -s shows check.sh as 100644, and run_check_script skips on `[ -x ]`, so it also needs chmod +x.

## `examples/packages/edition_ahead/check.sh`

- **32-35** (P323-18, T2-weak-oracle): `warns` pipes the build into `grep -c ... || true`, discarding the build status. Gate 2 (older editions stay silent) passes when the build fails outright.
  - Evidence: Lines 59-65 only require a count of 0. A compiler that rejected `tongariki` with an error would produce 0 matching warnings and print OK.
  - Defence: Finding stands: `| grep -c || true` drops the build status, and line 49 only verifies the orongo build. Mitigation: test-editions builds tongariki fixtures and other builds cover hanga-roa, so the practical exposure is small.

## `examples/packages/shadowed_core_names/check.sh`

- **24-25** (P325-3, H1-masked-gate): 'builds and lints clean' only counts the word 'warning' in lint output; the exit status of `kai lint` is discarded by the pipe and `|| true`.
  - Evidence: warns="$(... "$KAI" lint "$m.kai" 2>&1 | grep -c "warning" || true)": a lint that crashes or prints only an error gives warns=0 and the case passes.
  - Defence: Confirmed by running: `kai lint` on a bad file exits 1 with no 'warning' text, and the pipe plus `|| true` discards that status. The `kai run` on line 22 already catches compile errors, so only lint-specific failures are masked.

## `examples/packages/symbol_join_injective/main.kai`

- **1-4** (P325-4, T2-weak-oracle): main.out.expected ('1 2') is never compared: the fixture is not listed in tools/test-packages.sh. Add a run_positive row.
  - Evidence: grep for symbol_join over tools, Makefiles, registry and .github finds nothing; it is reached only by the corpus walk in test-backend-parity.sh, which compares C against native and reads no golden. Both backends calling the same function (printing '1 1') would pass.
  - Defence: No symbol_join row in test-packages.sh, gate rows or the golden allowlist. The fixture is reached only by corpus walks: backend parity and prune differential compare two builds against each other, and no corpus.sh consumer was seen comparing this golden. It printed '1 2' here. Add a run_positive row.

## `examples/packages/symbol_join_injective/main.out.expected`

- **1-1** (P529-19, H2-unrun-or-rerun): The golden is not listed in tools/test-packages.sh, so the program's expected output is never compared by the package harness. Add a run_positive entry.
  - Evidence: No reference to 'symbol_join_injective' outside its directory; the backend-parity walk compares backends with each other.
  - Defence: No harness names the fixture, so the '1 2' golden is never compared. Backend parity does build it (a symbol collision would fail the oracle build) but only compares backends. Add run_positive; delete nothing.

- **1-1** (X-unwired-fixtures-2-4, H2-unrun-or-rerun): The golden is never compared: the fixture is missing from test-packages.sh. Add run_positive for it.
  - Evidence: No harness names symbol_join_injective. tools/lib/corpus.sh finds its main.kai, but test-backend-parity.sh only compares the target backend with the C oracle and does not read this golden. Output that is wrong on both backends would pass.
  - Defence: Coverage gap upheld: keep the golden and add run_positive. No harness names the fixture. tools/lib/corpus.sh picks up its main.kai for backend parity, which compares backends and does not read this golden. audit-golden-wiring passes only by its filename heuristic.

## `examples/perceus/borrow_closure_1127.kai`

- **1-25** (P328-1, T1-cant-fail): The borrowed-closure loop the fixture and its counter gate name is never executed. `go` is closure-specialised for `x => x`, so the program builds no closure. incref_total<100 and leaked<100 hold whether or not `^f` is borrowed. Strengthen it with a capturing closure that is not specialised.
  - Evidence: Emitted with installed kaic2 0.210.2 (same as VERSION) into scratch: kai_main loops with plain i64 adds, and the only other function is go__cspec__... with no closure or apply. kaix_apply_borrow appears only in the unused generic `go`. Gate is stage2/Makefile:6895 (test-perceus-1127-borrow-closure); the native variant is at gate-variants.txt:94.
  - Defence: Claim holds; strengthen, do not delete. In the C emitted by installed kaic2 0.210.2, kai_main loops on plain i64 and go__cspec has no closure or apply; apply_borrow is only in the uncalled generic go. closure_spec_pass runs in monomorph_pass.kai:364 and I found no switch to disable it. Consumers: Makefile:6895, gate-variants:94, rc-leak pin 0:0. None can see the named borrow regression.

## `examples/perceus/borrow_closure_pipe_1130.kai`

- **1-18** (P328-2, T1-cant-fail): The apply-pipe borrow path it pins is never run. `g` is specialised on `n => n + 1`, leaving only integer adds, so a consuming apply in the pipe rewrite cannot turn it red. Line 1 also carries an issue number.
  - Evidence: Emitted kai_main computes a = x+1, b = x+1 inline, with no closure and no apply. kaix_apply_borrow is only in the uncalled generic `g`. Gate test-perceus-1130-borrow-pipe (stage2/Makefile:6986) checks output and leaked<100.
  - Defence: Claim holds; strengthen, do not delete. Emitted kai_main computes x+1 twice inline, and the apply_borrow calls are only in the uncalled generic g. Consumers: Makefile:6986, gate-variants:107, rc-leak pin. None runs without closure specialisation.

## `examples/perceus/borrow_fn_name_hoisted_1512.kai`

- **1-25** (P328-3, T1-cant-fail): It claims to pin that every decl sees the known-fn-name set for `kai_closure` materialisation. All apply_twice call sites are closure-specialised, so no closure is materialised and leaked<100 cannot move.
  - Evidence: Emitted kai_main calls only use_early, use_mid and use_late, which go to apply_twice__cspec__* bodies that are plain adds. There is no kaix_closure or static_closure anywhere in the user code. Gate is stage2/Makefile:6919.
  - Defence: Claim holds; strengthen, do not delete. use_early, use_mid and use_late are fully specialised into integer adds, so no kai_closure is materialised on any executed path. Only consumers are Makefile:6919 (leaked<100) and the rc-leak pin.

## `examples/perceus/borrow_hof_tail_drop_1130.kai`

- **1-27** (P328-4, T1-cant-fail): The header claims a fresh closure goes into a borrowed HOF slot and must be dropped after each call, or `leaked` grows O(N). `even` is passed as an immortal static closure, and `list.filter` is a runtime extern that consumes its predicate. There is no borrowed slot and no drop-after wrap, so the closure cannot leak.
  - Evidence: stdlib/core/list.kai:459 `extern "kai"("kai_core_filter") pub fn filter` has no `^`. The runtime ends with `kai_decref(pred)` (core_collections.h:912). Emitted keep_evens is `t0 = static_closure(even); t1 = kaix_core_filter(xs, t0)`. kai_static_closure_build sets rc=INT32_MAX. Gate is stage2/Makefile:7006.
  - Defence: The closure path is untested: `even` is a static closure (rc INT32_MAX) and list.filter is kaix_core_filter, which decrefs pred itself. No borrowed slot or drop-after exists. The fixture still checks output, list leaks and the tail loop, so retarget it or fix the header rather than delete it. Checked Makefile:7006, gate-variants:110, rc-leak pin and emitted C.

## `examples/perceus/borrow_stdlib_hof_1127.kai`

- **1-22** (P328-6, T2-weak-oracle): The header says the counter gate pins per-element closure RC elision for map, filter and foldl. The gate only checks output and leaked<100. The lambdas are immortal static closures, so losing the borrow changes neither.
  - Evidence: stage2/Makefile:6934 (test-perceus-1127-borrow-hof) has no incref_total bound, unlike the borrow-closure gate. gate-variants.txt:98 has no bound. Emitted C passes static_closure(lam_main_15_30) and similar, with rc=INT32_MAX.
  - Defence: The counter gate (Makefile:6934, gate-variants:98) bounds only leaked, with no incref bound. map and filter receive static closures and foldl is closure-specialised, so losing `^` cannot move it. Output and list leaks are still checked (rc pin 0:0), so strengthen it.

## `examples/perceus/branch_aware_dup.kai`

- **1-43** (P329-4, T2-weak-oracle): The fixture is for branch-aware dup elimination but only checks the output (plus the generic leak pin). A balanced redundant dup/drop pair on every arm would pass.
  - Evidence: The header admits it "asserts the program produces the right answer". No Makefile target or gate-variant names it; rc-leak-gate diffs stdout and allocation/leak counts, not incref.
  - Defence: No Makefile target or gate-variant names it. The rc-leak pin (3:3) would catch an unbalanced dup but not a balanced redundant dup/drop pair. Strengthen with an incref bound; do not delete.

## `examples/perceus/int_cache_reuse_bump.kai`

- **60-66** (P331-6, T2-weak-oracle): The fixture for the widened int cache and reuse-in-place only checks the printed head value (50).
  - Evidence: test-perceus-int-cache diffs stdout and prints '(reuse-in-place + in-cache ints, no boxing)'. The ASAN variant and the rc-leak pin (0:0 leaked) would also pass if every h+1 allocated or reuse stopped firing.
  - Defence: The weak oracle holds: stdout diff only, and rc-leak pins leaked (0:0), not allocs. Searched the Makefile, rc-budget baseline and gate-variants for an int-alloc assertion and found none. The fixture itself must stay (ASAN variant and leak pin); strengthen it.

## `examples/perceus/reuse_record_basic.kai`

- **1-29** (P337-6, T2-weak-oracle): Named for the record reuse recogniser firing, but nothing checks that it fires.
  - Evidence: Its gates (issue118 C and asan, rc-leak, parity) compare stdout, sanitizer output and leaked (pin 0:0). A fallback to fresh allocation gives the same values. No reuse_in_place bound or C grep names it.
  - Defence: Weakness is real. The run shows reuse_in_place=1, but no gate asserts it for this file; the reuse_in_place bounds in the Makefile are on other fixtures. A fresh-allocation fallback gives the same stdout and leak pin.

## `examples/perceus/reuse_record_reversed_order.kai`

- **1-20** (P337-8, T2-weak-oracle): It guards the slot mapping of an in-place record reuse but never asserts that reuse happens. If the recogniser stops firing, it tests nothing it claims.
  - Evidence: It is reached only by the directory walks (rc-leak pin 0:0 and backend parity). No reuse_in_place bound or C grep refers to it.
  - Defence: Confirmed by running, and worse than claimed. With kai 0.210.2 the reversed-order rebuild does no in-place reuse on C or native: there is no reuse_in_place line and there are 2 record allocations (reuse_record_basic shows reuse_in_place=1). The slot mapping of in-place reuse is not exercised at all. This is a coverage gap to fix, not a file to delete.

## `examples/perceus/reuse_variant_basic.kai`

- **1-38** (P337-7, T2-weak-oracle): Claims the recogniser emits __perceus_reuse_variant for rotate_right, but the emitted code and reuse counter are never inspected.
  - Evidence: test-perceus-issue118 diffs stdout only and no gate greps this fixture's C. Disabling variant reuse keeps output and leak pin unchanged.
  - Defence: Weakness is real. reuse_in_place=1 today, but no gate reads the counter or the emitted C for this fixture.

## `examples/perceus/reuse_variant_no_misfire.kai`

- **1-39** (P337-5, T2-weak-oracle): The fixture claims to pin that the Some(Bool) rebuild is not reused while bump's arm is. Only stdout and the leak count are checked, never the emitted C or reuse_in_place.
  - Evidence: test-perceus-issue118 (stage2/Makefile) only diffs stdout. Values are boxed, so a misfiring in-place write still prints '8' and 'false', and leaked stays 0. No grep of this fixture's C exists in the Makefile or tools.
  - Defence: Weakness is real. It is listed in PERCEUS_ISSUE118_FIXTURES (stdout diff), its ASan variant and the rc-leak walk; no gate greps its C or bounds reuse_in_place. Running it gives reuse_in_place=1 today, but nothing pins that the count stays 1 rather than 2. Fix the oracle; do not delete.

## `examples/perceus/test_body_full_rewrite.kai`

- **16-28** (P339-2, T2-weak-oracle): The test's assert cannot by itself fail the only gate that runs it: the exit status of `kai test` is discarded.
  - Evidence: ledger_run in tools/rc-leak-gate.sh (lines 128-131) acts only on rc 124 and 137. Stdout is not compared for test fixtures. A failed assert goes unnoticed unless it also moves the leaked count.
  - Defence: Weakness confirmed by running. With the expected value changed, kai test exits 1 while the RC ledger is identical (leaked=0), and ledger_run ignores that status. No other gate runs '# fixture: test' files from examples/perceus.

## `examples/perceus/trmc_real_slot_donor_elision.kai`

- **1-46** (P339-13, T2-weak-oracle): The dedicated gates bound leaked < 50000, which is higher than the failure they describe (one orphaned Real per node on a single 20,000-node descent).
  - Evidence: test-perceus-1961-trmc-real-elision asserts `[ $leaked -lt 50000 ]` and gate-variants.txt line 227 has bound=leaked<50000. Keys ascend, so only the final push descends, leaking about 20,000 if the release were lost. Only the exact rc-leak pin would catch it.
  - Defence: The dedicated C and native bound is leaked<50000. Keys ascend, so only the final push descends and a lost release would leak about 20,000, which passes. Only the exact rc-leak pin (1:1, run in CI) catches it. Tighten the bound; keep the fixture.

## `examples/perceus/vec_push_growth_1151.kai`

- **1-7** (P340-2, T2-weak-oracle): The fixture claims the vec stays shared so every push takes the copy-on-write clone growth path. The module forwarder `vec.push` now keeps it unique, so the clone-capacity regression it guards is no longer exercised. The gate (Makefile 6699-6714) only diffs stdout and its comment repeats the claim.
  - Evidence: Built with installed kai 0.210.2 (C backend) and KAI_TRACE_RC=1: vec_inplace=200 vec_cow=0. vec_module_surface_1153 also states that the same forwarder gives vec_cow=0. Force a shared vec (keep the old binding live) and assert vec_cow > 0.
  - Defence: Finding holds. Built with KAI_TRACE_RC on both the native and C backends: vec_inplace=200 vec_cow=0, so the copy-on-write growth path it names is not exercised. vec_bare_words has only a single shared push, which would not catch repeated doubling. Fix the fixture, do not delete it.

## `examples/pipes/leading_op_paren_multiline.kai`

- **1-11** (P340-6, T2-weak-oracle): Claims to test the parenthesised multi-line predicate that used to fail, but there are no parentheses any more.
  - Evidence: git show e4b705070: `(x > 1\n and x < 10)` became an unparenthesised `x > 1\n and x < 10`.
  - Defence: git show confirms fmt removed the parentheses the header describes. leading_op_logical still has a parenthesised multi-line expression, but this file's stated shape is gone.

## `examples/pipes/leading_op_trailing_still_works.kai`

- **1-19** (P340-5, T2-weak-oracle): Claims to test operators at end of line, but all operators now lead their lines. The trailing form is not exercised.
  - Evidence: git show e4b705070: `let a = 10 +\n 2` became `let a = 10\n + 2`, and likewise for *, ^, ++, ==, and/or.
  - Defence: git show e4b705070 confirms every operator was moved to leading position. Some lint and perceus fixtures incidentally have trailing `+` or `*`, but this fixture no longer tests what it says. Restore and exempt it from fmt.

## `examples/pipes/trailing_pipe_still_works.kai`

- **1-15** (P340-4, T2-weak-oracle): Meant to pin the trailing-pipe shape (`x |>` at end of line), but every pipe now leads its line, so it duplicates leading_pipe_apply.kai and the trailing form is untested.
  - Evidence: Commit e4b705070 (kai fmt) rewrote `let r = 3 |>\n add1 |>` into leading `|>`. A grep of examples/**/*.kai outside fmt found no trailing `|>` left. Restore the shape and exempt the file from fmt.
  - Defence: Finding holds. e4b705070 rewrote the trailing `|>` into leading form, and a search of .kai files in examples, stdlib, tests, stage2/compiler and tools found no line ending in `|>`. The trailing shape still works with the installed kai, so restore it and add it to tests/fmt_tree_exempt.txt.

## `examples/process_fds/spawn_concurrent.kai`

- **81-88** (P343-17, T2-weak-oracle): Header claims every exit status reaches its own `wait`, but only the global sum of statuses is printed.
  - Evidence: spawners | await |> sum(): statuses swapped between children or fibers leave the total unchanged.
  - Defence: Only the sum 820 is printed, so permuted statuses pass; a failed wait would still show through the -1000 sentinel. Strengthen by comparing each spawner's total; keep the fixture.

## `examples/protocols/m12_8_local_param_shadows_op.kai`

- **37-44** (P343-16, T2-weak-oracle): Claims the `cmp` parameter binds instead of the protocol dispatcher, but prints only list lengths. Print the sorted lists.
  - Evidence: Golden is '5' / '5'. insert_by always yields 5 elements whatever comparator is bound, so calling Ord.cmp instead of the descending lambda passes.
  - Defence: The oracle is weak: both lengths are 5 for any comparator. The test is needed (it is the parameter-shadowing case with recursive passthrough); strengthen it by printing the lists, do not remove.

## `examples/refinements/fold_overflow_gt_max.err.expected`

- **1-1** (P343-18, T2-weak-oracle): The golden is the single word 'violates'; pin the call and predicate text.
  - Evidence: Any refinement violation message for any call would pass.
  - Defence: Ran it: the real message is "call to `must`: literal 0 violates `x > 9223372036854775807`" and only 'violates' is pinned. Tighten the golden.

## `examples/refinements/fold_overflow_lt_min.err.expected`

- **1-1** (P343-19, T2-weak-oracle): The golden is the single word 'violates'; pin the call and predicate text.
  - Evidence: test-violations only requires each expected line as a substring of stderr.
  - Defence: Ran it: the message names `must` and `x < 0 - 9223372036854775807 - 1`, yet only 'violates' is matched as a substring. Tighten the golden.

## `examples/runtime/exit_report_unstarted.kai`

- **1-2** (P388-2, T2-weak-oracle): The header claims that cancelling the unstarted actor releases the captured tree before the slabs go, but the gate never checks that anything was released.
  - Evidence: stage2/Makefile:10387-10406 (test-exit-report-asan) runs with detect_leaks=0 and checks only for sanitizer text, exit_code=0 and the absence of fibers_*_at_exit. stage2/runtime/rc_trace.h:181 prints leaked= under KAI_TRACE_RC and the gate ignores it. A cancel that joins the fiber but never drops its closure captures stays green. Strengthen by bounding leaked=.
  - Defence: The weak oracle is real; the fixture and target must stay, only the gate needs strengthening. The recipe (stage2/Makefile 10387-10406) uses detect_leaks=0 and never reads leaked=. rc-leak-gate covers only perceus and effects, and no other gate bounds this case. A run with installed kai 0.210.2 (native, not the gate's C/ASan build) shows leaked=5 of 213 allocations, so a bound is feasible.

## `examples/runtime/free_deep_nesting.kai`

- **1-3** (P388-5, T2-weak-oracle): The header says dropping the 1M-deep structure 'must reclaim it', but the gate only checks exit status and printed tag, so a drop that leaks the children passes.
  - Evidence: stage2/Makefile test-free-deep runs the binary at KAI_THREADS 1 and 8 and diffs stdout. No KAI_TRACE_RC leaked= bound is checked. The no-recursion half of the claim is covered by the crash; the reclaim half is not.
  - Defence: The reclaim half is unchecked: test-free-deep diffs only stdout and exit status, and no other gate runs this fixture. The fixture stays. Installed kai (native) with KAI_TRACE_RC shows leaked=1 of 3,000,002 allocations, so a leaked= bound would work.

## `examples/runtime/nest_limit_256.kai`

- **3256-3512** (P397-1, T2-weak-oracle): The header says every form is nested as deep as the parser accepts, but d_paren no longer is. The tree-wide kai fmt commit e4b705070 dropped its outermost redundant paren, leaving it one level below the limit, so a regression that rejects the 256th level of parens would still pass this fixture. Restore that level and keep the file out of the fmt sweep, or generate it as tools/deep-match-fixture.sh does. The same sweep grew the file from 29 lines / 19 KB (d32e6fe9d) to 4805 lines / 1.27 MB of indentation.
  - Evidence: git show d32e6fe9d has `= (1 + (1 + ...` (255 '('); the current file has `= 1 + (1 + ...` (254 '('). Probe with the installed `kai check` on scratch copies: the original d_paren with one extra paren around the innermost 1 fails with 'nesting exceeds 256 levels', while the current d_paren accepts one extra and rejects two. The claim is at lines 1-3. Bracket depth of d_lambda also dropped 128 to 127 under the same sweep, but the probe did not show that d_lambda has slack. The fixture runs in test-deep-chains and test-deep-chains-native (DEEP_CHAIN_FIXTURES, stage2/Makefile:2703).
  - Defence: The defence fails on the weak-oracle point. Nothing is to be deleted: the fixture must stay, because it is run by test-deep-chains and test-deep-chains-native through DEEP_CHAIN_FIXTURES, and 'slop' here only means the d_paren defect stands. Verified with the installed kai 0.210.2 (kai check on scratch copies): the d32e6fe9d original (29 lines, 19453 B) rejects one extra paren around the d_paren body with 'nesting exceeds 256 levels'. HEAD accepts one extra and rejects two, so its d_paren is one level short of what the header (lines 1-3) says. kai fmt on the original reproduces HEAD byte for byte, so e4b705070 caused it. I found no other positive fixture with a near-limit paren chain: a grep for long paren runs in examples, tests, stage2/tests and tools found only this area's negative nest_* fixtures, which check rejection past the limit. d_lamval also lost 254 parens in the sweep, but it still rejects one extra lambda, so it remains at the limit. I did not establish slack for d_lambda. Fix note: a hand-restored or unformatted fixture also needs an entry in tests/fmt_tree_exempt.txt, or test-fmt-tree reports it UNFORMATTED.

## `examples/shadowing/variant_index_arity_boundary.kai`

- **1-8** (P418-16, T2-weak-oracle): The header claims to pin two same-name types of different arity, but the file declares no such pair (Pair and Pair2 have different names).
  - Evidence: Lines 9 and 11: `type Pair[a, b] = PLeft(a) | PRight(b)` and `type Pair2 = POne | PTwo`. The only same-name type is core's Pair, which the header does not mention. A walker that confused same-name types of different arity is not provably exercised.
  - Defence: Finding holds for the header only; the fixture should stay. It was added with the variant index (adee452c6). `Pair` and `Pair2` are different names. The only same-name type is core's Pair, a record with the same arity 2, so the claimed different-arity separation is not exercised. Fix the header or add the pair; do not delete.

## `examples/statements/same_line_semicolon.kai`

- **1-6** (P418-1, T1-cant-fail): The fixture named for `;` as a same-line separator no longer contains a `;`. Restore `{ step(1); step(2) }` and protect the file from kai fmt.
  - Evidence: git show e4b705070 ('format the tree with kai fmt') rewrote `fn main() ... = { step(1); step(2) }` into two lines, so a parser that rejects `;` still passes it. Its siblings same_line_block and same_line_literals only test rejection.
  - Defence: Finding holds: git show e4b705070 rewrote the one-line `{ step(1); step(2) }` into two lines, so the fixture no longer exercises `;`. Fix it, do not delete it: restore the line and add the file to tests/fmt_tree_exempt.txt, which tests/fmt_tree.sh requires. Nuance: examples/perceus/cspec_arg_under_closure_binder.kai also uses a same-line `;`, so `;` is not wholly uncovered. I did not confirm which target runs that file.

## `examples/stdlib/hex_escape_literal.kai`

- **16-22** (P421-20, T2-weak-oracle): Claims byte-exact decoding of \xNN, but the mixed and NUL/0xff strings are only length-checked.
  - Evidence: A decoder producing the wrong byte values for \x09, \x0A, \x01 or \xff with the right count passes. The byte values are computable and printable.
  - Defence: Defect confirmed by reading: \x09, \x0A, \x01 and \xff are only length-checked. \x41\x42 is value-checked, and the historical cursor bug would still be caught by length. Strengthen the fixture; delete nothing.

## `examples/stdlib/json_derive_roundtrip.kai`

- **19-52** (P421-30, T2-weak-oracle): The header claims the round-trip is total in both directions, but decode_name prints only name, age and active.
  - Evidence: Line 22 omits height, nick and tags; a decoder that drops the Option value or the list elements passes.
  - Defence: Defect confirmed: decode_name prints only name, age and active, so wrong height, nick or tags values would pass. Widen the print; delete nothing.

## `examples/stdlib/list_windows_uniq_scale.kai`

- **1-4** (P421-31, T2-weak-oracle): Claims O(n*(L-n+1)) windows and O(n) amortized hashset.uniq, but nothing observes cost.
  - Evidence: Only result equality and counts are checked on 5000 elements with no time or step bound; a per-step length re-walk or quadratic uniq still passes.
  - Defence: Read the whole fixture: only equality and counts, with no time or step bound, so the stated complexity is not observed. The header should not claim it.

## `examples/stdlib/m12_5_uom_real_decimal_disjoint.err.expected`

- **1-2** (P421-43, T2-weak-oracle): The fixture is about a Real<USD> argument not coercing to Decimal, but the golden omits the `found:` line that would show the rejected type.
  - Evidence: It contains only 'type mismatch in function call' and 'expected: (Decimal<USD>) -> Int128'; any other bad argument or a mistyped `r` yields the same two lines. Sibling unit_mismatch checks `found:`.
  - Defence: Ran kai 0.210.2: the diagnostic has 'found:    (Real<USD>) -> ?t0'. lane-experience-issue-645 removed found: because the row/var suffix was brittle, but the substring 'found:    (Real<USD>)' is stable and can be added.

## `examples/stdlib/regex_subsume_alpha.kai`

- **1-25** (P424-15, T2-weak-oracle): Claims to exercise the range-vs-range subsumption path, but the output cannot show whether the assert was dropped.
  - Evidence: `echo` is only reached with strings in [a-c]+, which always satisfy [a-z]+. With no subsumption the output is the same.
  - Defence: Same output with or without subsumption. It is also in the ASan gate-variants list, so keep the file; only the oracle claim is weak.

## `examples/stdlib/regex_subsume_basic.kai`

- **11-37** (P424-14, T2-weak-oracle): Claims the redundant `requires` assert is elided, but only runtime stdout is checked.
  - Evidence: Every input reaching `shout` satisfies both regexes, so removing regex_pred_subsumed entirely gives identical output. No target inspects the emitted C for this fixture.
  - Defence: Stdout is the same whether or not the assert is elided, and no target greps the emitted C. The fixture must stay: stage2/gate-variants.txt runs it under ASan.

## `examples/stdlib/regex_subsume_unsupported.kai`

- **1-33** (P424-16, T2-weak-oracle): Claims the fixture pins that an unsupported shape does not wrongly drop an assert, but both predicates are identical, so no wrong drop is observable.
  - Evidence: Lines 18-19 use the same pattern on the refinement and the requires clause. A matcher that wrongly returned true gives the same output.
  - Defence: Read refine_entail: the matcher is consulted and returns false, then canonical equality drops the assert. A matcher wrongly returning true gives the same result.

## `examples/sugars/coalesce_basic.kai`

- **17-21** (P424-5, T1-cant-fail): The `??` precedence cases against `+`, `==`, `or`, `++` and the `.` section are fully parenthesised, so they no longer test precedence.
  - Evidence: git e4b705070: `none ?? 1 + 2`, `none ?? 0 == 0`, `flag ?? false or true`, `word ?? "" ++ "!"` and `| . ?? 0` all gained explicit parentheses. Any precedence table now gives the same output.
  - Defence: All five cases are parenthesised by e4b705070, so precedence is no longer tested. grep of examples and tests found no other positive unparenthesised `??` against these operators. The lines still need to stay; restore and exempt from fmt.

## `examples/sugars/coalesce_pipe_fn_left.kai`

- **5-5** (P424-6, T2-weak-oracle): The rejected shape is written with explicit parentheses, so the grouping of an unparenthesised `some | parse ?? 0` is no longer pinned.
  - Evidence: git e4b705070: `some | parse ?? 0` became `some | (parse ?? 0)`.
  - Defence: Grouping is explicit since e4b705070. coalesce_pipe_stage pins the unparenthesised `|>` case, not `|`. The negative diagnostic itself is still tested.

## `examples/sugars/coll_literal_after_if_no_else.kai`

- **7-8** (P424-1, T1-cant-fail): The header says a next line opening with `%` after an if without else is a collection literal. The line now opens with `(`.
  - Evidence: git e4b705070 (kai fmt) rewrote `%[5, 6, 7] |> ...` into `(%[ 5, 6, 7 ]) |> ...`. The `%`-as-modulo ambiguity is never exercised. Restore the bare form and exempt it from fmt.
  - Defence: Defect holds: e4b705070 changed `%[...]` to `(%[ ... ])`, so the `%` case the header names is not exercised. Searched examples, tests and stdlib for another line-initial `%[` after `if` and found none. Do not delete: restore the bare form and add a fmt exemption.

## `examples/sugars/double_trailing_newline_neg.kai`

- **17-25** (P424-10, T1-cant-fail): The newline rule for a second trailing block is never tested: after `apply_one { 7 }` the next token is `let`, not `{`.
  - Evidence: The second block is the RHS of `let extra =`, so it could not attach even if the same-line discipline were removed. It needs a bare `{ .. }` on the line after the first trailing block.
  - Defence: After `apply_one { 7 }` comes `let`, so a second trailing block can never attach; this predates fmt. trailing_lambda_newline_neg covers only callable-newline-block, not the second block. Fix the fixture rather than delete it.

## `examples/sugars/effect_holes_json_basic.kai`

- **1-12** (P424-13, T2-weak-oracle): Claims to be the smoke check for `--effect-holes-json`, but the flag is never passed. Only `hi` and `step 1` on stdout are checked.
  - Evidence: grep of the Makefiles, tools/ and .github finds no invocation of --effect-holes-json. The sugars directory runner compiles without it.
  - Defence: No Makefile, tools or CI invocation of --effect-holes-json, so the header is false. Keep the code: it is a positive compile test of `?eff` and `?p` row holes.

## `examples/sugars/effects_json_basic.kai`

- **1-5** (P424-12, T2-weak-oracle): Named and documented for `--effects-json`, but only the runtime stdout is checked. The smoke test it mentions does not exist for this file.
  - Evidence: A grep of the tree finds no runner referencing effects_json_basic. test-typecheck runs --effects-json only on examples/typecheck/effects_file.kai. Broken JSON for this program still passes.
  - Defence: Makefile test-typecheck runs --effects-json only on examples/typecheck/effects_file.kai; no runner passes it to this file. The header's smoke test does not exist. The program still runs as a sugars fixture.

## `examples/sugars/filter_pipe_arrow_lambda.kai`

- **1-6** (P424-4, T2-weak-oracle): Claims `|?` accepts an arrow lambda as its bare RHS, but the RHS is now a parenthesised expression.
  - Evidence: git e4b705070: `|? (n) => n > 3` became `|? (n => n > 3)`. A parser that rejected an unparenthesised lambda after `|?` would still pass.
  - Defence: RHS is now `(n => n > 3)`, not the paren-form arrow the header names. diagnostics/lambda_body_ends_at_nested_parens_unparenthesised has an unparenthesised `|? (l) => ..` but only in a negative case, so the positive shape is unpinned.

## `examples/sugars/filter_pipe_lambda_lambda_chain.kai`

- **1-12** (P424-3, T1-cant-fail): Regression for unparenthesised chained lambdas (`|? (n) => .. | (n) => ..`), but both lambdas are now parenthesised, so the grouping cannot go wrong.
  - Evidence: git e4b705070: `[1..6] |? (n) => n % 2 == 0 | (n) => n * 2` became `[1..6] |? (n => n % 2 == 0) | (n => n * 2)`. The header lines 4-6 still describe the old source.
  - Defence: Both lambdas are parenthesised, so the header's grouping is not tested positively. pipes/lambda_bare_stage_ends_at_pipe only pins the negative cut with `||`. Installed kai still compiles the unparenthesised `|? (n) => .. | (n) => ..` and prints 4 8 12, so restoring it is viable. Nothing to delete.

## `examples/sugars/if_cond_record_lit_delimited.kai`

- **24-30** (P424-7, T2-weak-oracle): The case 'record literal inside a block expression' is wrapped in parentheses, so it goes through the parenthesised path already tested at lines 16-19.
  - Evidence: git e4b705070: `if { let c = Cfg { v: 3 }; c.v == 3 } {` became `if ({ ... }) {`. A parser that fails to re-enable record literals inside a bare block condition still passes.
  - Defence: `if ({ ... })` goes through the parenthesised path, so a bare block condition is no longer covered. Found no other fixture for it. Restore rather than delete.

## `examples/sugars/if_no_else_next_line_starters.kai`

- **8-25** (P424-2, T1-cant-fail): The header claims `-` starts a new statement and an `else` on the next line still attaches. Neither is exercised.
  - Evidence: git e4b705070 rewrote `if c { 1 }` / newline `else { 2 }` into `} else {`, and `-1 |> show_int()` into `(-1) |> show_int()`. Line 25 now starts with `(`.
  - Defence: Defect holds for `-` (line 25 starts with `(`) and next-line `else` (now `} else {`). The `{` and `(` cases are still exercised, so the fixture stays; restore the two shapes.

## `examples/sugars/m12_6_contract_const_fold.kai`

- **1-27** (P427-39, T2-weak-oracle): Claims provably-true predicates are dropped at no runtime cost, but only stdout is checked, which is identical if folding is disabled.
  - Evidence: Every predicate holds; no emitted-C grep for this fixture.
  - Defence: Weak oracle confirmed: no emitted-code inspection, and no const-fold check found in tests or tools. The fixture still pins that folded contracts compile and run.

## `examples/sugars/m12_6_param_entail.kai`

- **1-23** (P427-38, T2-weak-oracle): Claims a `requires` identical to a parameter refinement is dropped, but only stdout is checked. Keeping the assert gives the same output.
  - Evidence: All inputs satisfy the predicates and there is no emitted-C inspection (refinements.kai pred_entailed_by_params).
  - Defence: Weak oracle confirmed: stdout only, all predicates hold, and no Makefile or tool greps the emitted C for this name. Keeping the assert gives identical output. Strengthen, do not delete.

## `examples/sugars/m7b_5b_var_handler_clause.kai`

- **1-67** (P427-2, T1-cant-fail): The header says it tests a `var` declared inside a handler-clause list. The code declares `var xs` in an ordinary block around the `handle`, so clause-list `var` support is never exercised.
  - Evidence: L30-33 `{ var xs := [] handle {...}`. Commit e4b705070 hoisted the var out of the clause list; `kai fmt` 0.210.2 does the same to a scratch program. The clause-list form still works (scratch program printed 6). A search for `var` as the first item after `with X {` in examples/ found no other fixture.
  - Defence: Coverage defect real. `var xs` sits in a block around `handle`. A scratch program with `var` as first item of a clause list still compiles and prints 1, 2; kai fmt hoists it out, so restoring needs an fmt exemption. No other clause-list var found by grep in examples, tests, stdlib, demos. The header's `@name` wording is stale too. Fix in place.

## `examples/sugars/param_group_basic.kai`

- **1-10** (P427-1, T1-cant-fail): The fixture claims to cover grouped parameters `(a, b, c: Int)` on a fn and a lambda, but every parameter is annotated individually. Breaking parameter grouping leaves it green. Restore the grouped spelling and keep the formatter off it.
  - Evidence: L5 `fn add3(a: Int, b: Int, c: Int)`, L8 `(x: Int, y: Int) =>`. Commit e4b705070 (`kai fmt` over the tree) replaced `fn add3(a, b, c: Int)` and `(x, y: Int)`. Running installed kai 0.210.2 `fmt` on a grouped fn expands it the same way. A grep over examples, tests and stdlib found no other positive grouped-parameter use; param_group_no_type is only the negative case.
  - Defence: Convention for 0-line test items: slop means the coverage defect is real. L5 and L8 annotate every parameter; kai fmt 0.210.2 expands the grouped form, so list the file in tests/fmt_tree_exempt.txt when restoring it. No grouped fn or lambda found in examples, stdlib, demos or the compiler. Partial defence: docs/info/syntax.md has `fn add3(a, b, c: Int)` in a ```kaikai block that test-doc-blocks builds, so fn grouping is parse-covered. Lambda grouping has no coverage. Fix in place, do not delete.

## `examples/sugars/trailing_lambda_basic.kai`

- **20-21** (P427-4, T1-cant-fail): `d` is labelled as the explicit zero-arity arrow form but is the same `call_zero { 6 }` shape as `c`, so `{ -> body }` as a trailing lambda is untested here.
  - Evidence: Commit e4b705070 changed `call_zero { -> 6 }` to `call_zero { 6 }`; `kai fmt` 0.210.2 still rewrites it that way. The header's 'Parser-level coverage only' is also stale, since the program is run and diffed against a golden.
  - Defence: L21 is the same shape as L20; kai fmt rewrites `call_zero { -> 6 }` to `call_zero { 6 }` (run). No `name { -> }` trailing form found elsewhere; lambda_block_expr only covers `{ -> 99 }` as a let binding. L8-9 'Parser-level coverage only' is stale.

## `examples/sugars/trailing_lambda_newline_neg.kai`

- **1-22** (P427-3, T1-cant-fail): The negative case says a newline between a callable and `{` must not attach a trailing lambda, but no `{` ever starts a line after a callable. The file only has two one-line `let`s.
  - Evidence: L18-19 `let _ = call_one` / `let f = { x -> x + 1 }`. A parser that attached newline-separated braces would still pass. The body has had this shape since commit 7e4db7584.
  - Defence: Coverage defect real: no line starts with `{` after a callable. double_trailing_newline_neg does not cover it either (its brace follows `let extra =`). No other fixture found by grep for newline/brace comments. Fix by adding the newline brace, do not delete.

## `examples/sugars/use_block_level.kai`

- **1-17** (P427-6, T1-cant-fail): The block-level `use Stderr` fixture only calls `eprint`, which resolves without `use`.
  - Evidence: A scratch program `fn main() : Unit / Stderr { eprint("x") }` compiled and ran on kai 0.210.2 with no `use`.
  - Defence: Run: `eprint` compiles with no `use` when Stderr is in the row. No other positive block-level `use` found by grep over examples, stdlib, demos, tests. Strengthen rather than delete.

## `examples/sugars/use_file_level.kai`

- **1-15** (P427-5, T1-cant-fail): The positive file-level `use Stdout` fixture only calls bare `print`, which resolves without any `use`. Ignoring the declaration leaves it green. Use an op that needs the open.
  - Evidence: Many sibling fixtures call `print` with no `use` (for example kind_theory_surface.kai).
  - Defence: This fixture only calls builtin `print`, so the `use` is not exercised semantically (it still pins that `use Stdout` parses). Positive file-level use is covered elsewhere by namespace-collisions/ladder_local_over_opened: without `use Src` a bare `pick()` fails with 'cannot find' (run). Fixture defect only; fix in place.

## `examples/tco/tail_jump_pending.kai`

- **1-1** (P430-8, T2-weak-oracle): Claims the cycle runs in constant stack 'without leaking', but only stack depth and stdout are checked.
  - Evidence: It runs through the tco/FIXTURES manifest, with no RC trace and no leak gate; git grep finds no other runner naming it. A jump that skips releasing the matched list still prints the same sum.
  - Defence: Claim holds. rc-leak-gate only walks examples/perceus and examples/effects, and the tco manifest checks only stdout and stack. 'Without leaking' is unverified. Reword the line or add a leak check; the fixture stays.

## `examples/unions/issue_379_match_first_arm_wider_then_narrower.kai`

- **1-19** (P432-2, T2-weak-oracle): Named for a wider first arm then a narrower one, but the first arm is Ok(v), which fixes no error type, so no wider-then-narrower pair exists.
  - Evidence: classify's arms are `[v, ...rest] -> Ok(v)` and `[] -> Err(NoDefinida("empty"))`. A typer that only handled the first arm narrower would still pass.
  - Defence: Claim holds. The first arm Ok(v) pins no error type, so no wider-then-narrower pair exists. Change the fixture rather than delete lines.

## `examples/units/m12_5_codegen_invariance.kai`

- **1-1** (P432-31, T2-weak-oracle): Claims both functions emit byte-identical C, but the gate only compiles it and throws the C away. Also carries the m12.5 label.
  - Evidence: test-units redirects kaic2 stdout to /dev/null for positive fixtures.
  - Defence: test-units discards the C for positive fixtures, and no other runner names this file. The byte-identical claim is unchecked.

## `examples/units/real_round_measure.out.expected`

- **1-6** (P432-30, H2-unrun-or-rerun): This golden is never compared. test-units only checks that positive fixtures compile, so the rounding results are unverified.
  - Evidence: stage2/Makefile test-units (3415-3437) reads only .err.expected and discards kaic2 output. git grep finds no other runner over examples/units.
  - Defence: Claim holds: test-units never compares this golden, and prune-differential compares pruned against whole-core output, not the golden. Do not delete the file, since prune-differential selects cases by its presence; wire it into a gate. The current output matches it (I ran it).

## `scripts/build-release.sh`

- **356-369** (P433-16, H1-masked-gate): Both release smoke tests discard the exit status of the staged kai run and only grep for the greeting (the manifest one at 383-389 too).
  - Evidence: '"$STAGE/bin/kai" run ... > "$out" 2>&1 || true' then grep -q 'hola installed mode': a program or wrapper that prints and then crashes or exits nonzero passes.
  - Defence: Real masking: '|| true' drops the exit status and only the grep decides. The stated reason (log before deciding) does not require discarding it, since the status can be captured and checked after the log. The fix adds no removal.

- **356-361** (X-gates-ci-12, H1-masked-gate): The release smoke tests discard the exit status of the staged `kai run` and only grep for the greeting. A binary that prints and then crashes in teardown passes. The kai.toml smoke test below does the same.
  - Evidence: `"$STAGE/bin/kai" run ... > "$out" 2>&1 || true`, then success is decided by `grep -q 'hola installed mode'` alone.
  - Defence: Finding stands. The comment justifies || true only as a way to log output before deciding, and the status could be captured as well. Success is decided by grep alone, in both this smoke test and the kai.toml one.

## `stage2/Makefile`

- **600-601** (P1-5, H2-unrun-or-rerun): examples/modules-qualified/cspec_homonym_named_fns (with main.out.expected) is in neither QUALIFIED_DIRS nor QUALIFIED_NEG_DIRS, so its golden is never compared by a gate.
  - Evidence: Repo-wide grep for cspec_homonym_named_fns (excluding build and .git) finds nothing, and the directory lists are explicit. Only the nightly prune-differential can reach it, comparing pruned with unpruned output, not the golden.
  - Defence: Finding holds; remedy is to add it to QUALIFIED_DIRS. No list, registry or gate row names it, and prune-differential compares pruned with unpruned output. I built it with the installed kai and it matches its golden.

- **1005-1007** (P1-4, H1-masked-gate): The kir-reach assertion that dead fns are absent from the IR is guarded by `[ -f build/s2-kreach-native.ll ] &&`, so a missing dump passes. The native-modular dump is never inspected, although the header says both partitions prune. A stale dump from an earlier run is also accepted.
  - Evidence: If KAI_NATIVE_DUMP_IR (read in stage2/llvm/llvm_emit.h:511) is renamed or produces no file, the whole `if` is false and the recipe prints OK. The header at 980-986 claims absence 'from a build's IR' for whole-program and partitioned native.
  - Defence: Finding holds; fix it, do not delete. The -f guard is legitimate on a C-only build, where the native legs skip, but it also passes a missing or stale dump when native did build. llvm_emit.h writes the dump once per emitted module, so a modular dump would hold only one partition and needs its own design.

- **1729-1731** (P1-12, T2-weak-oracle): The gate claims the modular binary is byte-identical to the whole-program build (comment 1667-1668 and the OK message), but only compares the two programs' stdout.
  - Evidence: `diff -q build/nmod-whole.out build/nmod.out` compares run output. A partition that changed codegen but not the printed result passes.
  - Defence: Finding holds: it diffs program stdout, not binaries, so 'byte-identical' is wrong. nmod.out is already compared with the golden just above. Reword to 'same output'.

- **2874-2874** (P4-4, T2-weak-oracle): `grep -qF "$(cat neg.err.expected)"` with a two-line golden passes if either line matches.
  - Evidence: Both issue_1542 goldens have two lines ('expected: (Box[Log]) ...' and 'found: (Box[Int]|Box[Beep]) ...'). grep -F treats newline-separated patterns as alternatives, so the shared 'expected' line alone passes with a wrong found type.
  - Defence: Confirmed by shell: a two-line grep -F pattern matches on either line. Both issue_1542 goldens share the first line. The goldens gate does not read .err.expected. Fix with a per-line loop.

- **3450-3452** (P4-7, T2-weak-oracle): Positive units fixtures send the emitted C to /dev/null, including m12_5_codegen_invariance whose stated contract is that two functions emit byte-identical C.
  - Evidence: examples/units/m12_5_codegen_invariance.kai header: 'Both functions should emit byte-identical C.' The recipe runs kaic2 > /dev/null and never compares.
  - Defence: Positive units output goes to /dev/null (lines 3434-3436; the cited 3450-3452 is test-explain). Searched stage2/Makefile, tools and tests: nothing else compares the two functions of m12_5_codegen_invariance.

- **4020-4020** (P4-8, T2-weak-oracle): The row-var fixtures run with stdout discarded although their output is deterministic.
  - Evidence: `./build/s2-$name > /dev/null`; m7b_12_row_var_console prints 'hi' and none of the four has an .out.expected, so printing nothing or the wrong text passes.
  - Defence: The four m7b_12_row_var fixtures have no sidecars, only .kai, so the goldens gate skips them and stdout is never checked.

- **4357-4357** (P4-1, T1-cant-fail): m8_4_cancel_caught checks that 'never reached' is absent with `grep -v "^never reached$" out > /dev/null`, which succeeds whenever any other line exists. Should be `! grep -q`.
  - Evidence: The fixture always prints 'before handle' first, so grep -v selects at least one line and exits 0 even if 'never reached' is printed.
  - Defence: Finding holds: a shell run shows `grep -v` exits 0 with 'never reached' present. m8_4_cancel_caught has no .out.expected, so the goldens gate does not cover it. The line needs fixing to `! grep -q`, not deleting.

- **4357-4357** (P292-1, H1-masked-gate): The m8_4_cancel_caught gate asserts that 'never reached' is absent with `grep -v "^never reached$" out > /dev/null`, which succeeds whenever any other line exists. Use `! grep -q`.
  - Evidence: grep -v exits 0 if at least one line does not match, and the output always has 'before handle'. examples/effects/m8_4_cancel_caught.kai has no .out.expected, so the goldens harness does not cover it.
  - Defence: Defence fails. A shell run with a file containing 'never reached' plus another line gives exit 0 from grep -v. The fixture has no .out.expected, so the goldens harness skips it, and backend parity cannot see a failure both backends share. Fix with `! grep -q`; do not delete the gate.

- **4400-4400** (P4-9, T2-weak-oracle): The cancel-on-fail binary's exit status is dropped with `|| true` (the same at line 4417), while the fixture promises a non-zero exit.
  - Evidence: m8x_10_nursery_cancel_on_fail.kai header: 'the program exits via the nursery's re-raise (... banner + non-zero exit)'. Exit 0 after printing the banner would pass.
  - Defence: Neither m8x_10 nor the eager fixture has .status.expected or a golden, so no gate asserts the absolute non-zero exit. The stderr banner check only partly implies it.

- **4635-4638** (P7-6, T2-weak-oracle): The message claims 'self-send + receive FIFO' but the check only greps for presence of 'hello' and 'world', in any order.
  - Evidence: Two independent grep -q calls; output 'world' then 'hello' (LIFO) passes. No golden for m8_7_actor_self_send.
  - Defence: Weak oracle confirmed: two independent greps accept either order, and m8_7_actor_self_send has no golden for any other harness to diff.

- **5232-5258** (P7-5, T2-weak-oracle): test-effects-stdout-specs greps one line per fixture although each output is deterministic. finally_nested_order claims 'innermost first, every scope's finally' but checks only '^inner A$'; finally_op_name_collision never checks the lifecycle finally line. Add .out.expected goldens.
  - Evidence: finally_nested_order.kai also prints 'outer B' and 'r=-1', and finally_op_name_collision.kai prints 'lifecycle 5'. Dropping or reordering those passes. Neither has a golden.
  - Defence: Weak oracle confirmed (add goldens). finally_nested_order and finally_op_name_collision have no .out.expected, so neither the goldens harness nor rc-leak-gate diffs them. The goldens of finally_return_order and finally_cancel_scope do not pin multi-scope unwind order.

- **5242-5242** (P286-7, T2-weak-oracle): examples/effects/finally_op_name_collision.kai claims the lifecycle finally and an op named finally coexist, but the gate only greps '^op 3$'.
  - Evidence: 'lifecycle 5' and 'r=9' are never checked, so a lifecycle clause that is silently dropped or shadowed by the op still passes. The fixture has no .out.expected.
  - Defence: Claim stands; add a golden. Only '^op 3$' is grepped and there is no .out.expected, so a dropped lifecycle clause goes unnoticed by this gate.

- **5243-5243** (P286-6, T2-weak-oracle): examples/effects/finally_nested_order.kai claims every skipped scope's finally runs, innermost first, but the gate only greps '^inner A$'.
  - Evidence: The fixture prints 'inner A', 'outer B', 'r=-1' and has no .out.expected. Skipping 'outer B' or reversing the order still passes. Backend parity only compares backends with each other.
  - Defence: Claim stands; add a golden. The Makefile row only greps '^inner A$', there is no .out.expected, and finally_return_order (which has a golden) covers one scope only, not nested unwind order.

- **5796-5805** (P7-4, T2-weak-oracle): Six of the eight unbox_phase2 fixtures have their output printed ('unbox run OK ... head -1') and never compared, so only exit status is checked.
  - Evidence: Only unbox_phase2_pow_idiv.out.expected and unbox_phase2_r8_let_in_interp.out.expected exist. arith, arith_real, cond, cond_real, match and match_scalar have no golden, so a wrong computed value passes.
  - Defence: Defect confirmed (add goldens). arith, arith_real, cond, cond_real, match and match_scalar have no .out.expected, so tools/rc-leak-gate.sh cannot compare their stdout either (it pins only the RC ledger). The fixtures just print. Structural greps in the same recipe check shape, not values.

- **5814-5938** (P7-1, T1-cant-fail): The 'boxed op survived inside body' negative greps in test-unbox-phase2 (5814-5819, 5829-5834, 5861-5872, 5883-5891, 5933-5938) can never match. Use c-probe.sh fn to extract the body, as test-tco-309 does.
  - Evidence: Emitted C (installed kaic2 0.210.2, same as VERSION) names the function 'int64_t kaiu_unbox_phase2_arith__arith_inner_loop(void) {', so the substring 'kaiu_arith_inner_loop' does not occur (grep -c = 0). The body is also multi-line, while grep matches one line, so '\{[^}]*kai_op_add\(' could not span it.
  - Defence: Defect confirmed (fix, do not delete). Emitted C (installed kaic2 0.210.2) names kaiu_unbox_phase2_arith__arith_inner_loop with a multi-line body, so the line-based greps cannot match; a mutant with an inserted kai_op_add( line still gives 0 matches. The operator names are stale too: the emitter writes kaix_op_*, so fixing only the symbol is not enough. The c-probe raw and return-signature checks inside the range work and must stay.

- **5814-5938** (P340-1, T1-cant-fail): All 13 negative greps of test-unbox-phase2 (no kai_op_add/mul/sub/div/lt/truthy/eq_v/pow_int inside the inner loop) cannot match, so the 'no boxed helper survived' claim of the arith, cond, arith_real, cond_real and pow_idiv fixtures is not checked.
  - Evidence: The regex is `kaiu_arith_inner_loop\(void\) \{[^}]*kai_op_add\(`. The emitted symbol is `kaiu_unbox_phase2_arith__arith_inner_loop` (module prefix), confirmed with the installed kaic2 0.210.2, where the unprefixed name occurs 0 times. grep is also line-based, while the body spans many lines. Use `tools/c-probe.sh fn` and then grep the body.
  - Defence: Finding holds. I emitted C with the installed kaic2 for arith and cond. The symbols are module-prefixed (kaiu_unbox_phase2_arith__arith_inner_loop) and the bodies are multi-line, so the line-based negative greps cannot match. The raw-binding probes still guard partially. Repair them with c-probe.sh fn rather than deleting them.

- **5814-5819** (X-gates-make-1, T1-cant-fail): The 'kai_op_add/kai_op_mul survived in arith_inner_loop' negative greps can never match.
  - Evidence: grep -E is line oriented but the pattern needs `{[^}]*kai_op_add(` on one line, while kc_fn_def (compiler/kir_c_fn.kai) prints ` {\n` and the body on later lines. The symbol is also module-prefixed: installed kaic2 0.210.2 emits `int64_t kaiu_unbox_phase2_arith__arith_inner_loop(void) {`, and grep -c 'kaiu_arith_inner_loop\(void\) \{' on that C is 0. kir_c*.kai contains no `kai_op_add`/`kai_op_mul` either. Fix by extracting the body with `c-probe.sh fn` and grepping the names the backend emits today.
  - Defence: Tried to defend and could not. Compiled the fixture with installed kaic2 0.210.2 (same as VERSION): it emits `int64_t kaiu_unbox_phase2_arith__arith_inner_loop(void) {` with the body on later lines, so the line-based, unprefixed regex matches nothing, even with a kai_op_add injected into the body. The intent is needed, so repair it (c-probe.sh fn with the module-prefixed name, and the operator names the backend emits today) rather than delete it. The raw-local probes do not cover a leftover boxed call.

- **5829-5834** (X-gates-make-2, T1-cant-fail): The cond_inner_loop negative greps (kai_op_lt, kai_op_truthy) can never match.
  - Evidence: Same two defects as X-gates-make-1: multi-line body against a single-line regex, and an unprefixed symbol `kaiu_cond_inner_loop`.
  - Defence: Emitted symbol is kaiu_unbox_phase2_cond__cond_inner_loop with a multi-line body, so both greps cannot match. Repair, do not just delete: the only other checks here are the raw-local probes for big and neq.

- **5861-5872** (X-gates-make-3, T1-cant-fail): The four arith_inner_loop_real negative greps (add, mul, sub, div) can never match.
  - Evidence: Same as X-gates-make-1. A boxed operation left in the body still passes; only the raw-local probes can turn this block red.
  - Defence: Emitted signature is `double kaiu_unbox_phase2_arith_real__arith_inner_loop_real(void) {` with the body below, so the four greps are inert. Only the raw double probes can fail. The intent is valid, so repair.

- **5883-5891** (X-gates-make-4, T1-cant-fail): The three cond_inner_loop_real negative greps (lt, truthy, eq_v) can never match.
  - Evidence: Same as X-gates-make-1.
  - Defence: Emitted symbol is kaiu_unbox_phase2_cond_real__cond_inner_loop_real with a multi-line body; the three greps cannot match. Repair rather than delete.

- **5933-5938** (X-gates-make-5, T1-cant-fail): The pow_idiv_inner_loop negative greps (kai_op_pow_int, kai_op_div) can never match.
  - Evidence: Same as X-gates-make-1. The preceding comment (issue #90) says these greps assert that no pow/div calls survived.
  - Defence: Emitted symbol is kaiu_unbox_phase2_pow_idiv__pow_idiv_inner_loop with a multi-line body; both greps are inert. The raw b/c probes and the stdout diff do not detect a leftover pow or div call. Repair.

- **6003-6005** (P7-2, T1-cant-fail): test-issue-892's 'boxing survived in loop_g body' check can never fire.
  - Evidence: The pattern requires 'static int64_t kaiu_..__loop_g(...) {...kai_int(' on one line. The emitted definition is 'int64_t kaiu_mono_arg_unbox_892__loop_g(int64_t p0, int64_t p1, int64_t p2) {' with no 'static' and a multi-line body; grep -c of the 'static int64_t ..loop_g' prefix is 0.
  - Defence: Defect confirmed (fix). The emitted definition has no 'static' and is multi-line; the grep matches 0 even on a mutant with kai_int(1) on the signature line. The emitter also writes kaix_int, not kai_int. The signature check above it still guards raw params.

- **6003-6005** (P331-1, H1-masked-gate): The negative gate 'boxing survived in loop_g body' for mono_arg_unbox_892 can never fire.
  - Evidence: grep -E is line-based, but the pattern needs 'static int64_t ...loop_g(...) {' and then kai_int( on the same line via `\{[^}]*kai_int`. kc_fn_def (stage2/compiler/kir_c_fn.kai:397-404) emits the signature followed by " {\n" and the body on later lines.
  - Defence: Defence fails. kc_fn_def emits the signature, then ' {\n', then the body, so the line-based grep -E cannot match. A shell snippet with a signature line and kai_int on the next line gave rc=1. Fix the gate (awk or a range match) rather than delete it, since the intent is real.

- **6003-6005** (X-gates-make-6, T1-cant-fail): The 'boxing survived in loop_g body' negative grep can never match.
  - Evidence: The pattern `static int64_t kaiu_mono_arg_unbox_892__loop_g\(.*\) \{[^}]*kai_int(f)?\(` requires signature and body on one line; the C printer puts the body on following lines. The test-issue-892 gate therefore never checks boxing in the hot loop.
  - Defence: Emitted C is `int64_t kaiu_mono_arg_unbox_892__loop_g(int64_t p0, ...) {`, with no `static` and the body on later lines, so the grep cannot match. Line 6001 checks only the spec signature of larger, not boxing in loop_g. Repair.

- **6084-6085** (P430-2, T2-weak-oracle): test-tco-309's 'count_down must not decref the scrutinee' check on issue_309_countdown greps for kaix_decref, which the C backend never writes into a function body.
  - Evidence: kir_c_ops.kai:192 and kir_c_fn.kai:60 emit drops as KD(...); kir_c_prog.kai:33 defines KD as kaix_internal_drop. 'kaix_decref' occurs in the compiler only in the native emitter. The rule3 gates grep for KD(r_xs_N); this one does not.
  - Defence: Claim holds. I emitted the C with installed kai 0.210.2: drops appear as KD(...), and kaix_decref is only written in thunks, FFI and vec paths. The assertion cannot fire on a scrutinee drop. Fix the pattern rather than deleting the lines.

- **6160-6163** (P7-8, T2-weak-oracle): perceus-1219 asserts the absence of 'tag variant' without first proving the RC ledger was printed.
  - Evidence: If the KAI_TRACE_RC report is missing or renamed, build/s2-1219boot.rc has no 'tag variant' line and the gate passes. Sibling gates test that the ledger line exists first.
  - Defence: Local gap confirmed: nothing in this recipe proves the ledger was printed. A missing report would be caught by perceus-812-tracer and rc-leak-gate, but a renamed 'tag variant' line would not. Fix by requiring the leaked= line.

- **6475-6480** (P7-3, T1-cant-fail): test-closure-spec-self-homonym's assertion that the homonym fns were not specialised can never fail: the regex omits the module prefix.
  - Evidence: KIR for the fixture shows 'fn kaiu_closure_spec_self_homonym__foldl(' and '..__fold_seeded('. The grep is '^fn kaiu_(foldl|fold_seeded)__cspec', which a specialisation named kaiu_closure_spec_self_homonym__foldl__cspec.. would not match (compare kaiu_collections__vec__foldl_loop__cspec__..).
  - Defence: Defect confirmed (fix). KIR for the fixture names the fns kaiu_closure_spec_self_homonym__foldl and __fold_seeded, and a module-prefixed cspec name does not match the regex. The output diff and two-backend run in the target remain useful.

- **6476-6479** (X-gates-make-7, T1-cant-fail): The closure-spec-self-homonym 'was specialised' check can never fire.
  - Evidence: The regex is `^fn kaiu_(foldl|fold_seeded)__cspec`, but root functions dump as `fn kaiu_closure_spec_self_homonym__foldl(...)` (installed kaic2 --emit=kir on the fixture). cspec_name (closure_spec_emit.kai:288-292) adds the same module prefix to specs, so a regression would print `kaiu_closure_spec_self_homonym__foldl__cspec__...`, which does not match. Only the stdout diff remains.
  - Defence: Ran --emit=kir on the fixture: the root fns dump as kaiu_closure_spec_self_homonym__foldl and __fold_seeded, and cspec_name (closure_spec_emit.kai) prefixes the module on specs, so `^fn kaiu_(foldl|fold_seeded)__cspec` can never match. The c/native stdout diff does not show whether a spec was made. Fix the prefix instead of deleting.

- **9174-9178** (P13-5, H1-masked-gate): test-native-check-runner's RC parity check passes when both trace lines are absent (empty equals empty).
  - Evidence: cl and nl come from `grep -oE leaked=... | head -1`; `[ "$cl" = "$nl" ]` then 'RC ${nl:-inert}'. Require non-empty values.
  - Defence: Ran it: both backends print leaked=106, so the line exists. An empty-equals-empty pass is pure masking; add non-empty checks, nothing to delete.

- **10036-10050** (P13-6, H1-masked-gate): The issue-1565 'no warning' and 'not reported unused' loops pass if kaic2 fails on the fixture, because only the absence of a grep match is checked.
  - Evidence: `if $(KAIC2) ... 2>&1 >/dev/null | grep -q '...'; then FAIL; fi` with no pipefail: a compile error or missing file yields no match. These fixtures have .out.expected files but this gate never builds or runs them.
  - Defence: The claim holds for this gate: a failing kaic2 gives no grep match and the loop passes. issue_1565_handler_alias_shadow is already compiled earlier under set -e. The other three fixtures are only caught elsewhere by the examples/effects corpus walk (tools/lib/corpus.sh), not by this gate.

- **10764-10766** (P13-8, H1-masked-gate): test-violations reports SKIP and exits 0 for a fixture with no golden.
  - Evidence: `else echo "violations SKIP $name (no golden)"`; all examples/refinements/*.kai currently have a golden, so this should be a failure.
  - Defence: Every examples/refinements/*.kai has a golden, so the SKIP arm only hides a lost one. Should fail instead.

- **10803-10805** (P13-9, H1-masked-gate): test-attributes reports SKIP and exits 0 for a fixture with no golden.
  - Evidence: Same shape as test-violations; all examples/attributes/*.kai currently have a golden.
  - Defence: Every examples/attributes/*.kai has a golden. Should fail instead of SKIP.

- **10981-11008** (P13-11, T2-weak-oracle): test-home-tu-partition claims to assert every decl-to-TU case but asserts only three of them; the imported pub fn, mono spec and lambda placements are unchecked. The comment also says a root private fn lands in __root__.c while the assertion requires main.c.
  - Evidence: Only assert_tu calls: root pub fn -> main.c, root private fn -> main.c, fn main -> __root__.c (11000-11002). The comment (10981-10989) lists lib__widget.c, the mono spec and lambdas; the fixture header lists seven cases. An empty widget TU that still links would pass.
  - Defence: Only three assert_tu calls. The final run is a whole-program build, not a link of the split stream, and test-modular-build does not include this fixture, so widget, mono and lambda placements are unchecked. The comment and fixture header disagree on where the private fn lands versus lambdas and specs. Strengthen or trim; do not delete the gate.

## `stage2/compiler/emit_native_fn.kai`

- **1109-1113** (P58-13, E1-swallowed): A store to an unbound register only prints to stderr and drops the store. It does not fail the module.
  - Evidence: nemit_load_reg (965-968) uses nemit_unsupported, which calls native_ctx_fail so emit_object refuses the module. This arm does not, so a lowering bug yields an object that is missing a store. It should use nemit_unsupported.
  - Defence: Registers are all collected before emission, so an unbound store is a lowering bug. nemit_load_reg fails the module for the same case. I found no legitimate unbound store (git log -S gives only the original walk commits). Making it fail could reject a program that today only warns, so check with the gates.

## `stage2/compiler/ffi_layout_check.kai`

- **130-134** (P73-7, E1-swallowed): The results of deleting and writing kai_ffi_check.c are discarded. A failed write leaves no layout check (or a stale one) without any diagnostic.
  - Evidence: `let _ = __file_delete(path)` and `let _ = __file_write(path, text)`. The driver side (tools/kai/cli_ffi_check.kai) reads this file as the check source. emit_c_shims.kai:84 writes kai_ffi.h the same way. The failure path was not reproduced.
  - Defence: The delete discard is justified, since a missing stale file is expected. No reason found to discard the write result beyond the same pattern in emit_c_shims: cli_ffi_check.run returns Ok when the file is absent, so a failed write skips the check. The stale-file half is not reachable from the driver, which writes under the build tmp dir. Practical impact is very small; failure path not reproduced.

## `stage2/compiler/kir_c_fx_trmc.kai`

- **150-153** (P121-19, E1-swallowed): A cons step with a number of heads other than one silently builds the cell with kaix_unit() as its head instead of failing the build.
  - Evidence: `_ -> "kaix_unit()"`. The native path (emit_native_trmc.kai ntrmc_head_val) falls back to a null pointer, so the backends also differ. The state is a frontend invariant violation; no reachable input found.
  - Defence: A builtin cons has one non-hole argument, so the wildcard is unreachable in valid KIR and would only hide an invariant break. The native twin also falls back silently, to null. A match arm is still required, so this is a swap to kc_unsupported with no lines saved.

## `stage2/compiler/kir_c_ops_calls.kai`

- **173-186** (P121-25, E1-swallowed): An arity mismatch in a runtime-core call silently truncates the argument list, while the sibling kc_raw_args fails the build.
  - Evidence: Line 185 `[] -> []` when parameters remain but arguments do not, compared with line 128 `kc_unsupported("raw call arity mismatch")`. Extra arguments are also dropped. No reachable input found.
  - Defence: The typer schemes are built from the same rcore_table, so a short argument list is unreachable, and truncating would only hide an invariant break, unlike kc_raw_args. The arm is needed for exhaustiveness, so it becomes kc_unsupported with no lines saved.

## `stage2/compiler/kir_c_ops_vec.kai`

- **114-118** (P121-32, E1-swallowed): kc_rec_pairs stops at the first malformed (value, name) pair and emits a shorter record instead of failing.
  - Evidence: `_ -> (list_reverse(vs), list_reverse(ns))` accepts any leftover, while kc_bit_names (line 80) fails the build for a non-literal name. The element count n is still passed to the runtime.
  - Defence: The wildcard also serves as the normal empty-list base case, so it cannot simply go. Accepting leftovers is unreachable, since lower_vec_rec_pairs always builds (value, name) pairs, and the native twin fails on a malformed pair. The fix splits the arm and saves no lines.

- **208-211** (P121-31, E1-swallowed): kc_static_idx prints index 0 when the index of a static fixed-vec read is not a literal.
  - Evidence: `_ -> "0"`, while the other malformed shapes in this file call kc_unsupported. Lowering is expected to set dyn for non-literal indexes; no reachable input found.
  - Defence: A non-dyn index always comes from fixed_vec_idx_atom, which yields only KIntV, so the wildcard is unreachable. A match arm is still required, so it becomes kc_unsupported. Note that fixed_vec_idx_atom itself also maps non-literals to 0.

## `stage2/compiler/kir_lower_scalar.kai`

- **35-38** (P139-23, E1-swallowed): fixed_vec_idx_atom turns any non-literal index into slot 0 instead of failing.
  - Evidence: `_ -> KIntV(0)`. Callers in kir_lower_forms.kai use it on the static path, relying on the typer to have proven a literal. No reaching input found; it should panic like kir_unsupported.
  - Defence: The fallback is latent only. infer_ops.kai:849-851 emits MkFixedVecGet only for an in-range EInt literal, and dynamic indexes use the _dyn mark (the write path checks `dyn`). Nothing needs the value 0; a panic would be the honest arm.

- **272-283** (P139-28, E1-swallowed): A missing LamInfo prints a line to stderr and lowers the lambda to unit, so the build continues with a wrong program.
  - Evidence: `None -> { eprint(..) LRes(KUnitV, st) }`, while kir_unsupported in the same file panics. examples/llvm/nested_lambda_with_mailbox.kai:9 records such a stray message having occurred. No current reaching input found.
  - Defence: The defect is real as a latent path: eprint, then KUnitV, and lowering continues. kir_lower_fns.kai:621-628 uses the same eprint-and-continue pattern, but I found no reason that requires continuing. No reaching input; the example comment refers to the old LLVM emitter.

## `stage2/compiler/resolve_program.kai`

- **704-712** (P202-5, T2-weak-oracle): `rst_call_reaches_decl` claims a call carries its id, but only checks that the body is some ESym. It should compare the symbol with rst_id("helper", None).
  - Evidence: rst_is_sym returns true for any Some(s). A resolver that stamps `helper` with a wrong declaration or builtin id would pass. The failure text is 'a call to a declaration does not carry its id'.
  - Defence: The oracle only checks that the body is some ESym. The claim is broader than the real gap: rst_root_shadows_module and rst_root_reaches_module compare the home of the stamp, so a wrong home would fail there. A wrong declaration in the same home would still pass. This is a strengthening, not a removal.

## `stage2/compiler/symtab_test.kai`

- **385-390** (P211-11, T2-weak-oracle): The core-visibility gate passes on any result other than URSym and has no positive control.
  - Evidence: `URSym(_) -> false; _ -> true`. A `ru_value_in` that resolved nothing at all, or returned URCands for the user helper, would pass. The fixture declares a core fn `other` that is never looked up. The expected result is URUnres for `helper` and URSym for `other`.
  - Defence: The finding holds: any non-URSym result passes, including URCands naming the user helper, and 'other' is never looked up. A grep of symtab_test and the Makefile found no other gate asserting core visibility. The test should be strengthened, not deleted.

## `stage2/llvm/llvm_emit.h`

- **511-516** (P229-26, E1-swallowed): A failed KAI_NATIVE_DUMP_IR write is discarded: no dump and no message.
  - Evidence: ir_err from LLVMPrintModuleToFile is disposed without being printed, and the return value is ignored.
  - Defence: The LLVM error is disposed unprinted. 'Never affects the emitted object' justifies not failing the build, not staying silent. The fix is to add a message; nothing is removable.

## `stage2/tests/segment_switch_test.c`

- **50-50** (P262-20, T2-weak-oracle): 'segment-side state survives' only checks n > 0 && acc > 0.5, although the exact accumulator is computable.
  - Evidence: A switch that corrupts the callee-saved FP register to any other value above 0.5 passes. The caller side (lines 90-92) recomputes the exact value; the segment side should do the same.
  - Defence: The weak oracle holds: acc > 0.5 accepts almost any corruption, while the caller side recomputes exactly. The check must not be deleted; strengthen it by recomputing with scale().

## `stage2/tests/test_intervals.kai`

- **231-233** (P262-32, T2-weak-oracle): 'ival_int_min and ival_int_max agree on the same value' passes even if min and max are swapped or either returns any one of its arguments.
  - Evidence: It only checks min(n,n) == n and max(n,n) == n. Distinct arguments with exact results would pin them.
  - Defence: min(n,n) == n cannot see a min/max swap. Also, this check block is not run by the Makefile's 'kai test'. The join test would catch a swap.

## `stage2/tests/test_util.kai`

- **149-174** (P265-3, H2-unrun-or-rerun): The six `check` property blocks are never run by any gate. The only runner uses `kai test`, which does not execute check blocks. Run them with `kai check` in test-compiler-units, or drop them.
  - Evidence: stage2/Makefile:7553 runs `../bin/kai test tests/test_$t.kai`. docs/info/testing.md separates `kai test` from `kai check` (run property blocks). Reproduced with the installed kai on a scratch file holding one test and an always-false check: `kai test` printed '1/1 tests passed', rc=0. No Make target or CI step runs `kai check` on stage2/tests.
  - Defence: The finding stands, and the fix is to run the blocks, not delete them. With the installed kai, `kai test` on a file with an always-false check passed 1/1 and never ran the check; `kai check` reported the counterexample. I found no `kai check` on stage2/tests in either Makefile, tools or CI. `kai check` on a copy of this file passes 6/6, so adding it to the gate is cheap. Note that the printed counterexample run returned through a pipe, so I did not verify the exit status of a failing `kai check`.

## `stdlib/core/option.kai`

- **240-250** (P466-5, T2-weak-oracle): "or_else does not call f on Some" only checks the returned value. Make the thunk panic so a call is detected.
  - Evidence: An or_else that evaluated f() eagerly and then returned `o` still yields Some(7) and passes, because the thunk `Some(0)` is pure.
  - Defence: The test must stay, since it is the Some-arm test for or_else. The weak-oracle claim is correct: a thunk returning Some(0) cannot reveal an eager call. Only change the thunk (to panic).

- **321-331** (P466-7, T2-weak-oracle): "ok_or_else does not call f on Some" only checks Ok(3). Make f panic.
  - Evidence: An implementation that always evaluated f() and discarded it on Some would pass.
  - Defence: Keep the test, since it is the only Some-arm test of ok_or_else. The oracle is weak as claimed: only the thunk needs to change to a panicking one.

## `tests/cache_trim.sh`

- **185-191** (P481-6, H1-masked-gate): Any failure of the native probe build is reported as 'skip native race (no LLVM)', so a broken native build skips the native race and the script still passes.
  - Evidence: The if tests only the build status plus the absence of 'native backend unavailable'; every other error takes the else branch and does not touch fail. tests/broken_import_paths.sh:25-31 does it correctly: it skips only on the 'not built' message and fails otherwise.
  - Defence: Any non-zero native build falls to 'skip (no LLVM)' without touching fail. The legitimate no-LLVM cases are identifiable by message (cli_compile.kai:249 and :278), as broken_import_paths.sh does, so the broad skip is not needed.

## `tests/ffi_header.sh`

- **23-28** (P481-7, H1-masked-gate): A native build of a trivial probe that fails for any reason drops 'native' from the backends and prints SKIP, and the script exits 0.
  - Evidence: `if "$KAI" build --backend=native ... >/dev/null 2>&1` discards stderr, so the cause is never inspected. A native-backend regression on a runner with libLLVM stays green. Compare broken_import_paths.sh:25-31.
  - Defence: Output is discarded and any failure drops the native backend with SKIP. The script runs from Makefile:869 and stage2/Makefile:11511. The no-LLVM message could be matched instead.

## `tests/fmt_fixtures.sh`

- **37-40** (P482-4, T2-weak-oracle): An input fixture with a missing or misnamed .expected.kai is skipped and the gate still passes.
  - Evidence: The branch prints SKIP and continues without incrementing fail. Every input currently has its expected file, so failing here would cost nothing.
  - Defence: Every input.kai in examples/fmt and examples/fmt/width has its expected file (checked by loop). No intentional golden-less input exists, so the SKIP has no use.

- **102-108** (P482-3, H1-masked-gate): A formatter panic is counted as a SKIP 'unsupported subset'.
  - Evidence: The skip condition is `grep -q "kai fmt:"` on stderr. The only strings with that prefix in stage2/compiler are panic() calls (fmt.kai:240, fmt_expr.kai:370-479, fmt_form.kai:171-174), and `kai fmt --help` says a file is refused only when it does not parse.
  - Defence: The only 'kai fmt:' strings in stage2/compiler are panics, and help says only unparseable files are refused, so the SKIP can only hide a panic. fmt_tree would still fail on these files. Lines go away with P482-1.

## `tests/guard_interfaces.sh`

- **31-33** (P483-17, T2-weak-oracle): A 'moves' case passes when the mutated library produces no digest at all, for example when the mutation makes it unparseable or kaic2 crashes.
  - Evidence: digest() is `kaic2 ... 2>/dev/null | grep | cut`, so failure yields an empty string with status 0; empty differs from $base. Only the base digest is checked for emptiness (line 39). Require a non-empty $d.
  - Defence: An empty digest differs from base and passes a 'moves' case. I ran a scratch copy with the installed 0.210.2 kaic2: all 22 mutations currently yield a non-empty digest, so requiring one would not break the gate.

## `tests/guard_memo.sh`

- **145-151** (P484-5, T2-weak-oracle): The shadow scenario only checks that the string 'guard memo differs' is absent. It ignores the run's exit status and never shows that shadow mode compared any hit.
  - Evidence: The claim is 'a hit also runs the check and must match it'. If KAI_GUARD_MEMO=shadow were treated as off, or the run crashed, the grep finds nothing and prints ok. cli_guard_memo.kai:148 is the only producer of the string. shadow.rc and shadow.n are written and never read.
  - Defence: The finding holds. grep for KAI_GUARD_MEMO=shadow and 'memo differs' in tests, Makefiles and CI finds only this block. shadow.rc and shadow.n are never read, so shadow treated as off, or a crash, still prints ok. The scenario itself must stay; it needs a stronger oracle. Confirmed by reading cli_guard_memo.kai replay and shadow.

## `tests/kai_test_jobs.sh`

- **76-76** (P484-6, T2-weak-oracle): The header says each spelling (-j <n> and -j<n>) must be reached, but peak reaching 2 is asserted only for '-j 2'.
  - Evidence: Line 75 checks peak_seen -eq 2 after '-j 2'. After 'run "-j2" 2 -j2' only the upper bound is checked, so parsing -j2 as -j1 still passes.
  - Defence: The finding holds. cli_test.kai:87-88 is the only -jN parser, and grep finds no other test that passes -jN with a digit. Line 76 only checks the upper bound, so reading -j2 as -j1 passes. Rejecting the flag would still fail through the exit status.

## `tests/migrate_fixtures.sh`

- **39-42** (P484-8, H1-masked-gate): An input fixture with no .expected.kai is skipped and the gate still exits 0. It should fail.
  - Evidence: SKIP neither increments fail nor counts. Deleting or misnaming an expected file drops that fixture silently. Every current input in examples/migrate has its expected file, so the hole is latent.
  - Defence: The finding holds. SKIP does not count as a failure. Listing examples/migrate shows every *.input.kai has its expected file and no marker asks for a skip, so the hole is latent.

## `tests/namespace_matrix_classes.sh`

- **49-52** (P485-9, T2-weak-oracle): The drift check cannot detect a removed class for generic names, because it greps the whole design doc for the bare word.
  - Evidence: 'grep -qF' for 'type', 'effect', 'unit' or 'Kind' matches any prose occurrence, so deleting those classes from section 2 of docs/namespaces-design.md still passes.
  - Defence: The finding holds. grep -qF searches the whole design doc, so common words such as type, effect, unit and Kind still match after their section 2 rows are deleted.

## `tests/native_cache_retry.sh`

- **27-32** (P485-2, T2-weak-oracle): The test claims a failed hold retries, but never shows that the hold failed or that a retry ran.
  - Evidence: It checks only exit 0 and output 'retry-ok'. If run_prehold_hook() were no longer called (cli_native.kai:193 and :323), or a trimmed cache simply re-emitted before the hold, it still passes.
  - Defence: The finding holds. KAI_PREHOLD_HOOK is used only by this test (git grep). With run_prehold_hook() gone, PRELINK trimming alone is survived by the held objects and the test still passes. Nothing asserts that the hold failed.

## `tests/native_includes.sh`

- **75-77** (P485-3, T2-weak-oracle): 'unchanged compiles nothing' compares two readings of the compile counter without ever requiring the counter to be above zero.
  - Evidence: The cc shim logs only invocations containing -MF. If the driver stopped passing -MF (cli_cdeps.kai:25), before and after are both 0 and the check passes while recompiling every time.
  - Defence: The finding holds. The cc shim counts only -MF invocations (cli_cdeps.kai:25 emits it), and nothing requires the count to be above zero. The check catches recompilation only while the shim is actually reached with -MF.

## `tests/src_entry.sh`

- **2-9** (P487-1, T2-weak-oracle): The header says `kai build` and `kai run` of a non-entry file resolve modules from the entry's directory, but no check builds or runs a non-entry file. Only `typecheck` is applied to one.
  - Evidence: Checks at lines 52-69 are: run (entry), test, typecheck tests/math_test.kai, mutate, run ./tool, and run/build/test of the dependent package. A regression in build/run of a non-entry file would pass. Wired at Makefile:867.
  - Defence: Real gap: fix by adding a check or narrowing the header, do not delete it. Lines 52-69 only typecheck a non-entry file; build and run are applied to the entry or the dependent package. I searched tools/test-packages.sh, src_layout_imports/check.sh (test only) and grepped for entry = "src" fixtures, and found no build or run of a non-entry file.

## `tests/stdlib/decimal_test.kai`

- **40-47** (P487-7, T2-weak-oracle): The test is named 'div rounds to the requested scale', but decimal.div truncates, and none of the cases tells the two apart.
  - Evidence: stdlib/decimal.kai:219 is `raw: num / den`, and its doc says truncation drops digits beyond target_scale. 10/3 at scales 4 and 2, -7/2 and 10/2 give the same results under rounding and truncation. Rename the test and add a case such as 2/3.
  - Defence: Fix, do not delete. decimal.div computes num / den and its doc says truncation. None of the four cases differs between truncation and rounding, and decimal_test.kai has no other division case that would.

## `tests/stdlib/http_loopback_test.kai`

- **347-348** (P487-9, T2-weak-oracle): The two asserts meant to prove that both differently-cased Authorization headers survive are the same check.
  - Evidence: has_header (lines 44-45) lowercases both the request and the name, so dropping either duplicate header still passes. Assert the exact header lines or values 'a' and 'b'.
  - Defence: has_header lowercases both sides, so lines 347 and 348 are the same check. tests/http_redirects.py:57 does assert both values with get_all (run by test-http-redirects), so coverage exists elsewhere, but these asserts still do not prove what they appear to. Fix by asserting exact lines.

## `tests/stdlib/json_test.kai`

- **62-62** (P487-19, T2-weak-oracle): Under 'decode rejects leading zeros', rejects("1.5e01x") passes only because of the trailing x.
  - Evidence: A leading zero in an exponent is legal JSON, so the rejection comes from 'x' and says nothing about leading zeros. A decoder that mishandled e01 would still pass.
  - Defence: A leading zero in an exponent is legal JSON, so only the trailing x causes the rejection. Fix, for example by asserting that 1.5e01 decodes.

- **341-341** (P487-18, T2-weak-oracle): The unbalanced deep-object rejection never tests unbalanced nesting, because the built string starts with '1'.
  - Evidence: repeat_str(s, n, acc) returns acc ++ s ++ s... (line 22), so repeat_str("{\"a\":", 1000, "1") is `1{"a":{"a":...`. It is rejected as trailing text after the number 1. A decoder that accepted unclosed objects would still pass.
  - Defence: Confirmed by reading repeat_str: it returns acc followed by the copies, so the input starts with 1 and is rejected as trailing text. Fix the assert, do not delete it.

## `tests/test_deps.sh`

- **43-45** (P493-12, T2-weak-oracle): The '--list ran a block' check greps for a 'SIDE EFFECT' marker that no fixture in tests/test_deps prints.
  - Evidence: grep -rn 'SIDE EFFECT' tests/test_deps* finds only line 43 itself. Only the summary and status record patterns can ever match, so a --list that executed block bodies without emitting those records would pass. Add a block that prints the marker.
  - Defence: Defect confirmed; the check itself must stay. No file under tests/test_deps prints SIDE EFFECT, so that alternative can never match. The summary and status patterns still work. Add a printing block; do not delete the check.

- **62-63** (P493-13, H1-masked-gate): The plain run is followed by `|| true` and the check expects zero deps records, so a run that fails or prints nothing passes.
  - Evidence: Line 62 discards the status and stderr; line 63 compares `grep -c '"type":"deps"'` with 0, which holds for an empty plain.out.
  - Defence: Defect confirmed; the check itself must stay. The plain run discards status and stderr, and a zero count holds for empty output. No fixture fails on purpose (the earlier runs of the same package run under set -e without `|| true`), so nothing justifies the mask.

## `tools/check-attribution-trailers.sh`

- **26-32** (X-gates-shell-4, H1-masked-gate): `for c in $(git rev-list "$base..$head")` loses git's status. A bad or unfetched SHA gives zero iterations and an OK verdict.
  - Evidence: Reproduced in a scratch git repo: `check-attribution-trailers.sh deadbeef cafebabe` prints 'fatal: ambiguous argument' and then 'check-attribution-trailers OK', rc=0. Fix: assign the rev-list to a variable first so set -e sees the failure.
  - Defence: set -e does not see a failing command substitution in a for word list, and nothing else validates base or head. The caller, tier1.yml:98, checks out with fetch-depth 0, which makes a bad SHA unlikely in CI but does not make the construct needed. Verified by reading.

## `tools/closure-shape-gen.sh`

- **196-205** (X-gates-shell-6, H1-masked-gate): The parity run is `|| true` and only a 'SKIP' line is treated specially. Any other early failure leaves no FAIL lines, so diverge is empty and the matrix passes without running anything.
  - Evidence: Reproduced in scratch with BACKEND_PARITY_SHARD=bad: parity.log holds 'test-backend-parity FAIL - ... is not I/N', yet the script prints 'generated=256 compile=256 diverge=0', rc=0. Fix: require the parity summary line, or a nonzero status with FAIL lines.
  - Defence: The '|| true' is needed because parity exits nonzero on divergence, but nothing requires the run to have happened. report() computes compile = n - nocompile from the generated files, so an empty log gives diverge=0. The only caller is test-closure-shape-matrix in stage2/Makefile. Requiring the parity summary line keeps the intent. Verified by reading.

## `tools/core-defer-gate.sh`

- **18-27** (P493-11, T1-cant-fail): expect_none passes when the probe fails to compile: emit pipes kaic2 into `grep -c` and ignores kaic2's status, so a failed compile counts as 0 references.
  - Evidence: `set -u` only, no pipefail. A scratch run with KAIC2=/usr/bin/false failed only the three expect_some probes; all five expect_none probes passed. A probe that stops typechecking is therefore reported as green while the others pass. Check kaic2's exit status.
  - Defence: Defect confirmed; the gate itself must stay. In a scratch copy with KAIC2=/usr/bin/false only the three expect_some probes failed and all five expect_none probes passed. The script has no pipefail and no status check.

- **18-27** (X-gates-shell-1, H1-masked-gate): emit() pipes kaic2 into `grep -c` and drops the compiler's status. expect_none treats a crash or type error (count 0) as 'no Eq/Ord impl emitted'.
  - Evidence: Reproduced in a scratch copy with stage2/kaic2 replaced by `exit 139`: only the 3 expect_some probes FAIL; all 5 expect_none probes pass silently. A crash specific to those programs would leave the gate green. Fix: check kaic2's status before counting.
  - Defence: The masking finding stands; the code itself stays. Here slop means no justification was found for the masking. All 8 probes are valid programs, so a nonzero kaic2 status is never expected, and the stderr file is kept but never checked. The gate is run from stage2/Makefile (test-core-defer). expect_some still catches a total crash, so the gap is limited to the expect_none programs. Verified by reading.

## `tools/core-full-gate.sh`

- **13-13** (P496-10, H1-masked-gate): A missing stage2/kaic2 makes the gate exit 0 with SKIP, and its Make target declares no kaic2 prerequisite, so `make test-core-full` on an unbuilt tree succeeds without checking anything.
  - Evidence: Makefile:291-292 `test-core-full:` has no prerequisites. The sibling core-ops and typed-cut targets depend on $(TARGET).
  - Defence: test-core-full has no prerequisite, so a standalone run on an unbuilt tree exits 0. In tier0 the earlier kaic2-dependent gates build it first under serial make, and CI uses a prebuilt artifact, so exposure is standalone use. The fix is to fail instead of SKIP.

## `tools/core-ops-gate.sh`

- **58-89** (X-gates-shell-2, H1-masked-gate): A --full-core build failure is counted as `skip`, and the verdict only requires total>0 and fail=0, so the gate passes with zero operations built.
  - Evidence: Reproduced with a stub kaic2 that answers --guard-core-inputs and crashes on every compile: 'core-ops OK - 0 of 21 operations built pruned and ran; 21 skipped', rc=0. Fix: require pass>0 or pin the expected skips.
  - Defence: Skipping an operation that does not build whole is intended (header: 'whenever it builds with the whole core'). Passing with pass=0 has no rationale, and the final check only tests total>0 and fail=0. core-full-gate.sh would catch a total full-core breakage for a trivial program, but not per-operation ones. A pass>0 floor keeps the intended skips. Verified by reading.

- **86-89** (P496-9, H1-masked-gate): The gate only requires that some operation was found and none failed. If every operation is skipped it prints OK with 0 built.
  - Evidence: Lines 58-59 count any failure of the --full-core build as a skip. Line 87 checks `total > 0`, and line 88 `fail == 0`. There is no floor on `pass`.
  - Defence: Defect real: only total>0 and fail==0 are required, so all operations skipped prints OK with 0 built. core-full-gate would catch a wholly broken full core, but not a per-probe breakage such as a bad edition flag. Add a floor on pass.

## `tools/evidence-frame-gate.sh`

- **27-48** (P496-1, T1-cant-fail): Both greps look for `kai_evidence_lookup_*` in emitted C, but the emitter writes `kaix_evidence_lookup_*`, with the effect label held in a separate `eff_` variable. Both counts are always 0, so the gate passes whatever dispatch is emitted. Fix the patterns and add a positive control.
  - Evidence: Lines 35-36 grep `kai_evidence_lookup_node_l(KAI_EFF("Cell"))` and `kai_evidence_lookup_node_by_id`. stage2/compiler/kir_c_fx_ops.kai:59-68 and :92 emit `const char *eff_ = KAI_EFF(..); ... kaix_evidence_lookup_node_l(eff_)` and `kaix_evidence_lookup_node_by_id(...)`. grep found no `kai_evidence_lookup` string in any stage2/compiler/*.kai. A synthetic emitted line piped through both patterns matched 0.
  - Defence: Defect is real; fix it, do not delete. kir_c_fx_ops.kai:55-95 emits kaix_evidence_lookup_* with the label in eff_. I ran the installed kaic2: the emitted C holds kaix_evidence_lookup_or_default_l, and both gate patterns count 0. No other kai_evidence_lookup string exists in the compiler. The fix must also cover the lookup_or_default form.

## `tools/field-types-gate.sh`

- **39-41** (P496-16, H1-masked-gate): The per-file command ends in `exit 0` and keeps only `^untyped field` lines, so a compiler crash or panic on a corpus file looks the same as a clean file.
  - Evidence: `2>&1 >/dev/null | grep "^untyped field" | sed ...; exit 0` discards the kaic2 status.
  - Defence: Defect real but narrow. 'exit 0' and ignoring status 1 are needed for rejected programs and xargs, but a panic or signal is indistinguishable from a clean file. Fix by distinguishing crash statuses, not by removing lines.

## `tools/gen-runtime-bc.sh`

- **199-203** (P498-4, E1-swallowed): A failed wasm bitcode compile deletes the outputs and returns 0 with no message of its own, also abandoning the remaining wasm targets.
  - Evidence: `|| { rm -f "$_gw_bc" "$_gw_inl" "$_gw_stamp"; return 0; }`. Lines 48-49 promise non-zero when clang is present but the compile failed.
  - Defence: A compile failure removes the current target's files and returns 0, skipping the remaining targets, against the EXIT comment. Clang's stderr still shows, so it is not fully silent. The only documented skip is for a missing sysroot, and build-release.sh copies wasm bitcode only if present.

- **301-311** (P498-5, H1-masked-gate): The context-switch soundness gate is skipped silently when llvm-nm cannot be resolved, and an llvm-nm that errors counts as a clean result.
  - Evidence: `if [ -n "$LLVM_NM" ]` has no else. `"$LLVM_NM" "$bc" 2>/dev/null | grep -qE ...` treats no match, including empty output from a failure, as pass.
  - Defence: No else branch when llvm-nm is unresolved, and a failing llvm-nm reads as clean. I found no other check for swapcontext or kai_seg_switch in the bitcode; tls-hoist-gate covers a different property.

## `tools/mutate-known-equivalent.txt`

- **21-47** (X-baselines-1, H2-unrun-or-rerun): The line-keyed suppressions have drifted from their sources, so they no longer point at the sites their reasons describe. Re-key them, or delete the ones that cannot be re-justified, and fail the run on an entry that matches no mutation site.
  - Evidence: string.kai:67 is `""")]`, :95 and :282 are blank, :172 and :439 are doc text, :251 and :332 are `}`, :424 is a comment, and :157 is `if lo == 0` in a trim function (reason says `n == width`). type_scope.kai:67 is `cores,`; the DTest arm is at :131. The file was last tuned before the string.kai edits of 2026-11-24/25. cli_mutate.kai `equivalent` only looks entries up per site and never reports unused ones.
  - Defence: Drift confirmed: type_scope.kai:67 is now `cores,` (the DTest arm is at line 131), and the string.kai keys point at blanks, braces, docs or unrelated guards. Re-key, do not delete: the `w <= 0` equivalences still exist at string.kai 248, 311, 431 and 621, and tests/stdlib/README.md (sed workflow and table) relies on the file. The loader only looks entries up per site and never reports unused ones. Searched cli_mutate.kai, README, docs/info/mutate.md and CI.

## `tools/native-cgen-quality-gate.sh`

- **29-91** (P514-1, H1-masked-gate): The spill-ratio gate looks for the symbol rb_tree__insert_loop, but the native backend emits kaiu_rb_tree__insert_loop. The slice is empty, the gate prints SKIP and exits 0. Fix the symbol name and make a missing symbol a failure.
  - Evidence: Built examples/perceus/rb_tree_bench.kai with kai 0.210.2 native: nm shows _kaiu_rb_tree__insert_loop. Running a scratch copy of the gate printed 'SKIP — could not isolate _rb_tree__insert_loop (found 0 lines)' with rc=0. The objdump pattern <rb_tree__insert_loop>: cannot match <kaiu_rb_tree__insert_loop>: either. The target is registered in stage2/test-registry.txt:234 (native-gates-1).
  - Defence: No defence found. Ran a native build (kai 0.210.2, KAI_NATIVE_OPT=2) in scratch: the symbol is _kaiu_rb_tree__insert_loop and the '^_rb_tree__insert_loop:' slice matches 0 lines, so the gate always SKIPs. It is wired as native-gates-1. With the corrected name the default build reads 861/2863 = 30% and CGLEVEL=0 reads 2311/4831 = 47%, so a 33% ceiling still discriminates, though the margin is thinner than the 23% the comment states. x86-64 ceiling not checked.

## `tools/native-perf/inline-gate.sh`

- **95-95** (P514-3, H1-masked-gate): The hot-call count comes from '$DISASM "$BIN" | grep -cE ... || true' with no pipefail. A failing or empty disassembly counts 0 calls and prints OK.
  - Evidence: Script uses 'set -eu' only (line 27). The pass condition is CALLS <= THRESHOLD, so 0 passes. native-cgen-quality-gate.sh:73 does check the disassembler status.
  - Defence: Read the script: 'set -eu' only, '|| true' on the pipeline, and pass means CALLS <= 50, so a failed or empty disassembly passes. The later KIR mask check and CPU backstop do not measure hot-path calls.

## `tools/ncore-prekey-gate.sh`

- **33-37** (P514-2, H1-masked-gate): If neither cold build caches a core object the gate reports SKIP and exits 0, with no check that the native backend is absent. A regression that stops core-object caching altogether passes.
  - Evidence: The only condition is [ -z "$ka" ] || [ -z "$kb" ] followed by exit 0. Sibling gates distinguish 'native backend unavailable' from failure (native-cgen-quality-gate.sh:67).
  - Defence: The SKIP itself is needed (test-ncore-prekey is not guarded by KAI_LLVM, so a C-only build caches nothing), but it must be conditioned on the backend being absent. Partial cover elsewhere: stage2 test-native-core-obj and examples/cache/ncoreobj_*.sh assert the cached object, but they drive kaic2 directly with --core-cache-dir, not through bin/kai.

## `tools/nscol-run.sh`

- **81-88** (P517-2, H1-masked-gate): A missing or empty golden passes. needle_in gets an empty needle and grep -qF "" matches any non-empty output. The testsym loop (lines 128-132, then return 0) and check_diag (lines 155-157, missing DIAG.expected) pass the same way. The fix is to require a non-empty golden.
  - Evidence: worker calls the check inside `if ! why=$(...)`, so set -e is off. A scratch repro of both shapes with a missing file printed PASSES. All goldens declared in the matrix exist today, so this is latent.
  - Defence: Partly guarded: tests/namespace_matrix.sh lines 106-109 (in FAST_GATES) fails when a golden for a matrix axis, including DIAG.expected, is missing. Nothing found checks for an empty golden, so an empty needle still passes. Latent hole; the fix adds a non-empty check and removes nothing.

## `tools/partition-linearity-gate.sh`

- **44-48** (P517-7, H1-masked-gate): allocs discards kaic2's exit status through the pipe. If the generated module stops checking but the ledger is still printed, the gate measures the failing run and can report OK.
  - Evidence: The script uses only set -u, with no pipefail or rc check. The only validation is that a number was extracted and that d1>0. nest-alloc-gate.sh:38-40 does check the status. Found by reading, not run.
  - Defence: Confirmed with the installed kaic2: a --check that fails with rc=1 still prints alloc_total. The pipe drops that status and no other guard exists beyond digits and d1>0. The fix is a status check like nest-alloc-gate.sh:38-39.

## `tools/pattern-shape-gen.py`

- **845-852** (P517-10, T2-weak-oracle): run_class never reads the generated binary's exit code and ignores extra output lines. A backend that prints every expected line and then crashes, or prints more, counts 0 diverging.
  - Evidence: run.returncode is not referenced. bad only iterates enumerate(exp).
  - Defence: run.returncode is never read and extra output lines are ignored; gate() has no other check. A crash after all expected output counts as 0 diverging. The fix adds code.

## `tools/perf-ab-commits.sh`

- **42-44** (P517-15, E1-swallowed): A failed cc is not checked and ms discards each benchmark's exit status. A crashing or missing binary is reported as a fast timing.
  - Evidence: cc ... 2>/dev/null has no `||` and there is no set -e. ms runs "$1" >/dev/null 2>&1 and reports elapsed time regardless.
  - Defence: No set -e, the cc result is unchecked and ms ignores the exit status. No later guard exists, and the script has no caller that would catch it. A missing /tmp/ab_c is timed as fast, or a stale one is reused.

## `tools/prune-differential.sh`

- **49-64** (X-gates-shell-7, H1-masked-gate): Each variant runs under `timeout 300` with no check that timeout exists. The corpus set only compares pruned against whole, so when both exit 127 it passes without executing kai.
  - Evidence: Reproduced on a PATH without timeout(1) (the macOS default): `--backend c corpus` reports '1 cases x [c], 0 failed', rc=0. The combos sets catch it through PRUNE_DIFF_EXPECT_OK; corpus does not. Fix: use tools/lib/timeout.sh or require a ran-ok reference.
  - Defence: tools/lib/timeout.sh exists for this and is not used. Exposure is narrow: CI (prune-differential.yml) has timeout, combos sets catch exit 127 through PRUNE_DIFF_EXPECT_OK, and 'make prune-differential' runs combos before corpus. Only a direct corpus run on a host without timeout passes vacuously. Verified by reading.

- **122-130** (P520-4, H1-masked-gate): The verdict counts only FAIL or BUG lines. The xargs exit status is ignored, and an empty case list is not rejected, so a worker that dies without printing (for example mktemp failing, or the --one script not executable) or a corpus walk that yields nothing reports '0 failed' and exits 0.
  - Evidence: Script runs with `set -u` only; line 125 appends xargs output to $FAILS and never reads $?; line 127 greps '^FAIL\|^BUG'; line 130 is `[ "$n" -eq 0 ]`; TOTAL is printed but never checked.
  - Defence: Found no guard. The script runs with set -u only, never reads the xargs status and never checks that TOTAL is above 0. The CI step propagates the script's own exit through PIPESTATUS, so nothing outside compensates. A worker that is killed without printing, or an empty list, passes.

## `tools/rc-native-census.sh`

- **153-161** (P520-6, T2-weak-oracle): The exit status is judged only for 124. A fixture on the nondeterminism-exempt list that exits nonzero without a sanitizer banner (panic, abort, wrong exit code) is classified OK.
  - Evidence: rc is captured at line 154, then only `sanitizer_hit`, `rc -eq 124` and the golden diff are tested; nondet_exempt skips the diff, leaving verdict=OK.
  - Defence: For fixtures on the exempt list, a nonzero exit without a sanitizer banner is classified OK. The one exempt fixture that exits nonzero by design (m8_fiber_stack_overflow) has no .out.expected, so the census never collects it. The gap is narrow: it covers the few exempt fixtures, and ASAN reports segfaults itself.

- **153-161** (X-gates-shell-11, H1-masked-gate): The run's exit status is only compared with 124. A fixture that crashes or panics after printing its golden, or any nondet-exempt fixture that exits nonzero without a sanitizer line, is OK.
  - Evidence: classify_one: rc is used only in `elif [ "$rc" -eq 124 ]`; .status.expected is never consulted here, unlike test-effects-goldens.sh:105-139. A fix must honour .status.expected.
  - Defence: rc is only compared with 124. No reason found for ignoring other statuses. test-effects-goldens.sh checks status for examples/effects, but not under this ASan native build. A fix has to honour the 5 *.status.expected files in examples/effects, so a plain 'rc != 0' would break the census.

## `tools/rc-selfhost-detector.sh`

- **98-108** (X-gates-shell-12, H1-masked-gate): The ASAN binary's exit status is ignored; only a sanitizer message or an output diff fails. The native column has no strict run, so a nonzero exit after correct output passes there.
  - Evidence: Line 98 runs "$abin" with no rc capture. Only the C column's strict run (lines 117-122) checks a status.
  - Defence: The ASan run's status is not captured. detect_leaks=0 and halt_on_error=1 are set, but a panic or signal after the full output, with no matching sanitizer text, passes. The strict status check is C only, and the comment calls the ASan pass native's absolute check. Verified by reading.

## `tools/respelling-confined-gate.sh`

- **40-51** (P520-10, T2-weak-oracle): The gate only checks that no other file calls hs_spell. If hs_spell is renamed or removed, it reports OK with 0 sites. It also never checks the header's claim that rt_name is the one caller, and the reported site count includes the definition line.
  - Evidence: ns is printed but never asserted; the pattern `hs_spell\(` matches `fn hs_spell(` at stage2/compiler/spec_names.kai:32 as a 'minting site'.
  - Defence: By reading: ns is only printed, and the definition line at spec_names.kai:32 matches the pattern. Renaming hs_spell would report OK with 0 sites. spec_names is allow-listed as a whole file, so the one-caller claim about rt_name is not checked. Found no other gate on hs_spell.

## `tools/runtime-global-audit.sh`

- **112-127** (P520-21, T2-weak-oracle): The class column is validated only as a word from the list. A global classed 'tls' is never checked for _Thread_local in the source, which is the exact defect the header names.
  - Evidence: Header lines 5-8 and 15 say a class A global must be _Thread_local; the loop only tests membership in VALID_CLASSES, and the comparison is by symbol name alone.
  - Defence: By reading: the class is only tested for membership and no code greps a tls symbol for _Thread_local. The header claims only that the partition is total, and TSAN gates may catch some races, but no static check verifies the class.

## `tools/symid-names-gate.sh`

- **52-77** (P523-3, H1-masked-gate): compared() discards the compiler's exit status (`kaic2 ... | awk | sort`, no pipefail). If kaic2 fails on stage2/main.kai, `extra` is empty and the gate prints `symid-names OK`. A written-eq.txt entry that is no longer reported also goes unnoticed.
  - Evidence: Reproduced in a scratch script with `false` in place of kaic2 under `set -eu`: the empty-extra branch is taken. The probe run only proves the check works on the probe, not that the main.kai run succeeded.
  - Defence: Defect is real (ran a snippet with `false` under sh and bash: the empty-extra branch is taken). The probe run does not prove the main.kai run succeeded. A fix must check the compiler's status without breaking on the expected written-eq report.

- **53-57** (X-gates-shell-5, H1-masked-gate): compared() discards kaic2's status (no pipefail). If compiling stage2/main.kai with --check-written-eq crashes, the list is empty, `extra` is empty and the gate passes.
  - Evidence: Reproduced with a stub kaic2 that answers the probe and exits 139 on main.kai: `--final --compiled` prints 'symid-names OK', rc=0. The probe only guards total breakage, not a crash on the compiler source.
  - Defence: compared() takes its status from sort, and the '|| true' on the main.kai call covers grep's no-match case. The probe guards only total loss of the check. A compiler crash on main.kai would also break the selfhost, but a crash specific to --check-written-eq would pass. Any fix must first confirm the exit status of this mode on success. Verified by reading.

## `tools/symid-pipeline-gate.sh`

- **133-134** (P523-5, T2-weak-oracle): The builtin row-label check compares row_id of `^row main Stdout#` with id_of `^kperform kaiu_ma__go Stdout.print` without first requiring either line. If both disappear it compares empty with empty and passes.
  - Evidence: No `need` for `row main Stdout#` or for the `ma__go Stdout.print` kperform appears in the script, and row_id and id_of print nothing when no line matches.
  - Defence: No `need` covers `row main Stdout#` or the ma__go Stdout.print kperform. id_of and row_id print nothing on no match, so empty equals empty.

- **408-435** (P523-4, H1-masked-gate): The three corpus sweeps (`#-1` performs, unstamped type ids, shared site ids) run each compile with `...| grep ...; exit 0`. A kaic2 crash or compile error on a fixture produces no matching line and counts as a pass.
  - Evidence: Lines 411, 423 and 434: the inner sh -c always exits 0 and only the grepped diagnostic lines reach `out`; line 411 also sends stderr to /dev/null. Only the whole-compiler runs at 419 and 428 check the status.
  - Defence: A crash that prints no matching line passes. The `exit 0` has a partial reason: the sweeps include fixtures that are meant to be rejected (68 .err.expected in examples/effects, and var_* rejects in the first sweep). A fix cannot simply require status 0; it must tolerate expected rejects and fail on crashes.

## `tools/test-backend-parity.sh`

- **93-104** (P523-15, H1-masked-gate): The native probe turns any hello-world build failure into SKIP with exit 0. The comment says a C-only kaic2 is detected by a known sentinel, but no sentinel is checked, so a broken native backend passes when run without parity-preserve-native.sh.
  - Evidence: Line 99 discards all output and treats any non-zero status as 'unavailable'. The wasm probe at 71-80 does match the sentinel. CI calls this script directly (tier1-native.yml:508-510); whether an earlier CI step asserts native capability was not checked.
  - Defence: No sentinel is matched and any build failure is a SKIP. parity-preserve-native.sh probes the same way, so a broken backend reads as C-only there too. The native-parity CI job asserts no capability before the call; other native jobs would likely fail but this gate passes. The wasm probe shows the sentinel pattern.

- **97-103** (X-gates-shell-15, H1-masked-gate): Any failure to build the trivial native probe, with stderr discarded, is reported as 'SKIP (native backend unavailable)' with exit 0, including in the tier1-native ratchet where the backend is required.
  - Evidence: Lines 99-102. .github/workflows/tier1-native.yml:501-510 calls the script with no preceding capability assert, unlike the leak step, which adds one so it does not silently skip. The kaic2 link-time probe covers emit only, not a broken bin/kai native link.
  - Defence: The SKIP itself is needed for C-only checkouts. The comment says such a kaic2 rejects with a known sentinel, but the code does not check for it and also skips under NATIVE_PARITY_RATCHET=1. Other tier1-native jobs would likely fail on a totally broken native link, which limits the exposure. Narrow the skip; do not remove it.

- **441-450** (P523-21, H1-masked-gate): There is no check that the walk found any fixture. A mistyped BACKEND_PARITY_DIRS or a moved directory gives total=0 and a passing gate.
  - Evidence: kai_corpus_entry_points skips missing directories (`[ -d "$dir" ] || continue`), and both the plain and ratchet verdicts pass with zero failures.
  - Defence: The walk skips missing dirs and there is no total check. In ratchet mode the baseline is filtered by the same dirs, so it passes with 0 fixtures. A shard can legitimately be empty only when N exceeds the count, so a guard should check before sharding.

- **508-527** (P523-13, H1-masked-gate): The ratchet recheck reads exit codes through a pipeline without pipefail, so `oref` and `rt` are always 0. A new exit-code-only divergence with identical output 'converges' on recheck, is reported as flaky and the ratchet passes.
  - Evidence: Lines 513 and 521 are `x="$(cmd | normalize)" || rc=$?` and the script sets only `set -eu`. Reproduced: a command exiting 3 against one exiting 0 with the same output gives oref=0 rt=0.
  - Defence: Real defect: `set -eu` only, and `$(cmd | normalize) || rc=$?` yields 0 (ran a snippet). Exit-only divergences converge on recheck.

- **541-549** (P523-14, H1-masked-gate): In ratchet mode a fixture whose oracle build fails is recorded as FAIL, then forgiven: the recheck's oracle build also fails, returns 2, and the fixture is not counted as a new gap. The gate exits 0.
  - Evidence: Lines 361-368 record the oracle build failure; line 511 returns 2; line 547 only echoes. The comment at 504-507 says the pre-recheck observation is kept, but the caller drops it. CI runs ratchet mode (tier1-native.yml:508, tier1.yml:954).
  - Defence: Verdict 2 is only echoed and never appended to real_new_gaps, so the ratchet exits 0, contrary to the comment at 504-507.

## `tools/test-build-out-dir.sh`

- **23-35** (P523-22, T2-weak-oracle): Both specs build to the same `$work/$b/nested/dir/bin`, so the single-file build runs with the parent directory already created by the package build. It never tests creating a missing directory.
  - Evidence: `out` at line 25 depends only on $b, not on $spec, and nothing removes the directory between iterations.
  - Defence: `out` depends only on $b, so the single-file build reuses the directory the package build created. Nothing removes it between iterations.

## `tools/test-check-parity.sh`

- **115-124** (P523-25, T2-weak-oracle): The header says PASS means both modes reject with identical stderr, but a negative fixture that both build and --diags-json accept (status 0, same stderr) also prints PASS.
  - Evidence: No branch tests rc_build -ne 0 before `echo "PASS $rel"`; only equality of codes and stderr is checked. test-negative covers rejection separately.
  - Defence: No branch requires rc_build to be non-zero, so accept/accept prints PASS against the header. test-negative owns rejection and the parity contract still holds, so the impact is small.

## `tools/test-core-modules.sh`

- **24-31** (P523-23, T2-weak-oracle): `want` (the number of test blocks) is only tested as greater than 0. A file with 10 test blocks where only 1 runs and passes is reported ok, although the header says each file with test blocks must run them.
  - Evidence: The condition at line 30 compares ran passed with ran total and with 0, never with $want.
  - Defence: `want` is only compared with 0, so 1 of 1 passes for a file with 10 test blocks. Whether ran equals the `^test ` count for every file was not run; check that before tightening.

## `tools/test-doc-blocks.sh`

- **72-87** (P526-7, T2-weak-oracle): A ```kaikai-neg block passes on any failed `kai build`, so an unrelated parse error, a stale name or a compiler crash counts as the documented rejection.
  - Evidence: The else branch prints OK for kaikai-neg without reading $log. No expected diagnostic is declared or matched.
  - Defence: Nothing to remove. The header's contract is only 'must FAIL to build' and the code honours it, but it is a weak oracle: the log is never read, so any failure passes. At least 10 kaikai-neg blocks rely on it. Tightening it is an enhancement to the contract.

- **138-171** (P526-6, H1-masked-gate): With zero blocks the gate reports OK. A failing `git ls-files` inside the for-list does not trip `set -e`, and a KAI_DOC_PAGES value that matches no tracked page does the same.
  - Evidence: `for rel in $(git -C "$ROOT" ls-files '*.md')` discards git's status. total=0 then skips xargs and prints 'test-doc-blocks: OK — 0/0 blocks' with exit 0. Nothing asserts total > 0.
  - Defence: Keep the code and assert total > 0. A scratch run with KAI_DOC_PAGES=nope.md printed 'OK — 0/0 blocks' with rc=0. The failing git ls-files path is by reading only. No caller in the tree sets KAI_DOC_PAGES or asserts a block count.

## `tools/test-effects-goldens.sh`

- **51-63** (P526-3, H1-masked-gate): probe_native_or_skip turns any failure to build a trivial native program (link error, broken runtime, compiler crash) into SKIP with exit 0, with output discarded. The tier1-native CI step calls the script directly and does not require a PASS line.
  - Evidence: Lines 57-60 exit 0 on any non-zero `kai build`. .github/workflows/tier1-native.yml around line 744 runs `TARGET_BACKEND=native tools/test-effects-goldens.sh` with no grep for a result, unlike the RC leak step just above it, which says a skip must fail there.
  - Defence: Keep the skip: test-effects-goldens-native is in the light pool, where a C-only kaic2 must skip. The defect is that absent and broken are not told apart. A scratch copy with a failing bin/kai printed SKIP with rc=0. In tier1-native the preceding RC leak step in the same job requires PASS on native builds, so a generally broken backend still turns the job red.

- **53-62** (X-gates-shell-16, H1-masked-gate): Same masked probe as the parity harness: any native build failure of the probe turns the native goldens gate into a successful SKIP.
  - Evidence: Lines 57-60 send all output to /dev/null and `exit 0`. tier1-native.yml:741-744 runs it with TARGET_BACKEND=native and no assert. Only the known 'not built' message should skip, as tools/test-module-name-ident.sh:18-19 does.
  - Defence: Same pattern. The comment justifies skipping a C-only kaic2, not every probe failure, and output goes to /dev/null. The skip must stay for C-only runs but could match the sentinel message. Verified by reading.

## `tools/test-info.sh`

- **76-82** (P526-1, T2-weak-oracle): The gate says every lint rule the compiler emits is named by `kai lint --help` and `kai info lint`, but its extraction only sees rules written as LF("name" on one line, so it checks 1 of 14 rules.
  - Evidence: `grep -ho 'LF("[a-z_]*"' stage2/compiler/*.kai` returns only LF("discard_pure_value". The other 13 (dead_code_unused_priv, tuple_record_literal, redundant_if_bool, ...) break the line after `LF(`, as `grep -hA1 'LF($' stage2/compiler/lint*.kai` shows. A new multi-line rule missing from help or docs passes.
  - Defence: Keep the gate and fix the extraction. Running the script's grep yields only discard_pure_value, while a multi-line extraction finds 13 more names (14 total). A git grep over tools, Makefiles, the registry and CI found rule names only in cli_tool_help.kai, with no other gate tying them to help or docs.

## `tools/test-kai-cli.sh`

- **113-116** (X-gates-shell-19, H1-masked-gate): `if kai help | grep -Eq <leak>; then fail; else ok` reports ok when `kai help` or `kai <verb> --help` crashes or prints nothing.
  - Evidence: Lines 113-115: the pipeline status is grep's and there is no pipefail, so no-match and crash are the same branch.
  - Defence: Partly covered: a crashing or empty 'kai help' already fails the 'expect_line help' case just above, at line 106. For build, run, test and check --help, no other assertion was found in test-kai-cli.sh or test-cli-flags.sh, so a crash there passes.

## `tools/test-native-selfhost-gate.sh`

- **213-244** (P529-4, H1-masked-gate): The Layout self-compile leg is wrapped in 'if [ -f "$LAYOUT" ]' (also at 239). If the fixture is renamed, the leg is skipped silently and the gate still prints 'achieved'. It should fail.
  - Evidence: examples/sugars/kinds_layout_derive.kai exists and is checked in; no else branch at 215 or 239.
  - Defence: Real masked gate; nothing to delete, only fix. There is no else branch at 215 or 239 and no other check in this script fails if the fixture is renamed; line 246 still prints 'achieved'.

## `tools/test-negative.sh`

- **150-150** (P318-12, T2-weak-oracle): For .err.expected only line 1 is matched, so the distinguishing text of many fixtures is never checked. Affected: all default_partial_root_* and default_partial_inside_* (`has no clause for b`), default_extern_partial_*, default_handle_in_*, default_merge_*, default_parametric_* (`for one instantiation`), default_root_row_missing, effects/collision_segfault and effects/const_initialiser_effect. The `_once` fixtures (default_merge_ill_typed_once, default_root_ill_typed_once) also count nothing. Fix by renaming these goldens to .diag.expected.
  - Evidence: `needle=$(head -1 "$exp")`. tools/diags-json-parity.py compares stderr with --diags-json, not with the golden. Static reading.
  - Defence: Weak oracle holds: only line 1 is matched (documented in the script header). The fix is renaming the affected goldens to .diag.expected, not removing code. Each renamed golden must be rerun. Substring matching still cannot count the `_once` cases.

## `tools/test-p2-status.sh`

- **129-140** (P529-7, T1-cant-fail): 'staleness key folds the writer' compares stamps from two sandboxes whose paths differ. input_hash hashes sha256sum output, which includes those absolute paths (and the stub clang path), so the stamps always differ.
  - Evidence: In a scratch copy I changed make_sandbox "$TMP/w19" 19 to 18, giving an identical writer version in both. The check still printed 'ok staleness key folds the writer'. Fix by re-generating in the same sandbox after changing only the stub's version.
  - Defence: Confirmed by running: two scratch sandboxes built with identical writer version 18 gave different stamps, because input_hash folds absolute paths. The check cannot fail; fix it, do not delete it.

## `tools/test-packages.sh`

- **64-65** (P529-11, H1-masked-gate): A missing fixture directory or golden becomes a skip and the run stays green (same at 96-97, 128 and 165 for a non-executable check.sh).
  - Evidence: Every listed fixture is checked in; the exit status depends only on FAIL (419-423).
  - Defence: Skips do not affect the exit code (419-423). The documented fail-open policy covers unrendered git manifests (run_rendered), not missing checked-in dirs or goldens. Fix only.

- **98-100** (P529-10, T2-weak-oracle): run_negative never checks that the build failed ('|| true'), only that the substring appears. An empty .err.expected first line matches anything.
  - Evidence: Header lines 17-18 and 89 say 'Build must FAIL with that substring'. A build that succeeds with a warning containing the text passes.
  - Defence: The exit status is discarded with '|| true', contrary to the header's 'Build must FAIL'. Nothing to delete; capture and assert the status.

- **98-101** (X-gates-shell-9, H1-masked-gate): run_negative ignores whether `kai build` failed (`|| true`) and only greps the first expected line. A build that succeeds while printing that text passes, and an empty .err file matches anything.
  - Evidence: Code: `out="$(... "$KAI" build . 2>&1)" || true` then `grep -qF "$substr"`. The exit status is never read. Fix: require a nonzero status and a non-empty substr.
  - Defence: The header says a negative build must fail, but the status is discarded. The empty .err case is hypothetical: every *.err.expected under examples/packages is 21 to 80 bytes. The success-with-matching-text hole remains.

- **135-137** (P529-9, H1-masked-gate): run_parity ends both captures with '|| true' and compares only stdout, so a package that fails to build on both backends gives '' = '' and reports ok.
  - Evidence: parity-transitive, parity-auto_install and parity-git_tag_alias have no golden run here. Those dirs ship only kai.toml.template, rendering failure is ignored at 54-55, and lines 348-350 say transitive OOMs on Linux yet 'run_parity still covers it'.
  - Defence: Real defect in run_parity; fix only. The evidence overstates it: auto_install and git_tag_alias have check.sh scripts that compare main.out.expected. Only transitive lacks a golden run, and backend parity would still flag an oracle build failure there.

## `tools/test-parity-preserve-native.sh`

- **113-116** (P529-21, T2-weak-oracle): The C-only case passes if make.argv is missing, so a script that never rebuilds still satisfies 'C-only rebuild stayed C-only'.
  - Evidence: The case statement's default arm matches the empty string from cat of a missing file; comment 108-109 says 'Rebuild plainly'.
  - Defence: parity-preserve-native.sh runs 'make kaic2' on the C-only path, but the test's default case arm also matches a missing make.argv and nothing else asserts the call. Strengthen it; delete nothing.

## `tools/test-posix-shell.sh`

- **24-24** (P529-22, T2-weak-oracle): The header claims every #!/bin/sh script must parse under a POSIX shell, but only tools/kai/plugins/* and tests/*.sh are checked.
  - Evidence: 72 other #!/bin/sh scripts in tools/, scripts/ and install.sh are never checked, including test-negative.sh, test-packages.sh and install.sh. dash -n currently passes on them.
  - Defence: The header says every #!/bin/sh script, while the loop covers only plugins and tests/*.sh. dash -n passed on all of them when I ran it across tools, scripts, install.sh and tests. Widen the glob.

## `tools/test-record-layout.sh`

- **34-54** (P529-23, H1-masked-gate): The mask loop has no zero-count guard, so if the '/* mask:' line format changes, no mask is checked and the gate passes with '0 masks match'.
  - Evidence: Only count (layout lines) is guarded at line 53; mcount is never tested.
  - Defence: record_layout.h has 10 mask lines, but mcount is never checked, so a format change would pass with 0 masks. Add a guard; delete nothing.

## `tools/test-release-determinism.sh`

- **27-28** (P529-24, H1-masked-gate): Each cache part is compared only if it exists ('|| continue'). If the cache layout moves or KAI_*_CACHE_DIR is set in the environment, nothing is compared and it prints ok.
  - Evidence: cli_caches.root takes KAI_LTO_CACHE_DIR, KAI_MODULAR_CACHE_DIR and KAI_NATIVE_MODULAR_CACHE_DIR over the XDG path; no counter of compared parts exists.
  - Defence: No compared-part counter, and cli_caches.root lets the KAI_*_CACHE_DIR variables override XDG. CI does not export them globally (only per command), so it takes a developer environment or a layout move. Fix only.

## `tools/test-stage1-homonyms.sh`

- **30-33** (X-gates-shell-20, H1-masked-gate): The program runs inside a process substitution, so a crash or nonzero exit after printing the expected output passes.
  - Evidence: `diff -u expected <("$tmp/prog")` returns diff's status only; bash discards the substitution's status.
  - Defence: Process substitution drops the program's status and nothing else checks it. The output diff still catches a crash before complete output. This is a test script in tools/, not frozen stage1 source, so fixing it is low risk, not high.

## `tools/test-stage1-imports.sh`

- **31-34** (X-gates-shell-21, H1-masked-gate): Same lost program status through `<("$tmp/prog")`.
  - Evidence: Only diff's status decides the gate.
  - Defence: Same as 20: only diff's status decides. Only a crash after complete output slips through. It is a tools/ test script, so the fix risk is low.

## `tools/test-stage1-shadow-capture.sh`

- **30-33** (X-gates-shell-22, H1-masked-gate): Same lost program status through `<("$tmp/prog" 2>&1)`.
  - Evidence: Only diff's status decides the gate.
  - Defence: Same as 20. '2>&1' catches panic text on stderr, but a silent nonzero exit after correct output passes. It is a tools/ test script, so the fix risk is low.

## `tools/test-upgrade-resolver.sh`

- **171-177** (P529-30, T2-weak-oracle): The 'failed resolve must not exit 0' cases grep for an exact source spelling instead of running the code. The messages also say bin/kai while reading the kai-upgrade plugin. install.sh's latest_tag resolver is never executed, though the header claims a regression test for it.
  - Evidence: Only upgrade_latest_tag is extracted and run (27-96). install.sh:90 latest_tag is covered solely by the grep at 175.
  - Defence: These greps match exact source text. The end-to-end cases use a working manifest, so the failing tags path never runs, and no test executes install.sh latest_tag. The grep is the only guard today: replace it with execution rather than delete it.

## `tools/test-wasi.sh`

- **125-131** (P529-32, T1-cant-fail): 'bitcode macro mismatch is refused' accepts either outcome of a failed build: any failure that does not mention 'bitcode' prints ok.
  - Evidence: The else arm calls ok 'bitcode absent: no macro guard to exercise' without checking that the bitcode is actually absent. Only a successful build fails.
  - Defence: The final else prints ok for any failure that does not mention 'bitcode', without checking that bitcode is absent. Both real guard messages (cli_native.kai, cli_wasm.kai) contain 'bitcode'. Fix the branch; delete nothing required.

## `tools/tier1-light-plan.sh`

- **96-105** (P532-4, T2-weak-oracle): --check, described as re-deriving all slices, compares the slice[] that place() just built with the same t[] in one run. It never exercises the slice-mode output (line 95) that CI consumes.
  - Evidence: A change to line 95 that drops or truncates a target in the printed slice still passes `--check`, and therefore test-light-partition. The only input-driven failure is 'listed twice', which slice mode also reports. A stronger check would run slice mode for 1..n and compare the union with the pool.
  - Defence: The gap is real and I found no other guard. Line 95 exits before the check code, and nothing in the Makefiles or .github compares the targets that ran (tier1-light-cost lines) with the pool. --check is still wanted (duplicates, place() losing a target, per-slice report), so strengthen it rather than remove it.

## `tools/walker-catchall-audit.sh`

- **42-45** (P532-2, H1-masked-gate): observed() pipes its loop into `sort -u` with only `set -u` (no pipefail), so `return 1` from a failed observed_type is lost. The 'scan errored' branch in audit() (line 78) cannot fire. Capture to a file and then sort, or set pipefail.
  - Evidence: `f(){ for a in 1; do false || return 1; done | sort -u; }; f` returns 0. Today a lost type is still caught indirectly, because its pinned entries then show as stale (45 baseline entries have 'decl' in their name), with a misleading message.
  - Defence: The defect is real and nothing should be deleted, only fixed. With set -u and no pipefail, the `| sort -u` status replaces the `return 1`, so the 'scan errored' branch is unreachable. In a scratch copy with Decl renamed, --list exited 0. The audit still failed with exit 1 and printed 'no constructors read for Decl' on stderr, followed by a misleading stale-entry list.
