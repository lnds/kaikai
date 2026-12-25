# com: stage2-tests

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/tests/effect_runtime_test.c`

### 1-7  net 4, risk low, history-comment
- **Claim** (P262-15, C2-history, 1-7): Header carries milestone labels 'm7a #5' and 'm7a #6 (lowering) will provide the end-to-end coverage', a plan already delivered.
  - Evidence: Compiled effect programs are covered by test-effects and the effects goldens today. The durable fact is that the test drives kai_evidence_push/pop/lookup directly.
  - Defence: Milestone labels and a delivered plan. Keep that the test drives kai_evidence_push/pop/lookup directly.
- **Claim** (X-comments-history-131, C2-history, 4-6): 'm7a #6 (lowering) will provide the end-to-end coverage'
  - Evidence: lowering shipped
  - Defence: Future-tense note about lowering that has shipped.
- **Second judge** (remove, net 4, risk low): Milestone plan already delivered. Keep one or two lines on what the smoke test covers.

## `stage2/tests/link_runtime_test.c`

### 1-10  net 6, risk low, false-comment
- **Claim** (P262-16, C4-false-comment, 1-10): Header defers an end-to-end link demo to 'Phase 5.5+ alongside spawn_actor' because the actor surface lacks pid handoff. spawn_actor now exists.
  - Evidence: stdlib/actor.kai:108 defines pub fn spawn_actor. The header also carries the Phase 5 and m8.x #6 plan labels.
  - Defence: Defers work until spawn_actor exists, and stdlib/actor.kai defines it. Phase labels too. The first sentence about driving the registry directly stays.
- **Claim** (X-comments-history-54, C4-false-comment, 5-10): Says the end-to-end demo waits for spawn_actor (m8.x #6)
  - Evidence: spawn_actor exists; same claim at stage2/Makefile:5494-5495
  - Defence: spawn_actor exists, so the stated blocker is gone.
- **Second judge** (remove, net 6, risk low): Defers a demo until spawn_actor, which exists in stdlib/actor.kai. Keep what the test exercises.

### 79-81  net 1, risk low, history-comment
- **Claim** (P262-17, C2-history, 79-81): Comment explains that the assertions stayed valid after the reason argument was added ('so the existing assertions hold').
  - Evidence: Change-context narration.
  - Defence: 'So the existing assertions hold' narrates a change. One line about simulating a's termination is enough.
- **Second judge** (remove, net 1, risk low): Drop 'so the existing assertions hold'. Keep that the call simulates a's termination and that peers without trap_exit get cancel_requested.

### 114-120  net 0, risk low, history-comment
- **Claim** (P262-19, C2-history, 114-120): 'Tier 2 trap-exit propagation' and 'the existing v1 behaviour' are plan and version labels. The same 'Tier 2' label repeats at lines 170 and 182.
  - Evidence: The labels describe delivery stages, not behaviour.
  - Defence: 'Tier 2' and 'v1' are delivery labels (also at lines 170 and 182). The two scenarios described stay.
- **Second judge** (remove, net 0, risk low): Only the 'Tier 2' and 'v1' labels go. The two-scenario description is accurate and useful.

## `stage2/tests/test_chars.kai`

### 1-2  net 1, risk low, history-comment
- **Claim** (P262-21, C2-history, 1-2): Header says 'first per-module test under issue #677 Phase 1'.
  - Evidence: Issue number and phase label.
  - Defence: Issue number and phase label.
- **Second judge** (remove, net 1, risk low): Issue number and phase narrative. A one-line header is enough.

### 75-79  net 5, risk low, false-comment
- **Claim** (P262-22, C4-false-comment, 75-79): NOTE claims `kai info testing` shows `assert` inside `check` as the example shape. The page now shows a Bool body and warns against assert.
  - Evidence: docs/info/testing.md: 'A check body is a Bool expression... Do not use assert inside check'. The note also pins 'bin/kai 0.83.3'.
  - Defence: docs/info/testing.md now says a check body is a Bool expression and not to use assert, so the note's claim about the page is false and the rule is documented there. It also pins an old version.
- **Second judge** (remove, net 5, risk low): docs/info/testing.md now warns against assert inside check, so the note is stale. The Bool-body rule is documented there.

## `stage2/tests/test_diag.kai`

### 21-23  net 2, risk low, false-comment
- **Claim** (P262-24, C4-false-comment, 21-23): Says tier1 wiring is deferred until #452. The file is wired into tier1.
  - Evidence: stage2/Makefile test-compiler-units runs test_chars, test_diag and test_util, and test-registry.txt lists test-compiler-units light.
  - Defence: test-compiler-units is wired (registry line 32, Makefile 7550), so the deferral is false. Keep the runner line if wanted.
- **Claim** (X-comments-history-53, C4-false-comment, 21-23): 'tier1 wiring is deferred until #452'
  - Evidence: test-registry.txt:32; stage2/Makefile:7550 loop includes diag
  - Defence: test-compiler-units runs diag, so 'deferred' is false.
- **Second judge** (remove, net 2, risk low): The file runs in test-compiler-units, so the deferred-wiring claim is false. Keep the runner line.

### 162-165  net 3, risk low, false-comment
- **Claim** (P262-27, C4-false-comment, 162-165): Says the documented `kai info testing` example shape is misleading (assert inside check). The doc no longer shows that.
  - Evidence: docs/info/testing.md states the body is a Bool expression and says not to use assert.
  - Defence: The 'documented example is misleading' claim is false against the current docs/info/testing.md.
- **Second judge** (remove, net 3, risk low): The documented example is no longer misleading. At most a short 'Property checks.' line remains.

## `stage2/tests/test_intervals.kai`

### 12-13  net 1, risk low, false-comment
- **Claim** (P262-26, C4-false-comment, 12-13): Says tier 1 wiring is deferred. The test runs in tier1.
  - Evidence: stage2/Makefile test-compiler-intervals runs this file, and test-registry.txt lists it light.
  - Defence: test-compiler-intervals is wired light, so the deferral is false. Line 12's runner note can stay.
- **Claim** (X-comments-history-51, C4-false-comment, 12-13): 'Tier 1 wiring deferred until #452'
  - Evidence: stage2/test-registry.txt:31 registers test-compiler-intervals light
  - Defence: test-registry.txt:31 registers test-compiler-intervals; keep the runner line.
- **Second judge** (remove, net 1, risk low): test-compiler-intervals runs the file. Keep only the runner line.

### 190-192  net 2, risk low, false-comment
- **Claim** (P262-28, C4-false-comment, 190-192): Same stale warning about a misleading `kai info testing` example.
  - Evidence: docs/info/testing.md now documents the Bool body correctly.
  - Defence: Same stale warning. Also points at the test_chars note that P262-22 removes.
- **Second judge** (remove, net 2, risk low): The warning about a misleading example is stale.

## `stage2/tests/test_util.kai`

### 1-3  net 2, risk low, history-comment
- **Claim** (P265-1, C2-history, 1-3): Header narrates the extraction with an issue number, phase and sub-lane label (#677 Phase 1h, H1a) and the import cycle it broke.
  - Evidence: Lines 1-3. The repo rules ban issue numbers and lane names in comments. Only 'unit tests for compiler/util.kai' is durable.
  - Defence: Read the file. The issue number, phase and lane label are C2 under the repo rules. A one-line 'unit tests for compiler/util.kai' is all that lasts, and no tool reads this header.
- **Second judge** (remove, net 2, risk low): Issue, phase and lane narrative. Reduce to a one-line header.

### 5-12  net 6, risk low, false-comment
- **Claim** (P265-2, C4-false-comment, 5-12): Header claims coverage of every pub fn in util.kai and says Tier 1 wiring is deferred. Both are false.
  - Evidence: 12 pub fns have no util.<name> reference in the file: join_with, sb_new, sb_append, sb_build, byte_str, string_index_of_char, list_uniq, string_lt_loop, json_hex_digit, json_escape, json_quote, has_interp. test-compiler-units (stage2/Makefile:7550) runs this file and is registered light in stage2/test-registry.txt:32.
  - Defence: Checked every `pub fn` in util.kai against `util.<name>` in the test: the same 12 are missing. The 'Tier 1 wiring deferred' line is also false, since test-compiler-units runs this file and is listed `light` in test-registry.txt. Nothing in lines 5-12 is an invariant.
- **Claim** (X-comments-history-52, C4-false-comment, 11-12): 'Tier 1 wiring deferred'
  - Evidence: test-registry.txt:32 test-compiler-units light runs chars/diag/util
  - Defence: test-compiler-units (stage2/Makefile:7550) runs util, so 'deferred' is false.
- **Second judge** (remove, net 6, risk low): About 11 pub fns in util.kai are not referenced by the test, and the deferred-wiring claim is false. Keep the runner line.
