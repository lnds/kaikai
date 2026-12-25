# tst: Makefile

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `Makefile`

### 1644-1644  net 1, risk low, repeated-test-recipe
- **Claim** (P271-17, T4-redundant-test, 1644-1644): stress-fixtures re-runs m4c_flow_through with a weaker check than stage2 test-m4c.
  - Evidence: stage2/Makefile test-m4c (around lines 5621-5662) compiles and runs the same file, fails on nonzero exit, and also asserts the KIR specialisations. The header at 1638 says these are patterns the per-feature suite does not exercise.
  - Copy that stays: stage2/Makefile:5621
  - Defence: stage2 test-m4c (light registry, so it runs in daily shards too) builds and runs the same file and adds KIR assertions. The only differences are incidental: the root recipe uses literal `cc` (gcc on the CI runner even with CC=clang), -O0 and no core cache. Nothing says that is intended. The header at 1638-1640 needs the matching edit.
- **Second judge** (remove, net 1, risk low): stage2 test-m4c (tier1 light, so also in daily) compiles, links and runs m4c_flow_through on the same C backend and also checks the KIR specialisations. Join line 1643 to '; do' and trim the stress-fixtures comment.
