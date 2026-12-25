# com: metrics

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `metrics/regen.sh`

### 2-3  net 1, risk low, false-comment
- **Claim** (P433-8, C4-false-comment, 2-3): Says to run after each lane merge to collect retros, but lane retros are no longer written.
  - Evidence: metrics/README.md:27-28: 'Lane retros are no longer written, so the dataset is historical'.
  - Defence: CLAUDE.md:122 forbids new retro files and metrics/README.md says the dataset is historical, so 'run after each lane merge' is stale.
- **Second judge** (remove, net 1, risk low): New lane retros are no longer written and the script does its own cd. Keep what it regenerates.
