# dead: stage2

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/Makefile`

### 198-206  net 9, risk low, dead-code
- **Claim** (P1-1, G1-dead, 198-206): `STACK :=` is an empty variable kept with a history essay so that `$(STACK)` recipe prefixes expand to nothing. No recipe uses it. The comment also names stage2/compiler.kai.
  - Evidence: grep '(STACK)' over stage*/Makefile and Makefile matches only the comment at stage2/Makefile:203.
  - Defence: Grep for STACK and $(STACK) over the Makefiles, mk, tools, .github and scripts finds only the comment at 203 and the empty assignment at 205. No recipe uses it.
- **Second judge** (remove, net 9, risk low): No recipe or makefile expands $(STACK); only the assignment and its own comment mention it. KAI_MAIN_STACK is a different variable.

### 1717-1717  net 1, risk low, dead-code
- **Claim** (P1-2, G1-dead, 1717-1717): test-native-modular creates build/nmod-cache and assigns `cache`, which nothing reads.
  - Evidence: emit() at 1718 passes no --core-cache-dir, and no $$cache occurs in lines 1714-1751.
  - Defence: 'build/nmod-cache' occurs only on this line in the tree. The shell variable is not exported, and no later command in the recipe reads it.
- **Second judge** (remove, net 1, risk low): $$cache is never read later in the test-native-modular recipe, and nothing else references build/nmod-cache.

### 1762-1762  net 1, risk low, dead-code
- **Claim** (P1-3, G1-dead, 1762-1762): test-issue-1706-runner-mode-key creates build/nmod-1706-cache and never uses it.
  - Evidence: emit() at 1763-1764 takes no cache flag, and no $$cache occurs in the rest of the recipe (1759-1787).
  - Defence: 'build/nmod-1706-cache' occurs only on this line, and emit() passes no cache flag.
- **Second judge** (remove, net 1, risk low): The 1706 recipe assigns and creates build/nmod-1706-cache and never refers to it again.

### 3280-3336  net 57, risk low, dead-code
- **Claim** (P4-24, X1-duplicate, 3280-3336): test-stdlib-survey is a second copy of the per-fixture stdlib rule, kept to run without stopping at the first failure; `make -k test-stdlib` now does that because there is one target per fixture.
  - Evidence: Lines 3287-3349 mirror 3374-3406 and have drifted (it merges stderr into the compared stdout at 3320-3322). No CI or target calls it; only lane-experience docs mention it, so it is a manual tool.
  - Copy that stays: stage2/Makefile:3374
  - Defence: Range corrected: 3337-3351 hold STDLIB_FIXTURES and test-stdlib itself and must stay. The survey has no caller in CI, the registry or tools. `make -k test-stdlib` covers continue-on-failure, without the pass/fail tally.
- **Claim** (X-make-targets-1, G1-dead, 3280-3336): test-stdlib-survey is a non-failing copy of the test-stdlib loop that nothing runs.
  - Evidence: A repo-wide grep finds only the rule and its own echo (old lane docs aside). Same fixture filter as STDLIB_FIXTURES, and it never exits non-zero. Also drop its .PHONY or aggregate tokens if any.
  - Defence: Searched the whole tree including .PHONY, registry, workflows, tools and docs. Only the rule, its own echo, the .PHONY token at line 209 and old lane docs name it. Added as a diagnostic convenience (703da4ade). Remove the .PHONY token too.
- **Second judge** (remove, net 57, risk low): test-stdlib-survey is in .PHONY and its own definition only; no registry, workflow or script runs it, and only historical lane docs mention it. make -k test-stdlib over the per-fixture targets covers the keep-going use, losing only the pass/fail totals.

### 11378-11380  net 3, risk low, dead-code
- **Claim** (X-make-targets-2, G1-dead, 11378-11380): print-native-wrapper-slice has no caller.
  - Evidence: Grep finds only the rule and .PHONY. tools/tier1-light-costs-refresh.sh uses print-light-targets and print-native-wrapper-targets, not the slice printer.
  - Defence: Only the rule and .PHONY (11367) name it; no script, workflow or doc calls it. test-native-wrapper computes the slice itself at 11384.
- **Second judge** (remove, net 4, risk low): print-native-wrapper-slice appears only in .PHONY and its own rule; CI and tools use only the -targets sibling. It is a debug print target, and its .PHONY entry goes too.

## `stage2/runtime_llvm_native_shim.c`

### 47-47  net 1, risk medium, dead-code
- **Claim** (P262-9, G1-dead, 47-47): Forwarder kaix_core_llvm_build_invoke_n backs a compiler prim that no compiler code calls.
  - Evidence: 'llvm_build_invoke_n' appears in stage2/compiler only in its own rcore_table row (native_prims.kai:266-267). The rest is the shim and the llvm_ctx.h and llvm_stubs.h bodies. Removing it means removing the row, forwarder and bodies together.
  - Defence: llvm_build_invoke_n appears in compiler sources only in its rcore_table row; pickaxe shows only the commit that added it. No tools, stdlib or stage1 use. Remove row, shim forwarder, llvm_ctx.h body and stub together.
- **Claim** (X-c-named-once-5, G1-dead, 47-47): Forwarder for the llvm_build_invoke_n prim, which no compiler source calls (invokes go through native_build_call with a landing pad set). Remove together with findings 6-8, as the shim is kept in lockstep with rcore_table.
  - Evidence: No llvm_build_invoke_n( call in stage2/compiler; the name occurs only in the native_prims.kai table, the implementation, the stub and this line.
  - Defence: No .kai source calls llvm_build_invoke_n, and git log -S shows no call was ever removed (added in 75da9b87f). The shim is its only C consumer. No tool or Makefile compares the shim with the tables. Remove together with ids 6-8.
- **Second judge** (remove, net 1, risk medium): No compiler source calls llvm_build_invoke_n. The shim is kept in lockstep with rcore_table, so the table row, the kai_ body and the stub must be removed in the same change. Otherwise a declared prim has no forwarder.

### 74-74  net 1, risk medium, dead-code
- **Claim** (P262-10, G1-dead, 74-74): Forwarder kaix_core_llvm_build_inttoptr backs a prim that the stage2 compiler never calls.
  - Evidence: Apart from the shim, bodies and stubs, the only hits are the table rows in native_prims.kai:323 and the frozen stage1/compiler.kai:3759. No stage2/compiler/*.kai calls it.
  - Defence: No stage2 compiler caller; only the row, shim, codegen body, stub and the frozen stage1 table row, which only matters if stage2 source called the prim. Remove the stage2 pieces together.
- **Claim** (X-c-named-once-9, G1-dead, 74-74): Forwarder for the llvm_build_inttoptr prim, which nothing calls. Remove together with findings 10-12.
  - Evidence: No llvm_build_inttoptr( call in any .kai source. The frozen stage1 table also lists it (compiler.kai:3759) but never calls it.
  - Defence: No .kai source calls llvm_build_inttoptr, and git log -S shows no call ever removed. stage1/compiler.kai:3759 is only a table row, which emits no C reference without a call. Remove together with ids 10-12.
- **Second judge** (remove, net 1, risk medium): No compiler source calls llvm_build_inttoptr; stage1 has its own table. Remove only together with the rcore_table row, the kai_ body and the stub.

### 115-115  net 1, risk medium, dead-code
- **Claim** (P262-11, G1-dead, 115-115): Forwarder kaix_core_native_ctx_frame_slot_eff backs a prim that the stage2 compiler never calls.
  - Evidence: Hits are only the shim, llvm_ctx.h:212, llvm_stubs.h:45 and the table rows (native_prims.kai:119-120, stage1/compiler.kai:3698).
  - Defence: No stage2 caller; pickaxe shows it was added and later dropped from use. Only the row, shim, llvm_ctx.h, stub and the frozen stage1 row remain.
- **Claim** (X-c-named-once-13, G1-dead, 115-115): Forwarder for the native_ctx_frame_slot_eff prim, which nothing calls. Remove together with findings 14-16.
  - Evidence: No native_ctx_frame_slot_eff( call in any .kai source. The frozen stage1 table also lists it (compiler.kai:3698) but never calls it.
  - Defence: The last caller of native_ctx_frame_slot_eff was removed in 4a8fc62c2. The only other mentions are table rows (stage2 and the uncalled stage1 one), the stub and the definition. Remove together with ids 14-16.
- **Second judge** (remove, net 1, risk medium): No compiler source calls native_ctx_frame_slot_eff. Remove only together with the rcore_table row, the kai_ body and the stub.
