# com: mk

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `mk/llvm.mk`

### 21-22  net 2, risk low, false-comment
- **Claim** (P433-5, C4-false-comment, 21-22): Points to docs/lane-experience-l0-llvm-static-prep.md for the retro, size measurements and CI plan; that file does not exist.
  - Evidence: ls docs/lane-experience-l0-llvm-static-prep.md: No such file or directory. Note that mk/llvm.mk is hashed into the prebuilt asset name (scripts/llvm-prebuilt.sh:47), so even a comment edit forces a new libLLVM asset.
  - Defence: The cited doc does not exist in docs/ (the retros were pruned). Editing mk/llvm.mk changes CFG_HASH (scripts/llvm-prebuilt.sh), which renames the prebuilt asset, so batch this with a real change.
- **Second judge** (remove, net 2, risk low): The referenced retro file does not exist.

### 159-162  net 1, risk low, history-comment
- **Claim** (P433-6, C2-history, 159-162): Plan label 'L3' in comments and output here and at lines 67 and 137.
  - Evidence: 'The number L3 needs to estimate...', '(L3 measurement)', 'linked binary size in L3'. Editing the file renames the libLLVM asset, so batch it with a real change.
  - Defence: 'L3' is a plan label with no referent in the file. The durable fact (linked size is about 30-50% of the sum of the .a files) stays. Same asset-rename cost as P433-5; lines 67 and 137 also carry the label.
- **Second judge** (remove, net 1, risk low): Drop the L3 plan-label sentence. Keep that the linked size is about 30-50% of the sum of the .a files.
