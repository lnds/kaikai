# sml: stage2-runtime

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/runtime/harness.h`

### 403-429  net 2, risk low, unused-option
- **Claim** (P241-1, A1-speculative, 403-429): KaiTestEntry.run, the `run` parameter of kai_test_register and the `if (e->run)` branch serve a second registration shape that nothing uses.
  - Evidence: The only caller of kai_test_register is stage0/runtime_llvm.c:2504 (kaix_test_register), and it passes NULL. kir_c_prog.kai and emit_native.kai both call kaix_test_register with a body. A grep over stage0, stage1, stage2 and tools finds no other caller.
  - Defence: rg over the whole tree finds one caller of kai_test_register (stage0/runtime_llvm.c:2504), and it passes NULL. stage0/emit.c and stage1 never call it. The C backend emits kaix_test_register only (kir_c_prog.kai:202). The non-NULL shape probably served the AST-to-C lowering deleted in b904d4687. The boot seed builds against its own frozen runtime.h. Removal means dropping the field, the branch and the parameter, and editing the one caller.
- **Second judge** (remove, net 2, risk low): The only kai_test_register caller passes NULL (stage0/runtime_llvm.c:2504), and the C backend now emits kaix_test_register. That non-frozen shim line needs editing along with the harness comment.

## `stage2/runtime/harness_extra.h`

### 464-492  net 4, risk low, impossible-case
- **Claim** (P242-5, D1-impossible, 464-492): The kai_check_has_orig_cx flag is always 1 when kai_check_fail_shrunk runs, and the length clamp in save_orig cannot trigger.
  - Evidence: The only caller path (stage0/runtime_llvm.c:2612-2619) calls kai_check_cx_save_orig before fail_shrunk. kai_check_cx_len never exceeds KAI_CHECK_CX_BUF-1 (lines 218-224).
  - Defence: The only caller path (runtime_llvm.c:2612-2619) saves the original before fail_shrunk, and cx_len never exceeds BUF-1. Removing the flag also requires deleting tools/baselines/runtime-globals/kai_check_has_orig_cx, which the global audit tracks.
- **Second judge** (remove, net 4, risk low): fail_shrunk's only caller runs save_orig first, so the flag is always 1. append_raw keeps the length below the cap, so the clamp cannot fire. The stage0/runtime.h copy keeps the global-audit baseline entry valid.

## `stage2/runtime/heap.h`

### 375-381  net 2, risk low, unused-option
- **Claim** (P243-2, K1-unset-knob, 375-381): KAI_CELL_POOL_NO_RELIEF is never defined.
  - Evidence: A repo-wide grep finds only the #ifndef at line 375.
  - Defence: Never defined by any Makefile, script, gate or doc. It arrived in 65d386c85, whose message gives no use for it.
- **Claim** (X-knobs-2, K1-unset-knob, 375-381): KAI_CELL_POOL_NO_RELIEF is an #ifndef switch around the allocator page release that nothing ever defines.
  - Evidence: The only occurrence in the tree is heap.h:375. Commit 65d386c85 added it, and its gate (tools/cell-pool-trim-gate.sh) builds only with -DKAI_CELL_POOL_TRACE. No doc mentions it. Only the #ifndef and #endif lines go. A user could in principle pass it through CFLAGS by hand, but it is undocumented.
  - Defence: grep for NO_RELIEF over the whole tree finds only stage2/runtime/heap.h:375. git log -S shows only 65d386c85, whose message describes the page release and no opt-out. The trim gate builds with KAI_CELL_POOL_TRACE only. A manual CFLAGS override is possible but undocumented. Only the #ifndef and its matching #endif go; the platform #if block stays. The preprocessed output is unchanged, so risk is low even though the file is memory management.
- **Second judge** (remove, net 2, risk low): KAI_CELL_POOL_NO_RELIEF occurs only at its own #ifndef.

## `stage2/runtime/rc_trace.h`

### 67-67  net 1, risk medium, legacy
- **Claim** (X-legacy-6, L1-legacy, 67-67): Ledger pointer reuse_emitted to the legacy kai_rc_reuse_total counter, which nothing increments.
  - Evidence: git grep finds no writer of kai_rc_reuse_total in stage2; line 88 adds a value that is always zero.
  - Defence: The pointed-to counter is never incremented, so line 88 adds zero. Removing line 67 alone would leave reuse_emitted unset while line 88 dereferences it, so the struct field (line 35) and the '+ *b->reuse_emitted' term must be edited in the same change.
- **Second judge** (remove, net 2, risk medium): Nothing in stage2 increments kai_rc_reuse_total. Line 67 cannot go alone, because line 88 dereferences reuse_emitted. The field at line 30, the term at line 88 and types.h:739 must go together. The runtime-globals baseline entry stays, since stage0/runtime.h still defines the counter.

## `stage2/runtime/reactor.h`

### 551-554  net 4, risk low, impossible-case
- **Claim** (P253-7, A1-speculative, 551-554): Shutdown sentinel (NULL work) in the file-pool worker that nothing ever submits.
  - Evidence: The comment says 'not exercised in v1'. The only kai_filepool_submit callers are in kai_reactor_run_in_pool (940, 954), and every work pointer passed to it is a thunk function (effects.h:393-524).
  - Defence: The only kai_filepool_submit callers are reactor.h:940 and 954, both inside kai_reactor_run_in_pool with a thunk as work, so NULL is never submitted. kai_rc_ledger_fold stays used by mn_boot.h:277 and 301, so nothing becomes orphaned.
- **Second judge** (remove, net 4, risk low): The only enqueue path is kai_filepool_submit from kai_reactor_run_in_pool, and every caller passes a real thunk. Nothing submits a NULL work item and there is no teardown that does.
