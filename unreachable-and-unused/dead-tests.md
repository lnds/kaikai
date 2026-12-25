# dead: tests

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tests/fmt_width.sh`

### 174-174  net 1, risk low, dead-code
- **Claim** (P483-14, G1-dead, 174-174): This cp is redone at line 180 before anything reads the file.
  - Evidence: Lines 175-176 format $probe, not $tmp/pkg/src/a.kai.
  - Defence: Lines 175-176 read $probe, and line 180 copies again before the file is used.
- **Second judge** (remove, net 1, risk low): The two kaic2 runs in between read $probe, not the copy. The same cp is repeated before kai fmt touches pkg/src/a.kai.

## `tests/fs_err_denied.sh`

### 18-22  net 1, risk low, dead-code
- **Claim** (P483-15, A1-speculative, 18-22): A for loop over a single value.
  - Evidence: `for backend in "${1:-c}"` iterates once; stage2/Makefile:11866 and :11869 pass c or native.
  - Defence: A single-item loop with no break or continue. Callers pass one backend (stage2/Makefile:11866 and :11869).
- **Second judge** (remove, net 1, risk low): The loop iterates over the single value ${1:-c}. A plain assignment behaves the same; only the `done` line is saved.

## `tests/guard_interfaces.sh`

### 26-26  net 1, risk low, dead-code
- **Claim** (P483-16, G1-dead, 26-26): The cp is immediately overwritten by the sed redirect on the next line.
  - Evidence: Line 27 writes `sed ... "$FX/shapes.kai" > "$WORK/lib/shapes.kai"`.
  - Defence: Line 27 truncates and rewrites the same file from $FX.
- **Second judge** (remove, net 1, risk low): The sed redirect on the next line overwrites the same file completely from the same source.

## `tests/km_ledger.sh`

### 43-51  net 9, risk low, dead-code
- **Claim** (P484-12, G1-dead, 43-51): The corrective scope pass counter watches four files that no longer exist, so it always prints 0. The script's file list (lines 37-38) also names four missing files, which are skipped silently.
  - Evidence: ta_scope.kai, unit_scope.kai, proto_scope.kai and const_scope.kai are all absent from stage2/compiler. emit_shared.kai, infer.kai, emit_c.kai and tycon_home.kai are also absent. The target test-km-ledger is allowlisted as hand-run (tools/test-wiring-allowlist.txt:15) and named in docs/namespaces-design.md:694, so the rest of the script may be kept or removed with that doc.
  - Defence: None of the four files exists. tools/corrective-pass-ratchet.sh already gates the same four names plus bare_pick in FAST_GATES, so no tripwire is lost. docs/namespaces-design.md:694 asks lanes to record the ledger, so keep the script; header lines 12-14 change with it.
- **Second judge** (remove, net 13, risk low): None of the four pass files exists, so the counter prints 0. tools/corrective-pass-ratchet.sh (in FAST_GATES, baseline 0) covers those four plus bare_pick. Also drop the header paragraph and the four missing files in the list.
