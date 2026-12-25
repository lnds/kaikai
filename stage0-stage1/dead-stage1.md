# dead: stage1

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage1/compiler.kai`

### 3894-3902  net 9, risk low, dead-code
- **Claim** (P460-1, G1-dead, 3894-3902): emit_string_lit_body is an identity function with no caller. Its comment about hello-only string handling and later milestones is stale.
  - Evidence: grep -w over stage1/compiler.kai finds only the definition at 3898.
  - Defence: grep -rnw over the tree finds only the definition. It is an identity function with a stale comment. Risk is high only because stage1 is frozen.
- **Claim** (X-named-once-69, G1-dead, 3894-3901): emit_string_lit_body is an unused identity stub with a milestone-era comment (frozen stage1).
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence; identity stub. Frozen stage1.
- **Second judge** (remove, net 9, risk low): emit_string_lit_body has only its definition in code (lines 3894-3901 plus a blank). It is an identity stub with a stale milestone comment.

### 4479-4495  net 17, risk low, dead-code
- **Claim** (P460-2, G1-dead, 4479-4495): interp_is_triple is never called. is_triple already arrives on EStr.
  - Evidence: grep -w finds only the definition at 4479.
  - Defence: interp_is_triple appears only at its definition across the tree. Callers receive is_triple from EStr.
- **Claim** (X-named-once-70, G1-dead, 4479-4494): interp_is_triple is unused (frozen stage1).
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence. Frozen stage1.
- **Second judge** (remove, net 17, risk low): interp_is_triple appears only at its definition. Triple-quoting arrives as EStr's is_triple flag.

### 4573-6162  net 11, risk medium, dead-code
- **Claim** (P460-20, X1-duplicate, 4573-6162): Interpolation setup is copied: the body_start/body_end plus iscan_collect block appears five times, and the tokenize, parser_new("<interp>"), parse_expr block five times. Two helpers would cover them.
  - Evidence: Span split at 4589-4596, 4773-4776, 4924-4927, 5877-5881 and 6117-6123. Parse block at 4577-4579, 4786-4788, 4937-4939, 5892-5894 and 6160-6162.
  - Copy that stays: stage1/compiler.kai:4573
  - Defence: The duplication is real and in one file. The saving is smaller than claimed: emit_string_expr and pcs_rewrite_estr_span need body_start/body_end for has_interp, and pcs_rewrite_interp_src reuses toks. Two helpers cover about three split sites and four parse sites, roughly 10 net lines.
- **Claim** (P460-6, A1-speculative, 4641-4815): The `globals` parameter threaded through the whole fv_* family is always the empty list, so `list_has(globals, name)` never fires.
  - Evidence: The only external entry is lam_captures at 4815, which calls fv_expr(body, own, [], []) and filters against st.globals afterwards.
  - Defence: The only outside entry is lam_captures at 4815, which passes [] for globals (fv_stmts has no caller). The list_has(globals, name) branch never fires; the filter on st.globals happens afterwards.
- **Claim** (P460-30, C2-history, 4679-4681): 'stage 0 bug #9' narration, repeated at 4731-4736.
  - Evidence: CLAUDE.md bans issue numbers in comments.
  - Defence: Bug-number narration banned by CLAUDE.md. One statement of the scope-threading rule must survive here or at 4731-4736.
- **Claim** (P460-31, C2-history, 4701-4703): 'stage 0 bug #7' tag on the pattern-scope rule.
  - Evidence: Keep the sentence about extending `own`.
  - Defence: Only the 'stage 0 bug #7' tag is noise; the pattern-bindings-extend-own sentence is a real invariant.
- **Claim** (P460-32, C3-bloat, 4731-4736): Repeats the scope-threading explanation already given at 4679-4681, with a bug number.
  - Evidence: Same rationale, adjacent code.
  - Defence: Repeats 4679-4681 with a bug number. Keep a one or two line statement of the rule in one place.
- **Claim** (P460-3, G1-dead, 4739-4742): fv_stmts, a projection of fv_stmts_scoped(..).acc, has no caller.
  - Evidence: grep -w fv_stmts finds only line 4739.
  - Defence: No caller. stage2 has no fv_stmts of its own that imports this one; the other hit is an example comment.
- **Claim** (P460-4, G1-dead, 4769-4771): fv_stmt, a projection of fv_stmt_scoped(..).acc, has no caller.
  - Evidence: grep -w fv_stmt finds only line 4769.
  - Defence: No caller in stage1. The stage2 fv_stmt hits are a different function in another compiler with another signature.
- **Claim** (P460-33, C2-history, 5089-5130): 'Issue #82' tags and leak-history prose repeated on and, or and if.
  - Evidence: The durable fact is one line: the condition temp is never aliased into the result, so it is decref'd.
  - Defence: Issue tags and leak history. Keep that the temp is never aliased into the result and that kai_op_truthy does not consume.
- **Claim** (P460-34, C3-bloat, 5155-5186): The m12.6 locals-threading explanation is written at 5155-5159 and 5181-5186 and again at 5305-5308.
  - Evidence: Same 'shadowed global fn loses the local' reason three times.
  - Defence: Same shadowing explanation repeated (also 5305-5308). One copy must remain, plus the note on what BlockAcc.locals is for.
- **Claim** (P460-17, X1-duplicate, 5209-5241): stmt_extends_locals and the pat_extends_locals* trio re-implement pat_bindings. The only difference is de-duplication, which list_has lookups do not need.
  - Evidence: pat_bindings (3087-3118) walks the same pattern kinds, including the list rest name.
  - Copy that stays: stage1/compiler.kai:3087
  - Defence: pat_bindings walks the same pattern kinds including the list rest. locals is consumed only through list_has, so duplicates are harmless. stmt_extends_locals (5202-5207) stays and calls pat_bindings.
- **Claim** (P460-16, X1-duplicate, 5339-5348): emit_param_reads is identical to emit_lam_arg_reads.
  - Evidence: Both emit `    KaiValue *kai_<p> = args[i];\n` per Param with the same recursion (4977-4985 and 5339-5347). emit_fn_thunk can call the former with 0.
  - Copy that stays: stage1/compiler.kai:4977
  - Defence: Same emitted text and recursion as emit_lam_arg_reads, in the same file. The one caller passes start 0.
- **Claim** (P460-25, C4-false-comment, 5528-5547): The pass header says only non-last reads are wrapped and the last read transfers, names pcs_last_use_for, and points to stage2/compiler.kai.
  - Evidence: pcs_is_non_last (6070-6087) dups every use when a name has two or more. The function is last_use_for. stage2/compiler.kai does not exist (the same dead path is cited at 6107-6108 and 6519-6520).
  - Defence: pcs_is_non_last dups all uses when there are two or more, pcs_last_use_for does not exist, and stage2/compiler.kai does not exist.
- **Claim** (P460-12, G1-dead, 5560-5708): Native-handle Perceus exclusion (native_handle_fns, param_is_handle, pcs_rhs_is_handle, pcs_arms_all_handle, pcs_name_in) exists so kaic1 can compile stage 2's native emitter, which it no longer can. Its comments also contradict each other: they say user fns are not tracked and also mention a nonexistent `hfns`, and they claim only emit_object returns RInt. Removal also touches the call sites at 5716, 5856, 6052 and 6719.
  - Evidence: A freshly built kaic1 fails to parse stage2/main.kai (driver.kai:155, driver_cli.kai:544, emit_native.kai:339). docs/build-system.md:154 says stage 1 does not compile stage 2 and KAIC_BOOT=kaic1 holds only for trees stage 1 can still parse. Counter-evidence to weigh: that KAIC_BOOT mode is still documented, and `make test-rboxed-prim-scope` exercises the rprelude path under kaic1.
  - Defence: A kaic1 I built from this tree fails to parse stage2/main.kai (rc 3, errors in driver.kai, driver_cli.kai, driver_args.kai). The other kaic1 inputs in Makefiles are examples/minimal, --tokens runs, compiler.kai itself and the rboxed fixture, whose binder is RBoxed, so none binds a handle. test-handle-boxed-slot uses kaic2. The exclusion is in stage1 codegen, so risk stays high; call sites and the dropmask branch must change with it.
- **Claim** (P457-26, X1-duplicate, 5704-5708): pcs_name_in is the same function as list_has.
  - Evidence: Both are linear string membership over [String] with identical arms. Both are in the same file, so no import cycle applies. (Found by searching outward from list_has.)
  - Copy that stays: stage1/compiler.kai:2953
  - Defence: Same semantics as list_has (2953) in the same file. Its callers need renaming.
- **Claim** (P460-35, C2-history, 6070-6076): Phase tag and the story of the previous 'lexically-last raw' rule.
  - Evidence: Keep the dup rule and order-independence.
  - Defence: Phase tag can go. The sentence that last-use-raw is unsafe under C's unspecified argument evaluation order is a trap the code does not show and must stay, so less is removable than claimed.
- **Second judge** (remove, net 8, risk low): Remove only the uncalled fv_stmts (4 lines) and trim the stage0 bug-number narration (about 4 lines), keeping the scoping why. Keep the five interpolation blocks: their fast paths and per-part actions differ, and a helper in frozen code saves little. The always-empty `globals` parameter is real but removing it is signature churn with no meaningful line gain.
- **Second judge** (remove, net 11, risk low): Remove only the dead parts. fv_stmts has no caller (fv_stmt at 4769 has none either). The fv_* globals parameter only ever receives [] from lam_captures. The repeated bug-number comments can be trimmed. Reject the interpolation helpers: the sites differ (has_interp needs the bounds, and the rewrite path needs toks), so a refactor of frozen stage1 would save only a few lines. The claimed 231 is far too high.
- **Second judge** (remove, net 22, risk medium): Partial, far below 231. fv_stmts has no caller (4 lines), and so does the unclaimed fv_stmt. The only outside call into fv_* passes [] for globals, so that branch is dead, but dropping the parameter is mostly in-place edits. Trimming the bug-number comments saves about 4. An interp_parts helper nets about 7, using it only where has_interp does not need the bounds. A parse_interp helper for the four identical parse sites nets about 8 (pcs_rewrite_interp_src still needs toks). stage1 is frozen and must remain valid kaikai-minimal.
