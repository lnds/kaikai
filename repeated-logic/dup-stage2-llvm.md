# dup: stage2-llvm

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/llvm/llvm_codegen.h`

### 50-80  net 5, risk low, duplicate-logic
- **Claim** (P226-12, X1-duplicate, 50-80): The natural-alignment stamping ladder is written twice, in build_store and in build_load.
  - Evidence: Lines 56-64 and 72-80 are the same if/else over LLVMTypeKind, differing only in the instruction and type variables.
  - Defence: The two alignment ladders match exactly; a static helper taking the instruction and type serves both in the same header. The x86-64 misalignment explanation must be kept once. Net after the helper is about 6.
- **Second judge** (remove, net 5, risk low): The alignment ladder in build_store and build_load is identical apart from the instruction and type variables, so a two-argument static helper covers both.

### 345-393  net 15, risk low, duplicate-logic
- **Claim** (P226-11, X1-duplicate, 345-393): kai_llvm_build_global_string and kai_llvm_build_string_span are the same global-constant construction and differ only in how the length is obtained (strlen or s->as.s.len).
  - Evidence: Lines 354-367 and 381-392 match statement for statement. Both could call one static helper taking (b, s, len).
  - Copy that stays: stage2/llvm/llvm_codegen.h:369
  - Defence: The bodies differ only in strlen(bytes) against s->as.s.len, so one static helper taking a length keeps both behaviours. Both entry points are prims with callers and must stay as wrappers. Net saving is smaller than claimed once the helper is paid for, and excludes comment lines already counted in P226-8 and P226-9.
- **Claim** (P226-8, C4-false-comment, 346-353): The comment tells the reader to mirror 'the mature LLVM-text emitter', which is not in the compiler, and narrates a past crash.
  - Evidence: ls stage2/compiler shows only emit_c_* and emit_native_* emitters. The comment at lines 377-380 repeats the same LLVMBuildGlobalStringPtr rationale. Lines 594-596 also still mention LLVM-text paths.
  - Defence: No LLVM-text emitter exists in stage2/compiler any more. The trap that LLVMBuildGlobalStringPtr is unserialisable on LLVM 22 with opaque pointers is real and must survive once, especially if P226-11 merges the copy at 377-380 that repeats it.
- **Claim** (X-dups-runtime-18, X1-duplicate, 352-367): build_global_string and build_string_span build the same private constant global. The first can compute strlen and share the body.
  - Evidence: The block from LLVMGetInsertBlock to the return is identical apart from where bytes and length come from (strlen versus as.s.len). Both entry points are live (runtime_llvm_native_shim.c:61,76).
  - Copy that stays: stage2/llvm/llvm_codegen.h:369
  - Defence: The two emit the same private constant global and differ only in strlen versus s.len. Both entry points are live, so both wrappers stay and only the shared body merges. The first one's strlen behaviour (stop at NUL) must be kept.
- (entry withheld, ask the maintainer)
- **Second judge** (remove, net 17, risk low): Keep both symbols (table-reached) and share a (bytes, len) global-constant helper, with strlen kept in global_string. Trim the stale history comments, keeping why LLVMBuildGlobalStringPtr is avoided.

## `stage2/llvm/llvm_emit.h`

### 245-302  net 6, risk low, duplicate-logic
- **Claim** (P229-23, X1-duplicate, 245-262): Reading the bitcode file into a buffer, parsing it in a context and reporting errors is written again here, as in the whole-program path (104-125) and, silently, in kai_spare_parse (309-315).
  - Evidence: Same LLVMCreateMemoryBufferWithContentsOfFile plus LLVMParseIRInContext sequence and messages. They differ only in the word 'inline' and the cleanup of `pre`.
  - Copy that stays: stage2/llvm/llvm_emit.h:104
  - Defence: Same read and parse sequence as lines 104-123 in the same header, with no cycle problem. They differ in the message wording and the cleanup of pre. No existing function to call: a helper has to be extracted. kai_spare_parse is deliberately silent and need not share it.
- **Claim** (P229-22, X1-duplicate, 250-302): The `for (...) free(pre[i]); free(pre);` cleanup is written five times in link_runtime_bc_modular. One exit label or helper would do.
  - Evidence: Lines 250-251, 259-260, 265-266, 277-278 and 301-302 are identical.
  - Defence: The five cleanup pairs are identical and in one function; a goto exit or small helper serves them all. The net saving is small once the helper is paid for.
- **Claim** (P229-24, X1-duplicate, 270-274): The triple and data layout reconciliation is copied from the whole-program path.
  - Evidence: Lines 140-142 and 271-273 have the same three statements.
  - Copy that stays: stage2/llvm/llvm_emit.h:139
  - Defence: Same three statements as lines 139-143. A helper with the arch-clash check inside would also fix bug B2.
- **Second judge** (remove, net 6, risk low): Only the repeated pre[] cleanup in the modular linker is worth merging, via one exit label. Keep the separate read/parse paths: diagnostics differ, the spare parser is silent, and only the whole-program path checks for an arch clash. The triple block saves nothing.
