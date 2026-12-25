# tst: tools

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tools/backend-parity-skips.txt`

### 119-124  net 6, risk medium, check-not-run
- **Claim** (X-baselines-4, H2-unrun-or-rerun, 119-124): The issue_141_log_default skip gives a reason that no longer holds: the timestamp is masked before comparison. It still keeps the fixture out of the backend-parity and M:N corpus walks. The entry is also read by rc-native-census, so the census needs its own handling first.
  - Evidence: _kai_log_emit writes `[%Y-%m-%dT%H:%M:%SZ]`, which kai_corpus_normalize_timestamps replaces; test-backend-parity.sh target_normalize and lib/mn-observe.sh:59 both call it. However rc-native-census.sh nondet_exempt reads this line, and the census compares stdout+stderr with a golden holding only `log_default: ok`, so deleting it alone would turn the census red.
  - Defence: The reason is obsolete: after timestamp masking, C and native builds gave identical 2>&1 output at 1 and 4 threads. The claim's census caveat is wrong: golden_matches accepts stdout alone, stdout is exactly `log_default: ok` and the log lines go to stderr, so removing the line does not turn the census red. Removal adds the fixture to the parity, M:N and wasm/wasi walks. The wasm/wasi walks were not run and could report a new gap.
- **Second judge** (remove, net 6, risk medium): Parity and M:N walks mask [ISO-Z] timestamps on both sides (corpus.sh:119-120, test-backend-parity.sh target_normalize/oracle_run). The census needs no extra handling: golden_matches accepts stdout alone and the golden is only 'log_default: ok'. Not run here.

## `tools/prune-differential-skips.txt`

### 2-3  net 2, risk low, check-not-run
- **Claim** (X-baselines-3, H2-unrun-or-rerun, 2-3): Both entries (m8x_2_yield_interleave, m8x_4_recv_blocking) are obsolete. Their output order is pinned, so they are excluded from the pruning differential for no reason. Keep the file, which the workflow path filter names.
  - Evidence: Both fixtures have a sibling .env with KAI_THREADS=1, dated before the skip file (2026-10-21). prune-differential.sh run_variant reads it via kai_corpus_meta and exports it; the workflow runs the script from the repo root, so the relative env path resolves. The M:N gate compares both byte for byte (its order-dependent list is empty).
  - Defence: The skip was justified when added (88f3b9417): the script then had no KAI_THREADS handling. 45bec631d later made run_variant read the sibling .env, and both fixtures pin KAI_THREADS=1. I ran each natively 8 times at one thread and the output was identical every time. Keep the file, which the workflow path filter names. The env lookup is relative to cwd, which is the repo root in the workflow.
- **Second judge** (remove, net 2, risk low): Both fixtures have .env KAI_THREADS=1, which prune-differential.sh passes through kai_corpus_meta, so their output order is pinned. Keep the file and its header.

## `tools/rc-native-census-skips.txt`

### 15-15  net 1, risk low, check-not-run
- **Claim** (X-baselines-2, H2-unrun-or-rerun, 15-15): Obsolete skip: `perceus/let_bound_big_int_multiuse:1639` parks a signed-shift UBSan bug that is already fixed, so this fixture stays out of the nightly ASAN+UBSan census.
  - Evidence: stage0/runtime_llvm.c:1442 kaix_core_bit_shl shifts in uint64_t with `& 63`. Fix dc8c2bec8 (#1644, closes #1639) is an ancestor of 175b3d1b7, the commit that added the census and this line. rc-native-census.sh has no stale-entry check. I did not run the fixture.
  - Defence: kaix_core_bit_shl now shifts in uint64_t with a masked count (stage0/runtime_llvm.c:1442, same in runtime_llvm_decls.h). Fix dc8c2bec8 is an ancestor of 175b3d1b7. The only reader is the grep in collect_fixtures, and the file's own rule says to remove the line once the issue closes. The census itself was not re-run under UBSan.
- **Second judge** (remove, net 1, risk low): The parked shift bug is fixed: kaix_core_bit_shl shifts through uint64_t (runtime_llvm.c:1442). The skip header says to remove the line once fixed. The census was not re-run here.

## `tools/symid-survives-gate.sh`

### 1-58  net 58, risk low, test-cannot-fail
- **Claim** (P523-1, T1-cant-fail, 1-58): The gate looks for `EHandle(..., sym_none())`, but EHandle no longer has a SymId slot, so it cannot fail. Its header, ALLOW list and suggested fix describe the old node shape. Remove the script and its Makefile target and FAST_GATES entry, or retarget it at the DeclRef slot.
  - Evidence: ast.kai:142 has EHandle(Expr, DeclRef, [TypeExpr], Option[Expr], Option[Binder], [HClause], Option[HReturn]); ast_ids.kai:39 has DeclRef = DrWritten(..) | DrSym(SymId). The scan regex needs `, sym_none()` as a direct argument, which would not type-check. The identity-free form DrSym(sym_none()) does not match (tried: grep -c gives 0). The same scan over stage2/compiler matches no site at all.
  - Defence: ast.kai:142 gives EHandle a DeclRef second slot and no SymId slot, so sym_none() cannot be a direct argument. The regex also does not match DrSym(sym_none()) (ran it: 0). Searched Makefile (365-366, FAST_GATES 236), CI and tools. The other references are only the Makefile target and a comment in decl-symid-survives-gate.sh:13-16, which must be edited too. The script cannot fail as written. Retargeting it at DrSym is the alternative.
- **Second judge** (remove, net 61, risk low): EHandle has no SymId slot (ast.kai:142), so no well-typed code can match the sym_none() regex; the gate reports 0 sites. Remove the script, its Makefile target and FAST_GATES/.PHONY entries, and the companion paragraph in decl-symid-survives-gate.sh.

## `tools/test-kai-cli.sh`

### 121-121  net 1, risk low, repeated-test-recipe
- **Claim** (P526-12, T4-redundant-test, 121-121): The `info --list` first-line check is contained in test-info.sh, which compares the whole list with docs/info.
  - Evidence: tools/test-info.sh lines 31-38 require `kai info --list` to equal every sorted docs/info/*.md name, through the same bin/kai. Both test-info and test-kai-cli are in tier1.
  - Defence: test-info compares the whole `info --list` output with docs/info. Both are in `make tier1`. In CI test-kai-cli appears only via shard-9 in daily.yml, whose matrix also has shard-5 (test-info), and shard-5 also runs in tier1.yml. The only difference is LC_ALL=C sorting.
- **Second judge** (remove, net 1, risk low): test-info.sh compares the whole `info --list` output with docs/info and checks exit status. Both run in tier1 (shards 5 and 9).

## `tools/test-p2-status.sh`

### 142-148  net 7, risk low, test-cannot-fail
- **Claim** (P529-8, T4-redundant-test, 142-148): The 'first word is active or optout' loop repeats what the exact-string checks already assert.
  - Evidence: Lines 97, 103, 109 and 116 compare the full status string for the same two sandboxes, so any first-word change fails there first.
  - Defence: The loop revisits only the none and regen sandboxes, whose full status strings are compared exactly at 97, 103, 109 and 116. assert-runtime-bc.sh only compares the status with 'active'. No unique failure mode found.
- **Second judge** (remove, net 7, risk low): The loop re-reads two sandboxes whose exact status strings are already asserted (lines 97 and 116), so it cannot fail unless those fail first.
