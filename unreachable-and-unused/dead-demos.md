# dead: demos

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `demos/Makefile`

### 28-29  net 2, risk low, dead-code
- **Claim** (P274-11, G1-dead, 28-29): CORE_PRELUDES is never read, and PRELUDES is always empty.
  - Evidence: CORE_PRELUDES occurs only at line 28 of demos/Makefile. PRELUDES is assigned empty and expanded only at line 70.
  - Defence: git grep shows CORE_PRELUDES is never read and PRELUDES is only empty. tools/test-demos-deadline.sh overrides other variables, not these. Line 70 is edited in place.
- **Claim** (X-knobs-5, K1-unset-knob, 28-29): CORE_PRELUDES is defined empty and never expanded. PRELUDES is always empty but is still passed to kaic2 at line 70 (drop that expansion too).
  - Evidence: grep over demos/ finds CORE_PRELUDES only at Makefile:28. PRELUDES is set only to empty (line 29) and used at line 70, and no workflow or script overrides it. kaic2 has no --prelude flag in driver_args.kai, so there is nothing left to put in it.
  - Defence: CORE_PRELUDES is never expanded and PRELUDES is only ever empty. No workflow, script or markdown doc under docs/ or demos/ documents overriding them, and kaic2 has no --prelude in driver_args.kai. The $(PRELUDES) expansion at line 70 must be edited out in the same change. The stale prelude comment at lines 18-27 is related but was not claimed.
- **Second judge** (remove, net 2, risk low): CORE_PRELUDES is never expanded and PRELUDES is empty, expanded only at line 70; no command-line override found. The stale prelude-chain comment above should be trimmed in the same edit (not counted).
