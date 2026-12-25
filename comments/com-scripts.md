# com: scripts

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `scripts/build-release.sh`

### 79-93  net 5, risk low, history-comment
- **Claim** (P433-10, C2-history, 79-93): 'Lane 1.5 flip' narration and pasted rationale. It also says the vendored set is 'X86+AArch64', which is false.
  - Evidence: mk/llvm.mk:116 builds X86;AArch64;WebAssembly and lines 103-106 require WebAssembly.
  - Defence: The lane label is history and 'X86+AArch64' is false (mk/llvm.mk builds WebAssembly, and the script requires it). Keep the static-link rationale and why LLVM_CONFIG points at the vendored llvm-config.
- **Second judge** (remove, net 7, risk low): Shrink, keeping: static libLLVM so no system LLVM is needed, prebuilt else source build, and LLVM_CONFIG must point at the vendored static config. The X86+AArch64 set is wrong because WebAssembly is included.

### 174-191  net 9, risk low, false-comment
- **Claim** (P433-11, C4-false-comment, 174-191): Justifies KAI_BACKEND=c with a segfault under the former LLVM-IR backend, with issue numbers and 'tracked as a follow-up' narration.
  - Evidence: Refers to the 'LLVM IR emitter' and 'LLVM path is opt-in', while native is now the default (lines 80-81, 345-348). Keep one line saying the helpers are built with the C backend and retest the need.
  - Defence: Issue narration around a segfault under the old LLVM-IR backend; I did not retest whether native still needs the workaround. Keep the two durable facts: the installed prefix must ship kai-pkg and kai-lsp, and they are built with KAI_BACKEND=c. The code lines inside the range stay.
- **Second judge** (remove, net 9, risk low): The rationale refers to the former LLVM-IR backend. Keep that installed mode expects kai-pkg and kai-lsp pre-shipped. The KAI_BACKEND=c pin stays; I did not verify that native runs these tools.

### 216-224  net 6, risk low, history-comment
- **Claim** (P433-12, C2-history, 216-224): Story of a past shipping bug and the 'llvm-c-parity lane'. Only the fact that the stage2 runtime.h serves both backends needs to stay.
  - Evidence: 'Shipping stage0/runtime.h here was a latent bug from the script's first commit...', 'The llvm-c-parity lane unified...'.
  - Defence: Past-bug story and a lane name. The durable fact is that the shipped runtime.h must be the stage2 one, because both backends bind to it.
- **Second judge** (remove, net 6, risk low): Keep that the single stage2 runtime.h serves both the C and LLVM shims. The shipping-bug story goes.

### 229-239  net 6, risk low, bloated-comment
- **Claim** (P433-13, C3-bloat, 229-239): Plan label 'P2' and a long rationale over the bitcode copy, including a 'legacy cc-link path' narrative.
  - Evidence: The durable facts are that the bitcode is host-platform specific and must be present; the rest restates the error message at lines 242-245.
  - Defence: Plan label P2 and long prose. Keep that the bitcode is host-platform specific and that its presence is asserted to avoid silently shipping the slow path.
- **Second judge** (remove, net 6, risk low): Shrink, keeping: the bitcode is inlined into native builds, is specific to the host platform, and the assert prevents a silent slow fallback.

### 319-322  net 1, risk low, false-comment
- **Claim** (P433-15, C4-false-comment, 319-322): Says the probe passes no input so it gets a usage error, but a source file is passed.
  - Evidence: Lines 324-325 write $DIST/.cap.kai and pass it to kaic2 --emit=native.
  - Defence: The comment says no input is passed, but the script writes .cap.kai and passes it to kaic2 --emit=native. The sentinel-grep rationale stays.
- **Second judge** (remove, net 1, risk low): A source file is passed, contrary to the comment. Keep that the probe greps for the C-only sentinel.

### 343-351  net 5, risk low, false-comment
- **Claim** (P433-17, C4-false-comment, 343-351): Says the smoke test runs with KAI_NO_STDLIB unset, but the script never unsets it. It also carries 'Lane 1.5 flip' narration.
  - Evidence: grep KAI_NO_STDLIB scripts/build-release.sh matches only this comment (line 343).
  - Defence: KAI_NO_STDLIB appears nowhere else in the tree and the script never unsets it. Keep why both backends are smoked.
- **Second judge** (remove, net 5, risk low): KAI_NO_STDLIB is never unset. Keep: PATH is restricted to test auto-detection, both backends are tested, and `|| true` lets output be logged before the verdict.
