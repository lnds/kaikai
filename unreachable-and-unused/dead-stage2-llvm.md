# dead: stage2-llvm

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/llvm/llvm_codegen.h`

### 94-101  net 8, risk low, dead-code
- **Claim** (P226-15, G1-dead, 94-101): The position_at_start prim has no kaikai caller.
  - Evidence: llvm_position_at_start appears only at native_prims.kai:166, plus the stub and shim.
  - Defence: llvm_position_at_start is never called; only the native_prims row, stub and stage1 name table mention it (no shim forwarder). alloca_entry positions the builder itself.
- **Second judge** (remove, net 8, risk low): No kaikai source calls the prim. It appears only in the stage2 and stage1 prim tables, the stub and the definition. Remove the stage2 table entry with it; stage1 is frozen and only emits it if called.

### 219-221  net 3, risk low, dead-code
- **Claim** (P226-16, G1-dead, 219-221): The build_inttoptr prim has no kaikai caller.
  - Evidence: Only native_prims.kai:321-323 (comment and row), the shim at runtime_llvm_native_shim.c:74 and the stub reference it.
  - Defence: No kaikai caller; row, shim forwarder, stub and stage1 table only. The comment at 212-215 also mentions inttoptr and needs trimming.
- **Claim** (X-c-named-once-11, G1-dead, 219-221): kai_llvm_build_inttoptr: reached only through the uncalled prim. The comment above mentions inttoptr and needs a small rewording.
  - Evidence: git grep: only the definition, the stub, the shim and the prim tables.
  - Defence: Reached only through the uncalled prim. The comment at 212-215 mentions reading back via inttoptr and needs rewording; its KaiVarSlot one-word invariant still matters for ptrtoint.
- **Second judge** (remove, net 3, risk low): No kaikai caller. The only C reference is the kaix_core wrapper (shim line 74), which must go together with the stub and table entry. The comment above needs rewording.

### 227-241  net 15, risk low, dead-code
- **Claim** (P226-14, G1-dead, 227-241): get_undef, build_insertvalue and build_extractvalue prims have no kaikai caller.
  - Evidence: Grep for llvm_get_undef(, llvm_build_insertvalue( and llvm_build_extractvalue( across stage2 sources, tools and examples finds only the native_prims table rows, shim forwarders and stubs, which would go with them.
  - Defence: No call in stage2 sources. Only the native_prims rows, stubs and the frozen stage1 name table refer to them (no shim forwarder, despite the claim). Emission is per call. Native struct-by-value works today (docs/ffi.md) through a classifier that does not use these; the WIP insertvalue marshalling was replaced in f00a5fd1c.
- **Second judge** (remove, net 15, risk low): get_undef, insertvalue and extractvalue are reached only through prim table entries that nothing calls. The stubs at lines 81-83 and the table entries must go too.

## `stage2/llvm/llvm_ctx.h`

### 212-220  net 9, risk low, dead-code
- **Claim** (X-c-named-once-15, G1-dead, 212-220): kai_native_ctx_frame_slot_eff: reached only through the uncalled prim.
  - Evidence: git grep: only the definition, the stub, the shim and the prim tables.
  - Defence: Reached only through the shim. The frame slots data stays in use by the sibling slot_count and slot_index functions.
- **Second judge** (remove, net 9, risk low): The prim lost its caller and only the table, stub and shim wrapper (line 115) still name it. Remove all of them together.

### 354-368  net 15, risk low, dead-code
- **Claim** (P229-1, G1-dead, 354-368): kai_llvm_int64_type, int32_type, ptr_type and void_type are prims that no stage2 compiler source calls. The emitter reads the types cached in KaiNativeCtx (native_ctx_i64t, ptrt and so on). The ptr_type comment also cites stage2/runtime_llvm.c, which does not exist.
  - Evidence: A grep of each prim name over stage2/compiler/*.kai, excluding native_prims.kai, returns 0 uses. The other references are the native_prims.kai rows 144-147, these definitions, the stubs and stage1/compiler.kai (frozen prim table). runtime_llvm.c exists only under stage0/.
  - Defence: Searched the whole tree for the prim name, kai_ and kaix_core_ forms: only the native_prims rows, the definitions, the stubs and the frozen stage1 table. The emitter uses the types cached in the ctx. Line 369 documents float_type and must stay, so the range ends at 368. The native_prims rows and stubs must go together.
- **Second judge** (remove, net 15, risk low): The int64, int32, ptr and void type prims have no kaikai or C caller; the context caches these types. Remove the table entries and stubs too.

### 381-384  net 4, risk low, dead-code
- **Claim** (P229-2, G1-dead, 381-384): kai_llvm_fn_type_1 has no caller. The emitter uses fn_type_0, fn_type_boxed and fn_type_n.
  - Evidence: llvm_fn_type_1 appears only in native_prims.kai, this header, the stubs and stage1/compiler.kai. No emit_native*.kai calls it.
  - Defence: No caller of llvm_fn_type_1 in stage2/compiler, the shim or tools. Only the prim row, the stub and the frozen stage1 table. Remove the row and stub with it.
- **Second judge** (remove, net 4, risk low): fn_type_1 appears only in the table, the stub, the definition and a table comment, which needs a small edit.

### 398-400  net 3, risk low, dead-code
- **Claim** (P229-3, G1-dead, 398-400): kai_llvm_builder_new has no caller. kai_native_ctx_new creates the builder itself.
  - Evidence: llvm_builder_new appears only in native_prims.kai:163, this header, the stubs and stage1/compiler.kai.
  - Defence: Tree-wide grep finds no call. kai_native_ctx_new calls LLVMCreateBuilderInContext itself. Remove the row and stub with it.
- **Second judge** (remove, net 3, risk low): llvm_builder_new has no caller; kai_native_ctx_new calls LLVMCreateBuilderInContext itself.

### 440-443  net 4, risk low, dead-code
- **Claim** (P229-4, G1-dead, 440-443): kai_llvm_build_call_0 has no caller.
  - Evidence: llvm_build_call_0 appears only in native_prims.kai:250, this header, the stubs and stage1/compiler.kai.
  - Defence: Tree-wide grep finds no call and no string-built name. Only the row, the stub and the stage1 table.
- **Second judge** (remove, net 4, risk low): llvm_build_call_0 has no kaikai or C caller beyond its table entry and stub.

### 765-775  net 11, risk low, dead-code
- **Claim** (X-c-named-once-7, G1-dead, 765-775): kai_llvm_build_invoke_n and its comment: reached only through the uncalled prim.
  - Evidence: git grep: no internal C caller; native_build_call calls LLVMBuildInvoke2 directly.
  - Defence: Reached only through the shim. native_build_call calls LLVMBuildInvoke2 directly. The comment at 765-767 describes this function's then/unwind blocks, so it can go with it.
- **Second judge** (remove, net 11, risk low): invoke_n is named only by the table, the stub and the shim wrapper (line 47); no compiler source calls it. Remove them together.

## `stage2/llvm/llvm_emit.h`

### 723-724  net 2, risk medium, dead-code
- **Claim** (P229-25, X1-duplicate, 723-724): kai_emit_pool_start initialises the native target and asm printer, which every worker already does once through kai_llvm_init_targets.
  - Evidence: Workers run kai_llvm_emit_object_impl, which calls kai_llvm_init_targets at line 526. That goes through pthread_once to kai_llvm_init_targets_once (lines 378-379), before any target lookup.
  - Copy that stays: stage2/llvm/llvm_emit.h:378
  - Defence: Every worker runs kai_llvm_emit_object_impl, which calls kai_llvm_init_targets (pthread_once) before the only LLVMGetTargetFromTriple. The main thread's walk does no target-registry lookup. Likely left over from before the once-guard was added (commit 846fae117).
- **Second judge** (remove, net 2, risk medium): Workers call kai_llvm_init_targets (pthread_once) before any target lookup in the emit function, so the direct init in pool_start is redundant. Registration moves from the main thread to the first worker.

## `stage2/llvm/llvm_stubs.h`

### 45-45  net 1, risk low, dead-code
- **Claim** (X-c-named-once-16, G1-dead, 45-45): No-LLVM stub of the uncalled native_ctx_frame_slot_eff.
  - Evidence: Referenced only by the shim line in finding 13.
  - Defence: The stub is referenced only by the shim line in id 13.
- **Second judge** (remove, net 1, risk low): No-LLVM stub of the uncalled frame_slot_eff prim. Remove it with K1858.

### 55-109  net 11, risk low, dead-code
- **Claim** (P229-5, G1-dead, 55-109): Stubs for prims nothing calls: int64/int32/ptr/void_type (55-58), build_inttoptr (79), get_undef (81), fn_type_1 (85), builder_new (88), build_call_0 (92) and position_at_start (109). The inttoptr, get_undef and position_at_start bodies are in llvm_codegen.h.
  - Evidence: No use of these prim names in stage2/compiler/*.kai outside native_prims.kai. inttoptr also has a kaix_core_ wrapper at runtime_llvm_native_shim.c:74, which must go together with it. The native_prims rows must be removed too.
  - Defence: The ten stubs belong to prims with no caller. They are needed only while the native_prims rows exist. inttoptr also has a kaix_core_ wrapper in runtime_llvm_native_shim.c:74, and the llvm_codegen.h bodies of inttoptr, get_undef and position_at_start must go with it. stage1's own table is frozen and unaffected, since stage2 calls none of them.
- **Claim** (X-c-named-once-12, G1-dead, 79-79): No-LLVM stub of the uncalled llvm_build_inttoptr.
  - Evidence: Referenced only by the shim line in finding 9.
  - Defence: The stub is referenced only by the shim line in id 9.
- **Claim** (X-c-named-once-8, G1-dead, 100-100): No-LLVM stub of the uncalled llvm_build_invoke_n.
  - Evidence: Referenced only by the shim line in finding 5.
  - Defence: The no-LLVM stub exists only so the shim line links without libLLVM. It has no other reference and goes with id 5.
- **Second judge** (remove, net 11, risk low): Stubs at lines 55-58, 79, 81, 85, 88, 92, 100 and 109 (11 lines, not 12) belong to prims nothing calls. Remove them with the definitions and table entries.
