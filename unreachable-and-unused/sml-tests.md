# sml: tests

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tests/fmt_property.sh`

### 95-99  net 5, risk low, unused-option
- **Claim** (P483-6, K1-unset-knob, 95-99): The --classify flag and FMT_PROPERTY_CLASSIFY mode (also lines 401-404) are used by nothing and documented nowhere.
  - Evidence: grep over Makefiles, workflows, scripts and docs finds FMT_PROPERTY_CLASSIFY and --classify for this script only inside the script itself.
  - Defence: Added in 6af62a463 for the test-fmt-classify target, which 9ffa40385 dropped as covered by the shards. No remaining caller or doc in Makefiles, CI, tools, tests or docs. Lines 401-404 go with it.
- **Second judge** (remove, net 10, risk low): --classify and FMT_PROPERTY_CLASSIFY appear only in tests/fmt_property.sh (both blocks, 95-99 and 401-404). No Make target, CI job or doc sets them.
