# com: Makefile

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `Makefile`

### 326-327  net 2, risk low, false-comment
- **Claim** (P271-4, C4-false-comment, 326-327): Orphaned comment about symbol ownership by module symbol id sits above the builtin-table target. The tier0 OK message (line 227) still advertises that gate.
  - Evidence: The two lines are followed directly by the test-builtin-table comment. grep for 'owner is a module' / 'module symbol's id' in tools, Makefile and stage2/Makefile finds only lines 227 and 326.
  - Defence: git -L shows these two lines were added by fb02e0056 and now sit above the unrelated builtin-table comment. No symbol-owner target follows them. The tier0 OK message on line 227 still names the gate and needs the same edit.
- **Second judge** (remove, net 2, risk low): Lines 326-327 describe a different gate than the builtin-table target below; lines 328-329 stay.

### 536-614  net 0, risk low, history-comment
- **Claim** (P271-28, C2-history, 536-614): Issue numbers and phase labels (#820, #120, #878, #1207 F1, F2, step 5) in the gate comments.
  - Evidence: Lines 536, 542, 549, 569, 576, 597-599, 612.
  - Defence: Issue and phase labels banned by CLAUDE.md. They are mostly inline, so the edit is in place with little net removal; the gate rationales stay.
- **Second judge** (remove, net 0, risk low): Strip issue numbers and phase labels in place; the gate rationales stay.

### 626-633  net 0, risk low, false-comment
- **Claim** (P271-8, C4-false-comment, 626-633): Says every tier1 phase appears in exactly one shard and the union is the full gate. It is not so.
  - Evidence: test, test-migrate, test-mn-determinism, test-runtime-global-audit and demos-no-regression are in no shard. tier1-unsharded (line 1634) exists for them.
  - Defence: False as written: tier1-unsharded exists for test (stage0/stage1), test-migrate, test-mn-determinism, test-runtime-global-audit and demos-no-regression, which no shard names. The rest (separate runners, the aggregator, the required check name) is still useful, so rewrite rather than delete.
- **Second judge** (remove, net 0, risk low): 'Every phase in exactly one shard' is false (rc-leak-gate and field-types are split, doc-blocks and demos run elsewhere). Reword.

### 667-688  net 17, risk low, bloated-comment
- **Claim** (P271-9, C3-bloat, 667-688): A hand-copied 'coverage invariant' target list duplicates the recipes and is stale. Only the rule 'adding a phase to tier1 means adding it to a shard' and the doc-blocks exception need to stay.
  - Evidence: Lists light(1/8)..light(8/8) while TIER1_LIGHT_SLICES := 11, and includes test-release-platforms, test-kaic-boot and test-canonical-aliases, which are not tier1 prerequisites.
  - Defence: The list says 8 light slices (there are 11) and includes targets that are not tier1 prerequisites. No script reads it: audit-test-wiring.sh strips comments, and test-light-partition only checks the light slices. Keep the add-to-a-shard rule and the doc-blocks exception.
- **Second judge** (remove, net 17, risk low): Hand-copied stale list. Keep the add-to-a-shard rule, the doc-blocks exception and the test-light-partition assertion.

### 910-934  net 4, risk low, history-comment
- **Claim** (P271-29, C2-history, 910-934): Audit headers narrate issues #643 and #648 and the m14 follow-up with its closing date and retired fallback.
  - Evidence: Lines 910, 921, 925, 930-934 ('closed 2026-05-17', 'was retired together with this gate flip').
  - Defence: Issue numbers, a closing date and the retired-fallback narrative, all banned. Keep what each audit walks and the same-arity limitation.
- **Second judge** (remove, net 6, risk low): Condense the audit headers, keeping what each verifies and the same-arity limitation.

### 1050-1060  net 1, risk low, history-comment
- **Claim** (P271-30, C2-history, 1050-1060): Issue numbers and shipping history in the migrate and fmt-selfhost headers (#1047, #786, 'shipped in #784').
  - Evidence: Lines 1050, 1056, 1059.
  - Defence: #1047, #786 and #784 references. The invariants (idempotence, empty skip-list) stay.
- **Second judge** (remove, net 1, risk low): Drop issue numbers and 'shipped in'; keep the invariants and the empty skip-list rule.

### 1085-1090  net 1, risk low, false-comment
- **Claim** (P271-13, C4-false-comment, 1085-1090): Shard-placement essay says the sibling fmt gates are on shard 1. They are on shard 5.
  - Evidence: tier1-shard-5 (line 757) runs test-fmt, test-fmt-package, test-fmt-paths and the rest. tier1-shard-1 runs no fmt gate.
  - Defence: The sibling fmt gates run in tier1-shard-5, not shard 1. The two placement constraints (job time ceiling, not under the TIER1_SELFHOSTS guard) are real traps and should stay, so only a short rewrite applies.
- **Second judge** (remove, net 1, risk low): The sibling fmt gates are on shard 5. Keep the rule against placing it under the TIER1_SELFHOSTS guard.

### 1143-1293  net 1, risk low, history-comment
- **Claim** (P271-31, C2-history, 1143-1293): Issue numbers, version labels and lane references in the bench, check, typecheck, parity and library-mode headers.
  - Evidence: 'bench v1.x (issues #40 + #437)', 'check v1 (issue #44)', '#1427' twice, '#454', 'cache lanes' at lines 1143, 1195, 1238, 1281, 1287, 1293.
  - Defence: Issue numbers, version labels and 'cache lanes' are banned contingent references. Mostly inline edits.
- **Second judge** (remove, net 1, risk low): Drop issue numbers and version labels; keep failure modes and rationale.

### 1380-1447  net 5, risk low, history-comment
- **Claim** (P271-32, C2-history, 1380-1447): Incident narration with issue numbers in the negative, independence-oracle and package harness headers.
  - Evidence: #511, the #510 story (1384-1386), #962, #569, '#565 and #567 shipped to main' (1443-1444).
  - Defence: Incident history with issue numbers. The invariants (negative tests exist to assert rejection; self-host never exercises package mode) stay.
- **Second judge** (remove, net 6, risk low): Drop incident narration in the negative, oracle and package headers; keep what each gate asserts.

### 1666-1674  net 4, risk low, history-comment
- **Claim** (P271-33, C2-history, 1666-1674): Performance history with issue, PR and phase numbers in the BinSerialize budget comment.
  - Evidence: '#489', '#485 was 19 s; PR #487 dropped that', '#452 Phase A.0'. tools/binserialize-budget.txt already records the rationale.
  - Defence: tools/binserialize-budget.txt already records the #487 and #485 baselines and the ratchet policy. Keep the Tier 2 reason and the O(N) decode guard. The failure message on line 1685 also cites PR #487.
- **Second judge** (remove, net 4, risk low): Keep the measurement, tier placement, budget file and the O(N) guard; drop the performance history.
