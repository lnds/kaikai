# dup: stage0

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage0/runtime_llvm.c`

### 867-881  net 7, risk low, duplicate-logic
- **Claim** (P451-34, X1-duplicate, 867-881): kaix_arena_variant repeats kaix_variant's boxed-args to KaiVarSlot bridge line for line.
  - Evidence: Lines 610-620 and 871-879 are the same stack/heap slot copy; only the constructor differs.
  - Copy that stays: stage0/runtime_llvm.c:610
  - Defence: The slot bridge is identical apart from the constructor and both live in the same file. A shared helper costs about 8 lines, so the net gain is small.
- **Claim** (X-dups-runtime-14, X1-duplicate, 870-879): kaix_arena_variant repeats the boxed-args to KaiVarSlot bridge (stack or heap buffer, fill, free). One static inline helper serves all five copies.
  - Evidence: 870-877 is identical to 610-617. This file is compiled against stage2/runtime.h (tools/gen-runtime-bc.sh:57-58), so it is live stage2 runtime code, not frozen bootstrap.
  - Copy that stays: stage0/runtime_llvm.c:610
  - Defence: Same boxed-args bridge as kaix_variant. runtime_llvm.c is actively developed and compiled against stage2/runtime.h, not the frozen stage. A helper without the kaix_ prefix is ignored by gen-runtime-decls.py. It must sit outside KAI_HOT_ONLY blocks, and the stack buffer stays in the caller.
- **Second judge** (remove, net 7, risk low): The boxed-args to KaiVarSlot bridge is identical (16-slot stack or heap, fill, call, free) in kaix_variant, reuse_or_alloc_variant, variant_reuse_at, variant_at and kaix_arena_variant. All are in the same file, so one static inline helper with no flags works. runtime_llvm.c is still actively edited and used by the native backend, so it is not the frozen compiler. 7 is for this site; converting all five saves about 15.
