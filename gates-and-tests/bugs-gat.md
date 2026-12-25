# Bugs: gat

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## Required cost-ab check is skipped, and so satisfied, when cost-ab-base fails or times out

- id X-gates-ci-B3, high, confirmed-by-reading
- `.github/workflows/tier1.yml:1152`

**Impact.** A compiler PR can merge with compile cost never measured. CLAUDE.md and docs/build-system.md describe cost-ab as a required check that blocks increases above 1%.

**Cause.** cost-ab became required (5eaeb956a) without a !cancelled() plus explicit needs-result check. The comment above cost-ab-base still says the job 'informs, never blocks' and is not in the aggregator, which is stale.

**First report.** The required cost-ab check is skipped, and therefore satisfied, when the cost-ab-base job fails or times out. No aggregator reads either job.

The base compiler build breaks or hits the 50-minute ceiling on a compiler PR. cost-ab is skipped, GitHub treats the skipped required job as passing, and the PR can merge with compile cost never measured.

Evidence: cost-ab has `needs: [changes, bootstrap, cost-ab-base]` and an `if:` without a status function, so the implicit success() applies. The tier1 aggregator's needs list has neither cost-ab nor cost-ab-base. tier1-tsan in the same file uses !cancelled() to avoid exactly this.

**Defence (confirmed-by-reading).** cost-ab needs cost-ab-base with no status function, so it is skipped if that job fails, and neither is in the aggregator's needs. That a skipped required check satisfies the merge rests on standard GitHub behaviour and the docs calling it required; branch protection was not visible. cost-ab-base itself would show red, and a bootstrap failure blocks through the aggregator.

**Reproduction.**

```
Read .github/workflows/tier1.yml. cost-ab (line 1151) has `needs: [changes, bootstrap, cost-ab-base]` and an `if:` with no status function, so success() is implied. cost-ab-base (from line 1072, timeout 50 min) has no continue-on-error handling seen. The tier1 aggregator's needs (line 1232) includes neither job. Expected: a base build failure on a compiler PR blocks the merge. Actual by GitHub Actions semantics: cost-ab is skipped, and a skipped required job counts as success. Not run on GitHub; live branch protection settings were not inspected.
```


## test-canonical-aliases cannot fail: the audit's exit status is replaced by tail's

- id P271-B1, high, reproduced
- `Makefile:936`

**Impact.** The gate is in FAST_GATES, which runs under the required tier1 check, and it passes on the very regression it exists to catch.

**Cause.** Makefile line 936 pipes into `tail -6` with no pipefail; neither the Makefile nor mk/*.mk sets SHELL or pipefail.

**First report.** The canonical-alias gate cannot fail because its exit status is replaced by tail's.

Add a `pub fn set_foo` with no `foo` to stdlib/collections/set.kai: the script exits 1, but `make test-canonical-aliases` exits 0 and fast-gates passes.

Evidence: `@./tools/audit-canonical-aliases.sh | tail -6` with no pipefail; `sh -c 'false | tail -6'` exits 0.

**Defence (confirmed-by-running).** In a scratch copy with a legacy-only `set_zzz` added to stdlib/collections/set.kai, tools/audit-canonical-aliases.sh exited 1 (LEGACY 1) and a recipe piping it to `tail -6` exited 0. No guard found, and no other target runs the script.

**Reproduction.**

```
Copied tools/audit-canonical-aliases.sh, stdlib/ and the recipe `@./tools/audit-canonical-aliases.sh | tail -6` to a temp folder. Unmodified: script rc=0, make rc=0. Then appended `pub fn set_foo() : Int = 0` to stdlib/collections/set.kai. Script alone: rc=1, 'LEGACY (canonical MISSING): 1'. `make test-canonical-aliases`: prints the same LEGACY 1 total but exits 0. Expected: make fails.
```


## Corrupt-blob and core version-bump gates never reach the cache loader on the second run (binary memo serves it)

- id P280-B2, high, reproduced
- `examples/cache/corec_corrupt_blob.sh:44`

**Impact.** Both negative gates (in test-core-cache, run by tier1-native and by `make test`) pass without exercising the loader, so a compiler that accepts a truncated or kaikai_version-mismatched core blob would not be caught by them. The product behaves correctly today (memo-off control). corec_format_version_bump.sh calls kaic2 directly and covers only the format_version field.

**Cause.** Both scripts use `kai run` twice on unchanged sources without KAI_BIN_MEMO=0 or a stats variable, and neither the Makefile recipe nor the workflow sets one. The second run executes the memoised binary and no compiler starts.

**First report.** The binary memo serves the second `kai run`, so the corrupt-blob and version-bump cache gates never exercise the loader.

A compiler that decodes a truncated or version-mismatched core blob into wrong declarations still passes: the second run executes the memoised binary and prints 15.

Evidence: Reproduced with kai 0.210.2: the truncated blob stayed at 100 bytes after the second run, and was rewritten only with KAI_BIN_MEMO=0. The same pattern is in corec_version_bump.sh:49.

**Defence (confirmed-by-running).** With kai 0.210.2 the truncated core blob was still 100 bytes after the second run and was rewritten only with KAI_BIN_MEMO=0. corec_version_bump.sh has the same shape (by reading, not run).

**Reproduction.**

```
Copies of examples/cache/corec_corrupt_blob.sh and corec_version_bump.sh with KAI set to the installed kai 0.210.2, plus a print of the blob after run 2 (XDG_CACHE_HOME in a temp folder). Expected: run 2 loads the damaged blob, re-parses and republishes it. Actual with KAI_BIN_MEMO unset: the truncated blob is still 100 bytes, the version blob still has byte 8 = ff, and both scripts print OK. Control with KAI_BIN_MEMO=0: the truncated blob is rewritten to 169060 bytes and byte 8 returns to 02.
```


## `ls -lT` in the republication gate yields empty stamps under GNU ls, so it passes on Linux CI

- id P280-B1, high, confirmed-by-reading
- `examples/cache/typedc_cut_bare_call_hits.sh:61`

**Impact.** On ubuntu (tier1-native.yml:459, test-user-cache) a warm build that fails to decode and rewrites every typed blob still prints OK. The C-equality and shadowing checks in the same script still work; only the republication check is vacuous.

**Cause.** BSD-only ls flag, with stderr discarded and no check that the stamp is non-empty.

**First report.** BSD-only `ls -lT` makes the republication gate vacuous on Linux CI.

On ubuntu, GNU ls reads the first tm-*.kab path as the -T tab size and errors. stderr is discarded, so stamp_cold and stamp_warm are both empty and equal. A cut that fails to decode and rewrites every blob still prints OK.

Evidence: test-user-cache runs on ubuntu-latest (tier1-native.yml:459). Inferred from GNU ls option syntax; not run on Linux.

**Defence (confirmed-by-reading).** GNU ls -T requires a column count, so it consumes the first blob path and errors. 2>/dev/null and the pipeline to awk hide it, both stamps are empty and cmp passes. CI runs test-user-cache on ubuntu-latest. Not run on Linux. The two C comparisons still work, but they cannot detect a failed decode.

**Reproduction.**

```
Line 61: blob_stamp() { ls -lT "$PROJ/.kai-cache"/tm-*.kab 2>/dev/null | awk ... | sort; }. GNU ls -T takes a value (tab size), so it consumes the first blob path and exits with 'invalid tab size'. No GNU ls on this machine, so this was simulated: a shim `ls` that fails that way, with the real blob_stamp function, a tm-1.kab rewritten between two stamps. Expected: stamps differ. Actual: both equal (111 bytes each by wc; cmp succeeds), so the gate passes. With BSD ls on macOS, -T means full timestamp and the gate works.
```


## Negative structural greps in test-unbox-phase2 can never match

- id P340-B1, high, reproduced
- `stage2/Makefile:5814`

**Impact.** A surviving boxed helper call in an inner loop passes this required (light, tier1) gate. Only the negative half is dead: the c-probe raw checks still catch a binder that becomes boxed.

**Cause.** Two independent reasons: the pattern lacks the module prefix (`unbox_phase2_arith__`), and grep is line-based, so `[^}]*` cannot cross from the header into the multi-line body.

**First report.** The negative structural greps in test-unbox-phase2 (lines 5814-5938) can never match, so the gate passes even when boxed helpers survive in the inner loop.

If the unbox pass regresses and arith_inner_loop emits kai_op_add(...), the grep for `kaiu_arith_inner_loop\(void\) \{[^}]*kai_op_add\(` finds nothing (the symbol is kaiu_unbox_phase2_arith__arith_inner_loop and the body is multi-line), so the check is silently green.

Evidence: C emitted by the installed kaic2 0.210.2 defines `int64_t kaiu_unbox_phase2_arith__arith_inner_loop(void) {` followed by one statement per line. `kaiu_arith_inner_loop(void)` occurs 0 times.

**Defence (confirmed-by-running).** C emitted by the installed kaic2 defines kaiu_unbox_phase2_arith__arith_inner_loop and ..__cond_inner_loop with one statement per line, so the line-based regex on the unprefixed name cannot match. The other negative greps have the same form. Medium because the c-probe raw-binding and output checks still catch part of a regression.

**Reproduction.**

```
cp examples/perceus/unbox_phase2_arith.kai .; KAIKAI_STDLIB_PATH=~/.kaikai/share/kaikai/stdlib ~/.kaikai/libexec/kaikai/kaic2 --path ~/.kaikai/share/kaikai/stdlib unbox_phase2_arith.kai > arith.c. The header is `int64_t kaiu_unbox_phase2_arith__arith_inner_loop(void) {`. Insert the line `kai_op_add(a, b); kai_op_mul(a, b);` right after it (arith_bad.c), then run grep -E 'kaiu_arith_inner_loop\(void\) \{[^}]*kai_op_add\(' arith_bad.c. Expected: match, so the gate fails. Actual: no match (rc=1). `tools/c-probe.sh raw arith_bad.c int64_t a` and `... s` also pass (rc=0). The cond, arith_real, cond_real and pow_idiv fixtures emit headers with the same module prefix (e.g. `double kaiu_unbox_phase2_arith_real__arith_inner_loop_real(void) {`), so their greps cannot match either; the injection was run only on arith.
```


## test-namespace-collisions-nohomespell reports OK when the runner fails or checks nothing

- id P517-B2, high, reproduced
- `stage2/Makefile:11825`

**Impact.** A required light gate (tier1) passes without having checked any fixture when the runner aborts or its workers are lost. The trigger is an infrastructure failure, not a code regression by itself. A stale log from an earlier run would also be read if the script died before writing.

**Cause.** The recipe joins with `;`, ignoring the runner status, and treats 'no FAIL line' as success. nscol-run.sh swallows xargs failure with `|| true` and relies on the ratchet to notice missing verdicts, and this axis has no ratchet.

**First report.** test-namespace-collisions-nohomespell reports OK when tools/nscol-run.sh fails or leaves no verdicts.

nscol-run.sh exits non-zero before writing the log (for example the matrix script fails), or every worker is lost. The recipe ignores the exit status with ';', grep finds no FAIL line, and it prints 'namespace-collisions-nohomespell OK'.

Evidence: The recipe is `$(NSCOL_RUN) nohomespell LOG; if grep -q '^... FAIL ' LOG; then ... fi; echo OK`. This axis has no ratchet, which nscol-run.sh:210-211 relies on to catch lost workers.

**Defence (confirmed-by-running).** Ran a scratch copy of nscol-run.sh with a matrix script that exits 1: empty log, and the recipe's grep logic would print OK. The mechanism differs slightly from the claim: without pipefail, fixtures() swallows the failure in the nohomespell branch, so the script itself does not fail. Lost workers are also unreported on this axis.

**Reproduction.**

```
Copied the recipe into a scratch Makefile. (1) `make x NSCOL_RUN=false`: prints 'grep: build/nscol-nohomespell.log: No such file or directory' then 'namespace-collisions-nohomespell OK', rc=0. (2) With the real script, `make x NSCOL_RUN="NSCOL_JOBS=bogus <repo>/tools/nscol-run.sh"`: 'xargs: -P bogus: invalid', the log is 0 bytes, 'OK', rc=0. Expected in both: failure.
```


## The bulk format commit made fmt golden inputs identical to their expected outputs, so the gate no longer tests normalisation

- id P300-B1, high, reproduced
- `tests/fmt_tree.sh:51`

**Impact.** A formatter regression that keeps blank-line runs, redundant or missing parentheses, or the original layout passes the golden comparisons for these fixtures. blank_lines_block, for example, no longer has any blank-line run in its input. The one remaining differing pair still catches a complete no-op formatter. fmt_property.sh checks meaning preservation and idempotency according to its header, not canonical normalisation.

**Cause.** tests/fmt_tree.sh:51 includes all of examples in the canonical-format requirement and tests/fmt_tree_exempt.txt exempts only one fmt input. Commit e4b705070 therefore rewrote the *.input.kai files into canonical form.

**First report.** The tree-format gate requires every .kai under examples to be canonical, including the fmt golden inputs. The bulk format commit e4b705070 therefore normalised them, and the golden pairs stopped testing normalisation.

A formatter change that stops normalising (for example one that keeps blank-line runs or redundant parentheses as written) still passes the input-to-expected comparison for those fixtures, because input and expected are identical.

Evidence: cmp over examples/fmt/*.input.kai against *.expected.kai gives 69 inputs with only 1 differing. git ls-files includes examples at line 51. tests/fmt_tree_exempt.txt exempts only examples/fmt/record_field_comments.input.kai among fmt inputs.

**Defence (confirmed-by-running).** cmp shows 68 of 69 fmt input/expected pairs identical (only record_field_comments differs, including 0 of 22 width pairs differing), and fmt_tree.sh covers examples/ with that one fmt exemption. That those pairs cannot detect lost normalisation follows by reading fmt_fixtures.sh. Partial coverage remains elsewhere: fmt_package.sh feeds some unformatted input and the package-check cases in fmt_fixtures.sh need a dirty file to be flagged.

**Reproduction.**

```
Copy tests/fmt_fixtures.sh, EDITION and examples/fmt to a scratch tree, with stage2/kaic2 replaced by a stub that only cats its last argument (a formatter that normalises nothing). `sh tests/fmt_fixtures.sh`. Expected: the normalisation pairs fail. Actual: 90 OK and only record_field_comments fails on input versus expected. The other FAIL, deep-match-255, is a scratch-tree artifact (missing tools/lib/timeout.sh). cmp: 68 of 69 top-level pairs and 22 of 22 width pairs are byte-identical.
```


## evidence-frame gate greps for kai_ names while the C emitter writes kaix_ names, so it cannot detect the regression

- id P496-B1, high, reproduced
- `tools/evidence-frame-gate.sh:35`

**Impact.** A required gate (test-evidence-frame, in KAIC2_GATES_REST) passes on the exact failure it exists to catch. It can now fail only if kaic2 itself errors.

**Cause.** tools/evidence-frame-gate.sh:35-36 matches `kai_evidence_lookup_node_l(KAI_EFF("Cell"))` and `kai_evidence_lookup_node_by_id`. stage2/compiler/kir_c_fx_ops.kai:59-68 and :92 emit `kaix_evidence_lookup_node_l(eff_)` and `kaix_evidence_lookup_node_by_id`, with the label held in a variable.

**First report.** The evidence-frame gate, part of the kaic2 gates, can never fail: it greps `kai_` names where the compiler emits `kaix_` names.

A regression makes user effect Cell resolve by the by-name walk. The emitted C contains `kaix_evidence_lookup_node_l(eff_)`, the grep counts 0, and the gate prints PASS.

Evidence: stage2/compiler/kir_c_fx_ops.kai:59-68 and :92 against tools/evidence-frame-gate.sh:35-36. Verified with a synthetic line; kaic2 was not built.

**Defence (confirmed-by-running).** Ran the installed kaic2 on the gate's fixture: the emitted names are kaix_evidence_lookup_*, and the gate's grep patterns count 0. Source kir_c_fx_ops.kai:59-92 shows the walk and by-id forms are kaix_ too, so neither pattern can match. I did not produce an actual regressed walk.

**Reproduction.**

```
Copy tools/evidence-frame-gate.sh to a scratch tree with a stub stage2/kaic2 that prints what kfx_walk_node emits:
const char *eff_ = KAI_EFF("Cell"); void *node_ = kaix_evidence_require(kaix_evidence_lookup_node_l(eff_), eff_);
void *n2 = kaix_evidence_lookup_node_by_id((KaiHandlerId) 1);
`sh tools/evidence-frame-gate.sh`. Expected: GATE FAIL, rc=1. Actual: `gate OK two_instances_through_call ('Cell' resolves by capability slot, no walk)`, `KAI_EVIDENCE_FRAME_ONLY gate: PASS`, rc=0.
```


## Native codegen-quality gate never measures: the symbol name lacks the kaiu_ prefix, so it always SKIPs with exit 0

- id P514-B1, high, reproduced
- `tools/native-cgen-quality-gate.sh:29`

**Impact.** The gate runs in the required tier1-native job (stage2/test-registry.txt: native-gates-1) and passes whatever the register allocator does.

**Cause.** FN="rb_tree__insert_loop" omits the kaiu_ prefix of user symbols, and a missing symbol is treated as a skip rather than a failure.

**First report.** The native codegen-quality gate never measures anything: FN lacks the kaiu_ prefix of user symbols.

On a native-capable kai 0.210.2, any register-allocation regression (for example codegen level None) still yields 'SKIP — could not isolate _rb_tree__insert_loop' and exit 0.

Evidence: Reproduced in a scratch copy: SKIP, rc=0. nm on the built bench shows _kaiu_rb_tree__insert_loop.

**Defence (confirmed-by-running).** Native build in scratch: nm shows _kaiu_rb_tree__insert_loop; the gate's '_rb_tree__insert_loop:' label matches 0 lines in otool output, which takes the SKIP/exit 0 branch. Ran the build and match steps, not the gate script itself. No other gate was found that measures spill ratio.

**Reproduction.**

```
Copy tools/native-cgen-quality-gate.sh, examples/perceus/rb_tree_bench.kai and rb_tree.kai into a scratch tree, then `sh tools/native-cgen-quality-gate.sh ~/.kaikai/bin/kai W/cg`.
Expected: a measured spill ratio.
Actual: 'SKIP — could not isolate _rb_tree__insert_loop (found 0 lines)', rc=0, while nm shows `T _kaiu_rb_tree__insert_loop`. With KAI_NATIVE_CGLEVEL=0 (the regression the gate targets): same SKIP, rc=0. Control with FN=kaiu_rb_tree__insert_loop: 2863 instructions, 861 stack accesses (30%), PASS.
```


## rc-leak-gate ignores a test fixture's exit status, so a failing `# fixture: test` can PASS

- id P339-B1, high, reproduced
- `tools/rc-leak-gate.sh:131`

**Impact.** The required gate passes over a failing test. test_body_full_rewrite is the only test fixture in the gated corpora; it is excluded from backend parity and no other runner naming it was found, so on native its assertion is never enforced.

**Cause.** ledger_run uses rc only to detect 124/137 (timeout), and measure_one skips the stdout comparison for test fixtures.

**First report.** The leak gate ignores a fixture's exit status apart from timeouts, so a failing `# fixture: test` (run via `kai test`) passes if the leaked count is unchanged.

In examples/perceus/test_body_full_rewrite.kai, change the expected 500700 (or break the in-place update so total is wrong). `kai test` exits 1, but the gate records only leaked and growth; if these stay 0:0 it prints PASS.

Evidence: ledger_run does `... || rc=$?; case "$rc" in 124|137) echo TIMEOUT` and never reads rc again. measure_one skips the stdout comparison for test fixtures, and tools/lib/corpus.sh excludes them from parity. Found by reading the code; not executed.

**Defence (confirmed-by-running).** Ran a scratch copy of test_body_full_rewrite.kai with kai 0.210.2 and KAI_TRACE_RC=1. The original exits 0 and the copy with a wrong expected value exits 1; both report the same ledger (alloc=free=2401, leaked=0). tools/rc-leak-gate.sh ledger_run only acts on rc 124 and 137, measure_one skips the stdout comparison for '# fixture: test', and tools/lib/corpus.sh leaves such files to this gate, so the failed assert would pass. I did not run the gate itself.

**Reproduction.**

```
Copy of tools/rc-leak-gate.sh over a small corpus, with bin/kai forwarding to the installed kai 0.210.2.
(a) examples/perceus/test_body_full_rewrite.kai with 500700 changed to 500701, pin 0:0: `KAI_LEAK_BACKEND=native bash tools/rc-leak-gate.sh` prints 'rc-leak-gate: PASS', although `kai test` exits 1. The default C backend does fail this variant (leaked=2001), so the report's own example passes only on native.
(b) Fixture replaced by `# fixture: test` / `test "fails" { assert 1 + 1 == 3 }`: default C gate prints 'rc-leak-gate: PASS — 2 fixtures', while `kai test` on it prints '0/1 tests passed', rc=1.
Expected: FAIL in both.
```


## Parity ratchet recheck loses exit codes, downgrading a deterministic exit-code regression to flaky

- id P523-B1, high, reproduced
- `tools/test-backend-parity.sh:521`

**Impact.** The required native-parity ratchet passes on any regression that changes only the exit status.

**Cause.** In recheck_diverges, `$(run ... | normalize) || rc=$?` under `set -eu` without pipefail takes the normalizer's status (0), so oref and rt are always 0. The first walk redirects to a file and is correct.

**First report.** The ratchet recheck loses exit codes (pipeline without pipefail), so real exit-code regressions are downgraded to flaky (see P523-13).

A fixture prints the same output but exits 1 on native and 0 on C: the first walk flags it, both rechecks see oref=0 and rt=0, flaky_warn fires and the ratchet passes.

Evidence: Lines 513 and 521 use `$(... | normalize) || rc=$?` under `set -eu` only; reproduced in a scratch script.

**Defence (confirmed-by-running).** A snippet of the same construct under `set -eu` gives oref=0 for a command exiting 3, under both bash and sh. The script enables no pipefail, so exit-only divergences are reported as flaky.

**Reproduction.**

```
Real tools/test-backend-parity.sh with its libs in a scratch tree, one fixture, and a stub bin/kai whose C binary prints 'same' and exits 0 and whose native binary prints 'same' and exits 1. `BACKEND_PARITY_DIRS=examples/x NATIVE_PARITY_RATCHET=1 bash tools/test-backend-parity.sh`.
Expected: 'ratchet FAIL', non-zero.
Actual: 'pass=0 fail=1', then 'ratchet WARNING (flaky)', 'ratchet OK', rc=0.
```


## Deep M:N sweep step deadline (6600 s) is longer than the job timeout (45 min)

- id P265-B2, medium, confirmed-by-reading
- `.github/workflows/tier1-mn-corpus.yml:183`

**Impact.** On nightly or manual deep runs, a wedged shard is not reported as a named step failure, and any healthy shard needing more than 45 min is cut off (actual shard durations were not measured). PR runs (2100 s deadline) are unaffected.

**Cause.** The deep-run deadline was set without raising, or branching on, the job's timeout-minutes.

**First report.** The nightly deep sweep's step deadline (6600 s, 110 min) exceeds the job's timeout-minutes of 45 (line 156), so the bounded step can never fire on DEEP runs.

A wedged or slow deep shard is killed at 45 min and reported as `cancelled` with no named step, the outcome the comment at lines 173-175 says the bound prevents. A healthy sweep longer than 45 min is also cut.

Evidence: mn-corpus-shard has timeout-minutes: 45; deadline=6600 is passed to tools/ci-bounded-step.sh when inputs.artifact is empty (schedule or dispatch).

**Defence (confirmed-by-reading).** mn-corpus-shard has timeout-minutes: 45 and the deep arm (inputs.artifact empty) passes 6600 s to ci-bounded-step.sh, so the step deadline cannot fire first. Whether a healthy sweep exceeds 45 minutes was not measured.

**Reproduction.**

```
Read .github/workflows/tier1-mn-corpus.yml. Line 156 sets `timeout-minutes: 45` (2700 s) on mn-corpus-shard. Line 183 sets `deadline=6600` when inputs.artifact is empty (schedule or workflow_dispatch), passed to tools/ci-bounded-step.sh. Expected, per the comment at lines 173-175: the step deadline is below the job ceiling, so a wedge fails as a named step. Actual: 6600 > 2700, so the deadline cannot fire and the job is ended by the job timeout. Not run on GitHub Actions.
```


## RC-detector PR path filter misses the stage2 runtime, kir_lower.kai and kir_c_*.kai

- id P268-B2, medium, reproduced
- `.github/workflows/tier1-native.yml:177`

**Impact.** A PR touching only those files sets rcdet=false, so the RC detector is skipped and the aggregator accepts that. Other gates still run (native-rc-leak-gate on full scope, tier1-asan whose filter covers stage2/runtime* and stage2/compiler/), and the nightly rc-detector.yml would catch a regression only after merge.

**Cause.** The filter lists stage0/runtime.h but not stage2/runtime.h or stage2/runtime/ (where kai_decref lives, ctors.h). `kir_lower_[^/]*` requires an underscore, and there is no kir_c pattern.

**First report.** The RC-detector path filter misses the live stage2 runtime, kir_lower.kai and the kir_c_* C emitter. It lists stage0/runtime.h instead.

A PR that changes only stage2/runtime/ctors.h (where kai_decref is defined), stage2/runtime.h, stage2/compiler/kir_lower.kai or kir_c_ops.kai sets rcdet run=false. The RC detector is skipped and the tier1-native aggregator passes.

Evidence: The line 177 regex was run against these paths with grep -E: all returned 0 matches. kai_decref is at stage2/runtime/ctors.h:326, included by stage2/runtime.h. `kir_lower_[^/]*` requires an underscore. The cron run in rc-detector.yml would catch a regression only after merge.

**Defence (confirmed-by-running).** The line 177 regex run with grep -E does not match stage2/runtime/ctors.h, stage2/runtime.h, kir_lower.kai or kir_c_ops.kai. stage2/runtime.h includes only runtime/ headers, not stage0/runtime.h, and the detector runs both C and native. The aggregator passes when rcdet is false. The daily cron and other gates cover part of it.

**Reproduction.**

```
Took the exact regex from .github/workflows/tier1-native.yml line 177 and ran `echo <path> | grep -cE "$re"`. Expected a match (1) for RC-affecting files. Actual: stage2/runtime/ctors.h 0, stage2/runtime.h 0, stage2/compiler/kir_lower.kai 0, stage2/compiler/kir_c_ops.kai 0. Controls: stage0/runtime.h 1, stage2/compiler/kir_lower_match.kai 1.
```


## test-binserialize-budget reports OK in 0 ms when the benchmark binary crashes

- id P493-B3, medium, reproduced
- `Makefile:1679`

**Impact.** A crashing or broken decoder passes the perf gate. It runs only from daily-tail, so it is a secondary gate.

**Cause.** wall_s is empty when `time ... && awk` short-circuits on a nonzero exit; awk turns it into 0 and no run status is checked.

**First report.** test-binserialize-budget passes when the benchmark binary crashes: wall_s is empty, wall_ms becomes 0, and 0 is under the ceiling.

/tmp/bench-binserialize exits nonzero; `time ... && awk` yields nothing, awk converts the empty string to 0, and the target prints 'binserialize-budget OK - 100 decodes in 0 ms'.

Evidence: Makefile:1678-1681 and the following if; no status check on the run. In the bench itself, run_decode maps Err to 0 (tools/bench-binserialize-roundtrip.kai:80) and main returns 0, so a broken decoder also passes as very fast.

**Defence (confirmed-by-running).** A scratch copy of the recipe's shell logic with `false` as the binary printed 'OK 0 ms' with rc 0. The recipe has no status check on the run. By reading, run_decode maps Err to 0 and main returns 0, so a broken decoder also passes.

**Reproduction.**

```
Copied the recipe to a temp folder (paths under /tmp redirected there, kaic2 prerequisite removed) with a stub bin/kai producing a binary that does `exit 1`, then ran `make test-binserialize-budget`. Expected: failure. Actual: 'binserialize-budget OK — 100 decodes in 0 ms (0.00 ms/decode <= 60 ms ceiling)', exit 0. By reading only: tools/bench-binserialize-roundtrip.kai run_decode maps Err to 0, final_pos is never checked and main returns 0, so a broken decoder also passes.
```


## Poker demo compares flushes by high card only, reporting a false tie

- id P274-B2, medium, reproduced
- `demos/poker/main.kai:209`

**Impact.** Wrong winner in a demo program (not the compiler or stdlib, hence medium). No expected output or comment treats this tie as intended; the golden's 'dos escalas color' case is a straight flush. demos/poker_dealer/main.kai has the same code (confirmed by reading).

**Cause.** Color is declared Color(Int) and built as Color(g1.rango), so mano_keys yields only [a] and the other four cards are dropped.

**First report.** A flush keeps only its high card, so two flushes with the same high card compare as a tie. poker_dealer has the same code.

manos_ganadoras(["AP 9P 7P 5P 3P", "AC KC QC JC 9C"]) returns both hands, but the second should win.

Evidence: The variant is Color(Int), built as Color(g1.rango) at line 209, and mano_keys returns [a] for it.

**Defence (confirmed-by-running).** A scratch copy of poker returned both 'AP 9P 7P 5P 3P' and 'AC KC QC JC 9C' as winners. poker_dealer has the same code (confirmed by reading only).

**Reproduction.**

```
Copied demos/poker/main.kai to a temp folder, replaced main to print manos_ganadoras(["AP 9P 7P 5P 3P", "AC KC QC JC 9C"]), ran `kai run main.kai` (0.210.2). Expected: only "AC KC QC JC 9C". Actual: both hands returned, '[AP 9P 7P 5P 3P][AC KC QC JC 9C]'. Control with non-flush high-card hands ("AP 9C 7P 5P 3P" vs "AC KD QC JC 9C") correctly returned only the second.
```


## Any native build failure in the determinism probe is treated as 'native unavailable' and skipped

- id P283-B1, medium, reproduced
- `examples/cache/wrapper_build_determinism.sh:60`

**Impact.** A regression that breaks native package builds on a native-capable kaic2 turns every native determinism check into a skip and test-core-cache stays green. Other native CI jobs would likely catch a total native breakage, but not one specific to this package-build path.

**Cause.** `... build --backend=native . ... > "$WORK/probe.log" 2>&1) || NATIVE=0` with no capability check and no printing of probe.log.

**First report.** The native build probe turns any native build failure into a skip.

A regression that makes 'kai build --backend=native .' fail for a package on a libLLVM kaic2 sets NATIVE=0; every native check prints SKIP or is bypassed and the script exits 0.

Evidence: '... "$KAI" build --backend=native . -o "$WORK/probe/out" > "$WORK/probe.log" 2>&1) || NATIVE=0', with no capability check. By code reading; not executed.

**Defence (confirmed-by-reading).** Line 60 is '... kai build --backend=native ... || NATIVE=0' with no capability check. Native checks then print SKIP, the switches-off block is bypassed and the script exits 0. No guard found in the script; not executed.

**Reproduction.**

```
Copy of wrapper_build_determinism.sh with KAI pointed at a wrapper that exits 1 ('native regression (forced)') for any --backend=native call and otherwise execs the installed kai. Expected: FAIL. Actual: 'OK (c, memo 0)', 'SKIP (native) - native backend unavailable', the same for memo 1, the switches-off block is bypassed, exit=0.
```


## kai fmt rewrote the trailing-pipe regression fixture into leading-pipe form

- id X-identical-fixtures-B1, medium, reproduced
- `examples/pipes/trailing_pipe_still_works.kai:8`

**Impact.** The fixture no longer tests what its header and name claim, and no other .kai source found covers an operator at end of line, so a parser regression there would pass unnoticed. Trailing pipes work today.

**Cause.** The tree-wide format commit did not list this file in tests/fmt_tree_exempt.txt, unlike other leading_op fixtures.

**First report.** The tree-wide kai fmt run destroyed the trailing-pipe regression test.

If parsing an operator at end of line ('3 |>' then 'add1') breaks, this fixture still passes because its source now uses leading pipes.

Evidence: git log -p shows e4b705070 (style: format the tree with kai fmt) rewrote the body; the header still describes the trailing-pipe shape. tests/fmt_tree_exempt.txt exempts other leading_op fixtures but not this one.

**Defence (confirmed-by-reading).** git show e4b705070 confirms kai fmt rewrote the trailing |> body into leading form. A grep of .kai files, Makefiles and shell scripts found no other trailing |> code (only interpolation strings). I ran the original body with installed kai and it still works (prints 9); no parser break was injected. leading_op_trailing_still_works.kai also has only leading operators despite its header, so it does not cover this either.

**Reproduction.**

```
`git show e4b705070 -- examples/pipes/trailing_pipe_still_works.kai`: `let r = 3 |>` / `add1 |>` became `let r = 3` / `|> add1`. Running `kai fmt` on a copy of a trailing-pipe program rewrites it to leading `|>` (the original form still runs and prints 4 for `3 |> add1`). grep for lines ending in `|>` in .kai files under examples, tests, stdlib, demos and stage2 finds only a string literal in stage2/compiler/infer_clause_holes.kai:672.
```


## test-native-core-obj-bc-state exits under set -e before restoring the hidden bitcodes or printing its diagnostic

- id P1-B1, medium, reproduced
- `stage2/Makefile:2001`

**Impact.** The first run still fails, so it is not a false pass, but the diagnostic is lost and the tree is left without the runtime bitcodes. Later runs of the gate SKIP green until the bitcodes are regenerated (gen-runtime-bc.sh runs from the kaic2 link rule, so an up-to-date kaic2 does not trigger it). CI runs this gate in tier1-native.

**Cause.** The absent build is a plain command under `set -e`, so `bs=$$?` and the two `mv` restores are never reached. It needs `bs=0; ... || bs=$$?`.

**First report.** test-native-core-obj-bc-state runs under `set -e` and then reads `bs=$$?`. If the bitcode-absent build fails, the shell exits at once, before the hidden runtime bitcodes are moved back and before the FAIL message.

The stale-core-object regression the gate targets (link failure at line 2001) leaves stage0/runtime_llvm.bc and runtime_inline.bc moved into build/ncobcstate. No diagnostic from absent.err is printed, and later native builds in that tree run without the bitcode.

Evidence: Line 1992 is `@set -e; \`, and lines 2001-2004 are the plain command, then `bs=$$?;`, then the two `mv` restores, all in one shell. It should be `bs=0; ... || bs=$$?`.

**Defence (confirmed-by-running).** A shell snippet with 'set -e; false; bs=$?' exits before the next statement, and the recipe at 1992-2004 has that shape with no trap, so the two restoring mv commands and the FAIL message are skipped. stage0 bitcodes stay hidden until the $(TARGET) recipe reruns gen-runtime-bc.sh, and meanwhile this gate would SKIP with exit 0. The gate itself was not run.

**Reproduction.**

```
Copied the recipe (stage2/Makefile, target test-native-core-obj-bc-state) into a scratch Makefile with dummy stage0/runtime_llvm.bc and runtime_inline.bc and a stub bin/kai that exits 1 ('forced link failure' on stderr) for the '-o .../absent' build. `make x`. Expected: both .bc moved back, then 'FAIL: bitcode-absent build did not link' and absent.err. Actual: 'make: *** [x] Error 1' and nothing else; stage0/ is empty, hidden-llvm.bc and hidden-inline.bc stay in build/ncobcstate. A second `make x` prints 'native-core-obj-bc-state SKIP (runtime bitcodes not generated)' and exits 0.
```


## issue-1542 negative gate treats the two-line expected diagnostic as two alternative patterns

- id P289-B1, medium, reproduced
- `stage2/Makefile:2874`

**Impact.** test-issue-1542 (light, run by the required tier1 shards) still fails if the fixture is accepted or if neither line appears. It cannot detect a diagnostic where only one of the two lines is right.

**Cause.** `grep -F` splits a pattern containing newlines into alternatives (OR), not a multi-line match.

**First report.** The issue-1542 negative gate greps with a two-line pattern, so either line is enough.

If kaic2 rejected either fixture with `expected: (Box[Log]) -> Unit / Log` but a wrong `found:` type, the gate would still report success.

Evidence: grep -qF "$(cat ../examples/effects/$neg.err.expected)" treats newlines as alternative patterns; both issue_1542_row_kind_slot_{wrong_effect,non_effect}.err.expected have 2 lines. Read from the recipe; not executed.

**Defence (confirmed-by-running).** Tried to refute: the recipe (stage2/Makefile ~2870-2876) has no per-line loop or second check, and grep -qF "$(cat two-line-file)" returned 0 on input holding only line 1. It is already masking a mismatch: installed kai 0.210.2 (matching the repo VERSION, not built from this HEAD) prints 'found:    (Box[]) -> ?t0' for the non_effect fixture while the golden says '(Box[Int])', and the grep still passes. The sibling issue-743/842 recipes use the same grep form.

**Reproduction.**

```
printf '  = note: expected: (Box[Log]) -> Unit / Log\n  = note: found:    (Box[WRONG]) -> ?t9\n' > neg.err; grep -qF "$(cat examples/effects/issue_1542_row_kind_slot_wrong_effect.err.expected)" neg.err && echo OK. Expected: no match, because the 'found:' line is wrong. Actual: prints OK. Both wrong_effect and non_effect .err.expected files have 2 lines.
```


## Three gate rows in gate-variants.txt are never run

- id X-make-targets-B1, medium, reproduced
- `stage2/gate-variants.txt:638`

**Impact.** The incref_total<100 bound and the ASAN and threads=1,4 runs for the inline-string fixtures never execute. The fixtures lie in examples/perceus and examples/actors, which the corpus sweeps (tools/lib/corpus.sh) walk, so their plain output may still be checked elsewhere; only these specific properties are unguarded.

**Cause.** Rows 638, 641 and 642 of stage2/gate-variants.txt have no entry in test-registry.txt, TIER1_ASAN_LEGS or any workflow or script.

**First report.** Three declared gates never run: test-perceus-borrowed-descent-pairs-native (row 638), test-string-inline-asan (641) and test-string-inline-native (642). Each row generates a Make target, but no test-registry.txt pool, TIER1_ASAN_LEGS list, workflow or script names it.

A regression in borrowed traversal (incref_total no longer below 100) or a use-after-free on inline strings crossing fibers leaves all of CI green.

Evidence: A repo-wide grep for the three names and their fixtures (borrowed_descent_pairs, string_inline_cross_fiber, string_inline_bytes_split_lines) over Makefile, stage2/Makefile, stage2/*.txt, tools, tests and .github hits only gate-variants.txt. examples/perceus and examples/actors have no FIXTURES manifest. tools/audit-test-wiring.sh only collects `^test-*:` rules from the Makefiles (line 89), so gate rows are never checked.

**Defence (confirmed-by-reading).** The three rows (gate-variants.txt 638, 641, 642) generate targets that no registry pool, ASAN leg list, workflow, Makefile or script names. rc-leak baselines do cover borrowed_descent_pairs and string_inline_bytes_split_lines, but that does not check the incref_total<100 bound or the ASAN thread sweep, so 'all CI green' is slightly overstated.

**Reproduction.**

```
From the repo root:
awk '$1!~/^#/ && NF {print $1}' stage2/gate-variants.txt | sort -u | while read t; do cat Makefile stage2/Makefile stage2/test-registry.txt tools/*.sh .github/workflows/* | grep -qwF -- "$t" || echo "ORPHAN $t"; done

Expected: no output. Actual:
ORPHAN test-perceus-borrowed-descent-pairs-native
ORPHAN test-string-inline-asan
ORPHAN test-string-inline-native
stage2/Makefile uses GATE_NATIVE_TARGETS and GATE_ASAN_TARGETS only to define the rules and .PHONY, so no pool picks them up.
```


## audit-golden-wiring counts a golden as read when its basename appears anywhere

- id X-unwired-fixtures-1-B1, medium, reproduced
- `tools/audit-golden-wiring.py:132`

**Impact.** The guard against unread goldens passes goldens that nothing reads, so at least two negative tests never run while appearing covered. The header documents file-name matching, but a generic basename such as main.err.expected makes that rule vacuous.

**Cause.** golden_consumed returns True on `corpus.names(g) or corpus.names(b)`, where b is only the basename. The later suffix_near_dir check also accepts any ancestor directory such as examples/effects.

**First report.** golden_consumed accepts a golden as read when any harness mentions just its basename (main.out.expected, main.err.expected), whatever the directory. The later suffix_near_dir check also matches any ancestor such as examples/effects. The guard against unread goldens therefore passes goldens that nothing reads.

examples/modules/pub_enforced_negative_import/main.err.expected and examples/effects/actor_cross_spawn_send.err.expected are read by no harness, yet the audit prints 'audit-golden-wiring OK'.

Evidence: Ran the script read-only: it printed OK. Calling its Corpus.names showed the full path is False and the bare basename True for the four unrun directories tested. Line 132 is `if corpus.names(g) or corpus.names(b): return True`, and keys at lines 134-135 include every ancestor directory.

**Defence (confirmed-by-running).** Loaded golden_consumed against the clone without writing to it. The modules goldens are accepted on the bare basename (full path False, basename True). actor_cross_spawn_send.err.expected and lambda_tail_unhandled_effect.err.expected have unique basenames and are accepted by the ancestor 'examples/effects' window match and by the directory-leaf plus suffix check. A made-up golden in a nonexistent examples/modules subdirectory is also reported consumed. The script prints OK. Name matching is documented as a textual heuristic, but it defeats the guard's purpose. Side note: the clone has untracked files stage2/compiler/g, g.kai and sc.kai that this check did not create.

**Reproduction.**

```
Import tools/audit-golden-wiring.py, build Corpus from the harness files and call golden_consumed. Expected False for a path nothing can read. Actual True for invented examples/modules/zzz_none/main.err.expected, examples/modules/zzz_none/main.out.expected and examples/effects/zzz_none.err.expected, and True for the unread examples/modules/pub_enforced_negative_import/main.err.expected and examples/effects/actor_cross_spawn_send.err.expected. The script itself prints `audit-golden-wiring OK`. A grep for the two real fixture names finds no harness reference.
```


## Package-fixture wiring check C in audit-test-wiring.sh examines no directory at all

- id P322-B1, medium, reproduced
- `tools/audit-test-wiring.sh:103`

**Impact.** Check C is completely vacuous, not just mostly. Three package tests with check.sh are never run by test-packages.sh, which lists fixtures by hand, and the audit does not report them.

**Cause.** tools/audit-test-wiring.sh:103 uses `ls a b c ... || continue`, which requires all three files to exist. The intent is to require at least one.

**First report.** The package-fixture wiring audit (check C) is almost vacuous: `ls a b c >/dev/null 2>&1 || continue` skips a directory unless all of kai.toml, kai.toml.template and check.sh exist. (Found while checking the page fixtures; this file is outside the pages.)

examples/packages/default_bench_check, default_inherit_cycle and default_inherit_lib have check.sh and kai.toml, are run by nothing, and the audit does not report them.

Evidence: `ls` exits nonzero if any operand is missing; reproduced in a scratch directory (two of three files present gives rc=1).

**Defence (confirmed-by-running).** `ls` with one missing operand returns 1. Running the loop condition over this clone matched none of the 68 package dirs, so check C examines nothing here. After rendering, only dirs that have a template, a rendered kai.toml and check.sh would be checked.

**Reproduction.**

```
`for d in examples/packages/*/; do ls "$d"kai.toml "$d"kai.toml.template "$d"check.sh >/dev/null 2>&1 && c=$((c+1)); done` -> c=0 of 68. ls exits 1 for default_bench_check, default_inherit_cycle and default_inherit_lib, which have kai.toml and check.sh. `bash tools/audit-test-wiring.sh` prints OK. No Makefile, tools, tests, registry or workflow file references those three.
```


## A wasm runtime bitcode compile failure makes gen-runtime-bc.sh exit 0

- id P498-B1, medium, reproduced
- `tools/gen-runtime-bc.sh:203`

**Impact.** A real wasm compile error is reported as success, the remaining wasm targets are skipped, and wasm builds silently lose the bitcode. stage2/Makefile:275 already calls the script with `|| true`, so that path would not stop even with a non-zero exit. The effect is on direct callers and on any reliance on the exit status.

**Cause.** In gen_wasm_bc the compile line ends with `|| { rm -f ...; return 0; }`, which contradicts the header contract that a compile failure with clang present exits non-zero.

**First report.** A wasm bitcode compile failure exits successfully.

With a matching clang and a wasi sysroot, a compile error that only shows under --target=wasm32-wasip1 removes the .bc files and returns 0, so `make` succeeds with no wasm runtime bitcode and the other targets are skipped.

Evidence: `|| { rm -f ...; return 0; }` inside gen_wasm_bc, contrary to the EXIT comment on lines 48-49.

**Defence (confirmed-by-reading).** '|| { rm -f ...; return 0; }' makes the script succeed and skips the remaining targets. Clang errors still print. cli_wasm.kai treats missing bitcode as none, and build-release.sh copies only existing files, so a release could omit it without failing.

**Reproduction.**

```
Copy tools/gen-runtime-bc.sh to a scratch tree with empty runtime inputs, a stub tls-hoist-gate.sh, a fake WASI_SYSROOT and CLANG18 set to a stub that exits 1 only for --target=wasm32*. Run `CLANG18=... LLVM_CONFIG=/nonexistent WASI_SYSROOT=... sh tools/gen-runtime-bc.sh`. Expected: non-zero exit, per the EXIT comment. Actual: `stub: wasm compile error`, then `generated .../runtime_llvm.bc + .../runtime_inline.bc`, rc=0, and no wasm32 bitcode in stage0.
```


## perf-ab-commits.sh reuses the baseline worktree for any <baseline-ref>

- id P517-B1, medium, reproduced
- `tools/perf-ab-commits.sh:29`

**Impact.** A second run with a different ref silently reports the earlier commit's numbers as the new baseline. It is a manual developer tool, not a gate.

**Cause.** The only rebuild condition is `[ ! -x "$BASE_WT/bin/kai" ]`; the checked-out commit is never compared with BASE_REF.

**First report.** The baseline worktree is reused whatever <baseline-ref> is passed.

Run `perf-ab-commits.sh A`, then `perf-ab-commits.sh B`. /tmp/perf-ab-baseline-wt/bin/kai already exists, so the second run benchmarks commit A and reports it as the baseline for B.

Evidence: The only rebuild condition is [ ! -x "$BASE_WT/bin/kai" ]. The checked-out commit is never compared with BASE_REF.

**Defence (confirmed-by-reading).** The only rebuild condition is a missing $BASE_WT/bin/kai, and BASE_REF is never compared with the worktree HEAD. A second run with another ref reports the old commit as baseline. Overriding BASE_WT is a manual workaround, not a guard.

**Reproduction.**

```
Copy of tools/perf-ab-commits.sh (its /tmp/ab_* outputs redirected to scratch), with stub bin/kai in HEAD and in an existing BASE_WT (stub output 'base-old-build'). `BASE_WT=P/base C_SRC=c.c bash P/head/tools/ab.sh no-such-ref-zzz 1`.
Expected: error, or a rebuild at the requested ref.
Actual: rc=0, prints 'ratio base/C' and 'head vs base = -1.3%', and the baseline binary is the old 'base-old-build'.
```


## mn-c-clang-soundness: the 'kai-single-tu' arm takes the same modular path as 'kai-modular'

- id P520-B3, medium, reproduced
- `tools/run-mn-c-clang-soundness.sh:64`

**Impact.** The single-TU program-object link through bin/kai (cli_csingle) is not exercised by the gate, so a regression confined to it passes. The raw-single-tu arm still covers an ownerless single TU.

**Cause.** cli_cmodular.wanted defaults KAI_MODULAR to 'auto', true whenever the core cache is on. build_kai_single_tu sets only CC, and no KAI_MODULAR=0 is set for it.

**First report.** The 'kai-single-tu' and 'kai-modular' arms build the same way by default, so the single-TU program-object link shape the gate claims to cover is not built through bin/kai.

With the core cache on (default) and KAI_MODULAR unset, the first arm takes the modular path, identical to the KAI_MODULAR=1 arm. A regression confined to the single-TU program object (cli_csingle) passes.

Evidence: tools/kai/cli_cmodular.kai:30-35: KAI_MODULAR defaults to 'auto', which is true when t.core_cache is non-empty; cli_compile.kai:300 then calls cli_cmodular.build. build_kai_single_tu sets only CC. Fix is KAI_MODULAR=0 on that arm.

**Defence (confirmed-by-running).** Installed kai 0.210.2 with --backend=c and default environment printed 'c-modular: 2 TUs'; with KAI_MODULAR=0 it did not. cli_cmodular.wanted follows a non-empty core cache, and neither the script nor the stage2 Makefile target sets KAI_MODULAR=0. So both bin/kai arms build modular.

**Reproduction.**

```
Build a one-line program with `kai build --backend=c` (KAI_BIN_MEMO=0, CC set to a logging wrapper, fresh XDG_CACHE_HOME per arm).
KAI_MODULAR unset: 5 cc calls, 3 with SEPARATE_COMPILATION. KAI_MODULAR=1: 5 and 3. KAI_MODULAR=0: 4 and 2.
Expected for the 'single-tu' arm: the KAI_MODULAR=0 shape. Actual: identical to KAI_MODULAR=1.
```


## Parity ratchet drops a new failure when the C oracle does not build

- id P523-B2, medium, reproduced
- `tools/test-backend-parity.sh:547`

**Impact.** A change that breaks the C build of a corpus fixture leaves the native-parity ratchet green. Rated medium because the trigger is a broken oracle, not a native regression, and other C gates may catch it (not checked).

**Cause.** Verdict 2 is not appended to real_new_gaps. Suppressing the flaky warning is intended (docs/lane-experience-issue-885.md, 'Third verdict'), but that doc and the code comment also say the pre-recheck observation stands, and that observation was FAIL.

**First report.** In ratchet mode an oracle build failure is never counted as a new gap (see P523-14).

A change breaks the C build of one corpus fixture: the walk records FAIL, the recheck returns 2, and the output ends in `ratchet OK`.

Evidence: Lines 511 and 541-561: verdict 2 is not appended to real_new_gaps.

**Defence (confirmed-by-reading).** Lines 541-549 append only verdict 0. A walk-time oracle build failure returns 2 on recheck, and the ratchet ends OK. Other C corpus gates may still catch the broken build.

**Reproduction.**

```
Same harness as P523-B1 with BREAK_C=1 (the stub's C build exits 1).
Expected: the walk's FAIL stands and the ratchet fails.
Actual: 'fail=1', then 'oracle (c) failed to build on recheck; cannot judge, not counted as a new gap.', 'ratchet OK', rc=0.
```


## [low, confirmed once] stage2/bench/bench_perform_resume.c:84

make -C stage2 bench-effects fails to compile.

cc -I ../stage0 bench/bench_perform_resume.c errors with undeclared kai_evidence_push_l, kai_eff_intern (line 84) and kai_evidence_lookup_l (line 90).

Evidence: Ran cc -fsyntax-only with the target's include path: 3 errors. stage0/runtime.h only provides kai_evidence_push/pop.

Defence (confirmed-by-running): cc -fsyntax-only with -I ../stage0 gives the 3 undeclared-function errors. The functions live in stage2/runtime/; adding -I stage2 makes it compile and run (and it then reports 15.80x against the 5x threshold). Only the manual bench target is affected.


## [low, confirmed once] stage2/Makefile:1831

The 1869 and 1870 native gates call ./$(TARGET) directly instead of $(KAIC2), so they compile without --edition.

With EDITION newer than tongariki, these two gates test the oldest edition's surface, unlike their siblings. A current-edition regression in derive-json lowering can pass, or a fixture using newer syntax fails spuriously.

Evidence: Lines 1831 and 1848 use `./$(TARGET) --emit=native-modular`. Lines 149-157 say a harness driving the binary without --edition runs the OLDEST edition and that every invocation goes through $(KAIC2).

Defence (confirmed-by-reading): Lines 1831 and 1848 use ./$(TARGET) without $(EDITION_FLAG). edition_or_oldest returns EdTongariki while EDITION is hanga-roa, so both gates compile under the older edition. Line 10973 has the same bare invocation. I found no evidence that this currently changes either gate's result.


## [low, confirmed once] stage2/Makefile:4357

The m8_4_cancel_caught gate cannot detect that code after Cancel.raise() ran: `grep -v '^never reached$' file > /dev/null` is used as a negative assertion.

If the handler resumed the discarded continuation and the output included 'never reached' next to the other expected lines, grep -v would still exit 0 and the gate would print 'effects OK'.

Evidence: grep -v succeeds when any line fails to match. The fixture has no .out.expected, so test-effects-goldens does not back it up.

Defence (confirmed-by-running): In a scratch shell run, `grep -v "^never reached$" file >/dev/null` exits 0 on a file containing 'never reached' plus another line. The fixture has no golden (ls shows only the .kai), so no other stdout gate backs it up. This is a test-gate weakness, not a product defect.


## [low, confirmed once] stage2/Makefile:2901

Under set -e, a failing sanitizer run aborts the recipe before the block that prints the captured stderr (same in test-log-asan at line 2934).

ASAN reports and exits non-zero: the job fails with only make's error, and the report stays in build/<name>-asan.err, never printed.

Evidence: Lines 2898-2902 run the binary with 2> to a file and no `|| rc=$?`; test-monitor-ref-asan at 2977-2983 does it correctly.

Defence (confirmed-by-running): A make snippet with set -e shows a failing redirected command aborts before the report. Lines 2898-2902 and 2932-2934 have no `|| rc=$?`. The job still fails; only the sanitizer report is not printed.


## [low, confirmed once] stage2/Makefile:8393

test-perceus-747-native-real-slot-uaf runs under `set -e` and reads `bs=$?` / `rc=$?` after bare commands, so a failure aborts the shell before the restore and the diagnostics.

If the native ASAN `kai build` fails, the shell exits before line 8396. stage0/runtime_llvm.bc stays renamed to runtime_llvm.bc.hidden747, affecting later native builds in that tree, and the FAIL message and build log are never printed. If the binary aborts under ASAN (the UAF this gate exists to catch), the shell exits at 8399-8400, so the report block at 8402-8407 never runs.

Evidence: Line 8389 is `@set -e; \`; 8392 moves the .bc; 8393-8395 is `... kai build ... ; bs=$$?; \`; 8399-8401 is the same pattern with `rc=$$?`. `sh -c 'set -e; false; bs=$?; echo restored'` exits 1 without printing. test-heap-limit uses the correct `|| lo=$$?` form.

Defence (confirmed-by-running): I tried to refute it: line 8389 has `set -e`, and neither the build at 8393-8394 nor the run at 8399-8400 is guarded by `||` or a trap. A scratch /bin/sh and make reproduction of the same pattern exits at the failing command, so the .bc stays renamed and the diagnostics never print. The gate still fails red, and the leftover rename only affects a reused local tree.


## [low, confirmed once] stage2/Makefile:6003

test-issue-892-mono-arg-unbox's boxing-survived check is vacuous.

If loop_g regresses to boxing with kai_int() in its body, the emitted C has the signature ending in ' {' and kai_int on later lines. The single-line grep matches nothing and the gate prints 'issue-892 mono-arg-unbox OK' (provided output and the larger__mono__Int signature still match).

Evidence: Pattern is 'static int64_t ...__loop_g\(.*\) \{[^}]*kai_int(f)?\(' with grep -E and no -z. kc_fn_def in stage2/compiler/kir_c_fn.kai emits kc_sig, then " {\n", then the body. Shown by reading the code; not built or run.

Defence (confirmed-by-running): Tried to refute. kc_fn_def puts ' {\n' after the signature, and no other path puts the body on that line. A shell snippet of that shape gave no match (rc=1); the gate itself was not built or run. The larger__mono__Int grep and the output check remain, but neither inspects the loop_g body.


## [low, confirmed once] stage2/Makefile:6476

The closure-spec self-homonym negative check omits the module prefix and cannot fire.

If foldl or fold_seeded were wrongly specialised, the name kaiu_closure_spec_self_homonym__foldl__cspec.. does not match '^fn kaiu_(foldl|fold_seeded)__cspec' and the gate reports OK.

Evidence: KIR dump lists 'fn kaiu_closure_spec_self_homonym__foldl('.

Defence (confirmed-by-running): KIR dump names fn kaiu_closure_spec_self_homonym__foldl/__fold_seeded, and a prefixed __cspec name (hypothetical string) does not match the regex. The output diff on both backends remains.


## [low, confirmed once] stage2/Makefile:4844

Under set -e the signal recipes exit at the harness failure, before their diagnostic and output dump (same at 4866 and 4888).

A harness exiting nonzero fails make with no 'effects FAIL' line and no captured output, which was redirected to a file.

Evidence: sh -c 'set -e; for i in 1; do false; rc=$?; echo rc=$rc; done' prints nothing, exit 1.

Defence (confirmed-by-running): The same shape under /bin/sh with set -e exits 1 with no message. Make still fails, so only diagnostics and the captured output are lost.


## [low, confirmed once] demos/9d9l/huffman/main.kai:244

Text with a single distinct symbol fails the round trip. The tree is a bare Leaf, its code is the empty bit list, and decode emits one symbol.

Running the demo with argument `aaaa` gives bits [] and decoded "a", so it prints `decode:   MISMATCH a`.

Evidence: collect_codes on a root Leaf stores path [] (line 90). decode_step on Leaf with bits [] returns a single symbol (line 158). Traced by reading, not run. The line cited (file line 158) is inside decode_step.

Defence (confirmed-by-running): Ran a scratch copy with argument aaaa: bits 0, then 'decode:   MISMATCH a'.


## [low, confirmed once] demos/blackjack/main.kai:21

An ace is always worth 11.

A deal of two aces prints a hand value of 22; in blackjack it is 12.

Evidence: rank_value maps Ace to 11, and hand_value only sums.

Defence (confirmed-by-running): hand_value of two aces printed 22 in a scratch copy. No soft-ace logic anywhere in the file.


## [low, confirmed once] demos/9d9l/vectores/main.kai:117

A failed input read becomes empty text, and the demo exits 0 (E1).

Run from any directory other than demos/9d9l: vectores/tests/input.txt is not found, it prints an empty line and returns 0.

Evidence: `file.read("vectores/tests/input.txt") |> unwrap_or("")`. There is no golden in that folder's Makefile run to catch it.

Defence (confirmed-by-running): Built and ran from a scratch folder without the input: printed an empty line and exited 0. The note in backend-parity-skips.txt saying it panics with exit 1 is stale.


## [low, confirmed once] demos/9d9l/weather/main.kai:88

A JSON decode failure or missing field becomes a report of 0.0 degrees with an empty description (E1).

For an unknown city or a non-JSON reply from wttr.in, it prints `X  max: 0.0  min: 0.0  actual: 0.0` as if it were real data, and sorts it among the others.

Evidence: json_decode None maps to JNull (lines 86-89), and temp_of returns 0.0 for anything unparseable (lines 49-58).

Defence (confirmed-by-running): Ran a scratch copy with the network call stubbed out and a non-JSON body: 'Nowhere  max: 0  min: 0  actual: 0' (prints 0, not 0.0). http.request's failure path returns a Response rather than aborting.


## [low, confirmed once] benchmarks/ghc/cpu.py:2

The child's exit status is ignored and bench.sh has no set -e, so a failing compile or run is tabulated as a fast one.

If `kai build` fails for one program, the compile columns show the time taken to fail, and only the later run produces an OUTPUT DIFFERS note on stderr. In filter-acc and vec-layout run.sh, `|| true` in cpu() similarly times a crashed binary.

Evidence: subprocess.run has no check and the return code is unused; bench.sh line 19 discards build output.

Defence (confirmed-by-running): A copy of cpu.py on `sh -c 'exit 1'` printed a time and exited 0. By reading: bench.sh has no set -e and discards build output, a stale bin/ could mask the failure, and `|| true` in filter-acc and vec-layout cpu() times crashed binaries.


## [low, confirmed once] .github/workflows/tier1-native.yml:127

The namespace-collision path filter did not follow file splits: it misses monomorph_*.kai, driver_*.kai, stage2/runtime/ and kir_c_*.

A PR changing only stage2/compiler/monomorph_mangle.kai (name mangling), driver_scope.kai or stage2/runtime/effects.h skips the native namespace-collision axes on the PR.

Evidence: grep -E with the line 127 regex gives 0 matches for those paths. `(monomorph|driver)\.kai$` is anchored to the pre-split names, and `stage2/runtime\.h$` excludes the runtime/ directory although the comment at 116-117 names runtime.h for effect dispatch. Non-PR full runs still execute the corpus, so detection is delayed to main.

Defence (confirmed-by-running): grep -E shows no match for monomorph_mangle.kai, driver_scope.kai, runtime/effects.h or kir_c_ops.kai. Mitigation: the C and C-modular namespace axes run on the PR in tier1 shards 2 and 7, so only the native axes are skipped.


## [low, confirmed once] .github/workflows/tier1-native.yml:143

The native WebAssembly filter omits paths the job itself walks or sources (examples/web, examples/wasi, tools/lib/corpus.sh).

A PR adding or changing only a fixture under examples/web/ that fails on the native wasm target, or changing tools/lib/corpus.sh, skips native-wasm on the PR.

Evidence: grep -E with the line 143 regex returns 0 for examples/web/x.kai and tools/lib/corpus.sh. The job at lines 1057-1065 sources corpus.sh and walks examples/web or examples/wasi. The tier1.yml wasm filter includes these. native-wasm is not a required check.

Defence (confirmed-by-running): The line 143 regex does not match examples/web/x.kai, examples/wasi/x.kai or tools/lib/corpus.sh, although the job walks and sources them. native-wasm is not required, and full runs on main still cover it.


## [low, confirmed once] .github/workflows/tier1.yml:167

The wasm and browser scope filters use `kir_lower_`, which does not match stage2/compiler/kir_lower.kai.

A PR that changes only stage2/compiler/kir_lower.kai skips tier1-wasm and tier1-web (same pattern at line 183).

Evidence: Both regexes read `stage2/compiler/(kir_c_|kir_lower_|build_target)`; the file kir_lower.kai exists (619 lines) and has no underscore after kir_lower. Neither job is required.

Defence (confirmed-by-running): The regexes at tier1.yml lines 167 and 183 do not match stage2/compiler/kir_lower.kai because they require kir_lower_. Neither tier1-wasm nor tier1-web is required, and non-PR runs execute them.


## [low, confirmed once] benchmarks/alloc-trmc/run.sh:39

The benchmark ignores how each run ended, so a crashing binary is reported as a timing. Any native build failure is also labelled 'kaic2 without libLLVM' (line 30) and the script still succeeds.

The native binary segfaults at startup: the script prints a very low median CPU time for it as if it were a result.

Evidence: subprocess.run without a returncode check. The program exits with a specific nonzero code by design, so the expected code could be compared.

Defence (confirmed-by-reading): run.sh's cpu_ms calls subprocess.run without reading returncode and discards stdout and stderr, so a crash is timed as a result. Any `--emit=native` failure prints 'kaic2 without libLLVM' and the script continues. The program ends with exit(rounds(...) % 256), so the two backends' codes could at least be checked or compared; I did not compute whether the expected code is nonzero. Manual benchmark script, not a gate.


## [low, confirmed once] examples/editions/edition_cache_invalidation/check.sh:118

The native leg is skipped on any native build failure, not only on a C-only kaic2.

A native backend regression on the edition_cache_invalidation package prints 'SKIP (native NCO1): kaic2 cannot run the native backend' and the editions harness reports ok.

Evidence: The if condition is the build itself with output discarded. By code reading; not executed.

Defence (confirmed-by-reading): The if condition at line 118 is the native build with output discarded, so any failure prints SKIP and exits 0. Only the native cache-isolation leg is lost, and a broad native regression would likely show in other native gates. Not executed.


## [low, confirmed once] demos/toquefama/main.kai:25

count_famas takes index_of over the remaining suffix of guess, so the guess position is always 0 and famas are computed from whether the digit sits at position 0 of the secret.

count_famas([1,3,5,7,9], secret()) returns 4 instead of 0 for a perfect guess. Currently unreachable from input because parse_digits is todo!.

Evidence: Inside `match guess { [g, ...rest] -> ... list.index_of(guess, eq_g)`, the head of the current `guess` is g, so index_of is Some(0); the recursion passes `rest` as guess. Read from the source, not run.

Defence (confirmed-by-running): A scratch copy calling count_famas([1,3,5,7,9], secret()) with installed kai 0.210.2 printed famas=4 instead of 0. It is unreachable from user input because parse_digits hits todo!.


## [low, confirmed once] demos/toquefama/main.kai:38

Any 5-character input reaches todo! and aborts the demo, so the game can never be played.

Typing 12345 at the prompt panics with 'parse 5 digits from string'.

Evidence: parse_digits returns None for length != 5 and todo! otherwise. STATUS.md lists todo! as a feature the demo uses, so it may be intentional.

Defence (confirmed-by-running): Piping 12345 into the built demo panics with 'todo: parse 5 digits from string', exit 1. STATUS.md lists todo! among the demo's features, so the placeholder looks intentional, but the game cannot be played.


## [low, confirmed once] demos/wc.kai:45

A file that cannot be opened is reported as an empty file with a success exit.

Running the demo on a nonexistent path prints '0 0 0 <path>' and exits 0.

Evidence: open_fault(_m, _r) -> Counts { lines: 0, words: 0, chars: 0 }, followed by the normal print.

Defence (confirmed-by-running): The built wc on a nonexistent path printed '0 0 0 /nonexistent_x' and exited 0. The handler returns zero counts and the normal print follows; there is no other guard.


## [low, confirmed once] demos/wc.kai:22

Words are split only on spaces, so tab-separated words are counted as one, unlike wc.

A line 'a<TAB>b' counts 1 word; wc -w counts 2.

Evidence: string.split(line, " ") is the only separator.

Defence (confirmed-by-running): For a line 'a<TAB>b' the built demo printed '1 1 4', while wc -w reports 2. The header says words are split like wc but only splits on spaces.


## [low, confirmed once] stage2/web/kai_host.mjs:472

The CLI entry check compares import.meta.url (the resolved real path) with a URL built from process.argv[1], so through a symlinked path the script does nothing and exits 0.

`node link/kai_host.mjs app.wasm`, where link is a symlink to the directory holding kai_host.mjs, runs nothing and reports success. A path containing # or ? would likewise be mangled by the string-built file URL.

Evidence: Reproduced on a scratch copy: `node real/kai_host.mjs` prints the usage line, rc=2; `node link/kai_host.mjs` prints nothing, rc=0. The # and ? case is by URL parsing rules and was not run.

Defence (confirmed-by-running): On a scratch copy with node 23.10, the direct path printed usage with rc=2, while a symlinked directory and a file named h#x.mjs both printed nothing with rc=0. Only direct CLI use is affected; importers of `run` are not.


## [low, confirmed once] .github/workflows/pkg-cost-ab-noise.yml:122

The pipe into sed with no pipefail masks the failure of pkg-cost-ab.py --fail-above 3.

Identical trees measuring over 3 percent apart, or a python traceback, give a green measure job.

Evidence: The run step uses the default `bash -e` shell, where a pipeline's status is that of its last command (sed).

Defence (confirmed-by-running): The workflow step has no `shell:` or pipefail, and `bash -e -c` with a failing command piped into sed continued successfully. I did not run pkg-cost-ab.py itself. The workflow is dispatch-only.


## [low, confirmed once] .github/workflows/doc-blocks-main.yml:72

The failure issue is not filed when the doc-blocks job times out.

A doc push whose test-doc-blocks hangs past 60 minutes concludes as cancelled, `if: failure()` is false, and no doc-blocks-failure issue appears.

Evidence: Line 30 timeout-minutes: 60 and line 72 `if: failure()`; daily.yml:126 notes that a timeout reports cancelled, not failure.

Defence (confirmed-by-reading): `if: failure()` is false when the job is cancelled by its 60-minute timeout, and no other workflow watches doc-blocks-main (main-full-notify covers only tier1 and tier1-native).


## [low, confirmed once] examples/packages/add_failure/check.sh:26

The cache isolation does not work: the script sets KAIKAI_CACHE_ROOT, which the kai driver overwrites from KAIKAI_CACHE or the default cache directory.

Running the script makes `kai add` work in the developer's or runner's real package cache instead of $TMP/cache.

Evidence: tools/kai/cli_pkgcmd.kai in_package sets KAIKAI_CACHE_ROOT to cli_pkg.cache_root(t), and cli_pkg.kai:117 reads KAIKAI_CACHE.

Defence (confirmed-by-running): Installed kai with KAIKAI_CACHE_ROOT=<isolated> ran `kai add` on a bad source: $XDG_CACHE_HOME/kai/pkg was created and the isolated dir was not. in_package overwrites the variable. manifest_parse_error and unknown_dep_form set the same ineffective variable.


## [low, confirmed once] examples/packages/auto_install/check.sh:26

Under `set -e`, a failing `kai run` kills the script silently before the FAIL message and captured output are printed. git_tag_alias/check.sh:29 has the same pattern.

If auto-install breaks, test-packages shows FAIL with an empty log.

Evidence: `out="$(...)"` with a nonzero status triggers errexit; lines 27-33 never run.

Defence (confirmed-by-running): A shell snippet with set -eu and a failing out="$(...)" exited 3 before the next line. auto_install line 26 and git_tag_alias line 29 both have this shape, so the captured output is lost. The gate still fails.


## [low, confirmed once] tools/test-packages.sh:111

run_negative ignores the build's exit status (`|| true`) although its contract says the build must FAIL. (Outside the pages; it runs extern_private_type.)

If the private extern type in a pub signature were downgraded to a warning carrying the same text, the build would succeed and the fixture would still report ok.

Evidence: `out="$(cd "$abs_dir" && "$KAI" build . 2>&1)" || true` followed only by `grep -qF "$substr"`.

Defence (confirmed-by-reading): tools/test-packages.sh line 99 (not 111) has `|| true`, and only the substring is checked, although the header says the build must FAIL.


## [low, confirmed once] examples/packages/builtin_import/importpkg/other.kai:3

The doc string says `reduce` combines a string's length with its first-letter count, but the code passes the constant 1.

reduce("abc", f) calls f(3, 1) whatever the letters are.

Evidence: Line 4: `f(string_length(s), 1)`.

Defence (confirmed-by-reading): The doc says 'first-letter count' but the code passes the constant 1. The golden (4 = 3+1) pins the code, so only the fixture's doc string is wrong.


## [low, confirmed once] examples/protocols/proto_pa_self_inference.err.expected:1

An unannotated return-dispatched `from(x)` is reported as a missing impl for the argument type, not as Self being unfixed.

In proto_pa_self_inference.kai, `impl From[Source] for Target` exists and `let t = from(s)` is rejected with "no impl of `From` for type `Source`", which points the user at the wrong problem. The fixture header promises a helpful message.

Evidence: The golden line is that message; op_value_no_impl_ret_only_self.err.expected shows the same for `Usd`, although `impl From[Usd] for Eur` exists. Read from the goldens; the compiler was not run.

Defence (confirmed-by-running): kai 0.210.2 build prints "no impl of `From` for type `Source`" although impl From[Source] for Target exists; the Usd variant does the same. In the proto_pa fixture a 'type annotation needed' error on t.n is also printed, which softens it; with an unused binding the misleading message is the only error. It comes from validate_disp_call keying the lookup on the argument head even for return-dispatched ops. The program is still correctly rejected, so only the wording is wrong.


## [low, confirmed once] stage2/Makefile:6084

test-tco-309's negative decref assertion can never fail because it looks for a spelling the C backend does not emit.

If count_down regresses to dropping its scrutinee, the C body contains KD(...) rather than kaix_decref, so the gate still prints OK.

Evidence: kir_c_fn.kai:60 and kir_c_ops.kai:192 emit KD(...); no C emitter file writes kaix_decref. Found by reading the code, not by running it.

Defence (confirmed-by-running): Emitted the C with installed kai 0.210.2: scrutinee drops are spelled KD(...), never kaix_decref, so the negative grep in test-tco-309 cannot catch a drop. c-probe.sh does no macro expansion. No regression was injected.


## [low, confirmed once] stage2/Makefile:3433

test-units never runs positive fixtures or compares their .out.expected.

A wrong result from real.round_half_even or real.trunc on a measured Real in real_round_measure.kai leaves test-units green despite the golden sitting beside it.

Evidence: The positive branch runs only `$(KAIC2) ... $$f > /dev/null` and prints 'units OK'.

Defence (confirmed-by-reading): The positive branch of test-units only runs kaic2 with stdout sent to /dev/null. No other gate compares real_round_measure.out.expected (prune-differential only compares two builds with each other). The current output matches the golden, so this is a coverage gap, not a present wrong result.


## [low, confirmed once] tests/fmt_property.sh:410

The formatter property gate (and fmt_fixtures.sh:105) treats a kai fmt panic as a documented refusal.

A corpus file that parses but makes the formatter hit panic("kai fmt: map literal with an odd entry list") is counted as 'refused (out of scope)' and the gate exits 0.

Evidence: All 'kai fmt:' strings in stage2/compiler are panic() messages; the R status never influences the exit code. Traced by reading, not run (no built kaic2).

Defence (confirmed-by-reading): fmt_property.sh:410 and fmt_fixtures.sh:105 accept any stderr containing 'kai fmt:', and every such string in stage2/compiler is a panic. No formatter panic was triggered by running. Impact is limited because fmt_tree (tier0) reports REFUSED for non-exempt tracked files in the same corpus.


## [low, confirmed once] tests/km_ledger.sh:24

The 'n/a' fallback in score_of and loc_of (lines 24 and 27) is unreachable, so a missing or failing km yields empty columns.

With km not installed, 'km score ... 2>/dev/null | grep | sed || echo n/a' returns sed's status 0 and prints nothing. The ledger shows blank SCORE and LOC and exits 0.

Evidence: The script uses 'set -eu' without pipefail, and the pipeline's last command is sed.

Defence (confirmed-by-running): A shell snippet with a missing command in place of km, under set -eu without pipefail, printed an empty value with rc=0 instead of n/a. The script is a hand-run report.


## [low, confirmed once] tests/namespace_matrix_status.sh:407

The status report ignores DIAG.forbidden, so a diagnostic fixture that emits a forbidden line is counted as passing. The line cited is where the DIAG.expected handling sits in page numbering; in the file it is lines 78-83.

examples/namespace-collisions/diag_no_raw_c forbids 'KaiValue' and 'no member named'. If the diagnostic held both the expected needles and 'KaiValue', the report says the cell passes while the CI diag axis fails it.

Evidence: tools/nscol-run.sh check_diag reads DIAG.forbidden. namespace_matrix_status.sh never mentions it. Four fixtures carry the file.

Defence (confirmed-by-reading): namespace_matrix_status.sh:73-83 never reads DIAG.forbidden, while nscol-run.sh:158-164 enforces it and four fixtures carry the file. A fixture that also has an .out, .test or .check golden would not even reach the DIAG branch. It only affects a hand-run report; CI's diag axis still catches it.


## [low, confirmed once] tests/namespace_matrix.sh:177

The thin baseline path is relative to the current directory, unlike every other path in the script.

Run from stage2/ as ../tests/namespace_matrix.sh: the file is not found, thin_baseline stays 0, and the gate reports 'thin cells N > baseline 0' and exits 1 on a clean tree.

Evidence: thin_baseline_file="tests/namespace_matrix_thin_baseline.txt" has no $ROOT prefix and the script never cds.

Defence (confirmed-by-running): On a scratch copy, running from the root gave rc=0. Running from stage2/ reported 'thin cells 72 > baseline 0' with rc=1. The Makefile runs it from the root, so only manual invocation from elsewhere is affected.


## [low, confirmed once] tests/namespace_matrix.sh:107

An unknown axis label on a row with an existing fixture aborts the whole matrix check under set -e, skipping the remaining rows and the summary.

A row with axes 'c,natve' and an existing fixture prints the AXIS message, then golden="$(axis_golden natve)" returns 1 and the script exits. Later structural errors are never reported.

Evidence: axis_golden returns 1 for unknown labels, and a plain assignment from a failing command substitution triggers set -e. The gate still fails, so only the diagnostics are lost.

Defence (confirmed-by-running): On a scratch copy with axes 'c,natve', the script printed the AXIS messages and exited 1 without the summary line. The gate still fails; only the later diagnostics are lost.


## [low, confirmed once] tools/check-attribution-trailers.sh:26

A failing `git rev-list` in the for-word substitution does not trip `set -e`, so the commit check is skipped and the script reports OK.

`PR_BODY= sh tools/check-attribution-trailers.sh deadbeef cafebabe` prints 'fatal: ambiguous argument' then 'check-attribution-trailers OK' and exits 0.

Evidence: Reproduced in the clone (read-only command); observed rc=0.

Defence (confirmed-by-running): Ran it in the clone (read-only): git printed 'fatal: ambiguous argument', then the script printed OK and exited 0. CI checks out with fetch-depth 0 and passes real PR SHAs, so triggering it there is unlikely.


## [low, confirmed once] tools/closure-shape-gen.sh:196

The parity harness status is discarded with `|| true`; only a SKIP line or `^FAIL ` fixture lines are inspected, so a harness that dies early counts as zero divergence.

If test-backend-parity.sh exits with 'test-backend-parity FAIL - bin/kai not found', the gate prints 'generated=256 compile=256 diverge=0' and exits 0.

Evidence: Reproduced with a scratch copy and a stub parity script that exits 1; closure rc=0. The real harness's message at tools/test-backend-parity.sh (bin/kai not executable) does not match '^FAIL '.

Defence (confirmed-by-running): A scratch copy with a stub parity script that prints the FAIL line and exits 1 reported generated=256 compile=256 diverge=0. The script then ends on an empty diverge file. The make target depends on bin-kai, so that exact exit is unlikely, but other early exits are masked too. I saw no root Makefile or workflow caller of the target.


## [low, confirmed once] tools/bench-phases.sh:80

The 'no-stdlib' control row runs the same command as the 'default (emit C)' row, so it controls for nothing.

Line 80 runs `kaic2 --path $STDLIB_ROOT $SRC`; line 85 runs the same with an empty $prelude_flags. Both rows measure the full stdlib compile, and -q skips only a duplicate.

Evidence: prelude_flags is the empty string (line 42).

Defence (confirmed-by-reading): prelude_flags is empty, so the 'no-stdlib' row and the 'default (emit C)' row run the same command. It is only a bench script, and core is auto-loaded, so the control row measures nothing distinct.


## [low, confirmed once] tools/runtime-global-audit.sh:93

The enumerator drops every line containing '(', so definitions carrying __attribute__((...)) are never audited.

stage2/runtime/core_basic.h:536 `__attribute__((weak)) int __kai_build_debug = 0;` is a mutable global with no allow-list entry, yet it is not reported. A new racy global declared the same way also passes.

Evidence: `grep -vE '\('` at line 93, and the line-91 regex must start with a type word; grep of tools/baselines/runtime-globals for __kai_build_debug finds nothing.

Defence (confirmed-by-running): Ran enumerate_plain on stage2/runtime/core_basic.h: __kai_build_debug is not listed. The '(' filter drops any definition carrying __attribute__. The only such global seen is this weak write-once flag, so the present impact is nil and the hole is for future globals.


## [low, confirmed once] tools/runtime-preprocess-diff.sh:56

The preprocessor's exit status is lost in the pipe to sed and grep (POSIX sh, no pipefail).

If $CC -E fails partway in both trees (for example a header missing on the host), both truncated texts compare equal and the script prints 'identical' and exits 0.

Evidence: Reproduced in scratch: `cc -E -P t.c | sed ... | grep -v '^$'` on a file with a missing include printed the first line and returned status 0.

Defence (confirmed-by-running): In scratch, cc -E -P on a file with a missing include piped to sed and grep under 'set -eu' returned 0 with truncated text. A false 'identical' needs both trees to fail the same way; cc's error still reaches stderr, and a one-sided failure reports DIFFERS.


## [low, confirmed once] tools/prune-differential.sh:193

An empty array is expanded under set -u, which fails on bash 3.2.

On stock macOS (/bin/bash 3.2 as env bash), the pruned variant of a fixture with no extra env aborts with 'env[@]: unbound variable', while the whole-core variant runs, so cases report FAIL.

Evidence: `local env=()` at line 189 and `env "${env[@]}"` at line 193; `/bin/bash -c 'set -u; a=(); (echo "${a[@]}")'` gives 'unbound variable' on this machine.

Defence (confirmed-by-running): /bin/bash 3.2 gives 'env[@]: unbound variable' for an empty array under set -u. The shebang is env bash, so only hosts whose first bash is 3.2 are affected; this machine resolves to 5.3 and CI runs on Linux.


## [low, confirmed once] tools/run-mn-stress.sh:72

Uses `declare -A`, which bash 3.2 does not have.

On stock macOS bash 3.2, `tools/run-mn-stress.sh x.kai` builds the fixture and then aborts at 'declare: -A: invalid option' under set -e.

Evidence: runtime-global-audit.sh:100-102 documents that macOS ships bash 3.2 without declare -A.

Defence (confirmed-by-running): /bin/bash 3.2 aborts on 'declare -A count=([ok]=0)' with exit 1 (the message is 'ok: unbound variable'). It only affects stock macOS bash, and this is a maintainer tool, not a gate.


## [low, confirmed once] tools/tier1-light-costs-refresh.sh:55

A missing or unreadable log file is ignored: `cat "$@" | awk` runs under `set -eu` without pipefail, so the script rewrites the cost table and exits 0.

`tools/tier1-light-costs-refresh.sh typo.log`: cat prints an error, awk gets no log lines, every row is kept as 'no sample', rows outside the pool are dropped, and the table is overwritten with exit status 0. With one good and one mistyped log, the medians silently come from partial data.

Evidence: Line 40 is `set -eu`. Line 55 pipes cat into awk, so only awk's status counts, and line 120 copies the result over the cost file unconditionally.

Defence (confirmed-by-running): Ran a scratch copy with a stub stage2/Makefile and a missing log. cat printed 'No such file', the script exited 0 and rewrote the cost table, with every base 'kept'. The impact is limited: a manual developer tool, a git-tracked output and messages visible on stderr. No guard was found.


## [low, confirmed once] tools/walker-catchall-audit.sh:44

The failure of observed_type is swallowed by the `| sort -u` pipeline, so the scan-error path is never taken.

If `type Decl` is renamed so that no constructors are read, `--list` exits 0 with a partial list, and the audit reports the Decl baseline entries as stale ('delete its file') instead of 'scan errored'.

Evidence: The script has `set -u` only. A minimal reproduction of the same shape returns status 0.

Defence (confirmed-by-running): In a scratch copy with type Decl renamed, --list printed 'no constructors read for Decl' and exited 0, and the audit reported Decl baseline entries as stale instead of 'scan errored'. The audit still exits 1 and the real cause shows on stderr, so only the message misleads. --list itself also ends in an unconditional exit 0.


## [low, confirmed once] tools/tier1-light-plan.sh:95

A shard number outside 1..<shards> prints an empty slice and exits 0 instead of being rejected.

`make -C stage2 test-light-shard SHARD=2` with the default SHARDS=1 gets an empty slice, reports '0 targets' and succeeds without running any test.

Evidence: Line 88 validates only n and parallelism. Line 95 prints slice[want] whether or not want is in range, and the test-light-shard recipe skips the run when the slice is empty.

Defence (confirmed-by-running): tier1-light-plan.sh 2 1 test-a test-b gave empty output and exit 0. By reading, the test-light-shard recipe skips the run on an empty slice and succeeds. CI passes hard-coded shards 1..11 with TIER1_LIGHT_SLICES=11, and test-light-partition covers the pool. It bites manual misuse, or a mismatch that would only leave an extra shard idle. The native-wrapper recipe already rejects an empty slice.


## [low, confirmed once] tools/test-effects-goldens.sh:57

The native effects-golden gate skips with success when the native backend is broken, not only when it is absent.

In tier1-native, a change that makes `KAI_BACKEND=native kai build` fail for `fn main() : Int = 0` prints 'SKIP (native backend unavailable...)' and exits 0, so the step is green with no golden compared.

Evidence: probe_native_or_skip discards the build output and exits 0 on any failure; the workflow step does not check for a pass count.

Defence (confirmed-by-running): A scratch copy of the script with a bin/kai that exits 1 and TARGET_BACKEND=native printed SKIP and exited 0. The claimed tier1-native green outcome is refuted by reading the workflow: the earlier RC leak step in the same job builds with --backend=native and requires 'PASS — [1-9]', and the goldens step has no `if: !cancelled()`, so a broken backend fails the job first; test-native-parity.sh in native-fixtures also fails hard. The false green remains for local or direct runs, or a failure specific to the probe program.


## [low, confirmed once] tools/test-info.sh:80

The lint-rule documentation gate silently checks only discard_pure_value.

Delete `redundant_if_bool` from `kai lint --help` or docs/info/lint.md: test-info still passes.

Evidence: The grep pattern `LF("[a-z_]*"` matches one call site; the other 13 rule names are on the line after `LF(`.

Defence (confirmed-by-running): The script's exact grep pipeline returns only discard_pure_value out of 14 rule names, so the other 13 are never checked against `kai lint --help` or `kai info lint`. No other gate covers this. I ran the extraction, not a delete-a-rule-and-rerun scenario.


## [low, confirmed once] tools/native-perf/run.sh:57

Timing and build logs use fixed paths /tmp/.npt and /tmp/.npbuild, and best_time ignores the benchmark's exit status.

Two concurrent runs overwrite each other's timing file and report each other's numbers. A benchmark binary that crashes is reported with a normal best(s) time.

Evidence: Line 57 writes and reads /tmp/.npt with the status taken from the grep|awk pipeline; line 70 writes /tmp/.npbuild.

Defence (confirmed-by-reading): Half holds. Fixed /tmp/.npt and /tmp/.npbuild are shared between concurrent runs (read). The crash half is refuted by running a copy of best_time: under /bin/sh (the shebang) and dash, a benchmark that fails or segfaults makes set -e abort the script (rc 1/139), so no normal time is printed. It would be reported only if run with plain bash.


## [low, confirmed once] tools/cost-ab.sh:210

run_probe always passes the base tree's EDITION, and `accepts` validates the input tree with each side's binary against $tree/stdlib, while the measurement uses each side's own stdlib.

A branch bumps EDITION or changes stdlib so that the base tree is rejected and the head tree becomes INPUT_TREE. `accepts` compiles it with the head EDITION, but run_probe compiles it with the base EDITION and can die with '<bin> failed on main.kai'. Similarly a tree accepted with its own stdlib can fail against the other side's stdlib.

Evidence: Line 136 sets EDITION from BASE_TREE; line 184 uses $(cat $tree/EDITION) and $tree/stdlib; lines 210 and 754-755 of the page (run_probe calls) pass $EDITION and BASE_STDLIB/BRANCH_STDLIB.

Defence (confirmed-by-reading): accepts() validates with the input tree's stdlib and EDITION for both binaries, but run_probe uses each side's own stdlib and the base EDITION. The edition half is narrower: an edition unknown to the base binary already fails in accepts, so it needs a bump between known editions. The failure is a loud die.


## [low, confirmed once] tools/cost-ab.sh:116

--base-tree and --branch-tree are accepted and then silently ignored when --base is given.

`tools/cost-ab.sh --base origin/main --base-tree /other/tree` measures the worktree built from origin/main; /other/tree is overwritten without a warning.

Evidence: Lines 116-117 assign BASE_TREE and BRANCH_TREE unconditionally after option parsing.

Defence (confirmed-by-reading): Lines 116-117 overwrite both unconditionally. The usage lists options for both forms and does not say the tree flags are ignored with --base.


## [low, confirmed once] tools/coverage-probe.sh:99

The heading is interpolated into a grep regex, so a heading with brackets never matches itself and its skip marker is not seen.

For '## `State[t]`' the pattern treats [t] as a character class. A `<!-- coverage: skip -->` added under it is ignored and the heading is still probed.

Evidence: Line 99 `grep -A 1 "^## ${heading}$"`. The probed docs contain headings such as '## `State[t]`' and '## The `Actor[msg]` effect'.

Defence (confirmed-by-running): grep -A 1 on '## `State[t]`' with a skip marker returned no match. Latent: no bracketed heading in the probed docs carries a skip marker today.


## [low, confirmed once] tools/fixture-dir.sh:191

Under `set -e`, `n=$(grep -cF ...)` exits the script when the count is 0, before the diagnostic is printed.

A .warn-once.expected line that the compiler no longer emits: the fixture dies with no 'warning not exactly once' message and no stderr dump.

Evidence: Line 53 `set -eu`; grep -c exits 1 on zero matches and the assignment takes that status.

Defence (confirmed-by-running): A set -eu snippet with n=$(grep -cF ...) returning 0 exited 1 with no diagnostic. The fixture still fails; only the message and stderr dump are lost.


## [low, confirmed once] tools/fixture-dir.sh:134

A `# fixture: target=<name>` mark is silently ignored on the native backend instead of being rejected.

A fixture with a target mark in a directory declaring `backends: c native` builds for the host on native and passes without testing the named target.

Evidence: Line 111 computes tflag; the native compile() on line 137 does not use it, and line 134 does not reject it.

Defence (confirmed-by-reading): Native compile() ignores tflag and line 134 does not reject it. Latent: the only target marks are in examples/wasm and examples/wasi, both declaring backends: c.


## [low, confirmed once] tools/prebuilt-kaic2.sh:177

The usage text is cut off mid-sentence.

Running prebuilt-kaic2.sh with no subcommand prints header lines 2-16, ending at '...kaikai-prebuilt; the newest', and drops the rest of the KEEP and key explanation.

Evidence: sed -n '2,16p' "$0", while the header comment runs to line 21.

Defence (confirmed-by-reading): sed -n '2,16p' stops at 'kaikai-prebuilt; the newest', while the header runs to line 20.


## [low, confirmed once] tools/prebuilt-kaic2.sh:43

boot_tag writes a shared $STORE/bootroot/VERSION outside the lock.

Two worktrees run seed or has at once for commits with different VERSION files. One reads the other's VERSION, derives the wrong <sha>-<tag> key, and has misses a stored build or build_locked dies on the boot= mismatch.

Evidence: key_of calls boot_tag before with_lock (lines 106, 158-160, 174, 177). The store is shared by every worktree.

Defence (confirmed-by-reading): boot_tag writes the shared $STORE/bootroot/VERSION outside the lock, and kaic-boot.sh release_version reads it back. The race is real. The boot= check at line 139 prevents storing a wrongly keyed build, so the effect is a false miss in 'has' or a spurious die, in a narrow window.


## [low, confirmed once] tools/symid-names-gate.sh:72

The compiled check passes when the compiler run on stage2/main.kai fails (see P523-3).

kaic2 panics on stage2/main.kai with --check-written-eq after passing the probe: `extra` is empty and the gate prints `symid-names OK`.

Evidence: compared() pipes kaic2 into awk and sort without pipefail; reproduced with `false`.

Defence (confirmed-by-running): A snippet with `false` in place of kaic2 takes the OK branch. A main.kai that does not compile would fail other gates, but a panic only under --check-written-eq would not.


## [low, confirmed once] tools/symid-pipeline-gate.sh:438

The last EXIT trap replaces the earlier one and omits CTORCACHE, QCACHE, ECACHE and EIMP.

Every successful run leaves four temp directories behind.

Evidence: Line 351 traps seven directories; line 438 traps only CACHE, TWIN, CUTCACHE and STAMPCACHE.

Defence (confirmed-by-reading): The trap at line 438 replaces the one at 351 and omits CTORCACHE, QCACHE, ECACHE and EIMP.


## [low, confirmed once] tools/superlinear-survey.py:23

fn_re matches only `fn` and `pub fn`, not `pub(pkg) fn`.

A pub(pkg) function is never analysed under its own name: its body is appended to the preceding function, so rec, walks, callers and reported fn names are wrong.

Evidence: stage2/compiler has 3324 `pub(pkg) fn` definitions; tools/symid-census/sources.py:6 handles the qualified form.

Defence (confirmed-by-running): fn_re.match on a `pub(pkg) fn` line returns None, and stage2/compiler has about 3300 such definitions. This is an advisory manual survey tool, not a gate.


## [low, confirmed once] tools/superlinear-survey.py:50

Functions are stored by bare name, so homonyms in different files overwrite each other.

Two compiler files each defining a helper with the same name: only the last one loaded is analysed, and a superlinear list_append in the other is not reported.

Evidence: `FNS[n]=dict(...)` is keyed by n alone.

Defence (confirmed-by-running): FNS is keyed by bare name, and using the tool's own definition pattern there are 51 duplicated names across stage2/compiler/*.kai.


## [low, confirmed once] tools/test-backend-parity.sh:582

Ratchet messages name native parity and tools/native-parity-baseline.txt for every target.

A wasm or wasi run with a closed or new gap tells the developer to edit, or not edit, native-parity-baseline.txt instead of $PARITY_BASELINE.

Evidence: Lines 534, 552, 556 and 582 hard-code the text while lines 199-202 select the baseline per target.

Defence (confirmed-by-reading): Messages in the ratchet block hard-code native-parity and native-parity-baseline.txt while PARITY_BASELINE is selected per target at lines 199-202.


## [low, confirmed once] tools/test-packages.sh:135

Package parity passes when both backends fail.

examples/packages/transitive fails under 'kai run .' on C and native (for example the OOM the file mentions at 348-350): both captures are empty, so parity-transitive reports ok and no golden run exists for it.

Evidence: Both pipelines end in '|| true' with stderr discarded, followed by a bare string equality at 137.

Defence (confirmed-by-reading): Both captures end in '|| true' with stderr dropped, then compared for equality. Exposure is narrower than stated: auto_install and git_tag_alias are golden-checked by check.sh, and backend parity would flag an oracle build failure of transitive. I did not run the package.


## [low, confirmed once] tools/test-packages.sh:99

Negative package fixtures do not require the build to fail.

If the pub-leak check in pub_leak/consumer is demoted to a warning with the same text, the build succeeds and run_negative still reports ok.

Evidence: out="$(... kai build . 2>&1)" || true, then only grep -qF of the substring.

Defence (confirmed-by-reading): Line 99 discards the exit status and line 100 only greps for the substring; no guard elsewhere in run_negative. A successful build that prints the text passes.


## [low, confirmed once] tools/test-native-selfhost-gate.sh:176

Under set -e, vout="$("$BIN" --version 2>&1)"; vrc=$? exits at the assignment, so the crash diagnostic and cleanup at 177-180 never run.

The native-built compiler segfaults on --version: the job ends with a bare exit 139 and prints neither the output nor the message.

Evidence: set -eu at line 27; the comment at 192-194 describes this same trap, guarded there with '|| ncrc=$?'.

Defence (confirmed-by-running): A snippet with the same shape under set -eu inside an if body exited 139 at the assignment and never reached the next line. Line 176 is in an elif body, so set -e applies. The gate still fails, only the diagnostic and rm are lost.


## [low, confirmed once] tools/test-native-selfhost-gate.sh:196

The native-built compiler compiles the samples without $EDITION_FLAG (also line 216), while the C oracle it is compared byte for byte with gets it (204, 222).

For a construct whose lowering differs between the default oldest edition and the repo's EDITION, the gate reports a false native codegen divergence, and the current edition is never exercised by the native binary. Today's trivial and Layout samples have not been shown to differ.

Evidence: Lines 42-44 state a flagless kaic2 runs the oldest edition.

Defence (confirmed-by-reading): Lines 196 and 216 omit $EDITION_FLAG while 204 and 222 pass it. EDITION is hanga-roa and flagless runs use the oldest edition. No divergence has been shown for the current samples, so it is latent.


## [low, confirmed once] tools/test-web.sh:130

Expanding an empty array under set -u aborts on bash 3.2.

On macOS with /bin/bash and a driver on PATH, the first fixture without a .steps.js exits the script with 'steps[@]: unbound variable'.

Evidence: /bin/bash -uc 'steps=(); echo "${steps[@]}"' prints 'steps[@]: unbound variable' on GNU bash 3.2.57; the script sets set -u.

Defence (confirmed-by-running): /bin/bash -uc with an empty array reports 'steps[@]: unbound variable'. The script sets set -u and only two .steps.js files exist. It bites only where env bash is 3.2 and a browser driver is present; CI runs the browsers on a newer bash.


## [low, confirmed once] tools/test-release-determinism.sh:28

The determinism check can succeed without comparing any cache directory, and a broken native build silently drops the native leg.

With KAI_LTO_CACHE_DIR, KAI_MODULAR_CACHE_DIR and KAI_NATIVE_MODULAR_CACHE_DIR exported, XDG_CACHE_HOME is bypassed, all three parts are skipped and it prints ok. If the native probe at line 15 fails on a KAI_LLVM build, only c is tested and it still prints ok.

Evidence: '[ -d ... ] || continue' with no compared-count assertion; lines 14-17 treat any native build failure as absence.

Defence (confirmed-by-reading): '[ -d ] || continue' has no count, cli_caches.root is env_or(override, XDG path), and the native probe treats any build failure as absence. It needs exported cache variables or a broken native build.


## [low, confirmed once] tools/test-wasi.sh:130

A native wasm guard check reports ok for unrelated build failures.

A native build with CFLAGS -DKAI_HOST_FIBERS=1 that crashes or fails at link without mentioning 'bitcode' is printed as 'ok: bitcode absent'.

Evidence: Lines 125-131: the final else branch is unconditionally ok.

Defence (confirmed-by-reading): The else arm at 129-130 is unconditionally ok. The earlier successful native build at line 114 limits the unrelated causes to ones triggered by the changed CFLAGS.


## [low, confirmed once] tools/native-perf/README.md:12

The documented single-bench command passes a path that does not exist from the repo root.

`tools/native-perf/run.sh benches/arith_runtime.kai`, run from the root like the neighbouring examples, hands `benches/arith_runtime.kai` unchanged to `kai build`. It prints BUILD-FAIL for both routes.

Evidence: run.sh sets BENCHES="$*" and neither changes directory nor prefixes BENCHDIR. There is no root-level benches/ directory; the file is at tools/native-perf/benches/.

Defence (confirmed-by-reading): run.sh sets BENCHES="$*" and passes each path to `kai build` without a cd or a BENCHDIR prefix. There is no root-level benches/ directory, so the README's root-relative example fails with BUILD-FAIL. The installed kai reports 'file not found' for a missing path.


## [low, confirmed once] examples/namespace-collisions/cache_warm_same_result/main.kai:1

The cache/warm matrix cell is never exercised warm.

A defect where a warm-cache build resolves fa.tag/fb.tag to the wrong module passes the namespace corpus, since the fixture is built once per axis.

Evidence: tests/namespace_matrix.tsv:391 declares cache/warm; tools/nscol-run.sh check_c_build/check_kai_build build and run once with no warm-up run.

Defence (confirmed-by-reading): nscol-run.sh builds each fixture once per axis. The C axis passes a pre-warmed --core-cache-dir, but that caches only core, so fa/fb are never deliberately compiled twice. Other cache tests (test-user-cache, neg_import_cycle.user-cache) exist, but none found runs this homonym shape warm.


## [low, confirmed once] tools/mutate-known-equivalent.txt:37

A drifted suppression (`stdlib/core/string.kai:200:literal`) now hides a mutant that is not equivalent.

`kai mutate` on core.string perturbs `if string_length(from) == 0` in `replace` to `== 1`. It is counted as a known equivalent rather than run, although replacing a one-character `from` would then return the input unchanged.

Evidence: string.kai:200 is that `replace` guard. The entry's reason describes `w <= 0` / `else { w }` from string_cp_len stepping. cli_mutate.kai `equivalent` matches on file:line:operator only, and mutate.kai emits a literal mutant for the integer 0. Confirmed by reading the code, not by running kai mutate.

Defence (confirmed-by-reading): Refutation failed. `kai mutate --list` (installed 0.210.2) on a scratch copy of string.kai shows a literal site at 200:29, the `0` in `string_length(from) == 0`. mut_int_perturb turns it into `1`, and `equivalent` matches only file:line:operator, so tools/mutate-known-equivalent.txt line 33 skips it although it is not equivalent (a one-character `from` would no longer be replaced). The sibling `200:compare` entry is inert, since `==` has no compare mutant. The suppression itself was not run end to end. It affects mutation-report honesty only, and the README sed workflow carries it over too.


## [low, confirmed once] tools/audit-test-wiring.sh:52

The orphan-target guard counts a target's own recipe lines as references, so a target that names itself in an echo passes as wired.

test-stdlib-survey is run by no tier, workflow or script and is not allowlisted, yet the audit accepts it because its own recipe prints `echo "test-stdlib-survey: ..."`. Any new orphan gate with a self-naming recipe line passes the same way.

Evidence: Line 52 builds the refs from every Makefile line mentioning test-* and drops only definition and .PHONY lines. Recomputing the same refs while excluding each target's own recipe changes exactly one verdict: test-stdlib-survey.

Defence (confirmed-by-running): Rebuilt the script's refs file in scratch with the same shell pipeline: the only match for test-stdlib-survey is its own recipe echo, with none in workflows, registry or tools scripts, and it is not allowlisted. So target_wired passes it.
