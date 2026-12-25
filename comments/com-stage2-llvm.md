# com: stage2-llvm

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/llvm/llvm_bridge.h`

### 1-15  net 8, risk low, false-comment
- **Claim** (P226-6, C4-false-comment, 1-15): The header says it is compiled only under -DKAI_LLVM and that the default build and bootstrap never see it. It also carries 'KIR Lane 1' and 'this is the spike' narration.
  - Evidence: stage2/runtime.h includes it under KAI_LLVM || KAI_LLVM_BRIDGE, and stage2/Makefile:187 sets COMPILER_DEFS := -DKAI_LLVM_BRIDGE, so default compiler builds include it (stubs). Lines 16-17 of the same file say so. The TyHandle ABI note is the part to keep.
  - Defence: The 'default build never sees these' claim is false: COMPILER_DEFS sets -DKAI_LLVM_BRIDGE and runtime.h includes the header under it (with stubs). Keep the TyHandle ABI note (no kai_int boxing of a handle) and the accurate lines 16-17. Drop the KIR Lane and spike narration.
- **Claim** (X-comments-history-90, C2-history, 1-14): 'KIR Lane 1' and 'This is the spike that confirms'
  - Evidence: keep the ABI rule
  - Defence: Lane label and 'spike' phrasing; keep the ABI rule and why the FFI shim is not used.
- **Second judge** (remove, net 9, risk low): runtime.h also includes it under KAI_LLVM_BRIDGE, as the second comment states. Keep the ABI rule that handles are raw void* and are never boxed through kai_int.

## `stage2/llvm/llvm_codegen.h`

### 276-281  net 1, risk low, false-comment
- **Claim** (P226-7, C4-false-comment, 276-281): The comment says sdiv/srem cases 3/4 remain only for completeness and the raw div/mod path no longer routes through them.
  - Evidence: stage2/compiler/emit_native_ops.kai:199-231: nemit_raw_ibinop calls llvm_build_ibinop with op 3/4 when the divisor is a trapless literal (ndiv_trapless).
  - Defence: False: emit_native_ops.kai nemit_raw_ibinop calls llvm_build_ibinop with op 3/4 for trapless literal divisors. Rewrite rather than delete: keep the trap condition (sdiv/srem only when the divisor cannot be 0 or -1), the wrap/no-nsw rule and the no-RC fact.
- **Second judge** (remove, net 1, risk low): nemit_raw_ibinop still sends ops 3 and 4 through sdiv/srem for trapless literal divisors. Correct that sentence; keep the wrap and no-RC rules.

### 434-437  net 4, risk low, bloated-comment
- **Claim** (P226-10, C3-bloat, 434-437): A parenthetical comment about a reader that is not in this file, followed by no code.
  - Evidence: kaix_variant_tag_of is defined in stage0/runtime_llvm.c:745. The comment sits between add_global_extern_decl and the DWARF section.
  - Defence: Comment about kaix_variant_tag_of, which lives in stage0/runtime_llvm.c:745; nothing here follows it and no invariant of this file depends on it.
- **Second judge** (remove, net 5, risk low): Orphan parenthetical about a runtime reader, attached to no code.

## `stage2/llvm/llvm_ctx.h`

### 74-91  net 10, risk low, history-comment
- **Claim** (P229-8, C2-history, 74-91): Banner and essay with plan labels and review history ('Parte B', 'the asu-reviewed risk #1'). The durable rule is that no LLVM handle enters a kaikai record or list, and that all state lives in this C struct.
  - Evidence: 'Parte B' and the reviewer reference name no current code entity. The constraint itself fits in about 6 lines.
  - Defence: The invariant is real and must be kept: no LLVM handle enters a kaikai record or list, because kaic1 increfs fields. 'Parte B' and 'asu-reviewed risk #1' are plan history. Condense, do not delete.
- **Second judge** (remove, net 10, risk low): Condense. Keep that no LLVM handle enters a kaikai record or list because kaic1 increfs fields, that state lives in this struct, and that names are strdup'd and reset per function.

### 111-116  net 1, risk low, history-comment
- **Claim** (P229-9, C2-history, 111-116): Issue number and 'byte-identical to before this lane' in the DWARF field comment.
  - Evidence: Lines 111 and 115-116 contain '(#500)' and 'before this lane'.
  - Defence: The issue number and 'before this lane' are history. The field descriptions and the note that a non-debug build is unaffected should stay.
- **Claim** (X-comments-history-89, C2-history, 111-116): '#500' tags and 'byte-identical to before this lane'
  - Evidence: history sentence
  - Defence: Tag and history clause; keep the NULL-in-release invariant.
- **Second judge** (remove, net 1, risk low): Drop the issue tags and 'before this lane'. Keep that the fields are NULL outside debug and native_di_enabled gates them.

### 317-322  net 1, risk low, history-comment
- **Claim** (P229-10, C2-history, 317-322): Plan label 'P3 raw param' and 'the regression P3 fixes' in the reg_slot_at comment.
  - Evidence: P3 is a plan phase. The durable fact is that the back-edge store must match the raw alloca type.
  - Defence: 'P3' is a plan label. Keep the invariant that the back-edge store matches the raw alloca type.
- **Second judge** (remove, net 1, risk low): Drop the P3 plan label. Keep the raw-slot alloca type trap and the -1 meaning.

### 458-464  net 3, risk low, history-comment
- **Claim** (P229-11, C2-history, 458-464): 'Parte B' header that refers to 'The spine (above) builds main -> 42', a prototype stage that no longer exists in the file.
  - Evidence: Nothing above builds a main returning 42. The entry point is built by emit_native.kai:93-95.
  - Defence: 'The spine (above) builds main -> 42' refers to a prototype that is gone. The alloca/mem2reg model and the rule that handles are never boxed are worth a short header.
- **Second judge** (remove, net 4, risk low): Refers to a prototype spine building main -> 42. Keep that handles stay raw and non-RC.

### 654-668  net 4, risk low, false-comment
- **Claim** (P229-13, C4-false-comment, 654-668): The comment says KAI_NATIVE_CGLEVEL reaches only the prebuilt core object, not the user's own module, and narrates the default it replaced. The variable is read for every TargetMachine.
  - Evidence: kai_llvm_create_target_machine (llvm_emit.h:415 and 426) calls kai_llvm_cgen_level() for all emits, including the whole-program user object from kai_llvm_emit_object. tools/test-native-namespace.sh:71 sets it on a user probe.
  - Defence: kai_llvm_create_target_machine uses kai_llvm_cgen_level for every emit, user object included (test-native-namespace.sh:71 relies on the variable on a user probe). The sentence saying it reaches only the core object is false. The measured rationale for Default and the backend-tag note are needed.
- **Second judge** (remove, net 5, risk low): Both TargetMachine creations use kai_llvm_cgen_level, so the 'core object only' claim is wrong. Keep the Default rationale and the cache-key tag.

## `stage2/llvm/llvm_emit.h`

### 2-43  net 28, risk low, false-comment
- **Claim** (P229-16, C4-false-comment, 2-43): A 42-line essay with stale claims: the bitcode supplies `main`, the object is self-contained, the driver drops runtime_llvm.c from the link, only `main` stays external, and clang 18 is required. It also narrates the dead text-LLVM backend and sits above kai_llvm_is_owner_entry_point, not the link function it describes.
  - Evidence: stage0/runtime_llvm.c:2841 gates main out under KAI_HOT_ONLY, which gen-runtime-bc.sh sets on the bitcode. cli_native.kai builds a runtime owner object from llvm_c with OWNER_DEFS and links it. llvm_emit.h:44-57 keeps five entry points external. gen-runtime-bc.sh says the clang major must match llvm-config, not a fixed 18.
  - Defence: Stale claims checked: main is gated out of the bitcode (KAI_HOT_ONLY), cli_native links a runtime owner object, and five entry points stay external. Keep a short note: why the merge precedes the passes, the triple/layout ordering requirement, the env var no-op and the return contract.
- **Second judge** (remove, net 30, risk low): Stale essay (main is now owner-only) placed above the wrong function. Keep a short note at the link function: env opt-out, run after triple/layout and before passes, error return.

### 44-49  net 2, risk low, history-comment
- **Claim** (P229-17, C2-history, 44-49): 'Before the hot/owner split main lived in the merged bitcode ...' narrates the previous design.
  - Evidence: Lines 47-49. The durable fact is that the owner object's main calls these across the object boundary.
  - Defence: The pre-split narration is history. Keep that the owner object's main calls these symbols across the object boundary, so they must stay external.
- **Second judge** (remove, net 2, risk low): Drop the before-the-split narrative. Keep that these entry points must stay external.
