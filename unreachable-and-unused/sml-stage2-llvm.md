# sml: stage2-llvm

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/llvm/llvm_ctx.h`

### 173-176  net 4, risk low, impossible-case
- **Claim** (P229-7, D1-impossible, 173-176): kai_native_ctx_new assigns NULL or 0 to fields of a struct it has just calloc'd.
  - Evidence: Line 163 is calloc(1, sizeof(KaiNativeCtx)). regix, blkix, frameix, pad and dib are already left to calloc. Only ok = 1 on line 177 is needed.
  - Defence: The struct is calloc'd a few lines above. fnval, regs, blks, frames and their counts are already zero. Line 177 still needs ok = 1.
- **Second judge** (remove, net 4, risk low): Lines 173-176 zero fnval and the regs, blks and frames fields right after calloc. The ok=1 line is separate and stays.

## `stage2/llvm/llvm_emit.h`

### 546-575  net 1, risk low, unused-option
- **Claim** (P229-21, A1-speculative, 546-575): The link_runtime value 0 ('no merge') is never passed, so `link_runtime != 0` is always true.
  - Evidence: The only callers of kai_llvm_emit_object_impl pass 1 (line 778) or 2 (lines 690 and 791).
  - Defence: The only callers are lines 690, 778 and 791, passing 2, 1 and 2. The function is static inside this header set, so value 0 is unreachable and the prune argument 'link_runtime != 0' is always true.
- **Second judge** (remove, net 1, risk low): emit_object_impl is only called with 1 or 2, so the prune argument to run_passes (its only caller) is always true. The comment describing mode 0 can go.
