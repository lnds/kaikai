# dead: stage2-runtime

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/runtime/heap.h`

### 427-434  net 8, risk low, dead-code
- **Claim** (P243-1, G1-dead, 427-434): kai_var_block_pool_pop has no caller; kai_var_block_take pops the free list itself (lines 609-615).
  - Evidence: A grep of the tree finds only the definition, the frozen stage0 copy and a comment in tools/tls-hoist.allow:29. No emitter string names it.
  - Defence: No caller, declaration or emitter string anywhere; only the stage0 copy, lane docs and a comment in tls-hoist.allow:29, which should be edited too. kai_var_block_take pops the list itself. kai_bheap stays referenced by take and push, so the TLS gate entry holds.
- **Second judge** (remove, net 8, risk low): Nothing calls kai_var_block_pool_pop; kai_var_block_take pops the list inline. The only other mention is a comment in tools/tls-hoist.allow, which should be updated.

## `stage2/runtime/perceus_vec.h`

### 58-77  net 20, risk medium, dead-code
- **Claim** (P250-2, G1-dead, 58-77): kai_reuse_or_alloc_cons is reached only through the kaix_reuse_or_alloc_cons shim, which neither backend emits any more. Cons reuse now goes through kaix_cons_reuse_move.
  - Evidence: git grep 'reuse_or_alloc_cons' over stage2/compiler returns nothing. The only callers are stage0/runtime_llvm.c:925 and the generated runtime_llvm_decls.h:1053. kir_c_ops_cons.kai kc_cons_reuse emits kaix_cons_reuse_move. Removal also drops the shim and its decl.
  - Defence: The only compile-time caller is the kaix_reuse_or_alloc_cons shim (stage0/runtime_llvm.c:924, copied into runtime_llvm_decls.h). No emission string exists in the compiler or in v0.210.2. runtime_llvm.c is built against stage2 runtime.h (#include <runtime.h>), so the shim must go in the same change and the header must be regenerated, or the native link breaks. That file is in stage0/ but is still edited regularly. Comments at perceus_vec.h:415, in examples/perceus and in stage2/Makefile name the function.
- **Second judge** (remove, net 20, risk medium): Neither backend emits kaix_reuse_or_alloc_cons, and the seed stage2.c does not call it. Not removable alone: stage0/runtime_llvm.c:924, compiled against stage2/runtime.h for native links, calls this function. That shim must go too and runtime_llvm_decls.h must be regenerated (test-runtime-decls checks it). The file sits under stage0 but still receives stage2 feature commits.

### 121-126  net 6, risk medium, dead-code
- **Claim** (P250-3, G1-dead, 121-126): kai_reuse_or_alloc_record (the boxed-fields form) is reached only through kaix_reuse_or_alloc_record, which is not emitted. Both backends use the _s form via kai_reuse_or_alloc_record_site.
  - Evidence: git grep for 'kaix_reuse_or_alloc_record"' in stage2/compiler finds no emission (only a comment at kir_lower_ctors.kai:732). kir_c_ops_cons.kai:236 and emit_native_ops_cons.kai:834 emit kaix_reuse_or_alloc_record_s. The only caller is stage0/runtime_llvm.c:977.
  - Defence: Only caller is kaix_reuse_or_alloc_record (runtime_llvm.c:974 and the generated decls), which nothing emits. Both backends emit the _s form, which stays. The shim must be removed with it and the decls regenerated, or runtime_llvm.c will not compile.
- **Second judge** (remove, net 6, risk medium): Only reached through kaix_reuse_or_alloc_record; the emitters use _record_s. The shim in stage0/runtime_llvm.c:974 must be deleted in the same change and the decls header regenerated, never hand-edited, or the native link breaks.

### 128-170  net 33, risk medium, dead-code
- **Claim** (P250-4, G1-dead, 128-170): kai_reuse_or_alloc_variant and its long comment are reached only through the kaix_reuse_or_alloc_variant shim, which is not emitted (variant reuse uses kaix_variant_reuse_at_k / _i64). A short aliasing-guard note should move to the comments that refer to it (lines 62, 88, 432). The dead body also decodes the slot mask as 1 bit per slot, while kai_var_slot_kind uses 2 bits.
  - Evidence: git grep finds only comments for kaix_reuse_or_alloc_variant in stage2/compiler. Callers are stage0/runtime_llvm.c:989 and 998, plus the generated decls. kir_c_ops_cons.kai kc_con_reuse emits kaix_variant_reuse_at_k. types.h:335-336 shows the 2-bit decode.
  - Defence: Only caller is the unemitted kaix_reuse_or_alloc_variant shim. The body decodes the mask as 1 bit per slot, while types.h:335 uses 2 bits. Remove the shim and regenerate the decls together. Move a short aliasing-guard note, since lines 61, 88 and 432 refer to it, and fix the ranges.h:249 comment.
- **Second judge** (remove, net 33, risk medium): Only reached through kaix_reuse_or_alloc_variant, which is not emitted. That shim (stage0/runtime_llvm.c, around lines 984-1000) must go with it and the header be regenerated. Comments in _record_s and elsewhere cite its aliasing guard, so a short note has to survive, hence fewer than 37 lines.

### 172-224  net 50, risk low, dead-code
- **Claim** (P250-1, G1-dead, 172-224): The TRMC constructor-context block (KaiFieldAddr, KaiCctx, kai_field_addr_create, kai_cctx_empty, kai_cctx_apply_linear, kai_cctx_extend_linear and its essay) has no user. Both backends now emit kaix_cctx_* / kaix_field_addr shims with their own bodies.
  - Evidence: git grep outside stage0 finds these names only in this block and in a comment at stage2/compiler/tail_rewrite.kai:345. The kaix_cctx_apply/extend bodies (runtime_llvm_decls.h:838-843) do not call them. The C-from-AST emitter was removed in b904d4687, which is already in v0.210.2, the release used to boot. stage1 and stage0/emit.c do not emit them; stage0 has its own runtime.h.
  - Defence: No reason found to keep it. git grep over the tree and the v0.210.2 tag shows these names only here, in frozen stage0 (its own runtime.h and comments), one tail_rewrite.kai comment and docs/koka-parity-plan.md. The kaix_cctx_* shims have their own bodies and use neither the types nor the helpers. Neither the current compiler nor the release emits the names. Fix the tail_rewrite comment.
- **Second judge** (remove, net 50, risk low): KaiCctx, KaiFieldAddr and the kai_cctx_* helpers have no user in stage2. kaix_cctx_apply/extend and kaix_field_addr have their own bodies. Stage1 and the seed stage2.c emit none of the kai_ names. A few lines of rationale may be worth keeping, and the stale mention in tail_rewrite.kai:345 needs an edit.

### 233-233  net 1, risk low, dead-code
- **Claim** (P250-5, G1-dead, 233-233): kai_ptr_reuse is referenced only by C string fragments in emit_reuse.kai that nothing reaches.
  - Evidence: The only mentions are emit_reuse.kai:324 and 326, inside private rv_cell_settle, reached from rv_cell_binds. rv_cell_binds has no caller outside emit_reuse.kai (the only external uses of that module found are rd_scan_capable/rd_is_capable and rv_bind by name in refine_coerce.kai). Remove it together with those dead fragments.
  - Defence: The only uses are C strings in the private rv_cell_settle. Its caller is rv_slot_settles (not rv_cell_binds, as the evidence says), and git grep -w shows rv_slot_settles has no caller. rv_cell_binds and rv_slot_leaf_dups have no external caller either, and v0.210.2 has the same unreachable code. The dead emit_reuse.kai functions must go with it.
- **Second judge** (remove, net 1, risk low): The only references are strings in rv_cell_settle, reachable only from rv_slot_settles, which has no caller. The seed stage2.c has no kai_ptr_reuse. Those dead emitter strings should be removed with it.

### 322-322  net 1, risk low, dead-code
- **Claim** (P250-11, G1-dead, 322-322): '(void) mask; (void) name;' silences nothing: both parameters are used by the kai_variant_u fallback in the same function.
  - Evidence: Line 327: return kai_variant_u(tag, name, n, mask, slots).
  - Defence: mask and name are both used by the kai_variant_u fallback in the same function, so the casts suppress no warning.
- **Second judge** (remove, net 1, risk low): mask and name are used by the kai_variant_u fallback in the same function, so the void casts do nothing.

## `stage2/runtime/ranges.h`

### 441-444  net 3, risk low, dead-code
- **Claim** (P250-20, G1-dead, 441-444): Empty else branch, and an n > 0 guard that the for loop already covers.
  - Evidence: '} else {' is immediately followed by '}'.
  - Defence: The else branch is empty and the for loop already handles n <= 0.
- **Second judge** (remove, net 3, risk low): The else branch is empty and the for loop already handles n <= 0. Behaviour is identical.

### 881-916  net 31, risk low, dead-code
- **Claim** (P250-23, G1-dead, 881-916): kai_take_int, kai_take_char, kai_take_int32, kai_take_uint32, kai_take_uint64 and kai_take_int128 have no caller. Only kai_take_real (lines 887-891) and kai_take_enum are used, through kaix shims.
  - Evidence: git grep: char, int32, uint32, uint64 and int128 occur only at their definitions. kai_take_int appears only here, in stage0/runtime.h and in a comment at unbox_pass.kai:298. No shim or string concatenation in the compiler builds these names, and stage1 does not emit them.
  - Defence: No caller of these six in stage2, runtime_llvm.c, tools, examples or docs, no token pasting or string-built name, and v0.210.2 emits none of them. The only kai_take_int use is in stage0 against its own runtime.h. kai_take_real and kai_take_enum stay. Update the 'symmetry with kai_take_int' comment.
- **Claim** (X-c-named-once-2, G1-dead, 881-886): The stage2 kai_take_int has no caller either (sibling of the take_* rows; the name repeats only in comments and in the separate stage0 copy). Keep kai_take_real, which kaix_take_real uses, and the shared comment at 879-880.
  - Evidence: git grep -nw kai_take_int: in stage2 only the definition and comments (unbox_pass.kai:298, ranges.h:920, which need rewording). The calls at stage0/runtime.h use stage0's own copy. There is no kaix_take_int and no emitter string.
  - Defence: The stage2 kai_take_int has no caller or emitter. No kaix_take_int exists (only kaix_take_real and kaix_take_enum). The stage0 copy is separate and stays. The comments at ranges.h:920 and unbox_pass.kai:298 should be reworded, and the header comment at 879-880 stays for kai_take_real. The boot argument is the same as for id 1.
- **Claim** (X-c-named-once-1, G1-dead, 892-916): kai_take_char, kai_take_int32, kai_take_uint32, kai_take_uint64 and kai_take_int128 have no caller and no emitter. They were the box-to-raw helpers of the deleted AST-to-C backend.
  - Evidence: git grep outside docs finds only the definitions. No "kai_take_" string composition or ## pasting exists. The last emitter text was emit_c_rawtypes.kai, deleted in 9c8886deb; b904d4687 had already replaced the AST-to-C printer with KIR. Only an explicit KAIC_BOOT=<path> to a very old compiler could still emit them (docs/build-system.md:198 would then ask for boot_compat/).
  - Defence: No defence found. Searched the whole tree by substring, including docs, for caller, emitter string and ## pasting: only the definitions exist, and stage1 and stage0/emit.c never name them. Supported boots cannot emit them: the emitter went in b904d4687 (first seed tag v0.182.0), and both the release boot and the seed boot are now 0.210.x. Only an arbitrary old KAIC_BOOT=<path> could, which does not warrant a boot_compat entry.
- **Second judge** (remove, net 31, risk low): kai_take_int, char, int32, uint32, uint64 and int128 have no caller, emitter string or token paste in stage2; the stage0 kai_take_int is a separate copy. kai_take_real (887-891) stays, so the saving is 6 + 25 = 31, not 35. The comment near line 920 naming kai_take_int needs an edit.

## `stage2/runtime/reactor.h`

### 172-172  net 1, risk low, dead-code
- **Claim** (P253-6, G1-dead, 172-172): KaiFilepoolItem.waiter is written and never read. Delete the field and its only store at reactor.h:929.
  - Evidence: grep for '->waiter' and 'item.waiter' over stage2 and tools finds only the store at reactor.h:929. The drain identifies the fiber through f->reactor_data.
  - Defence: Searched stage0, stage2, tools and runtime: the only stage2 accesses to KaiFilepoolItem.waiter are the declaration and the store at reactor.h:929, which is also removed (one more line outside this range). Other 'waiter' hits are different structs. The frozen stage0 copy is separate.
- **Second judge** (remove, net 2, risk low): KaiFilepoolItem.waiter is only stored at reactor.h:929 and never read. Other ->waiter hits are a different struct (KaiSelectWaiter).

## `stage2/runtime/runtime_llvm_decls.h`

### 40-51  net 12, risk medium, dead-code
- **Claim** (P256-2, G1-dead, 40-51): Prototypes of the twelve unused kaix_bit_* entry points. Generated lines that go away together with P256-1.
  - Evidence: Same search as P256-1. The kaix_core_bit_* prototypes at lines 121-132 are the ones native code calls. Fix at the source and regenerate.
  - Defence: Lines 40-51 are exactly the twelve kaix_bit_* prototypes and the same search found no caller. They disappear on regeneration once the P256-1 source is deleted, not by hand-editing this generated file.
- **Second judge** (remove, net 12, risk medium): The compiler lowers bit ops to intrinsics or kaix_core_bit_*, and neither stage1 nor the seed emits kaix_bit_*. These lines are generated, so they can only go by deleting the kaix_bit_* definitions in stage0/runtime_llvm.c and regenerating the header. A hand edit fails test-runtime-decls.

### 759-821  net 63, risk low, dead-code
- **Claim** (P256-1, X1-duplicate, 759-821): The twelve kaix_bit_* bodies repeat the kaix_core_bit_* bodies at 868-879 operation for operation. Only the core_ set has a caller. The header is generated, so the fix is to delete the kaix_bit_* definitions in stage0/runtime_llvm.c (around line 223 onward) and rerun tools/gen-runtime-decls.py.
  - Evidence: A whole-tree word search (excluding docs, the header and stage0/runtime_llvm.c) finds no kaix_bit_* name and no kai_bit_* string that nprim_runtime_sym could turn into one. Native lowering uses core_native_call_sym, which yields kaix_core_bit_*. The stage0 comment says these mirror emit_c for the LLVM backend, and no emit_llvm* file remains. Only a comment at kir_lower_raw.kai:87 mentions kaix_bit_*.
  - Copy that stays: stage2/runtime/runtime_llvm_decls.h:868
  - Defence: Searched the whole tree for kaix_bit_ and kai_bit_, including compiler string builders (nprim_runtime_sym, kir_kaix_symbol, kc_ncall_sym), tools, the Makefile and examples. The only hits are the definitions, this header, comments, and a Makefile check that kai_bit_ does not leak. Native lowering uses kaix_core_bit_*. The bodies match operation for operation. The fix belongs in stage0/runtime_llvm.c (223 onward, plus its comment), followed by regeneration. No public or user-facing contract names these symbols. Risk is medium because they are exported runtime symbols.
- **Second judge** (remove, net 150, risk low): No emitter builds a non-core kaix_bit_* name: core builtins bind kaix_core_bit_*, thunks do not call these, stage1 does not use them and the newest seed stage2.c has no hit. Count is about 79 source lines in stage0/runtime_llvm.c (comment and 12 functions) plus about 75 regenerated header lines. This file is the live stage2 native runtime, not the frozen stage0 compiler.
- **Second judge** (remove, net 138, risk low): Nothing emits or calls kaix_bit_*. Native binds kaix_core_bit_* (core_native_call_sym) or lowers inline, and no kai_bit_ name reaches nprim_runtime_sym. Delete the 12 bodies and their comment in stage0/runtime_llvm.c, which is the live native runtime and not part of the frozen stage0 compiler, then regenerate the header. The Makefile gate that greps the shift operators in that file still matches the core_ one-liners.
- **Second judge** (remove, net 78, risk low): No emitter, stage source or table produces kaix_bit_*. Core bit builtins bind kaix_core_<name> (core_builtins.kai:548), bit ops are otherwise lowered raw in KIR, and no string builds 'kai_bit_'. The definitions served the removed textual LLVM backend. stage0/runtime_llvm.c is the live native runtime, not the frozen compiler. Delete lines about 208-285 there (about 78 hand-written lines) and regenerate the header, which drops a further 75 generated lines (bodies plus prototypes). Two comments that mention kaix_bit_* would need updating.

## `stage2/runtime/vec_ops.h`

### 111-127  net 17, risk low, dead-code
- **Claim** (P262-1, G1-dead, 111-127): kai_vec_get_field and kai_vec_get_field_borrow, the fused field-read entry points of the old AST-to-C backend, have no caller. Both backends now call kaix_vec_field_boxed, which reaches kai_vec_field_boxed.
  - Evidence: grep -w over stage0, stage1, stage2 and tools finds only the definitions; the only other mention is a docs/lane-experience note. kir_c_ops_vec.kai:27 and emit_native_vec.kai:93 emit kaix_vec_field_boxed. b904d4687 (delete AST-to-C lowering) is contained in v0.182.0 and later, and the release and seed boots are newest up to VERSION 0.210.2, so no boot-emitted C needs them. boot_compat does not reference them.
  - Defence: Whole-tree grep finds only the two definitions, a lane-experience doc and the vendored runtime copy inside the v0.182.0 seed tag (no compiler source there emits the names). KIR printing and native emit use kaix_vec_field_boxed. The boot takes the newest release or seed up to VERSION.
- **Claim** (X-c-named-once-3, G1-dead, 111-127): kai_vec_get_field and kai_vec_get_field_borrow, the fused boxed field reads of the old AST-to-C backend, have no caller. Keep kai_vec_field_boxed, which KIR reaches through kaix_vec_field_boxed.
  - Evidence: Outside docs both names appear only at their definitions. b904d4687 (in v0.182.0) removed the emit_c code that printed them. KpVecReadFieldBoxed lowers to kaix_vec_field_boxed in kir_c_ops_vec.kai and emit_native_vec.kai.
  - Defence: Only the definitions exist. The lower_vec_get_field_fused matches are compiler functions that lower to the kaix_vec_field_boxed path, not these C symbols. The AST-to-C emitter was removed before v0.182.0, so no supported release or seed boot (0.210.x) emits them. kai_vec_field_boxed stays.
- **Second judge** (remove, net 17, risk low): kai_vec_get_field and _borrow have no caller, emitter string, shim or seed reference. kai_vec_field_boxed stays in use.
