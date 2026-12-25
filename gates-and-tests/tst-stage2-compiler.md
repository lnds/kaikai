# tst: stage2-compiler

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/compiler/cache_delta_test.kai`

### 483-505  net 18, risk low, repeated-test-recipe
- **Claim** (P23-7, T4-redundant-test, 483-505): Inline determinism (2a) and sensitivity (2b) checks repeat what iface_acc_contract_ok already asserts
  - Evidence: iface_acc_contract_ok (410-427, called at 512) checks order/renumber invariance with the same pair(90,91)/id(42) twin and sensitivity to a changed scheme through the same iface_acc_extend/iface_acc_hash. The OK message at 521-522 prints hb/hm and would need trimming; the gate only matches OK*.
  - Defence: iface_acc_contract_ok checks order and renumbering invariance and scheme sensitivity through the same iface_acc_extend and iface_acc_hash, and the pinned digests run earlier. The OK message printing hb and hm needs trimming; the gate only matches OK*. The nested ifs must be restructured.
- **Second judge** (remove, net 18, risk low): iface_acc_contract_ok, run by the same selftest, covers entry reordering, tyvar renumbering (d1r equals the twin) and sensitivity to a changed scheme through the same extend and hash functions. The OK message uses hb and hm, so edit it, together with K218.

### 506-507  net 2, risk low, test-cannot-fail
- **Claim** (P23-8, T1-cant-fail, 506-507): 'iface hash not idempotent' compares a pure function with itself on the same input
  - Evidence: hb = mdelta_iface_hash(base) (line 493); line 506 recomputes mdelta_iface_hash(base) != hb. Cross-run stability is already covered by the pinned digests (462-467).
  - Defence: Recomputes the same pure hash on the same value. At most it could catch an in-place mutation between two uses; the pinned digests and the round-trip checks already hash repeatedly. No other reason found.
- **Second judge** (remove, net 2, risk low): It compares a pure hash with itself on the same value, and pinned_digests_ok already pins mdelta_iface_hash output to a constant.

## `stage2/compiler/resolve_program.kai`

### 786-801  net 12, risk low, repeated-test-recipe
- **Claim** (P202-4, T4-redundant-test, 786-801): The selftest gate `rst_walk_stamps` has the same body as `rst_call_reaches_decl` (lines 704-712). Its branch at lines 800-801 goes too, and the OK message count drops from 7 to 6.
  - Evidence: Both resolve [helper, caller -> helper] and return rst_is_sym(rst_sym_in(ds, rst_id("caller", None))). walk_stamps runs first, so the call_reaches_decl failure message can never be printed. Gate: make test-resolve-sym.
  - Defence: rst_walk_stamps and rst_call_reaches_decl have identical bodies, so they fail under the same breakage. The '7 gates' string appears only at line 813. The Makefile test-resolve-sym target only runs the selftest and pins no count. Update the count to 6.
- **Second judge** (remove, net 12, risk low): rst_walk_stamps has the same body as rst_call_reaches_decl (K1727, which stays), so the same breakage still fails. Also delete its branch and change '7 gates' to '6 gates'.
