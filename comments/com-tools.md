# com: tools

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tools/audit-canonical-aliases.sh`

### 7-10  net 2, risk low, history-comment
- **Claim** (P493-2, C4-false-comment, 7-10): Header says LEGACY callers still resolve through the typer's qualified-call legacy fallback, a mechanism 'we want to retire', and narrates the m14 migration.
  - Evidence: Makefile:933-934 says the legacy-prefix fallback was retired together with this gate. A current run reports BOTH 0 and LEGACY 0.
  - Defence: Only the LEGACY parenthetical about the typer fallback is false: the Makefile says the fallback was retired and grep of stage2/compiler found no legacy-prefix fallback. The BOTH/LEGACY/CANONICAL definitions explain the report output and must stay, so the claimed 6 lines is too high.
- **Second judge** (remove, net 2, risk low): Keep the class definitions; drop the retirement and migration narration. The fallback's existence was not verified.

## `tools/audit-prelude-private-types.sh`

### 10-18  net 4, risk low, history-comment
- **Claim** (P493-3, C4-false-comment, 10-18): Header says record-shape names are skipped until a record-side fix lands, and cites a lane retro.
  - Evidence: Line 103 greps every `^type [A-Z]`, records included, and the only skip is `Cont` (line 51). The record-side companion audit-prelude-private-records.sh exists and is wired at Makefile:927.
  - Defence: The skip claim is false: line 103 greps every `^type [A-Z]`, records included, and only Cont is skipped. The wiring line is also wrong, since the target is in the root Makefile (line 918) and stage2/Makefile has no such target. Keep one line saying this probes the sum-type redeclaration shape.
- **Second judge** (remove, net 4, risk low): Lane retro and 'today's fix' narrative. Keep that only sum-type redeclaration is probed and record-shape names are skipped.

### 20-26  net 1, risk low, history-comment
- **Claim** (P493-4, C2-history, 20-26): Parallelism comment labelled with a lane name ('lane tier1-perf'); line 2 also carries an issue number and line 118 'preserves old behaviour'.
  - Evidence: Repo rule bans issue numbers and lane names in comments. The durable fact (discovery serial, builds fan out, KAI_TEST_JOBS=1 is serial) fits in about 3 lines.
  - Defence: The lane name breaks the repo comment rule. The durable facts stay: discovery is serial, builds fan out with per-name temp files, the __probe worker mode, and KAI_TEST_JOBS=1 is serial.
- **Second judge** (remove, net 1, risk low): Drop the lane label and tighten; keep the worker protocol and KAI_TEST_JOBS=1.

## `tools/backend-parity-skips.txt`

### 24-27  net 2, risk low, false-comment
- **Claim** (X-baselines-11, C4-false-comment, 24-27): The header says the inline `// skip-backend-parity` annotation cannot be used in .kai fixtures because it would break the parse.
  - Evidence: lib/corpus.sh greps the first line for the substring, and examples/perceus/rboxed_prim_shared_let_1648.kai uses it as `# // skip-backend-parity`, a valid comment.
  - Defence: False comment: corpus.sh greps the first line for the substring, and rboxed_prim_shared_let_1648.kai and const_generic_call_lib.kai use it as `# // skip-backend-parity`. Keep a short pointer that the annotation exists (also in docs/testing-tiers.md), so net about 2. Lines 86-89 repeat the same false statement.
- **Second judge** (remove, net 4, risk low): test-backend-parity.sh has no skip-backend-parity annotation at all (grep found none), so the whole paragraph is misleading.

### 39-77  net 38, risk low, history-comment
- **Claim** (X-comments-history-47, C2-history, 39-77): RESOLVED entries narrated after removal
  - Evidence: no entry lines in this range
  - Defence: Comment-only resolved entries; corpus.sh skips '#' lines.
- **Claim** (X-baselines-8, C2-history, 40-77): Narrative of resolved and removed entries inside a parity-bugs section that is empty. It names the deleted LLVM emitter and says fixtures are unskipped that are listed below.
  - Evidence: Lines 40-77 hold no entry. Line 47 says poker_dealer is unskipped and line 74 says m8_fiber_stack_overflow is, yet both are skipped further down.
  - Defence: Comments only, about resolved entries and the deleted LLVM emitter. It contradicts the live entries: it says poker_dealer and m8_fiber_stack_overflow are unskipped, yet both are listed below. The `do NOT re-add` note adds no protection beyond the gates, which fail on a regression. The range is 38 lines, not 37.
- **Second judge** (remove, net 38, risk low): Tombstones of resolved entries under an empty section. Keep the section header and its must-be-empty rule.

### 130-149  net 19, risk low, history-comment
- **Claim** (X-comments-history-48, C2-history, 130-149): '#626 CLOSED' diary of moved and de-listed fixtures
  - Evidence: keep the description of the remaining category (150-158)
  - Defence: Closed-issue diary with no entry lines; reword the first line of the remaining category at 150.
- **Claim** (X-baselines-9, C2-history, 132-148): Account of what a closed issue moved and de-listed, heading the harness-categorization section. A few lines saying what that section holds are enough.
  - Evidence: Lines 132-148 describe moved fixtures, removed Makefile loops and de-listed programs; none of it is an entry or a rule.
  - Defence: Lines 132-148 are history of moved and de-listed fixtures. Lines 149-154 say what the section holds and why it is not a divergence, so they stay (light rewording of line 149). Header lines 19-20 point to this #626 note and need a touch-up.
- **Second judge** (remove, net 19, risk low): Diary of a closed issue. Keep a few lines saying the section holds library, harness-mode and package-mode fixtures, not parity bugs.

### 183-204  net 22, risk low, history-comment
- **Claim** (X-baselines-10, C2-history, 183-204): Two trailing RESOLVED / DE-LISTED sections with no entries, referring to emit_llvm.kai code.
  - Evidence: Lines 183-204 are comments only, to end of file.
  - Defence: Comments only to end of file, about resolved work and emit_llvm.kai code. No entry or rule; the harness keys only on `^path:` lines.
- **Claim** (X-comments-history-49, C2-history, 183-204): '#618 RESOLVED' and 'Aspirational demos DE-LISTED' tombstones (cites absent emit_llvm.kai)
  - Evidence: comment-only tail after last entry at 181
  - Defence: Tombstones after the last entry at 181; no entries in range.
- **Second judge** (remove, net 22, risk low): Two resolved and de-listed tombstones with no entries.

## `tools/batch-isolation.sh`

### 2-16  net 5, risk low, history-comment
- **Claim** (P493-10, C2-history, 2-16): Header narrates the '#962 Lane 4' plan, what is true '(today)' and what a future lane will change.
  - Evidence: Lines 2 and 12-16 carry an issue number, lane label and time-relative wording. The durable fact is that the batch .c must be byte-identical to a standalone compile for two files with clashing `tag` signatures.
  - Defence: Issue and lane labels and future plans are history, and PreludesLoaded is stale (driver.kai now uses CoresLoaded). The invariant stays: the batch output is byte-identical to standalone, the two files have clashing `tag` signatures, and it guards against leaks if the typecheck is ever shared.
- **Second judge** (remove, net 5, risk low): Keep the isolation invariant, byte-identity check and the adversarial pair; drop the lane plan and '(today)'.

## `tools/bench-binserialize-roundtrip.kai`

### 1-32  net 15, risk low, history-comment
- **Claim** (P493-9, C2-history, 1-32): Header is history: PR #487 and #485 numbers, earlier timings, a description of the previous harness and a dated lane rewrite.
  - Evidence: Lines 1-12 and 29-32 cite issue and PR numbers, '2026-05-20' and 'the original harness'. The durable facts are what it measures, how to reproduce it, the budget file and why a wrapper is used.
  - Defence: PR and issue numbers, timings, the date and the previous-harness narrative go. What must stay: the measured payload, the regression shapes the gate catches, reproduce steps, the budget file and Makefile target, and why a wrapper is used instead of impl BinSerialize for [T]. The claimed 22 lines is too high.
- **Second judge** (remove, net 16, risk low): Keep purpose, reproduce commands, the 100-decode division, the budget file and Make target, and the wrapper pattern. Drop PR history.

## `tools/bench-phases.sh`

### 6-9  net 4, risk low, false-comment
- **Claim** (P493-7, C4-false-comment, 6-9): Header says the script mirrors the --prelude list of bin/kai's stdlib_prelude_flags and must be kept in sync.
  - Evidence: Line 42 sets prelude_flags="" and lines 38-41 say no --prelude flag is needed. A grep for stdlib_prelude_flags in bin/kai and tools/kai found nothing.
  - Defence: stdlib_prelude_flags appears only in old lane docs and this header, not in bin/kai or tools/kai, and line 42 sets an empty list. The other references to the script (publish.sh, release.yml, cache-design.md) do not depend on the comment.
- **Second judge** (remove, net 5, risk low): The script sets prelude_flags empty and says no --prelude is needed; there is nothing to keep in sync.

## `tools/ci-touch-build.sh`

### 57-63  net 1, risk low, history-comment
- **Claim** (P493-16, C2-history, 57-63): Self-check comment narrates the earlier failure ('the recompile the shards were paying', 'the missing .o was the cascade trigger').
  - Evidence: The durable fact is that the root kaicN targets are .PHONY, so each stage sub-make is queried with -q.
  - Defence: Only the past-tense narration goes. The .PHONY root targets, the per-stage -q check, and the need to ship and touch stage0's .o files are real traps to keep.
- **Second judge** (remove, net 1, risk low): Keep the .PHONY trap and stage0 .o dependency; drop the past-recompile narration.

## `tools/compile-alloc-gate.sh`

### 5-10  net 2, risk low, history-comment
- **Claim** (P493-17, C2-history, 5-10): Comment tells how passes 'used to accumulate' and what share the fixed sites had.
  - Evidence: The durable fact is that the ceiling catches quadratic list accumulation that output-diffing tests cannot see.
  - Defence: The 'used to accumulate' and half-the-cells narration is history. The invariant that the ceiling catches quadratic accumulation invisible to output diffs must stay.
- **Second judge** (remove, net 2, risk low): Keep that the ceiling catches O(n^2) accumulation invisible to output diffs; drop the 'used to' account.

## `tools/gen-runtime-bc.sh`

### 18-29  net 8, risk low, bloated-comment
- **Claim** (P498-6, C3-bloat, 18-29): Long design essays in the header. The writer/reader version-match rationale is repeated almost word for word above resolve_clang.
  - Evidence: Lines 18-29 and 110-123 give the same writer<=reader, warning-per-function and '+zcm' explanation.
  - Defence: Lines 18-29 repeat the writer/reader rationale at 110-123; a short pointer suffices. Lines 9-17 are unique and record a silent cross-platform miscompile trap, so keep them.
- **Second judge** (remove, net 8, risk low): Repeated above resolve_clang. Keep that writer and reader LLVM majors must match, otherwise opt out.

### 61-65  net 1, risk low, false-comment
- **Claim** (P498-2, C4-false-comment, 61-65): The comment presents KAI_SEPARATE_COMPILATION as what distinguishes the twin from the main bitcode, but both are compiled with it.
  - Evidence: Lines 283 and 291 both pass -DKAI_HOT_ONLY=1 -DKAI_SEPARATE_COMPILATION=1.
  - Defence: The comment implies the flag distinguishes the twin, but both bitcodes use it. The rest (who consumes BC_INLINE and why state is external) is needed, so reword rather than delete 4 lines.
- **Second judge** (remove, net 1, risk low): Both bitcodes use identical flags including KAI_SEPARATE_COMPILATION. Keep that this is the per-partition twin with its own staleness.

## `tools/kai-lsp/main.kai`

### 4-34  net 24, risk low, false-comment
- **Claim** (P499-1, C4-false-comment, 4-34): The file header says 'hover-only', lists goto-def, diagnostics push and completion as not implemented, and says the file is about 600 lines. It also narrates the lane and an abandoned module layout.
  - Evidence: dispatch (643-698) handles definition, documentSymbol, completion and signatureHelp, and didOpen/didChange publish diagnostics. The file is 1820 lines. Lines 12-19 and 29-34 are also C2.
  - Defence: Header is false: dispatch handles definition, documentSymbol, completion and signatureHelp, and didOpen/didChange publish diagnostics (examples/lsp drivers and make test-lsp cover them). docs/lsp.md exists separately. Keep a short purpose line.
- **Second judge** (remove, net 24, risk low): Stale hover-only scope, line count and lane history. Keep a short description of the server and its kaic2 subprocess probe.

### 323-327  net 2, risk low, history-comment
- **Claim** (P499-6, C2-history, 323-327): The write_message comment cites an issue number and a roadmap. The same narration is at 832-834 ('kaikai v0.77.1').
  - Evidence: 'write_stdout (issue #447 — issue body in stdlib-roadmap)'. Only the reason (print would append a newline) needs to stay.
  - Defence: Issue number and roadmap narration are banned by the repo CLAUDE.md. Keep the invariant: write_stdout is used because print would append a newline and break framing.
- **Second judge** (remove, net 2, risk low): Keep the trap that print would append a newline; drop the issue, roadmap and version references at both sites.

### 665-666  net 1, risk low, false-comment
- **Claim** (P499-12, C4-false-comment, 665-666): 'Caller handles the actual exit on shutdown_seen' is false. The comment at 1799-1800 ('terminates the loop when shutdown was already seen') is false too.
  - Evidence: serve_loop exits on any 'exit' method without consulting the shutdown flag (1801-1815).
  - Defence: serve_loop exits on any 'exit' method and never consults the shutdown flag, so both comments (here and at 1799-1800) are false.
- **Second judge** (remove, net 3, risk low): The shutdown check is a no-op '() else ()' and nothing terminates on exit, so both comments are false.

## `tools/kai-pkg/main.kai`

### 788-796  net 5, risk low, false-comment
- **Claim** (P499-27, C4-false-comment, 788-796): time_now_unix returns a constant, while its comment describes a per-process env-var counter, shell $RANDOM and a random byte added below.
  - Evidence: The body is string_length("kaikai-pkg"), always 10. There is no counter, $RANDOM or random byte anywhere in the file.
  - Defence: Comment is false: the body is string_length("kaikai-pkg"), and grep finds no counter, $RANDOM or random byte. The function itself is bug B1 and needs a real token.
- **Second judge** (remove, net 5, risk low): The function returns a constant; no counter or random byte exists. Keep one line warning the token is not unique.

## `tools/kai/cli_build.kai`

### 276-276  net 1, risk low, false-comment
- **Claim** (P503-1, C4-false-comment, 276-276): Comment says the C backend stays the default for WebAssembly. The default is native.
  - Evidence: cli_build.kai:298-305 `wasm_backend`: native unless the user chose one or kaic2 lacks LLVM.
  - Defence: False: wasm_backend picks native unless the user chose a backend or kaic2 lacks LLVM, and wasm_backend has its own correct comment.
- **Second judge** (remove, net 1, risk low): wasm_backend defaults to native, and its own comment already says so.

## `tools/kai/cli_build_help.kai`

### 74-75  net 0, risk low, history-comment
- **Claim** (P503-4, C2-history, 74-75): User help carries a milestone label and migration status: "Only the m11 templates T1-T5 are migrated; older sites still print to stderr."
  - Evidence: m11 is an internal plan label. The durable fact is that only some diagnostics are collected (stage2/compiler/diag.kai:166-167).
  - Defence: 'm11 templates T1-T5' is an internal milestone label (see diag.kai comment). Keep a short statement that only some diagnostics are collected, which is useful to the user. No test pins the text.
- **Second judge** (remove, net 0, risk low): User-facing help text: drop the 'm11 templates T1-T5' label but keep that some diagnostics still print only to stderr. No golden matches it.

## `tools/kai/cli_info.kai`

### 18-18  net 1, risk low, restating-comment
- **Claim** (P505-17, C1-restates, 18-18): A shell pipeline restating the list/filter/strip/sort code below it.
  - Evidence: topics() lists the dir, filters .md files, drops the suffix and sorts; the comment adds no reason or constraint.
  - Defence: The pipeline restates the list, filter, strip and sort below. The dot-file filter it loosely explains is self-evident.
- **Second judge** (remove, net 1, risk low): Shell pipeline restating the code below.

## `tools/kai/cli_info_json.kai`

### 42-42  net 1, risk low, restating-comment
- **Claim** (P505-16, C1-restates, 42-42): An awk `sub` transliteration that only says what `trim_newlines` says.
  - Evidence: The function below is named trim_newlines and drops newlines from both ends.
  - Defence: The awk transliteration says only that newlines are trimmed from both ends, which the name and the body already show. The module's awk-compatibility note on `records` is separate and stays.
- **Second judge** (remove, net 1, risk low): Awk transliteration of what trim_newlines' name says.

## `tools/kai/cli_manifest.kai`

### 4-7  net 1, risk low, history-comment
- **Claim** (P505-15, C2-history, 4-7): The module doc narrates compatibility with a former driver ("historic readers", "same way it always has").
  - Evidence: Only the quirks (name within the first 30 lines, unquoted edition yields the whole line) describe current behaviour; keep those.
  - Defence: "Historic readers" and "same way it always has" are narrative. The block does carry a real trap, though: the quirks are deliberate compatibility and must not be 'fixed' casually. Reword to keep the 30-line and unquoted-edition quirks and that they are intentional; about one line saved.
- **Second judge** (remove, net 1, risk low): Keep the quirks (name within first 30 lines, unquoted edition yields the whole line); drop the historic-reader framing.

## `tools/kai/cli_native.kai`

### 112-112  net 1, risk low, restating-comment
- **Claim** (P508-12, C1-restates, 112-112): The private comment repeats the #[doc] directly below it on modular_link.
  - Evidence: Line 112 says 'without a cached owner, the runtime compiles into the link', and line 113 says the same in the doc string.
  - Defence: The #[doc] on the next line states the same fallback. The 'every partition plus one runtime owner' part adds no invariant.
- **Second judge** (remove, net 1, risk low): Duplicates the #[doc] directly below.

## `tools/kai/plugins/kai-upgrade`

### 53-56  net 1, risk low, history-comment
- **Claim** (P511-13, C2-history, 53-56): Comment narrates pre-manifest behaviour ('an old release with no manifest published yet upgrades exactly as before').
  - Evidence: The present-tense fact is that failure is silent because the caller falls back to the GitHub API; the history clause can go.
  - Defence: The last sentence narrates earlier behaviour. The invariant (silent failure because the caller falls back to the API) stays without it. No test greps the comment.
- **Second judge** (remove, net 1, risk low): Keep silent failure with GitHub API fallback; drop the 'upgrades as before' sentence.

## `tools/kaikai.vim`

### 6-9  net 2, risk low, false-comment
- **Claim** (P514-7, C4-false-comment, 6-9): The header cites stage2/compiler.kai, which does not exist (the lexer is stage2/compiler/lex.kai), and says a real LSP highlighter is scheduled for milestone m17, although kai lsp exists.
  - Evidence: ls stage2/compiler.kai: no such file. tools/README.md says type-aware information comes from 'kai lsp'.
  - Defence: stage2/compiler.kai does not exist and kai lsp does (tools/kai-lsp). Only the heuristic/no-semantic-info caveat is worth keeping.
- **Second judge** (remove, net 2, risk low): stage2/compiler.kai does not exist and the m17 LSP note is stale. Point to compiler/lex.kai and keep that highlighting is heuristic.

## `tools/km-new-files-gate.sh`

### 11-12  net 0, risk low, history-comment
- **Claim** (P514-8, C2-history, 11-12): Comment narrates an earlier broken case pattern ('an earlier A*|B) accepted a bare B'). Keep only the reason the grade set is spelled out.
  - Evidence: The current case statement at lines 51-72 lists grades explicitly.
  - Defence: The invariant (spell out grades because prefix matching mis-accepts) is worth keeping; the story about an earlier pattern is history.
- **Second judge** (remove, net 0, risk low): Reword timelessly: a prefix pattern such as A*|B) would accept B while rejecting B+. Keep that trap and the empty-grade rule.

## `tools/mn-corpus-baseline.txt`

### 37-46  net 10, risk low, history-comment
- **Claim** (X-baselines-7, C2-history, 37-46): Dated first-measurement statistics and the story of the last removed entry, in an empty baseline.
  - Evidence: The file has no entry lines; lines 37-46 narrate 2026-07-21 measurements and #1383/#1332. The contract above stands without them.
  - Defence: Dated measurement statistics and the story of a removed entry. The rules, including the platform-union one, are already in lines 1-35. The only reader, run-mn-corpus-determinism.sh, ignores comments.
- **Claim** (X-comments-history-50, C2-history, 37-46): First-measurement log and closed-queue story
  - Evidence: 0 entries; contract in 1-36 suffices
  - Defence: Measurement log; the ratchet contract above stays.
- **Second judge** (remove, net 10, risk low): Dated measurement and closed-queue story in an empty baseline; the script ignores comments.

## `tools/native-cgen-quality-gate.sh`

### 11-15  net 3, risk low, history-comment
- **Claim** (P516-1, C2-history, 11-15): Incident narrative (past change, percentages, 'stood for twelve releases'). The durable fact is that lowering the TargetMachine codegen level to None makes this loop spill.
  - Evidence: Text begins 'The history this exists to prevent'.
  - Defence: Keep the trap: codegen level None spills this loop (KAI_NATIVE_CGLEVEL=0 reproduced 47%). Percentages of past rebuild time and 'twelve releases' are incident history.
- **Second judge** (remove, net 3, risk low): Keep the trap that codegen level None makes this loop spill while selfhost stays identical; drop the incident narrative.

## `tools/native-parity-baseline.txt`

### 15-474  net 458, risk low, history-comment
- **Claim** (X-baselines-6, C2-history, 15-474): The baseline has zero entries. After the contract header it is a burn-down diary of closed gaps, lane names, dates and a long-finished native-default flip.
  - Evidence: `grep -v '^#'` yields no entry in 474 lines; test-backend-parity.sh strips comments before reading. The file itself must stay, since ratchet mode fails if it is missing.
  - Defence: No entries; test-backend-parity.sh strips comments and needs only that the file exists. The text is a burn-down diary. Keep a few lines: `Do NOT add a fixture here to silence a regression` (line 183) and `validated on Linux, a macOS-only pass is not a closed gap`. The nested-list-head residual is already in docs/native-parity-gaps.md and the flaky recheck rule is in the script. Line 15 starts the stale native-flip sentence; lines 1-14 hold the contract.
- **Claim** (X-comments-history-46, C2-history, 15-474): Burn-down diary in a baseline with zero entries; 'flip proceeds only when EMPTY' is already past
  - Evidence: 474 lines, 474 comments, 0 entries; keep header 1-14
  - Defence: No non-comment lines in the file; test-backend-parity.sh and docs use the file, not the diary; header 1-14 stays.
- **Second judge** (remove, net 458, risk low): Zero entries; burn-down diary. Keep the contract header and one line saying the ratchet is validated on Linux, so a macOS-only pass does not close a gap.

## `tools/native-perf/benches/arith_const.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P516-6, C2-history, 1-5): Refers to 'the brief's original 340KB/6.2s finding', which is task context. Keep only that the literal bound can be const-folded.
  - Evidence: The same 'brief' is named only in docs/native-codegen-perf-plan.md as lane context.
  - Defence: 'The brief' is lane context from docs/native-codegen-perf-plan.md. Keep that the literal bound is const-foldable and the case is kept to reproduce it.
- **Second judge** (remove, net 2, risk low): Drop the reference to 'the brief'. Keep that the literal bound can be const-folded, unlike arith_runtime.

## `tools/native-perf/benches/variant_match.kai`

### 32-33  net 1, risk low, false-comment
- **Claim** (P516-7, C4-false-comment, 32-33): Justifies 40K rounds as the point just below the native super-linear collapse, which has been fixed.
  - Evidence: CHANGELOG.md:4147 'stop variant_match super-linear collapse (immortal cache)'; docs/lane-experience-INDEX.md:22 describes the fix.
  - Defence: The perf plan states the super-linear collapse is fixed and native scales flat to 80K, so 'the stable point just below' is stale. 40K can stay noted as the figure the docs table used.
- **Second judge** (remove, net 1, risk low): The native-perf plan marks the super-linear collapse FIXED (§3.4). Keep a short note that n is fixed and made opaque through seed/seed.

## `tools/native-perf/inline-gate.sh`

### 12-24  net 8, risk low, bloated-comment
- **Claim** (P516-2, C3-bloat, 12-24): Long essay on why only hot-path calls are counted, and it is repeated around HOT_RE at lines 33-37. Keep: count hot ops only because separate compilation leaves non-hot calls as a structural floor.
  - Evidence: Lines 33-37 restate the hot-path whitelist rationale.
  - Defence: It carries a real trap (the total kaix_ count is not portable across native-modular because of external singletons) that must survive, but it fits in about 5 lines; lines 33-37 already describe the whitelist.
- **Second judge** (remove, net 8, risk low): Shrink to the trap: count only hot-path ops, because under separate compilation is_nil/is_cons stay as calls (structural floor), with a wall-time backstop.

## `tools/nest-alloc-gate.sh`

### 7-9  net 2, risk low, history-comment
- **Claim** (P517-5, C2-history, 7-9): The header narrates past incidents (what the occurs check did, 60M cells, 2.6 GB). Only the invariant and the reason for a ceiling need to stay.
  - Evidence: 'the occurs check did, and twenty 250-deep list literals cost 60M cells and 2.6 GB. Building each lambda's type applied did the quadratic half'.
  - Defence: Incident narrative (occurs check, 60M cells, 2.6 GB), which the repo CLAUDE.md bans in comments. The quadratic/cubic invariant and 'only a ceiling catches it' must stay.
- **Second judge** (remove, net 2, risk low): Drop the incident figures. Keep that per-level substitution is quadratic or cubic in depth and that output stays right, so only a ceiling catches it.

## `tools/nscol-ratchet.sh`

### 4-6  net 2, risk low, false-comment
- **Claim** (P517-4, C4-false-comment, 4-6): The header justifies the ratchet with 'The corpus carries fixtures whose defect is still live, so a plain exit-code gate would never be green'. No axis has an allowed failure now.
  - Evidence: All 11 files in tools/baselines/nscol/ contain 0.
  - Defence: All 11 baselines read 0, so the claim that a plain gate would never be green is stale. Only that sentence goes. The baseline semantics on lines 6-9 are live, and the ratchet itself is still needed for missing-fixture detection. The Makefile comment still says some fixtures fail by design.
- **Second judge** (remove, net 2, risk low): Every baseline in tools/baselines/nscol is 0, so the live-defect rationale is false. Keep the more/fewer-than-baseline rule and that a missing file means 0.

## `tools/progen-diff-skips.txt`

### 18-25  net 8, risk low, false-comment
- **Claim** (X-baselines-5, C4-false-comment, 18-25): Four bug descriptions with no skip entry under any of them, left behind when the entries were deleted.
  - Evidence: Lines 19, 21, 23 and 25 are comments separated by blank lines; the file has no non-comment line. Commit 321819ee4 and later ones dropped the fixed divergences' entries.
  - Defence: The file has no non-comment entry. Commit 321819ee4 removed the four entries and left their one-line descriptions. progen-diff.sh reads only `class:issue:regex` entries, and the header already states the delete-on-close rule.
- **Second judge** (remove, net 8, risk low): Four descriptions have no entry under them. They are plain comments, ignored by the matcher.

## `tools/rc-budget-gate.sh`

### 26-27  net 2, risk low, restating-comment
- **Claim** (P520-3, C3-bloat, 26-27): Repeats the backend rationale already given in the header.
  - Evidence: Lines 17-19 already say native folds a drop the C path pays and the two emit different counts.
  - Defence: Lines 17-19 already state the per-backend rationale, and the if/else shows one baseline per backend.
- **Second judge** (remove, net 2, risk low): The header already says the backends count differently because native folds a drop.

### 71-71  net 0, risk low, false-comment
- **Claim** (P520-2, C4-false-comment, 71-71): The comment says a shape may get cheaper without ceremony and only growth is a regression, but an improvement also fails the gate.
  - Evidence: Lines 81-83 print 'improved ... (lower the baseline)' and set status=1.
  - Defence: The comment is false: lines 81-83 set status=1 on an improvement. git log -S shows the comment and that branch both arrived in 694a4ac59, so no earlier behaviour justifies it.
- **Second judge** (remove, net 0, risk low): The code also fails on improvement and asks to lower the baseline. Rewrite the one line to say so.

## `tools/run-arena-c-fixture.sh`

### 2-11  net 2, risk low, history-comment
- **Claim** (P520-11, C2-history, 2-11): Header carries issue numbers and phase labels: 'issue #120', 'P0 runtime arena gate', 'bug-class (#697/#703)', and a docs/issue-120 pointer.
  - Evidence: Repo rule bans issue numbers in comments; the durable fact is only that the ASAN run proves the bulk free path has no use-after-free or overflow.
  - Defence: The issue numbers and P0 label are banned history. Keep the purpose, the ASAN rationale and, if wanted, the pointer to the existing design doc. The detect_leaks paragraph below is a real trap and is outside the cut.
- **Second judge** (remove, net 2, risk low): Drop the issue numbers, the P0 label and the issue doc pointer. Keep that the ASAN run is the load-bearing half and the detect_leaks trap.

## `tools/run-mn-corpus-determinism.sh`

### 4-15  net 4, risk low, history-comment
- **Claim** (P520-14, C2-history, 4-15): Header narrates the gap the gate was written to close and the harnesses it was assembled from.
  - Evidence: 'so nothing exercised the corpus above one thread while the default was one thread. This gate closes that'; 'the intersection of two harnesses that already existed'.
  - Defence: The gap narrative and the origin story are history. Keep the contract (N=1 is the reference for stdout and exit code) and the two observation conditions (stdout to a file, bounded runs).
- **Second judge** (remove, net 4, risk low): Drop the gap and provenance story. Keep the N=1 reference rule (stdout and exit code), stdout to a file, and bounded runs.

## `tools/run-mn-determinism.sh`

### 53-56  net 1, risk low, history-comment
- **Claim** (P520-16, C2-history, 53-56): Fixture comment uses the phase label F2 and lane wording; line 105 also says 'used to happen'.
  - Evidence: '# F2 reactor: ...' and '(the shutdown-hang check below catches the deadlock this lane closed)'.
  - Defence: 'F2' and 'this lane closed' are banned narrative, as is 'used to happen' at line 105. Keep what the fixture guards: I/O and CPU progress concurrently, an identical sum, and no lost wakeup.
- **Second judge** (remove, net 1, risk low): Drop the F2 and 'lane closed' wording. Keep that it guards the reactor handback against divergence and lost wakeups.

## `tools/run-mn-native-soundness.sh`

### 2-10  net 2, risk low, history-comment
- **Claim** (P520-17, C2-history, 2-10): Header carries an issue number and the story of how the bug shipped.
  - Evidence: '(issue #1234). The work-stealing bug this closes' and 'The C backend and TSAN gates are sound and never saw it — which is how it shipped.'
  - Defence: The issue number and the shipping story are history. Keep the mechanism (thread pointer cached across swapcontext), that only the native backend reproduces it, and why the gate loops.
- **Second judge** (remove, net 2, risk low): Drop the issue number and how it shipped. Keep the TLS caching across swapcontext, native-only reproduction and the reason for looping.

## `tools/run-mn-reactor-bench.sh`

### 5-23  net 8, risk low, history-comment
- **Claim** (P520-19, C2-history, 5-23): The header explains the removed F1 reactor design against F2 at essay length. Lines 479-480 ('the old 3') and 501-502 repeat the history.
  - Evidence: 'Under F1 the reactor ran inline on the owner scheduler thread'; 'more samples than the old 3'. The durable fact is why there are nthreads-1 hogs and a 4x ceiling.
  - Defence: The F1 versus F2 history can be condensed. The calibration is an invariant the code does not show (cooperative scheduler, so nthreads-1 hogs; a 4x ceiling) and must stay, so 13 lines is too many. The other history is at lines 91 and 113, not 479-502; the file has 120 lines.
- **Second judge** (remove, net 8, risk low): The F1 versus F2 essay describes a removed design. Keep the calibration: nthreads-1 hogs under a cooperative scheduler and the 4x ceiling.

## `tools/run-mn-stress.sh`

### 9-11  net 2, risk low, history-comment
- **Claim** (P520-20, C2-history, 9-11): Comment points to the untrustworthy numbers recorded in a lane report.
  - Evidence: 'a bare loop counting "output != expected" produced the untrustworthy numbers documented in docs/lane-experience-issue-1258.md'; publish.sh strips that file from the public mirror.
  - Defence: The pointer to a lane report is narrative. The report exists in this repo, but the invariant (separate ok/bad/crash/hang buckets) is already stated in lines 6-9.
- **Claim** (X-scripts-2, C2-history, 9-11): Header narrates an earlier bare-loop measurement and points to a lane-experience doc. Keep only the reason for the four buckets (a wedged scheduler and dropped output are different bugs).
  - Evidence: Lines 8-11 say 'a bare loop counting ... produced the untrustworthy numbers documented in docs/lane-experience-issue-1258.md'. That is history plus an issue number, which the repo's CLAUDE.md bans in comments.
  - Defence: Lines 7-9 carry the reason for the four buckets and stay. The rest of line 9 through line 11 is history about an earlier bare loop, with a pointer to an issue-numbered lane doc, which the repo rules ban in comments. The invariant it hints at (do not collapse hang, crash and bad) is already stated above. End line 9 at 'bugs.' and drop lines 10-11.
- **Second judge** (remove, net 2, risk low): Drop the earlier measurement and lane-report pointer. Keep why there are four buckets.

## `tools/test-backend-parity.sh`

### 212-218  net 4, risk low, false-comment
- **Claim** (P523-16, C4-false-comment, 212-218): The comment says sharding is safe only while the ratchet baseline is empty. The code filters the baseline to the shard's entry points, and CI shards non-empty wasm and wasi baselines.
  - Evidence: Lines 478-482 intersect failing.base with the shard's entry points. wasm-parity-baseline.txt has 71 rows and wasi 15; tier1.yml:956 and 965 shard /8.
  - Defence: Lines 476-482 filter the baseline by corpus dirs and shard entry points, and CI shards non-empty wasm (71) and wasi (15) baselines. The disjoint-union invariant in the first sentences should stay.
- **Second judge** (remove, net 4, risk low): The code filters the baseline by directory and shard entry points, and CI shards ratcheted runs. Keep that the shard union must equal the default corpus.

### 459-467  net 4, risk low, history-comment
- **Claim** (P523-17, C2-history, 459-467): The ratchet header carries a plan label ('Lane 1.5') and a stale status ('native backend is at ~60% corpus parity and the flip is blocked'). Keep only the rule that a failing set outside the baseline fails.
  - Evidence: tools/native-parity-baseline.txt has 0 non-comment rows, and native is already the default TARGET_BACKEND.
  - Defence: Plan label and stale status (native is the default and its baseline has 0 rows). Keep the three ratchet rules.
- **Second judge** (remove, net 4, risk low): Drop the plan label and stale 60% status. Keep the three ratchet rules.

### 488-502  net 8, risk low, bloated-comment
- **Claim** (P523-18, C3-bloat, 488-502): Fifteen lines of reasoning about the flakiness threshold. The facts to keep are that N consecutive clean rechecks are needed for a flaky verdict and one divergence makes it a real gap.
  - Evidence: The comment is as long as the recheck function it describes and argues the choice of N=2.
  - Defence: Condense, do not delete. It carries a trap the code does not show (the parallel walk can make a deterministic failure converge once, matching the note in docs/build-system.md) plus the verdict codes. About 7 lines hold that.
- **Second judge** (remove, net 8, risk low): Keep that a flaky verdict needs N consecutive clean rechecks, one divergence means a real gap, and one converging run proves nothing.

## `tools/test-cli-flags.sh`

### 8-12  net 2, risk low, history-comment
- **Claim** (P523-27, C2-history, 8-12): The header narrates the original failure and cites an issue number; lines 77 and 128 carry the same ('issue #1750', 'Reversion proof for the original repro').
  - Evidence: Lines 8-9 describe a past `kai check --backend=c f.kai` failure, line 12 says `(issue #318)`, line 77 `(issue #1750)`, lines 128-130 'the original repro'.
  - Defence: Narrates the old failure and cites issue numbers (lines 12 and 77), banned by the repo rules. Keep the property and the kai test/run/lsp exemptions.
- **Second judge** (remove, net 2, risk low): Drop the original-failure example and the issue number. Keep the never-consume rule and the test, run and lsp exemptions.

## `tools/test-native-parity.sh`

### 16-22  net 5, risk low, history-comment
- **Claim** (P526-16, C2-history, 16-22): Narrates the lane, the PR and the rebase that shipped a break (Lane 1, PR #780). The same file also carries 'KIR Lane 1.2' (line 2), 'P2 (... §P2)' (line 52) and 'Since the #1234' (line 75).
  - Evidence: The durable fact is that an opt-in backend needs its own gate; the repo CLAUDE.md bans lane names and issue numbers in comments.
  - Defence: Lane and PR narrative banned by the repo comment rule. Keep a short durable reason: the C-only tier1 jobs cannot see native breakage, so this backend needs its own gate. The 'opt-in' wording looks stale, as the installed kai reports backend native.
- **Second judge** (remove, net 5, risk low): Lane and PR narrative. Keep that an opt-in backend is invisible to tier1 unless a workflow runs it.

### 23-27  net 5, risk low, false-comment
- **Claim** (P526-15, C4-false-comment, 23-27): The SCOPE block says the native backend currently emits only the `main -> 42` spine and that fixtures must be limited to it.
  - Evidence: examples/native has 36 .kai fixtures including effect handlers, state, closures and list and tuple matches, and all are globbed by this script.
  - Defence: examples/native has 36 .kai fixtures, 9 of which match handle/effect, and the script globs all of them. The 'main -> 42 spine only' scope is false.
- **Second judge** (remove, net 5, risk low): The script walks every examples/native/*.kai file; the 'main -> 42 spine only' scope is obsolete.

## `tools/test-native-selfhost-gate.sh`

### 20-22  net 3, risk low, history-comment
- **Claim** (P529-1, C2-history, 20-22): Milestone status note with an issue number ('COMPILE + LINK + RUN + SELF-COMPILE are green - the circle closes').
  - Evidence: Narrates project progress; CLAUDE.md bans issue numbers and narrative in comments.
  - Defence: Lines 20-22 are a milestone status note with an issue number. Header lines 9-18 already say what the gate does, so no invariant is lost.
- **Second judge** (remove, net 3, risk low): Milestone status note with an issue number.

### 60-65  net 3, risk low, history-comment
- **Claim** (P529-2, C2-history, 60-65): Comment explains that rebuilding here used to re-run cc -O2. Only 'probe that the published kaic2 has the native backend' needs to stay.
  - Evidence: 'so rebuilding it here re-ran a cc -O2 over the whole ~100 MB translation unit' describes removed code.
  - Defence: The story about rebuilding with cc -O2 describes removed code. Keep the durable fact: the build job supplies the binary and the gate only probes its native capability.
- **Second judge** (remove, net 3, risk low): Keep only that the published kaic2 is probed for the native backend instead of rebuilt.

### 157-173  net 0, risk low, history-comment
- **Claim** (P529-3, C2-history, 157-173): Comments cite 'the milestone this gate ratchets toward (issue #1021)' and 'the inferred-row default-handler path #1021 fixed'.
  - Evidence: Lines 158 and 171 carry issue numbers and milestone narrative.
  - Defence: The issue references at 158 and 171 are banned by CLAUDE.md. The surrounding explanation (why --version proves link and run) is real and stays, so only about one whole line goes.
- **Second judge** (remove, net 0, risk low): Strip the issue references. The explanation of what --version proves stays.

## `tools/test-negative.sh`

### 17-21  net 5, risk low, false-comment
- **Claim** (P529-5, C4-false-comment, 17-21): Header documents a 'single-file fixture loaded as prelude' with an optional <name>.prelude.kai sibling. The script has no prelude handling.
  - Evidence: 'prelude' appears only at lines 17 and 20 of the script, and find examples/negative -name '*.prelude.kai' returns nothing.
  - Defence: run_one has no prelude handling: it only reads .flags, .forbidden and .user-cache. 'prelude' appears only at 17 and 20 and no *.prelude.kai exists under examples/negative.
- **Second judge** (remove, net 5, risk low): The script has no prelude handling and no .prelude.kai files exist under examples/negative/*/.

### 48-56  net 5, risk low, history-comment
- **Claim** (P529-6, C2-history, 48-56): Parallelism essay with a lane name ('lane tier1-perf') and comparison with the 'old serial loop' (again at 299-300).
  - Evidence: CLAUDE.md bans lane names and narrative in comments. The facts to keep are the worker mode and KAI_TEST_JOBS.
  - Defence: Lane name and serial-loop history. Keep the worker mode, per-fixture temp keys and KAI_TEST_JOBS in about 3-4 lines.
- **Second judge** (remove, net 5, risk low): Keep that invocations are independent, fan out over xargs with a __worker mode, and KAI_TEST_JOBS=1 is serial.

## `tools/test-packages.sh`

### 72-75  net 2, risk low, false-comment
- **Claim** (P529-12, C4-false-comment, 72-75): Comment says 'tail -n 1 keeps the last line, which matches the single-line goldens'.
  - Evidence: The code at 76 is grep -v '^kai:' and keeps every other line; no tail exists.
  - Defence: The comment describes tail -n 1, but line 76 is grep -v '^kai:'. The first sentence about dropping the preamble stays.
- **Second judge** (remove, net 2, risk low): The code has no tail -n 1; it only filters 'kai:' lines.

### 111-117  net 4, risk low, bloated-comment
- **Claim** (P529-13, C4-false-comment, 111-117): Claims this is 'the ONLY place package fixtures get native-vs-C parity coverage', with a decision date.
  - Evidence: Lines 28-31 of the same file say test-backend-parity.sh also builds every package fixture with a kai.toml, and tools/lib/corpus.sh:32 lists examples/packages.
  - Defence: 'ONLY place' is contradicted by lines 28-31, tools/lib/corpus.sh (examples/packages) and test-backend-parity.sh building kai.toml fixtures as packages. The date is banned narrative. Keep the KAI_BACKEND and SKIP notes.
- **Second judge** (remove, net 4, risk low): Drop the 'ONLY place' claim and decision date. Keep that the file-mode parity harness cannot resolve package deps.

### 187-224  net 3, risk low, history-comment
- **Claim** (P529-15, C2-history, 187-224): Issue numbers and tracker narration in the case list ('Keep this list in sync with that issue', 'regression guard for #567/#565/#512', 'Pre-existing driver-level checks').
  - Evidence: CLAUDE.md bans issue numbers and narrative in comments.
  - Defence: Tracker narration and issue numbers (187-188 and the 'regression guard for' notes). The per-case descriptions of what is exercised should stay.
- **Second judge** (remove, net 3, risk low): Drop the issue-sync and 'pre-existing' narration and the issue numbers. The case labels and the stale_cache trap stay.

## `tools/test-parity-preserve-native.sh`

### 4-10  net 3, risk low, history-comment
- **Claim** (P529-20, C2-history, 4-10): Header narrates how tier1-backend-parity 'used to declare kaic2 a prerequisite'.
  - Evidence: Past-tense history; the durable rule is that a native tree must never be silently downgraded into the C-only SKIP.
  - Defence: Past-tense history. Keep the invariant that a native tree must never be silently downgraded into the C-only SKIP.
- **Second judge** (remove, net 3, risk low): Rewrite as the invariant: a C-only relink when llvm-config is off PATH must not turn native parity into a silent SKIP.

## `tools/test-stdlib-modules.sh`

### 18-23  net 2, risk low, history-comment
- **Claim** (P529-29, C2-history, 18-23): Parallelism note names a lane ('lane tier1-perf') and refers to restoring the former serial behaviour.
  - Evidence: CLAUDE.md bans lane names in comments.
  - Defence: Lane name and serial-restore narration. The worker mode and KAI_TEST_JOBS facts stay.
- **Second judge** (remove, net 2, risk low): Drop the lane name and former-serial wording. Keep the per-module temp files and KAI_TEST_JOBS=1.

## `tools/test-upgrade-resolver.sh`

### 98-102  net 1, risk low, false-comment
- **Claim** (P529-31, C4-false-comment, 98-102): Says it drives the live manifest code 'from bin/kai' and that the tags API is 'now' the fallback.
  - Evidence: Lines 104-109 extract the functions from tools/kai/plugins/kai-upgrade.
  - Defence: 'from bin/kai' is wrong (lines 104-109 extract from kai-upgrade) and 'now' is narrative. The reason for the manifest path and the offline technique stay, so the net saving is about one line.
- **Second judge** (remove, net 1, risk low): The code is extracted from tools/kai/plugins/kai-upgrade, not bin/kai. Also drop the 'now' wording.

## `tools/tls-hoist-gate.sh`

### 15-20  net 3, risk low, false-comment
- **Claim** (P532-1, C4-false-comment, 15-20): The 'WHY BITCODE AND NOT TEXT' rationale cites bare `kai_active_fiber` and 'a dozen bare uses in runtime.h'. The runtime that this gate compiles (stage2/runtime.h and stage2/runtime/) no longer has that symbol. Keep the point that the property is about where the address materialises after optimisation, and drop the stale example.
  - Evidence: git grep kai_active_fiber finds 16 hits in the frozen stage0/runtime.h and none in stage2/runtime.h or stage2/runtime/*.h. stage0/runtime_llvm.c:77 includes <runtime.h>, and gen-runtime-bc.sh puts -I stage2 ahead of stage0, calling the stage0 one 'old'.
  - Defence: No defence found for the example. The gate builds with -I stage2 ahead of stage0, so <runtime.h> is stage2/runtime.h, which has no kai_active_fiber; the only source hits are in the frozen stage0/runtime.h. git log -S shows the symbol was the original motivation (#1320, #1343, #1386). Keep the invariant that the property is about where the address materialises after optimisation, so only bitcode can check it. Drop the stale example. This is a rewrite, not a deletion of the whole block.
- **Second judge** (remove, net 3, risk low): The gate compiles stage2/runtime.h, which has no kai_active_fiber (only stage0/runtime.h does). Keep that the property is where the address materialises after optimisation.
