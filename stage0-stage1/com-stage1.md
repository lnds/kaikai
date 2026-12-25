# com: stage1

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage1/Makefile`

### 39-41  net 1, risk low, history-comment
- **Claim** (P454-35, C2-history, 39-41): Milestone plan narration ('Milestones 6+ extend this'). Related labels: issue #343 at line 3 and the 'Hanga Roa' codename at line 8.
  - Evidence: test-tokens does only the token comparison; the sentence about milestones describes a plan, not behaviour.
  - Defence: The third line is plan narration with no behaviour behind it; the first two lines explaining the normalisation stay.
- **Second judge** (remove, net 1, risk low): The milestone plan line goes. The stage is frozen, but this is comment only.

### 77-79  net 1, risk low, false-comment
- **Claim** (P454-34, C4-false-comment, 77-79): Says test-run covers only hello.kai for now and later milestones extend it.
  - Evidence: Line 82 loops over all of ../examples/minimal/*.kai.
  - Defence: The loop covers all of examples/minimal/*.kai, not only hello.kai.
- **Second judge** (remove, net 1, risk low): The recipe loops over all examples/minimal/*.kai, not only hello.kai.

## `stage1/compiler.kai`

### 3-6  net 1, risk low, history-comment
- **Claim** (P457-41, C2-history, 3-6): File header narrates that the module 'grows' a lexer, parser, checker and emitter 'in successive milestones'.
  - Evidence: It describes how the file was built, not what it is. The pointer to docs/stage1-design.md exists and can stay.
  - Defence: 'Grows ... in successive milestones' is construction history. Keep the stage0/kaic1 description and the docs pointer.
- **Second judge** (remove, net 1, risk low): The 'grows in successive milestones' sentence is narrative. Keep the kaic1 role and the doc pointer.

### 1114-1127  net 2, risk low, false-comment
- **Claim** (P457-28, C4-false-comment, 1114-1127): The block is titled 'forward declarations' though it declares nothing, and its precedence table still lists `//` as a multiplicative operator.
  - Evidence: lex_punct (510-516) turns `//` into TkError, and parse_mul_rest accepts only * / %.
  - Defence: The title and lines 1116-1117 are false since nothing is declared, and '//' is rejected by lex_punct. The precedence table itself is useful and should stay.
- **Second judge** (remove, net 2, risk low): Nothing is forward declared and // is not an operator here. Keep the grammar table and fix the title and operator list.

### 1816-1816  net 1, risk low, false-comment
- **Claim** (P457-30, C4-false-comment, 1816-1816): Comment says parse_if returns p3's state when there is no else, but it returns rc.p, the state after the condition.
  - Evidence: Line 1815 is ok_e(rc.p, ...). p3 is bound at 1794. See bug P457-B1.
  - Defence: False: the code returns rc.p, not p3. The line should go with the fix for P457-B1.
- **Second judge** (remove, net 1, risk low): The code returns rc.p, not p3's state.

### 2246-2251  net 5, risk low, bloated-comment
- **Claim** (P457-38, C3-bloat, 2246-2251): The effect-row skipping rationale (with the 'm12.8.x phase 4' label) is repeated in full above skip_effect_row.
  - Evidence: Lines 2278-2286 state the same facts at the authoritative location.
  - Defence: skip_effect_row's own comment (2278-2286) states the same facts, including the bootstrap round-trip reason.
- **Second judge** (remove, net 6, risk low): The same rationale, including why rows are discarded, sits above skip_effect_row.

### 2648-2651  net 1, risk low, history-comment
- **Claim** (P457-34, C2-history, 2648-2651): AST dumper comment talks about inspecting the parser 'while the emitter is being written'.
  - Evidence: The emitter exists further down the same file.
  - Defence: 'While the emitter is being written' is stale. Keep the note that the format does not match stage 0 byte for byte.
- **Second judge** (remove, net 1, risk low): 'While the emitter is being written' is stale. Keep that the dump does not match stage 0 byte for byte.

### 3017-3019  net 1, risk low, history-comment
- **Claim** (P457-36, C2-history, 3017-3019): Comment refers to the plan label 'Parte B'.
  - Evidence: 'as Parte B's generic walk adds prims' is plan narration. The single-source-table reason stays.
  - Defence: 'Parte B' is a plan label. The single-source-of-truth reason stays.
- **Second judge** (remove, net 1, risk low): Drop the plan label 'Parte B'. Keep that the names derive from the table so the lists cannot drift.

### 3356-3360  net 4, risk low, false-comment
- **Claim** (P457-33, C4-false-comment, 3356-3360): The emitter header says this milestone only covers what hello.kai needs and that later milestones will extend emit_expr.
  - Evidence: This stage1 emitter compiles the full stage2 compiler source. The same header is history/plan narration.
  - Defence: The emitter compiles itself and stage2, so the hello.kai milestone text is false. Keep the first sentence about stage0/runtime.h.
- **Second judge** (remove, net 4, risk low): The emitter is no longer limited to hello.kai. Keep only that it produces C linked against stage 0's runtime.h.

### 3613-3628  net 5, risk low, history-comment
- **Claim** (P457-37, C2-history, 3613-3628): Raw-prelude header has the label 'KIR Lane 1.2' and narrates the earlier failure ('stage 1's ... fell through ... panicked at runtime').
  - Evidence: Lines 3622-3628 describe how the code behaved before this table existed. Only the reason for a static marshalling table is durable.
  - Defence: The lane label and past-failure narrative can go. Keep one sentence that a forwarder is a raw C function, so the kai_apply closure path would panic, and that the signatures are static because stage 1 has no types.
- **Second judge** (remove, net 6, risk low): The lane label and past panic narrative go. Keep why the table is hard-coded and the arg kind definitions.

### 3870-3872  net 2, risk low, false-comment
- **Claim** (P460-21, C4-false-comment, 3870-3872): Points to `project_kaic1_pattern_capture_bug.md`, which does not exist, and narrates the m12.6 incident.
  - Evidence: find over the repo for *pattern_capture_bug* returns nothing.
  - Defence: The referenced project_kaic1_pattern_capture_bug.md and incident text can go. Lines 3868-3870 state a real trap (a local shadowing a global silently loses) and should stay.
- **Second judge** (remove, net 3, risk low): The referenced project_kaic1_pattern_capture_bug.md does not exist. The shadowing rule above it stays.

### 3959-3973  net 2, risk low, history-comment
- **Claim** (P460-28, C2-history, 3959-3973): Milestone and lane narration (m14 v1.x, KIR Lane 1.2, 'replaces the broken kai_apply closure path').
  - Evidence: Comment text; only the shadowing and marshalling rules describe current behaviour.
  - Defence: Milestone and lane narration. Keep the shadowing rule and the marshalling-before-prelude_find ordering.
- **Second judge** (remove, net 2, risk low): Milestone tags and 'replaces the broken path' go. Keep the ordering rules: locals first, then C-API prims before prelude_find.

### 4283-4285  net 1, risk low, false-comment
- **Claim** (P460-22, C4-false-comment, 4283-4285): Claims record-variant fields are read with kai_op_field on the scrutinee because records are stored directly in variants.
  - Evidence: emit_record_lit drops the ctor name and emits kai_record. kai_op_field_borrow exits on anything that is not KAI_RECORD, while the test at 4287 requires KAI_VARIANT. See P460-B9.
  - Defence: False: record literals build KAI_RECORD while this test requires KAI_VARIANT; running B9 prints 'no match'.
- **Second judge** (remove, net 1, risk low): The code uses kai_op_field_borrow, not kai_op_field. Shorten and correct it, keeping that record fields are read from the scrutinee itself.

### 4298-4396  net 2, risk low, history-comment
- **Claim** (P460-7, A1-speculative, 4298-4396): emit_pat_binds and its list, variant and record helpers thread src, fns, variants, lams and locals that are never read. The `i` of emit_pat_binds_list is only incremented.
  - Evidence: No function in the family calls emit_expr or consults any of these; they are only passed among themselves.
  - Defence: In the emit_pat_binds family src, fns, variants, lams and locals are only passed to each other. In emit_pat_binds_list i is only incremented (emit_pat_binds_variant's i is used and must stay).
- **Claim** (P460-29, C2-history, 4366-4375): Issue/phase tag plus a 'Pre-fix the textual expansion leaked' story.
  - Evidence: Only the temp-plus-drop ownership rule is durable.
  - Defence: Issue tag and pre-fix story. Keep the ownership rule (temp plus drop for destructuring sub-patterns).
- **Second judge** (remove, net 2, risk low): Only trim the phase tag and the 'Pre-fix ... leaked' story at 4366-4375, keeping why the temp is needed. The unused parameters are real, but removing them rewrites about a dozen signatures and call sites in a frozen compiler for almost no line savings.

### 6446-6449  net 1, risk low, history-comment
- **Claim** (P460-36, C2-history, 6446-6449): Issue #297 (partial), 'Mirror of stage 2' and Tier 2.5 wording.
  - Evidence: Plan and tracker narration.
  - Defence: Issue number, mirror and tier wording. At most a short note on why plain pat_bindings suffices is worth keeping.
- **Second judge** (remove, net 1, risk low): Drop the issue number and tier wording. Keep that there are no raw locals, so no shadow needs skipping.

### 6516-6523  net 3, risk low, history-comment
- **Claim** (P460-37, C2-history, 6516-6523): Header cites 'm37', 'issue #42', 'commit ddd381e on main' and a port narrative.
  - Evidence: CLAUDE.md bans issue numbers and narrative.
  - Defence: m37, issue and commit references. Keep the why: goto form lets the kaic1-built kaic2 run on an 8 MiB stack.
- **Second judge** (remove, net 3, risk low): The issue, commit and m37 references go. Keep that self-tail calls become goto so kaic2 selfhosts within an 8 MiB stack.

### 6525-6534  net 6, risk low, false-comment
- **Claim** (P460-26, C4-false-comment, 6525-6534): 'Differences from stage 2' is false: DFn does carry a module, Stmt has SAssert besides SLet and SExprStmt, and TCO runs before perceus, not after.
  - Evidence: DFn's 8th field `mo` is used by fn_cname (5303). SAssert is declared at 773. The driver runs tcrec_rewrite_decls before perceus_pass (7307-7311). The first two false assumptions match bugs P460-B6 and P460-B1.
  - Defence: DFn carries a module, Stmt has SAssert, and the driver runs TCO before perceus. The bullet that Expr has no ty/mode is true (line 737) and can stay.
- **Second judge** (remove, net 7, risk low): DFn carries a module, Stmt has SAssert, and TCO runs before perceus. At most the note that Expr has no ty/mode survives.

### 6710-6718  net 3, risk low, history-comment
- **Claim** (P460-38, C2-history, 6710-6718): Lane and 'asu risk #1' labels around the handle exclusion in the dropmask.
  - Evidence: Process labels; only the 'must mirror param_is_handle' constraint is durable.
  - Defence: Lane and risk labels. The must-mirror-param_is_handle constraint stays. These lines overlap the removal in P460-12, so do not count them twice.
- **Second judge** (remove, net 4, risk low): Keep the trap: the dropmask must also exclude Handle params or LLVM pointers get decref'd. Lane labels and examples go.

### 7300-7309  net 5, risk low, bloated-comment
- **Claim** (P463-2, C2-history, 7300-7309): Ten-line comment opening with 'Issue #42' and narrating the pipeline rationale. It can be cut to about 4 lines that keep the invariant: TCO rewrite runs before perceus so tail position survives.
  - Evidence: Repo CLAUDE.md bans issue numbers in comments. The code is two calls at 7310-7311. stage1 is frozen.
  - Defence: I found nothing that depends on the issue number or the narrative. The invariant must stay: TCO runs before perceus because perceus wraps the body and destroys tail position, the sentinels survive the dup walker, and the dropmask uses the original use info. That takes about 5 lines. Frozen stage1.
- **Second judge** (remove, net 5, risk low): Cut to about four lines keeping that TCO runs before perceus so tail position survives.
