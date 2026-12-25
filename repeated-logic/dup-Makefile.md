# dup: Makefile

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `Makefile`

### 70-172  net 22, risk low, duplicate-logic
- **Claim** (P271-27, C2-history, 70-172): Issue and PR numbers and milestone narration in the test headers (#233, PR #236, #237, #279, #425, #456, 'm12.8.x post-Core REOPEN — Eric level 3 gate').
  - Evidence: Lines 70, 75, 78, 103, 121, 142, 168. The repo rule bans issue numbers and lane or plan labels; the durable reasons stay.
  - Defence: CLAUDE.md bans issue/PR numbers in comments, and these are issue, PR and milestone references. The durable traps (stdlib root path, abs/rel invocation, duplicate symbols) must stay.
- **Claim** (P271-25, X1-duplicate, 106-159): Three test-import-* recipes (and the loop in test-multi-module) repeat the same run, diff and cleanup block; one parameterised helper would do.
  - Evidence: Lines 112-119, 132-139 and 153-159 differ only in the source and expected paths.
  - Defence: The three import recipes run the same `kai run`, diff and cleanup sequence and differ only in paths and labels. test-multi-module is not identical (abs and rel cwd). A helper plus calls costs most of what it saves, so 28 is overstated.
- **Claim** (X-make-targets-20, X1-duplicate, 106-118): test-import-stdlib is a one-fixture copy of the test-import-prelude-dedup loop.
  - Evidence: Both run `kai run` on examples/imports/<case>.kai and diff <case>.out.expected. Adding import_loop_basic to that loop covers it.
  - Copy that stays: Makefile:125
  - Defence: Same kai run plus golden diff as the dedup loop. Update test: (line 48), tier1-unsharded (1634), .PHONY and the comment in import_loop_basic.kai, and move the explanatory comment.
- **Claim** (P271-23, G1-dead, 161-167): demos-verify is an uncalled wrapper for stage2 test-demos-core.
  - Evidence: grep finds only .PHONY, the definition and the comment at line 172 (which also needs editing). No workflow, doc or script invokes it.
  - Defence: A repo-wide grep finds demos-verify only in the Makefile (.PHONY, definition, the comment at line 172); no doc, workflow, script or CLAUDE.md names it. test-demos-core stays reachable through stage2. Edit .PHONY and line 172 too.
- **Second judge** (remove, net 22, risk low): test-import-stdlib runs the same run/diff as the prelude-dedup loop, so its fixture can join that loop (drop it from test and tier1-unsharded too). demos-verify has no caller, and test-demos-core still runs through the stage2 registry. Issue and PR narration in the headers can be trimmed. A single helper across the multi-module and qualified-record recipes is not worth it.

### 1316-1324  net 7, risk low, duplicate-logic
- **Claim** (P271-26, X1-duplicate, 1316-1324): def_at_imports repeats the loop body above it only to add `--path examples/library_mode`.
  - Evidence: Lines 1306-1314 and 1316-1324 are the same apart from --path.
  - Defence: The only difference from the loop body is `--path examples/library_mode`. Folding it into the loop needs a per-fixture case, or passing --path to all of them, which I did not verify leaves the goldens unchanged.
- **Second judge** (remove, net 7, risk low): def_at_imports can join the loop with a one-line case that adds --path examples/library_mode for that fixture only. The command, diff and messages stay the same.
