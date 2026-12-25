# sml: stage2

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/Makefile`

### 4330-4334  net 4, risk low, impossible-case
- **Claim** (P4-22, D1-impossible, 4330-4334): rc capture and the 'should exit 0' message are unreachable under set -e: a non-zero exit of the binary aborts the recipe first.
  - Evidence: Recipe starts with @set -e; line 4330 is a bare command without ||.
  - Defence: Under set -e a bare failing command aborts (checked with a make snippet), so the rc block is unreachable. Exit 0 is still enforced by set -e; only the custom message is lost.
- **Second judge** (remove, net 4, risk low): The recipe runs under set -e and the binary is a bare command, so a non-zero exit aborts before rc is read. Removing the rc block leaves the gate's behaviour unchanged.

## `stage2/runtime.h`

### 84-86  net 2, risk low, unused-option
- **Claim** (P229-29, K1-unset-knob, 84-86): Nothing defines KAI_NO_BENCH_CHECK, so harness_extra.h is always included and the guard is dead.
  - Evidence: A repo-wide grep, including docs and the changelog, finds only runtime.h:84.
  - Defence: Added by 402463cee so the C emitter could define it. b904d4687 deleted that emitter code and its gate test, and nothing else defines it; no docs mention it. Older emitted C that defines it would merely get the extra header if the guard went. The loss may be an unintended regression, so the owner may prefer restoring the define over dropping the guard. harness_extra.h itself must stay.
- **Claim** (X-knobs-1, K1-unset-knob, 84-86): The KAI_NO_BENCH_CHECK guard around runtime/harness_extra.h is never switched on. No emitter, build line, script or test defines it, so the header is always included.
  - Evidence: A tree-wide search for KAI_NO_BENCH_CHECK (excluding CHANGELOG and lane docs) finds only runtime.h:84. It was emitted by runtime_gates() (added in 402463cee). git log -S'runtime_gates' shows it was later deleted by b904d4687 together with the AST-to-C lowering, and tests/runtime_gates.sh is gone. A C file emitted by an older release that defines it would only get the extra header, which is the current behaviour for every program. If keeping bench/check code out of user programs is still wanted, restore the emitter define instead of deleting the guard.
  - Defence: An uncut tree-wide search finds KAI_NO_BENCH_CHECK only at stage2/runtime.h:84. The emitter define (runtime_gates, added in 402463cee) and tests/runtime_gates.sh were both deleted by b904d4687. C from a release or seed between those commits that still defines the macro would only get the extra header. Only the #ifndef and #endif go; the include stays. Removal drops a dormant optimisation: if bench/check code should stay out of user programs, restoring the emitter define is the alternative. Risk is low despite being the runtime umbrella, because nothing in the tree defines the macro.
- **Second judge** (remove, net 2, risk low): KAI_NO_BENCH_CHECK occurs only at runtime.h:84 across the whole tree, so the header is always included.
