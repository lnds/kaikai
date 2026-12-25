# small-simplifications

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. These save no lines; confirmed by the reader and one defender.

## `Makefile`

- **1-1** (P271-24, G1-dead): .PHONY names test-issue-779-asan, which the root Makefile does not define.
  - Evidence: A script comparing .PHONY names with root rules reports only this one. The target lives in stage2/gate-variants.txt:461.
  - Defence: The only root mention besides .PHONY is the TIER1_ASAN_LEGS_B entry, which is passed to `make -C stage2`. The root has no rule, so `make test-issue-779-asan` there is a silent no-op. No caller does that.

## `examples/lsp/hover_basic.lsp.py`

- **12-43** (P304-24, X1-duplicate): Binary check, env setup, Popen and JSON-RPC send/recv framing are copied in all 8 LSP drivers. This copy is the basis for a shared lsp_client.py; its lines offset the new helper.
  - Evidence: Same send/recv bodies in every examples/lsp/*.lsp.py. The Makefile glob *.lsp.py would not run a helper named lsp_client.py.
  - Defence: AST comparison shows recv identical in all 8 drivers and send differing only by an explicit utf-8 argument. A sibling lsp_client.py is importable from the script directory and not matched by *.lsp.py. The README requires no standalone copy. This copy becomes the helper, which costs about 30 lines against the savings elsewhere.

## `examples/packages/auto_install/check.sh`

- **26-33** (P323-10, D1-impossible): The `exit_code` FAIL branch is unreachable under `set -eu`: a failing `out="$(... kai run .)"` exits the script at the assignment, so the failure output is never printed. Use `|| { ...; }` on the assignment (see P323-B3).
  - Evidence: `set -e` applies to the status of an assignment from a command substitution; line 7 sets -eu and nothing disables it around line 26.
  - Defence: Branch is unreachable: set -eu exits at the failing assignment (reproduced in a shell snippet). The script runs as a subprocess, so the caller's `if` does not disable errexit. Fix with `|| {...}`, do not just delete.

## `examples/packages/manifest_parse_error/check.sh`

- **36-36** (P325-1, K1-unset-knob): The script sets KAIKAI_CACHE_ROOT to isolate the package cache, but the driver overwrites it, so the run uses the real user cache. Set KAIKAI_CACHE instead.
  - Evidence: tools/kai/cli_pkgcmd.kai:52 and cli_pkg.kai:176,229 spawn kai-pkg with set KAIKAI_CACHE_ROOT = cache_root(t); cli_pkg.kai:117 derives that from KAIKAI_CACHE only.
  - Defence: Confirmed by reading. in_package and the other spawn sites set KAIKAI_CACHE_ROOT from cache_root(t), which reads KAIKAI_CACHE, so the caller's value is overwritten. No other reader of the variable found. Fix by setting KAIKAI_CACHE; the line is not deleted.

## `examples/packages/unknown_dep_form/check.sh`

- **30-30** (P325-2, K1-unset-knob): Same ineffective KAIKAI_CACHE_ROOT on `kai fetch`; the intended tmp cache isolation does not happen. Use KAIKAI_CACHE.
  - Evidence: fetch_verb calls in_package, which sets KAIKAI_CACHE_ROOT from cache_root(t) (KAIKAI_CACHE), overriding the caller's value. examples/packages/add_failure/check.sh:26 has the same pattern.
  - Defence: Confirmed by reading: fetch_verb goes through in_package, which overwrites KAIKAI_CACHE_ROOT. The intended isolation does not happen. add_failure/check.sh:26 has the same pattern.

## `stage2/Makefile`

- **4843-4892** (P7-14, D1-impossible): The 'harness rc=$rc' handlers in the three signal recipes (4844-4848, 4867-4870, 4888-4892) are unreachable under set -e. A failing harness aborts before printing the message or the output. Use rc=0; cmd || rc=$?.
  - Evidence: sh -c 'set -e; for i in 1; do false; rc=$?; echo rc=$rc; done' prints nothing and exits 1.
  - Defence: Defect confirmed by running the same shape under /bin/sh with set -e: it exits 1 before rc=$?. Make still fails, only the message and output dump are lost. Moot if P7-11 is applied.

## `stage2/compiler/core_builtins.kai`

- **515-521** (P28-3, A1-speculative): core_entry_rows takes a `rest` accumulator that its only caller passes as [].
  - Evidence: The only call, at line 510, is core_entry_rows(name, cname, bsig_arity(sig), []). No other reference exists in the tree. The parameter and the `...rest` spreads can go.
  - Defence: Whole-tree grep finds one caller, at line 509, which passes []. The function is private, so the accumulator serves nothing.

## `stage2/compiler/core_cut.kai`

- **141-162** (P28-8, A1-speculative): The demand scan (demand_scan, dm_exprs, dm_expr, dm_positions) declares `/ Console` but nothing in the chain performs it.
  - Evidence: dm_node and every helper it calls are effect-free. xp_positions (expr_positions.kai:67) and decl_bodies have no effect row. core_cut.kai has no print, eprint or Console call.
  - Defence: cut_decl_exprs, xp_positions and dm_node's chain carry no effect row, and core_cut.kai has no print, panic or Console operation. Callers that hold Console can still call pure functions.

- **712-840** (P28-18, A1-speculative): core_typed_cut and the tc_* walkers declare `/ Console` with no operation that needs it.
  - Evidence: The tc_* bodies only update TcSt. cut_decl_exprs, xp_positions and disp_protos_fold's lambda do no IO, and core_cut.kai has no print call.
  - Defence: cut_decl_exprs, xp_positions and disp_protos_fold have no effect row, and the tc_* bodies only update TcSt. There is no Console operation in core_cut.kai.

## `stage2/compiler/derive_reach.kai`

- **272-281** (P31-13, X1-duplicate): The JSON constructor list and the `JsonValue`/`JsonError` pair are each written twice in this file.
  - Evidence: The same seven-constructor list is at line 273 (`dm_lib_sym`) and line 414 (`derive_ctor_id`). The type pair is at line 279 and at line 430 (`derive_type_ref`). Adding a constructor to one list only would make mentions and ids disagree.
  - Defence: Both the seven JSON constructor names and the JsonValue/JsonError pair are literally repeated in the same file (lines 273/414 and 279/430), with no cycle or behaviour reason to keep two. Factoring them into shared helpers saves no lines; the gain is only that the lists cannot diverge.

## `stage2/compiler/driver_lib_query.kai`

- **430-430** (P46-22, A1-speculative): is_user_pos takes `col` and ignores it at all seven call sites.
  - Evidence: Body is `line >= 1`.
  - Defence: Private function; `col` is unused. There are eight call sites, not seven, all in this file.

## `stage2/compiler/dump_decls.kai`

- **189-215** (P49-24, A1-speculative): The `file` parameter of dump_mono and dump_mono_out is never read.
  - Evidence: Neither body (lines 190-191, 213-214) references file. The only callers, driver_dump.kai:285-286, pass req.path.
  - Defence: Neither body reads file; only callers are driver_dump.kai:285-286. These are compiler pub symbols, not stdlib API.

## `stage2/compiler/emit_native_def.kai`

- **428-428** (P55-15, A1-speculative): nemit_build_teardown_defaults takes a defaults parameter it never reads. Remove the parameter and the argument at the call site.
  - Evidence: The body (429-432) uses only ctx; the single caller is emit_native.kai:460.
  - Defence: The body uses only ctx. The single caller in the tree is emit_native.kai:460, and the function is compiler-internal, with no string-built reference and no entry in stage1's handle list.

## `stage2/compiler/emit_native_ops.kai`

- **624-634** (P58-34, X1-duplicate): nemit_vec_set_rec hand-builds what ncall_sig4 does. nemit_const_once (694-700) does the same for ncall_sig2.
  - Evidence: ncall_sig4 and ncall_sig2 in emit_native_fn.kai build both buffers and call ncall_finish.
  - Defence: Both hand-build what ncall_sig4 and ncall_sig2 do, with the same emission order. The formatted sig4 call saves nothing; the const_once site would save a few lines.

## `stage2/compiler/infer_calls.kai`

- **62-62** (P85-12, X1-duplicate): An inline `Row { labels: [], tail: Some(fr.id), display_alias: None }` re-implements `row_with_tail`.
  - Evidence: row_with_tail(rid) returns exactly this record, and infer_calls already imports infer_env.
  - Defence: row_with_tail (infer_env:367) builds exactly this record and infer_env is already imported. Simplification only.

- **83-83** (P85-13, X1-duplicate): Same inline copy of `row_with_tail`.
  - Evidence: Identical record literal.
  - Defence: Same record literal as row_with_tail.

- **655-655** (P85-14, X1-duplicate): Same inline copy of `row_with_tail`.
  - Evidence: Identical record literal.
  - Defence: Same record literal as row_with_tail.

- **843-843** (P85-15, X1-duplicate): Same inline copy of `row_with_tail`.
  - Evidence: Identical record literal.
  - Defence: Same record literal as row_with_tail.

- **893-893** (P85-16, X1-duplicate): Same inline copy of `row_with_tail`.
  - Evidence: Identical record literal.
  - Defence: Same record literal as row_with_tail.

## `stage2/compiler/infer_instantiate.kai`

- **389-389** (P97-33, W1-passthrough): The call to capability_labels_only is an identity function; drop the call and its definition in infer_state.kai.
  - Evidence: infer_state.kai:1078: 'fn capability_labels_only(labels: [Label]) : [Label] = labels'. This is its only call site.
  - Defence: capability_labels_only is the identity (infer_state.kai:1078) and this is its only use. The invariant that every callee label flows to the caller is already stated at line 380. The saving of about 5 lines is in infer_state.kai.

## `stage2/compiler/infer_state.kai`

- **118-126** (P109-6, A1-speculative): label_args_have_tyvar takes a Subst it only threads into its own recursion.
  - Evidence: `s` is never read. The sole external caller is infer_unify_rows.kai:187. The comment at 109-117 justifies ignoring the substitution, so drop the parameter.
  - Defence: s is only threaded into the recursion. The one external caller is infer_unify_rows:187. The comment about checking the raw shape stays.

## `stage2/compiler/json_derive.kai`

- **385-390** (P115-25, A1-speculative): jd_skip_value takes a `shape` parameter it never reads.
  - Evidence: The body matches only on `dflt` and uses line and col. Its single caller is at line 349.
  - Defence: shape is never read and there is one caller. Removing it only shortens two existing lines, so the net saving is zero.

## `stage2/compiler/kind_resolve.kai`

- **740-740** (P118-2, W1-passthrough): rk_mo_or(mo, dflt) is just `mo ?? dflt`. It goes away with P118-1, so count it only if P118-1 is not taken.
  - Evidence: Body is `mo ?? dflt`. Its only callers are lines 725-727 and 746.
  - Defence: Body is mo ?? dflt, and grep -rnw finds uses only inside the rk_* copy. Counted as 0 because it goes with P118-1; it is 1 line if P118-1 is not taken.

## `stage2/compiler/kir_c_fn.kai`

- **295-304** (P121-8, A1-speculative): The evf parameter of kc_seed_direct is only threaded through the recursion and never read.
  - Evidence: The only external call (line 309) passes 0, and no arm of the body uses evf except to pass it on.
  - Defence: evf is only passed to the recursive call, and the sole external call passes 0. It is private, so the parameter can be dropped with no net line change.

## `stage2/compiler/kir_c_ops_raw.kai`

- **198-201** (P121-30, D1-impossible): In the one-argument case of kc_raw_bit, the `_` arm prints popcount for every op other than RbNot, so a binary bit op with the wrong arity would compile to a popcount instead of failing.
  - Evidence: RawBit (kir.kai:190) has RbCount as the only other unary op; naming it and sending `_` to kc_bad would fail loudly.
  - Defence: The wildcard is needed only for RbCount. A binary op with one argument would print popcount, although that shape is not reachable from valid lowering. Naming RbCount and sending the rest to kc_bad is hardening with no lines removed.

## `stage2/compiler/kir_lower_arms.kai`

- **567-572** (P130-8, A1-speculative): dup_variant_arm_binders takes `owned: Bool` and never reads it.
  - Evidence: The body uses only p, body and st. The single caller is lower_arm_rc (line 662).
  - Defence: The body uses p, body and st only; owned is never read. The single caller is line 662. The function is private.

## `stage2/compiler/kir_lower_forms.kai`

- **214-214** (P136-18, A1-speculative): lower_cell_set takes inm: Intrinsic and never reads it.
  - Evidence: The body (lines 215-245) uses only x, iargs and st.
  - Defence: inm appears only in the signature. The single caller is kir_lower_walk.kai:276. It is pub(pkg), not published API.

## `stage2/compiler/kir_tail_region.kai`

- **104-104** (P145-13, D1-impossible): The test list_is_empty(boxed) before kg_head(boxed) is redundant.
  - Evidence: kg_head([]) already returns true (line 89), so 'list_is_empty(boxed) or kg_head(boxed)' equals kg_head(boxed).
  - Defence: kg_head([]) already returns true, so the list_is_empty test never changes the result. It is a simplification with no line saved.

## `stage2/compiler/lex.kai`

- **943-944** (P148-6, A1-speculative): lex_match_word_at takes an `off` that every caller passes as 0, which makes it identical to lex_match_str (line 1069).
  - Evidence: grep over stage2/compiler: the only calls are lines 266 and 274, both with 0.
  - Defence: Searched the whole tree: the only calls are lines 266 and 274, both with off=0. The only other mention is a lane-experience doc. Overlaps P148-7.

## `stage2/compiler/loop_lower.kai`

- **48-51** (P151-5, A1-speculative): nullary_lambdas takes a count n that is always 2.
  - Evidence: Its only two calls, lines 34 and 36, both pass 2.
  - Defence: Private function; its only two calls (lines 34 and 36) pass 2.

## `stage2/compiler/migrate.kai`

- **264-273** (P151-12, A1-speculative): mig_apply_call takes ft and never reads it.
  - Evidence: The body (lines 264-273) references only e, callee and cargs; the one caller at line 277 passes ft.
  - Defence: ft is never read in the body; the only caller is mig_expr. No signature constraint found.

## `stage2/compiler/migrate_tparams.kai`

- **24-24** (P151-21, X1-duplicate): binder_spans inlines respelled_param, defined just above.
  - Evidence: respelled_param (lines 14-15) is fresh_name(snake_of(name), siblings), the same expression as line 24.
  - Defence: respelled_param(name, siblings) is exactly fresh_name(snake_of(name), siblings), in the same module.

## `stage2/compiler/modules_segments.kai`

- **401-404** (P154-26, G1-dead): The import-hole list of known stdlib modules includes "core", which is a directory and not a loadable module.
  - Evidence: module_to_path maps it to core.kai, and stdlib has core/ but no core.kai, so the entry never yields a hit from the stdlib.
  - Defence: stdlib/core.kai existed when the list was added (f621bc62e) and is gone now. A user's own core.kai under base_dir could still hit, but that is accidental for a 'known stdlib' list. Edit in place.

## `stage2/compiler/parse_type_decls.kai`

- **548-549** (P172-5, X1-duplicate): Quote stripping (`string_slice(span, 1, n - 2)` when n >= 2) rewritten here and again at 607-608.
  - Evidence: parse_c_type_ref.kai:77-80 `literal_body` has the same body. That module is already imported, but the fn is private, so it needs pub.
  - Defence: literal_body (parse_c_type_ref.kai:77-80) is identical, and there is no cycle because parse_c_type_ref does not import parse_type_decls. But it is private, and exporting it requires a #[doc] line. That cancels the one line saved here if counted for this site alone.

## `stage2/compiler/perceus_exit_drops.kai`

- **17-129** (P178-5, A1-speculative): The pcs_force_opaque_exit_drops / pcs_fed_* family declares a `/ Console` effect row although nothing in it does IO.
  - Evidence: The bodies call only pcs_has, pcs_read_count, pcs_name_in_tail, pcs_make_drop_stmt, map and list_append, all without effect rows.
  - Defence: The callees (pcs_has, pcs_read_count, pcs_name_in_tail, list ops) declare no effect row and do no IO. Nothing else requires the row; callers keep their own. Not compile-verified.

## `stage2/compiler/perceus_linear.kai`

- **197-197** (P178-29, D1-impossible): The pcs_any_arg_is_var disjunct is implied by pcs_any_arg_mentions.
  - Evidence: pcs_any_arg_mentions uses pcs_read_outside_lambda, which is true for a bare ELocal of the binder (perceus_reads.kai).
  - Defence: Logically implied by pcs_any_arg_mentions (a bare ELocal is a read outside lambdas). It does act as a cheap shallow check before the deep walk, so the gain is nil either way.

- **389-483** (P178-35, A1-speculative): The pcs_bmlp_*, pcs_nm_absent_from_nonrec_tails, pcs_nmant_* and pcs_name_in_stmts functions declare `/ Console` with no IO.
  - Evidence: They call only pure queries: pcs_has, last_use_for, pcs_read_count, pcs_mentions, pcs_max_paths_b_expr, is_self_callee and pcs_name_in_expr.
  - Defence: Callees (pcs_has, last_use_for, pcs_read_count, pcs_mentions, pcs_max_paths_b_expr, is_self_callee) declare no effects and do no IO. Not compile-verified.

## `stage2/compiler/proto_ids.kai`

- **76-78** (P184-7, A1-speculative): pid_with_impls takes a root parameter that it never reads.
  - Evidence: The body at line 78 is 'ProtoIds { ...ids, impls: pid_index_impls(impls, IdLeaf) }'. The three callers (protos_registry.kai:269, impl_identity.kai:137 and 154) pass reg.root only to fill the slot.
  - Defence: The body never reads root. It is pub(pkg), and grep over stage2 finds only the three callers, in protos_registry.kai and impl_identity.kai.

## `stage2/compiler/resume_segment.kai`

- **267-270** (P205-4, A1-speculative): clause_lambda takes an `at` parameter it never reads.
  - Evidence: Body uses only c's fields (ps, b, l, col). The single caller, line 232, wraps it in a closure only to pass `at`.
  - Defence: `at` is never read in the body and the only caller is line 232. A tree-wide word search found no other use.

## `stage2/compiler/tailgraph.kai`

- **36-37** (P214-5, A1-speculative): TgNode carries the module origin (Option[String]) that nothing reads.
  - Evidence: The only constructor is at line 126 and the only destructurings are tgnode_arity `TgN(_, a, _)` and tgnode_sym `TgN(_, _, s)`. grep for TgN( across stage2/compiler finds no other. The doc string still advertises the origin.
  - Defence: The only TgN constructor is at line 126 and both destructurings wildcard the first slot. grep over the tree finds no other match. The type is pub(pkg), and the doc string must be updated with it.

- **209-219** (P214-6, A1-speculative): tg_add_targets threads a `nodes: TgIx` parameter it never consults.
  - Evidence: Within lines 209-219, `nodes` appears only in the signature and in the two recursive calls.
  - Defence: nodes is only passed through the recursion. The function is private and its only outside caller is line 202.

## `stage2/llvm/llvm_codegen.h`

- **6-430** (P226-17, D1-impossible): Nine 'if (name) kai_decref(name)' or 'if (s)' guards run after the pointer was already dereferenced.
  - Evidence: Lines 6, 36, 45, 88, 366, 391, 407, 420 and 430 each follow name->as.s.bytes or s->as.s.bytes, so a NULL would have crashed first. Fix is to drop the guard; no line count change.
  - Defence: At all nine sites the pointer is dereferenced (->as.s.bytes) before the guard, so the guard cannot change behaviour. Keep the kai_decref call and drop only the condition.

## `stage2/llvm/llvm_ctx.h`

- **70-825** (P229-6, D1-impossible): `if (name) kai_decref(name)` and its symv/effv/label variants are repeated after the pointer was already dereferenced, and kai_decref returns on NULL anyway (lines 71, 199-200, 209, 219, 234-235, 292, 301, 307, 338, 345, 390, 396, 825).
  - Evidence: Each function reads name->as.s.bytes or similar before the guard. runtime/ctors.h:326-327 has `if (kai_is_value(v) || !v) return;`.
  - Defence: Every cited function dereferences the pointer before the guard, and kai_decref already returns on NULL. The guard can never matter; keep the decref call itself.

## `stage2/runtime/ctors.h`

- **757-757** (P238-3, D1-impossible): The `bc == cstr ||` shortcut (also at line 735) practically never matches, because bc is always the table's private heap copy. Drop it, or store the literal pointer if the fast path is wanted.
  - Evidence: The only writer of b->cstr is the store of `owned` at 727. The only way to match would be a caller passing the table's own private copy, which is never exposed.
  - Defence: The only store to b->cstr is the private `owned` copy and it is never handed out, so no caller can pass that pointer. memcmp gives the same answer without the shortcut. Same applies to line 735.

## `stage2/runtime/reactor.h`

- **528-528** (P253-9, D1-impossible): 'if (n > 0)' is always true after 'if (n <= 0) break;' on the previous line.
  - Evidence: Lines 527-528 of kai_reactor_signal_drain.
  - Defence: Line 527 breaks on n <= 0, so n > 0 always holds on line 528. It is a guard-only simplification with no net line saved.

## `stage2/runtime/segments.h`

- **613-613** (P259-5, D1-impossible): The handle_jmp != NULL half of the discard condition is already guaranteed by the walk that selected user_node.
  - Evidence: Line 589 only accepts a node with handle_jmp != NULL, and line 596 returns when none was found.
  - Defence: user_node is selected only if handle_jmp != NULL. handle_jmp is assigned only when a node is built (evidence.h 505, 525, 549, 721), and nothing clears it on this node during the clause call. The second half of the condition is redundant.

## `stage2/runtime/types.h`

- **651-651** (P259-27, D1-impossible): The vt >= 0 check can never fail.
  - Evidence: vt is loaded from the uint16_t field variant_tag (line 650).
  - Defence: vt is widened from the uint16_t variant_tag, so vt >= 0 is always true. The upper-bound check stays.

## `stdlib/encoding/toml.kai`

- **130-130** (P472-3, A1-speculative): wt_finish takes `keys` and `acc` parameters that every caller fills the same way (`t.keys`, `[]`). It can be `wt_finish(t) = wt_fin(t, t.keys, [], [])`.
  - Evidence: The three callers are wt_finish(st.root, st.root.keys, []) at line 96, wt_finish(last, last.keys, []) at line 366 and wt_finish(more, more.keys, []) at line 538.
  - Defence: wt_finish is private and is at line 130, not 131. It has three callers (96, 365, 538), all passing t.keys and []. wt_fin recurses on its own, not through wt_finish. No other use found. It is only a signature simplification with no line saving.

## `stdlib/math/bigint_division.kai`

- **17-17** (P472-6, X1-duplicate): The private zero_mag repeats the pub zero_mag in math.bigint_pow10.
  - Evidence: bigint_division.kai:17 and bigint_pow10.kai:26 are both `array_make(1, 0)`. bigint_pow10 imports only bits and karatsuba, so importing it from division creates no cycle.
  - Defence: Same body as the pub zero_mag in math.bigint_pow10. That module imports only bits and karatsuba, so there is no cycle. bigint_division does not import it yet, so removing line 17 costs a new import line (net 0). It would also make division depend on the decimal-conversion module, a weak objection.

## `stdlib/math/linalg.kai`

- **116-116** (P472-7, X1-duplicate): The column count of a row vector (`if vec.is_empty(x) { 0 } else { vec.length(vec.get(x, 0)) }`) is written three times. A private helper would hold it once.
  - Evidence: Lines 43 (cols), 74 (matmul) and 116 (transpose) have the same expression.
  - Defence: The same column-count expression is at linalg.kai 43, 74 and 116, all in one module. transpose and matmul could call the existing pub cols without a new helper. I found no behaviour difference. No net line saving.

## `tests/native_cache_edits.sh`

- **79-79** (P485-10, L1-legacy): Removes <copy>/.kai-cache, a directory the current kai never creates. Only that rm command on the line can go.
  - Evidence: cli_gc.kai:106 describes .kai-cache as something 'an older kai left'. The copied package was built only by the current bin/kai, with XDG_CACHE_HOME redirected.
  - Defence: git grep for .kai-cache in stage2/compiler, tools/kai, stage0 and bin finds only cli_gc.kai's cleanup of what an older kai left. The test builds its packages from scratch, so only the rm on that line is dead.

## `tools/cost-ab.sh`

- **183-192** (P496-12, D1-impossible): Both arms of the side test assign the same stdlib, and the `:-$HERE` default for BRANCH_TREE can never apply.
  - Evidence: Line 183 sets `stdlib="$tree/stdlib"` in both arms. BRANCH_TREE is always set by lines 117 or 127-128 before line 192.
  - Defence: Both arms assign stdlib=$tree/stdlib. BRANCH_TREE is always non-empty by line 192 (set at 117, or 127 with a fallback at 128), so the default never applies. In-place simplification.

## `tools/fixture-gate.sh`

- **183-183** (P497-2, W1-passthrough): The while-read/echo loop only copies its input to the file; `printf '%s\n' "$rows" > file` does the same.
  - Evidence: `printf ... | while IFS= read -r row; do echo "$row"; done > build/gate-$label.rows`.
  - Defence: The loop only copies rows. The one difference would be echo interpreting backslashes, and gate-variants.txt has none; printf '%s\n' would be safer.

## `tools/kai/cli_cmodular.kai`

- **145-150** (P503-7, A1-speculative): `jobs_setting(t: Toolchain)` never reads `t`.
  - Evidence: The body uses only the KAI_MODULAR_JOBS env var and cli_budget.slots(). Single caller at line 180.
  - Defence: `t` is unread and there is a single caller at line 180. Only a parameter goes.

## `tools/kai/cli_compile.kai`

- **162-165** (P504-4, A1-speculative): `native_link_inputs` takes a Toolchain `t` that it never reads.
  - Evidence: Lines 166-177 use only native and tmp.
  - Defence: `t` is not read in the body; private with one caller. Only a parameter goes.

## `tools/kai/cli_group.kai`

- **29-30** (P505-13, D1-impossible): `c == '_' or` is redundant beside char.is_alpha.
  - Evidence: stdlib/core/char.kai:13 defines is_alpha as including '_'.
  - Defence: stdlib/core/char.kai defines is_alpha as lower, upper or '_', so the explicit '_' test is redundant. It only shortens the line.

## `tools/kai/cli_manifest.kai`

- **202-202** (P505-12, D1-impossible): The `assignment_rhs(line, "width") |> is_none()` test can never decide the branch on its own.
  - Evidence: When assignment_rhs is None, line 200 makes v "", so ds is "" and the first disjunct is already true.
  - Defence: When assignment_rhs is None, v is empty and therefore ds is empty, so the second disjunct never decides. The line only gets shorter.

## `tools/kai/cli_native.kai`

- **388-390** (P508-11, A1-speculative): hold_objects takes an index i that both call sites pass as 0, and only forwards to hold_each with pin_objects().
  - Evidence: The calls at lines 195 and 325 both pass 0. No other caller exists.
  - Defence: Only the unused variability of parameter i is slop: both calls pass 0. The wrapper itself is needed, since it evaluates pin_objects() once and hold_each recurses on i. Dropping the parameter saves no lines.

## `tools/kai/cli_nativedeps.kai`

- **357-358** (P508-8, D1-impossible): The predicate n.pkg == d.pkg is always true. The expression is only a non-empty test.
  - Evidence: tables(d.pkg, ...) builds every Native with pkg: d.pkg through table() at line 120.
  - Defence: tables(d.pkg,...) calls table(name,...), which builds every Native with pkg: name. The predicate is always true, so this is only a simplification to a non-empty test.

## `tools/kai/plugins/kai-upgrade`

- **212-212** (P511-15, D1-impossible): The case pattern `*/Cellar/kaikai/*` is fully covered by the adjacent `*/Cellar/*`.
  - Evidence: Every path matching the first pattern matches the second, and both share one arm.
  - Defence: */Cellar/* subsumes */Cellar/kaikai/* and they share the arm. The test-kai-cli.sh Cellar/kaikai fixture stays covered.

## `tools/pattern-shape-gen.py`

- **616-648** (P517-13, A1-speculative): The fid parameter of gen_complete and gen_incomplete is always 0, and every caller overwrites m.fid afterwards.
  - Evidence: The only calls are at lines 647-648 with 0. Lines 734 and 746 reassign fid.
  - Defence: Grep of the whole file: the only calls (lines 647-648) pass 0, and both consumers of coverage_cases (lines 734 and 746) reassign m.fid. Dropping the parameter changes no line count.

## `tools/tls-hoist-gate.sh`

- **60-64** (P532-6, K1-unset-knob): The TLS_HOIST_ALLOW and TLS_OWNER_ALLOW env overrides are never set by any script, Makefile, CI job or doc. The two paths could be plain assignments.
  - Evidence: git grep TLS_HOIST_ALLOW|TLS_OWNER_ALLOW finds only lines 60 and 64 of this file. The usage block documents only the LLVM_DIS and CLANG18 hints.
  - Defence: git grep over the whole tree finds TLS_HOIST_ALLOW and TLS_OWNER_ALLOW only at lines 60 and 64. No Makefile, CI job, test (test-p2-status stubs the whole script) or doc sets them, and the USAGE block omits them. git log -S shows they arrived with the gates (#1386, #2632) with no consumer. They can become plain assignments, with no net line change.
