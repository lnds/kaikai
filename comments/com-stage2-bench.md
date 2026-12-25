# com: stage2-bench

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/bench/m5_unused_lets.kai`

### 18-38  net 18, risk low, history-comment
- **Claim** (P16-11, C2-history, 18-38): Bench header records old milestone baselines by commit hash, 'current HEAD' and future milestones.
  - Evidence: 'Pre-m5 baseline (built from commit 939705f)', 'm5 #9 step 2 (current HEAD...)', 'Capture-aware drops land with m5 #4 / full Perceus'. Only the reason for using literal-only RHS shapes is worth keeping, and its claim about the current emitter should be rechecked.
  - Defence: Milestone and commit-hash baselines are history. Nothing runs or parses this file (only docs/perceus-basic.md cites it, not the numbers in the header), and is_fresh_alloc no longer exists in stage2/compiler. Keep one or two lines saying the RHS shapes are capture-free literals, and the Reproduce block.
- **Second judge** (remove, net 18, risk low): Drop the commit baselines and milestone plans; keep that the RHS are self-contained literals so dropping them cannot chain-decref captures.
