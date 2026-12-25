# dup: stage2-compiler

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/compiler/anf_ops.kai`

### 29-31  net 2, risk low, duplicate-logic
- **Claim** (P16-14, X1-duplicate, 29-31): The public with_kind has private copies in refine_types.kai:223 and migrate.kai:147-148; those copies (about 3 lines) can go.
  - Evidence: migrate.kai's body is field-for-field identical; refine_types.kai uses 'Expr { ...e, kind: k }', which is the same result.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: The private copies in refine_types.kai:223 ({...e} spread) and migrate.kai:147-148 give the same result as anf_ops.with_kind. anf_ops imports only ast and marks, so there is no cycle. Net saving is about 2 lines after adding one import to each file. The cited anf_ops lines are the survivor and stay.
- **Second judge** (remove, net 3, risk low): The with_kind copies in refine_types.kai:223 and migrate.kai:147 give the same Expr as the pub one in anf_ops. anf_ops imports only ast and marks, so there is no cycle. Net counts the two added imports.

## `stage2/compiler/arm_release.kai`

### 130-140  net 11, risk low, duplicate-logic
- **Claim** (P16-12, X1-duplicate, 130-140): arl_ptr_binders re-implements arm_ptr_binders: binders of PBind sub-patterns whose slot kind is 0, in order.
  - Evidence: arm_top_plan.kai:38-49 has the same filter (PBind and kind_at(tys, i) == 0). arm_release already imports compiler.arm_top_plan, and arl_plan (line 128) is the only caller.
  - Copy that stays: stage2/compiler/arm_top_plan.kai:38
  - Defence: arm_ptr_binders (arm_top_plan.kai:38) is pub, applies the same PBind and kind_at==0 filter and returns the same order (reversed accumulator). arm_release already imports the module, and arl_plan is the only caller. Risk is medium only because it feeds RC codegen.
- **Second judge** (remove, net 11, risk low): arl_ptr_binders returns the same binders in the same order with the same kind_at test as arm_top_plan's pub arm_ptr_binders, and arm_release already imports arm_top_plan.

## `stage2/compiler/ast_build.kai`

### 180-201  net 18, risk low, duplicate-logic
- **Claim** (P19-1, X1-duplicate, 180-201): surface_map is a second exhaustive walker equal to surface_rebuild(sf, map(surface_children(sf), f)).
  - Evidence: ast_map.kai:92 already uses that composition. The arms map the same children in the same order (SfContract split by the list lengths). 8 callers (monomorph_subst, unit_walk, protos_calls, migrate, cell_promote, infer_glue, emit_shared_alias, desugar_refine_pred) can keep the name over a one- or two-line body. mmarm_map (104-107) and sf_opt_map (203) then become orphans.
  - Copy that stays: stage2/compiler/ast_build.kai:109
  - Defence: Read surface_children, surface_rebuild and mmarms_rebuild: same children, same order, so surface_rebuild(sf, map(surface_children(sf), f)) behaves the same. ast_map.kai:92 already uses it. f is pure. Searched the tree for name references outside .kai (gates, baselines) and found none. Only cost is an extra list per surface node. mmarm_map and sf_opt_map become orphans.
- **Second judge** (remove, net 22, risk low): Keep pub surface_map but make its body surface_rebuild(sf, map(surface_children(sf), f)), as ast_map.kai:92 already does; child order matches and f is pure. mmarm_map and sf_opt_map then become dead. The exhaustive matches in surface_children and surface_rebuild still break the build on a new constructor.

### 205-224  net 20, risk low, duplicate-logic
- **Claim** (P19-2, X1-duplicate, 205-224): sf_take and sf_drop re-implement core list take and drop over [Expr].
  - Evidence: stdlib/core/list.kai:23-43 has identical bodies, including n <= 0 handling. The compiler already calls them unqualified (import_cycles.kai:92, infer_stage_hint.kai:93). sf_take and sf_drop are used only at ast_build.kai:114-157.
  - Copy that stays: stdlib/core/list.kai:23
  - Defence: Bodies are identical to core take and drop, including n <= 0. No shadowing 'fn take' or 'fn drop' in stage2, and the compiler already calls take unqualified.
- **Second judge** (remove, net 20, risk low): sf_take and sf_drop match core take and drop including n<=0 and short lists; the compiler already uses take and drop unqualified (import_cycles.kai).

## `stage2/compiler/ast_decl.kai`

### 405-410  net 5, risk low, duplicate-logic
- **Claim** (P19-9, X1-duplicate, 405-410): field_index_of_t repeats the refine/dim peeling of rec_head_sym.
  - Evidence: rec_head_sym (413-418) peels TyRefineT and TyDimT to the TyCon sym, and returns sym_none otherwise, for which rec_find returns None (line 334). So the body is rec_field_index(recs, rec_head_sym(t), field).
  - Copy that stays: stage2/compiler/ast_decl.kai:413
  - Defence: rec_head_sym peels the same wrappers. sym_none is -1 and rec_find returns None for negative ids, so rec_field_index(recs, rec_head_sym(t), field) is equivalent.
- **Second judge** (remove, net 6, risk low): field_index_of can call rec_field_index(recs, rec_head_sym(t), field). For a non-nominal type rec_head_sym gives sym_none (-1) and rec_find returns None, the same result.

## `stage2/compiler/bang_hoist.kai`

### 35-42  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-49, X1-duplicate, 35-42): Expr rebuilt field by field to replace only kind
  - Evidence: Equals with_kind, or Expr { ...e, kind: X } with no import. Expr has exactly kind,line,col,ty,mode,site (ast.kai:18-25), and the spread is already used widely in the compiler.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: All other Expr fields come from the same e; Expr has exactly six fields. Record spread is already used in 22 compiler files. 4 is a floor (multi-line spread); a one-liner saves more.
- **Second judge** (remove, net 6, risk low): The field-by-field rebuild at bang_hoist.kai:35-42 only replaces kind; use with_kind (anf_ops, no cycle) or an Expr spread update. The mapping of kind is still evaluated first.

### 86-89  net 2, risk low, duplicate-logic
- **Claim** (X-identical-kai-87, X1-duplicate, 86-89): bh_elem is elem_value
  - Evidence: ListElem payload accessor; host in ast.
  - Copy that stays: stage2/compiler/anf_ops.kai:130
  - Defence: Identical to elem_value; host in ast, which defines ListElem.
- **Second judge** (remove, net 2, risk low): bh_elem is identical to anf_ops elem_value. It needs pub with #[doc] and an import in bang_hoist (shared with K349), which leaves a small saving.

## `stage2/compiler/block_scope.kai`

### 58-62  net 3, risk low, duplicate-logic
- **Claim** (P19-22, X1-duplicate, 58-62): bscope_holds hand-rolls any over [SymId].
  - Evidence: It is any(ids, x => sym_same(x, m)), with `if ... { true } else` around the recursion. Core list any is already used across the compiler.
  - Copy that stays: stdlib/core/list.kai:47
  - Defence: Same semantics as any(ids, x => sym_same(x, m)), including short circuit. It is a compiler-internal pub used by lint.kai, so keep the name. No references by string found.
- **Second judge** (remove, net 3, risk low): Keep the pub bscope_holds (used by lint.kai) and make its body any(ids, x => sym_same(x, m)); same short-circuit behaviour.

### 64-69  net 5, risk low, duplicate-logic
- **Claim** (X-identical-kai-71, X1-duplicate, 64-69): bscope_is_block is tbl_is_test
  - Evidence: block_scope already reaches diag_type_text.
  - Copy that stays: stage2/compiler/diag_type_text.kai:973
  - Defence: Identical to tbl_is_test; no cycle.
- **Second judge** (remove, net 5, risk low): bscope_is_block and tbl_is_test have identical arms. Do not make block_scope import the heavy diag_type_text: either publish bscope_is_block with a doc for diag_type_text to import (block_scope's imports are low-level) or move one predicate to ast_decl.

## `stage2/compiler/borrow_infer.kai`

### 239-243  net 5, risk low, duplicate-logic
- **Claim** (P19-29, X1-duplicate, 239-243): binf_arg_is_borrow_through is identical to binf_is_local.
  - Evidence: Lines 240-243 and 589-592 have the same body: ELocal(u) -> local_eq(u, nm), else false.
  - Copy that stays: stage2/compiler/borrow_infer.kai:589
  - Defence: Same body as binf_is_local, in the same file.
- **Second judge** (remove, net 5, risk low): binf_arg_is_borrow_through is identical to binf_is_local in the same file, with one caller. With K362 the final survivor is psr_is.

### 275-278  net 3, risk low, duplicate-logic
- **Claim** (P19-30, X1-duplicate, 275-278): Inline constructor-callee test duplicates bbe_is_ctor.
  - Evidence: Lines 683-686 are the same match on ESym with sym_is_ctor.
  - Copy that stays: stage2/compiler/borrow_infer.kai:683
  - Defence: The inline ESym/sym_is_ctor match is exactly bbe_is_ctor(f, tab), in the same file.
- **Second judge** (remove, net 3, risk low): The inline ECall arm in binf_tail_rebuilds_ctor is exactly bbe_is_ctor(f, tab), private in the same file.

### 337-342  net 4, risk low, duplicate-logic
- **Claim** (P19-32, X1-duplicate, 337-342): binf_exprs_ok hand-rolls all.
  - Evidence: [] -> true, pred(e) and recurse; `all` is used at line 128. The same shape appears at 376-381 (binf_none_escapes) and, as any, at 525-529 (binf_exprs_escape).
  - Defence: Equivalent to all(es, e => binf_uses_ok(...)) with the same short circuit; all is already used in this file.
- **Second judge** (remove, net 6, risk low): binf_exprs_ok has one outside caller (line 333) and is exactly all(stmt_exprs(s), e => binf_uses_ok(...)), with the same order and short-circuit.

### 551-580  net 29, risk low, duplicate-logic
- **Claim** (P19-28, X1-duplicate, 551-580): binf_pat_binders and its two helpers re-implement the recursive pattern-binder collector in modules_homes.
  - Evidence: modules_homes.pat_binders(p, acc) (438-470) is already imported and used at line 694; line 369 can map its result to ids. One divergence: this copy's `_` arm drops PSurface, which the shared one walks. Further variants: cs_pat_binders (closure_spec_emit.kai:219), ub_pat_binders (unique_binders.kai:124).
  - Copy that stays: stage2/compiler/modules_homes.kai:438
  - Defence: pat_binders (already imported) covers the same arms; the caller maps binder ids and order does not matter. The only difference, walking PSurface, can only add binders (conservative), and surface forms are lowered before this pass. It feeds reference-counting decisions, hence medium.
- **Second judge** (remove, net 29, risk low): Use map(pat_binders(p, []), b => b.id); borrow_infer already imports modules_homes and calls pat_binders. The only difference is PSurface, which ast.kai says is dissolved before resolution, so it cannot reach this pass. Binder order does not affect the all-conjunction consumer.

### 589-592  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-88, X1-duplicate, 589-592): binf_is_local is psr_is
  - Evidence: borrow_infer already imports perceus_reads.
  - Copy that stays: stage2/compiler/perceus_reads.kai:361
  - Defence: Identical to psr_is; direct import.
- **Second judge** (remove, net 3, risk low): binf_is_local is identical to psr_is in perceus_reads, which borrow_infer already imports. psr_is must become pub(pkg) with a #[doc].

## `stage2/compiler/brand_transp.kai`

### 105-110  net 6, risk low, duplicate-logic
- **Claim** (P19-35, X1-duplicate, 105-110): btr_nth_expr re-implements core list nth.
  - Evidence: stdlib/core/list.kai:15-20 has the same body; the one caller is line 101.
  - Copy that stays: stdlib/core/list.kai:15
  - Defence: Same body as core nth, including negative indices. One caller and no shadowing 'fn nth'.
- **Second judge** (remove, net 7, risk low): btr_nth_expr equals core nth, including negative and out-of-range indexes; one call site.

## `stage2/compiler/build_target.kai`

### 37-43  net 4, risk low, duplicate-logic
- **Claim** (P19-36, X1-duplicate, 37-43): first_refused is core list find written as filter plus head match.
  - Evidence: It equals find(cs, c => effect_is(s, c)); find is at stdlib/core/list.kai:83.
  - Copy that stays: stdlib/core/list.kai:83
  - Defence: filter followed by taking the head is core find(cs, c => effect_is(s, c)).
- **Second judge** (remove, net 5, risk low): Keep the named first_refused (several callers) and make its body find(cs, c => effect_is(s, c)); effect_is is pure, so the result is the same.

## `stage2/compiler/cache_delta_test.kai`

### 22-22  net 1, risk low, duplicate-logic
- **Claim** (P23-2, X1-duplicate, 22-22): tm_empty_row and empty_row are the same helper
  - Evidence: Both are Row { labels: [], tail: None, display_alias: None }; line 240 is the second.
  - Copy that stays: stage2/compiler/cache_delta_test.kai:240
  - Defence: tm_empty_row and empty_row have identical bodies in the same file. Call sites are renamed in place.
- **Second judge** (remove, net 2, risk low): tm_empty_row and empty_row in the same test file have identical bodies; rename the one use at line 25 and delete the helper and its blank line.

## `stage2/compiler/call_site_check.kai`

### 8-9  net 2, risk low, duplicate-logic
- **Claim** (P23-11, X1-duplicate, 8-9): ast_decl and ast_ids imported twice
  - Evidence: Same imports at lines 6-7.
  - Copy that stays: stage2/compiler/call_site_check.kai:6
  - Defence: Exact repeat of lines 6-7.
- **Second judge** (remove, net 2, risk low): call_site_check.kai lines 8-9 repeat the ast_decl and ast_ids imports of lines 6-7.

## `stage2/compiler/call_site_target.kai`

### 7-9  net 3, risk low, duplicate-logic
- **Claim** (P23-14, X1-duplicate, 7-9): ast_build, ast_decl and ast_ids imported twice
  - Evidence: Same imports at lines 4-6.
  - Copy that stays: stage2/compiler/call_site_target.kai:4
  - Defence: Exact repeat of lines 4-6.
- **Claim** (X-dups-compiler-1-9, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/call_site_target.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): call_site_target.kai lines 7-9 repeat lines 4-6 exactly.

## `stage2/compiler/cell_promote.kai`

### 36-38  net 3, risk low, duplicate-logic
- **Claim** (P24-1, X1-duplicate, 36-38): ast_build, ast_decl and ast_ids imported twice
  - Evidence: Same imports at lines 33-35.
  - Copy that stays: stage2/compiler/cell_promote.kai:33
  - Defence: Exact repeat of lines 33-35.
- **Claim** (X-dups-compiler-1-10, G1-dead, 36-38): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/cell_promote.kai:33
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): cell_promote.kai lines 36-38 repeat lines 33-35 exactly.

### 131-139  net 8, risk low, duplicate-logic
- **Claim** (X-dups-compiler-2-23, X1-duplicate, 131-139): cp_stmt is prc_map_stmt_exprs(s, cp_expr) written out.
  - Evidence: Arm-for-arm identical to ast_map.kai's prc_map_stmt_exprs.
  - Copy that stays: stage2/compiler/ast_map.kai:119
  - Defence: Arm for arm equal to prc_map_stmt_exprs with cp_expr (cp_opt is map(o, cp_expr)). Three call sites in this file, one new import, no cycle. cp_opt is still used elsewhere and stays.
- **Second judge** (remove, net 8, risk low): cp_stmt matches pub prc_map_stmt_exprs(s, cp_expr) arm for arm, including the optional assert message. ast_map imports only ast and ast_build, so there is no cycle. The count charges the one new import, shared with K229.

### 252-259  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-50, X1-duplicate, 252-259): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 6, risk low): cp_rw copies every Expr field and replaces only kind, which is anf_ops.with_kind. anf_ops does not reach cell_promote. The count charges the new import.

### 353-361  net 8, risk low, duplicate-logic
- **Claim** (X-dups-compiler-2-24, X1-duplicate, 353-361): cp_rw_stmt is prc_map_stmt_exprs(s, x => cp_rw(slot, x)) written out.
  - Evidence: cp_rw_opt maps cp_rw over an Option, matching what prc_map_stmt_exprs does for SAssert.
  - Copy that stays: stage2/compiler/ast_map.kai:119
  - Defence: Arm for arm equal to prc_map_stmt_exprs with x => cp_rw(slot, x). Call sites at lines 115, 202 and 344 are all local.
- **Second judge** (remove, net 9, risk low): cp_rw_stmt matches prc_map_stmt_exprs(s, x => cp_rw(slot, x)), with the same arms and the same option mapping. The ast_map import is counted under K227.

## `stage2/compiler/cell_scan.kai`

### 11-12  net 2, risk low, duplicate-logic
- **Claim** (P24-3, X1-duplicate, 11-12): ast_build and ast_ids imported twice
  - Evidence: Same imports at lines 9-10.
  - Copy that stays: stage2/compiler/cell_scan.kai:9
  - Defence: Exact repeat of lines 9-10.
- **Second judge** (remove, net 2, risk low): cell_scan.kai lines 11-12 repeat the ast_build and ast_ids imports of lines 9-10.

## `stage2/compiler/char_range.kai`

### 18-19  net 2, risk low, duplicate-logic
- **Claim** (P24-5, X1-duplicate, 18-19): ast_build and ast_ids imported twice
  - Evidence: Same imports at lines 16-17.
  - Copy that stays: stage2/compiler/char_range.kai:16
  - Defence: Exact repeat of lines 16-17.
- **Second judge** (remove, net 2, risk low): char_range.kai lines 18-19 repeat lines 16-17.

## `stage2/compiler/closure_spec.kai`

### 180-185  net 5, risk low, duplicate-logic
- **Claim** (P25-7, X1-duplicate, 180-185): syms_have re-implements symbol-list membership that exists as sym_list_has.
  - Evidence: grep finds sym_list_has(xs: [SymId], s: SymId) at infer_arms_vec.kai:538, plus a private sym_in at infer_head_dispatch.kai:444.
  - Copy that stays: stage2/compiler/infer_arms_vec.kai:538
  - Defence: sym_list_has (infer_arms_vec.kai:538) uses sym_same, which is sym_raw equality, so behaviour is identical. I computed the transitive imports of infer_arms_vec and it does not reach closure_spec, closure_spec_emit or monomorph_pass, so there is no cycle. Net allows for the added import.
- **Claim** (X-identical-kai-74, X1-duplicate, 180-184): syms_have duplicates sym_list_has
  - Evidence: sym_same is sym_raw equality (ast_ids:376). Host the survivor in ast_ids.
  - Copy that stays: stage2/compiler/infer_arms_vec.kai:538
  - Defence: sym_same is defined as sym_raw equality, so behaviour matches.
- **Second judge** (remove, net 5, risk low): syms_have equals sym_list_has, since sym_same is sym_raw equality. The survivor is pub(pkg) and infer_arms_vec does not reach closure_spec. The count charges the new import.

### 186-202  net 10, risk low, duplicate-logic
- **Claim** (P25-8, X1-duplicate, 186-202): filter_hofns and collect_hofns are hand-written filters.
  - Evidence: Both keep elements matching a predicate (decl_is_hofn, and decl_is_hofn and not pid_is_disp); `filter` is already used in this file at lines 129 and 260.
  - Defence: Both are order-preserving filters and core filter is already used in this file. No references outside closure_spec.kai. The range includes a section header that stays.
- **Second judge** (remove, net 11, risk low): Both functions are order-preserving filters and core filter does the same. filter_hofns can be inlined; collect_hofns can stay as a one-line wrapper because it has two callers.

### 419-426  net 7, risk low, duplicate-logic
- **Claim** (P25-5, X1-duplicate, 419-426): rewrite_expr rebuilds an Expr field by field, which is exactly `remap(e, k)`.
  - Evidence: remap (closure_spec_emit.kai:77-78) copies line, col, ty, mode and site and is already imported and used by this pass.
  - Defence: remap (closure_spec_emit.kai:77-78) copies exactly kind, line, col, ty, mode and site. It is pub(pkg) and already imported. The replacement line may wrap under the formatter.
- **Claim** (X-dups-compiler-1-51, X1-duplicate, 419-426): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 7, risk low): The field-by-field copy equals remap(e, map_expr_kind(...)). remap is already imported from closure_spec_emit.

### 467-474  net 6, risk low, duplicate-logic
- **Claim** (P25-6, X1-duplicate, 467-474): retarget_call hand-builds the same field-by-field Expr copy instead of calling remap.
  - Evidence: Same five copied fields as remap (closure_spec_emit.kai:77-78).
  - Defence: Same five copied fields as remap. The replacement is equivalent and remap is already imported.
- **Claim** (X-dups-compiler-1-52, X1-duplicate, 467-474): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 6, risk low): The record replaces only kind, so remap(e, ECall(...)) is identical, as closure_spec_emit.kai:393 already does.

### 527-589  net 20, risk low, duplicate-logic
- **Claim** (P25-9, X1-duplicate, 527-589): kids_have_arity0_proto_op, kids_applied, kids_passed and args_read_local are four hand-written `any` loops.
  - Evidence: Each is `[] -> false; [k, ...rest] -> pred(k) or recurse(rest)`; the sibling module already uses `any` (closure_spec_emit.kai:51).
  - Defence: The four helpers are plain short-circuit `any` loops, and core any short-circuits the same way (list.kai:47). All are private. The range also holds functions and comments that stay, so only the helpers count.
- **Second judge** (remove, net 21, risk low): The four helpers are short-circuiting existential loops, the same as core any with a lambda. Callers are only in closure_spec.kai.

## `stage2/compiler/closure_spec_emit.kai`

### 80-161  net 74, risk medium, duplicate-logic
- **Claim** (P25-10, X1-duplicate, 80-161): cspec_kids and its helpers (cs_opt_list, cs_arm_exprs, cs_field_exprs, cs_elem_exprs, cs_stmt_exprs, one_stmt_exprs, clause_exprs, ret_exprs) re-implement xp_children. The copy has drifted: it lacks ERegionBlk (see the bug).
  - Evidence: Compared arm by arm with xp_positions_kind (expr_positions.kai:70-117): same children in the same order except ERegionBlk. xp_children is pure and this module already imports expr_positions.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: A real duplicate of xp_children, and the helpers have no other callers (grep over stage2). The claim that the order matches is false for EHandle: cspec_kids yields body then init, xp_positions yields init then body. So spec request and emission order can change for handlers with an init, as can which read type count_reads_kids takes. Switching also adds ERegionBlk and fixes B1. Not behaviour-neutral. closure_spec.kai would need the expr_positions import.
- **Claim** (X-identical-kai-49, X1-duplicate, 110-114): cs_opt_list is opt_exprs
  - Evidence: Also lint.opt_list and resume_scan.opt_list. No cycle; ast is the better host.
  - Copy that stays: stage2/compiler/anf_ops.kai:99
  - Defence: Identical to opt_exprs; no cycle (ast is a better host).
- **Second judge** (keep, net 0, risk high): Not equivalent to xp_children. cspec_kids skips ERegionBlk, and it orders EHandle as body then init while xp_positions puts init first. This affects request collection, capture checks and emission order. The ERegionBlk gap is a possible bug to fix separately. The opt_exprs survivor named for cs_opt_list is private.
- **Second judge** (remove, net 80, risk medium): cspec_kids lacks ERegionBlk, while the rewrite's map_expr_kind enters it, so this is a real bug. With installed kai 0.210.2, an env-free lambda passed to a HOF inside region{} fails with 'unbound register'. The same code without region, or with a capturing lambda, works. Replace the callers with xp_children, which is a behaviour change: add that fixture. xp_children also yields handler init before body, which changes only the spec emission order. closure_spec.kai needs the expr_positions import. Delete tools/baselines/walker-catchall/closure_spec_emit.kai__cspec_kids.
- **Second judge** (remove, net 74, risk medium): cspec_kids and its 8 helpers match xp_children except two points. (1) It has no ERegionBlk arm. To preserve behaviour, write `ERegionBlk(_) -> []` plus `_ -> xp_children(e)`, counted here; dropping that arm is a separate bug fix (about 6 more lines) that changes which specs are found inside region blocks. (2) A handler's state init now comes before the body. The boolean walks and read count ignore order, and dedup_reqs is keyed by SymId, so only the emission order of specs can change. opt_exprs in anf_ops is covered by the same change. Delete tools/baselines/walker-catchall/closure_spec_emit.kai__cspec_kids in the same commit, or the audit fails.

### 185-190  net 5, risk low, duplicate-logic
- **Claim** (P25-15, X1-duplicate, 185-190): cs_has re-implements LocalId list membership that exists as lid_in.
  - Evidence: grep finds pub(pkg) fn lid_in(ls: [LocalId], l: LocalId) : Bool.
  - Copy that stays: stage2/compiler/infer_head_dispatch.kai:701
  - Defence: lid_in (infer_head_dispatch.kai:701) uses local_eq like cs_has. The transitive imports of infer_head_dispatch do not reach closure_spec, closure_spec_emit or monomorph_pass, so there is no cycle. cs_has is used in both closure_spec files; net allows for the added imports.
- **Claim** (X-identical-kai-78, X1-duplicate, 185-190): cs_has is unw_has
  - Evidence: Both pub(pkg) LocalId membership with identical doc; host in the LocalId module.
  - Copy that stays: stage2/compiler/unwind_clauses.kai:695
  - Defence: Identical to unw_has. closure_spec also calls cs_has, so rename those sites.
- **Second judge** (remove, net 5, risk low): cs_has, lid_in and unw_has are the same LocalId membership test. unw_has and lid_in are pub(pkg), and neither module reaches closure_spec_emit. The count charges the import in closure_spec.

### 192-202  net 6, risk low, duplicate-logic
- **Claim** (P25-14, X1-duplicate, 192-202): drop_param_at and drop_at are the same function over [Param] and [Expr]; one generic drop_at[a] suffices.
  - Evidence: Bodies are identical apart from element type and name.
  - Defence: drop_param_at and drop_at have identical bodies over different element types. Both are pub(pkg), used only by the two closure_spec files (grep over stage2), so a generic drop_at[a] works.
- **Second judge** (remove, net 6, risk low): drop_param_at and drop_at have identical bodies over two element types. One generic drop_at[a] covers both, including out-of-range and negative indexes.

### 435-443  net 6, risk low, duplicate-logic
- **Claim** (P25-17, X1-duplicate, 435-443): beta_descend spells out `remap(e, map_expr_kind(e.kind, ...))` field by field.
  - Evidence: remap at line 77 copies the same fields; retarget_self (line 398) and subst_params (line 618) already use that form.
  - Defence: Field-for-field equal to remap(e, map_expr_kind(...)), a form this file already uses in retarget_self and subst_params.
- **Claim** (X-dups-compiler-1-53, X1-duplicate, 436-443): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; spread is equivalent. Codegen path.
- **Second judge** (remove, net 7, risk low): beta_descend equals remap(e, map_expr_kind(...)), and remap is defined in the same file.

## `stage2/compiler/const_pattern.kai`

### 88-96  net 5, risk low, duplicate-logic
- **Claim** (P25-23, X1-duplicate, 88-96): cpat_unshadowed is a hand-written filter with an accumulator.
  - Evidence: It keeps each CD whose name is not in `binders`; order does not matter to the membership tests that consume it.
  - Defence: A hand-written filter that reverses order. The reversal is harmless because the consumers cpat_has_bare and cpat_has_homed only test membership. Net allows for the lambda at the call site.
- **Second judge** (remove, net 6, risk low): This is a filter. The original returns the list reversed, but cs is used only for membership (cpat_has_bare, cpat_has_homed) and an emptiness test, so order does not matter.

### 391-396  net 6, risk low, duplicate-logic
- **Claim** (P25-21, X1-duplicate, 391-396): range_pairs is a pass-through to zip_index(ds, 0), and zip_index is a copy of the one in infer_row_scc (core also has enumerate).
  - Evidence: infer_row_scc.kai:53-56 has the identical body; stdlib/core/list.kai:766 provides enumerate; range_pairs has one caller (line 370).
  - Copy that stays: stage2/compiler/infer_row_scc.kai:53
  - Defence: Use core enumerate, not infer_row_scc.zip_index, which is private. enumerate returns Pair, the caller already reads .fst and .snd, and the compiler already uses enumerate (default_wrappers.kai:144), so bootstrap is not a concern.
- **Second judge** (remove, net 7, risk low): range_pairs is a pass-through, and core enumerate yields fst/snd pairs, which is all the single caller reads. Use enumerate, since the zip_index in infer_row_scc is private.

### 464-467  net 4, risk low, duplicate-logic
- **Claim** (P25-22, X1-duplicate, 464-467): nth_decl re-implements the core list `nth`.
  - Evidence: core list exports nth(xs: [a], i: Int) : Option[a], already used elsewhere in the compiler (e.g. tail_report.kai:30).
  - Copy that stays: stdlib/core/list.kai:15
  - Defence: Same behaviour as core nth (list.kai:15), including None out of range. nth is already used by compiler modules. Two local callers.
- **Second judge** (remove, net 5, risk low): nth_decl is identical to core nth, including negative and out-of-range indexes. It has two call sites.

### 565-574  net 10, risk low, duplicate-logic
- **Claim** (P25-19, X1-duplicate, 565-574): drp_guard is identical to cpat_and_all with the parameters swapped.
  - Evidence: Both foldr the checks onto the user guard with EBinop(BoAnd, c, acc) at c's position (lines 100-109 and 566-574).
  - Copy that stays: stage2/compiler/const_pattern.kai:100
  - Defence: Identical foldr to cpat_and_all (same operator, operand order and position). Single caller. The survivor takes the arguments in the opposite order, so swap them at the call.
- **Second judge** (remove, net 10, risk low): drp_guard is cpat_and_all with its parameters swapped, in the same file. The single call site becomes cpat_and_all(guard1, list_reverse(checks)).

## `stage2/compiler/cont_crossing.kai`

### 327-333  net 7, risk low, duplicate-logic
- **Claim** (P25-25, X1-duplicate, 327-333): first_some re-implements core `find_map`.
  - Evidence: find_map[a, b, e](xs, f) returns the first Some of f over xs; first_some does the same for XPos and Crossing and has one caller (line 264).
  - Copy that stays: stdlib/core/list.kai:845
  - Defence: Same short-circuit first-Some as core find_map (list.kai:845), already used in default_sites and desugar_cell_access. One private caller.
- **Second judge** (remove, net 8, risk low): first_some is identical to core find_map, which the compiler already uses. It has one external call site.

## `stage2/compiler/core_builtins.kai`

### 621-628  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-54, X1-duplicate, 621-628): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 8, risk low): cst_expr only replaces kind. It becomes a one-line `Expr { ...e, kind: cst_kind(tab, e.kind) }`, the same form refine_types.with_kind uses, or anf_ops.with_kind (pub, no cycle). The result is identical.

### 664-674  net 3, risk low, duplicate-logic
- **Claim** (P28-5, X1-duplicate, 664-674): core_table_names repeats the borrow-variant expansion of core_names_of (lines 526-539). The two differ only in the builtin_bound filter.
  - Evidence: Both do flat_map over BF rows with `match core_borrow_variant(name) { Some(v) -> [name, v]; None -> [name] }`. A shared per-name expander serves both.
  - Copy that stays: stage2/compiler/core_builtins.kai:526
  - Defence: Compared with core_names_of: the borrow-variant expansion is the same and only the builtin_bound filter differs. Both are private in one module. The net saving is about 4 after adding a shared helper.
- **Second judge** (remove, net 3, risk low): The inner match on core_borrow_variant is identical in core_table_names and core_names_of. A small with-borrow-variant helper shares it with no flag, and the builtin_bound filter stays in core_names_of. The saving is small once the helper is counted.

### 685-713  net 22, risk low, duplicate-logic
- **Claim** (P28-6, X1-duplicate, 685-713): The private UnitCoercion type, its name table and its lookup restate CbStripUnit, CbAttachUnit and CbDetachUnit, already covered by builtin_name, builtin_of and builtin_is_unit_coercion.
  - Evidence: unit_coercion_name returns the same three strings as builtin_name (lines 108-110). sym_is_unit_coercion can be builtin_of(s) followed by builtin_is_unit_coercion. core_coercion_entries (line 657) can map the three Cb constructors. UcStrip, UcAttach, UcDetach and UnitCoercion appear nowhere outside this file.
  - Copy that stays: stage2/compiler/core_builtins.kai:414
  - Defence: Uc* appears nowhere else in the tree. builtin_name yields the same three strings. builtin_of uses literal ids, and the symtab_test gate stt_builtins_are_derived ties them to builtin_sym(builtin_name(b)) and round-trips them through builtin_of. sym_is_unit_coercion must stay as a short wrapper, because fwd_inline.kai calls it.
- **Second judge** (remove, net 23, risk low): builtin_name gives the same three strings. builtin_of is keyed by the same raw ids (symtab_test asserts builtin_sym(name) equals builtin_id), so sym_is_unit_coercion is builtin_of plus builtin_is_unit_coercion. The NEnt list can map the three Cb constructors and must stay ahead of the table rows to keep NmHelper.

## `stage2/compiler/core_cut.kai`

### 177-178  net 2, risk low, duplicate-logic
- **Claim** (P28-9, D1-impossible, 177-178): dm_ref tests dm_has(st.live, s) and returns st, then calls dm_ask, whose first branch is the same test.
  - Evidence: dm_ask (lines 183-191) begins with `if dm_has(st.live, s) { st }`.
  - Defence: dm_ask starts with the same dm_has(st.live, s) -> st test, so the branch in dm_ref changes nothing.
- **Second judge** (remove, net 2, risk low): dm_ask starts with the same dm_has(st.live, s) test returning st, so the middle branch of dm_ref can fold into the else with identical behaviour.

### 690-694  net 5, risk low, duplicate-logic
- **Claim** (P28-13, X1-duplicate, 690-694): pc_live has the same body as dm_has.
  - Evidence: Both are `match idx_chain_sym(ix, s) { [] -> false; _ -> true }`.
  - Copy that stays: stage2/compiler/core_cut.kai:135
  - Defence: Its body matches dm_has, which is generic over the index value and lives in the same module. All pc_live uses are in core_cut.kai.
- **Second judge** (remove, net 6, risk low): pc_live has the same body as dm_has in the same file, and dm_has is generic over NameIndex[a]. Only call-site renames are needed.

### 755-759  net 5, risk low, duplicate-logic
- **Claim** (P28-14, X1-duplicate, 755-759): tc_sym is identical to dm_sym_of.
  - Evidence: Both map DFn to fnid_sym(fid) and everything else to sym_none().
  - Copy that stays: stage2/compiler/core_cut.kai:130
  - Defence: Arms are identical to dm_sym_of in the same module. The other tc_sym in typed_cut.kai is a different private function returning a String.
- **Claim** (X-identical-kai-29, X1-duplicate, 755-758): tc_sym is dm_sym_of
  - Evidence: Same file. closure_spec_emit.cs_decl_sym (:266) is a further copy.
  - Copy that stays: stage2/compiler/core_cut.kai:130
  - Defence: Same file, identical to dm_sym_of.
- **Second judge** (remove, net 6, risk low): tc_sym(Decl) is identical to dm_sym_of in the same file. The tc_sym in typed_cut.kai is an unrelated private function.

### 787-791  net 5, risk low, duplicate-logic
- **Claim** (P28-15, X1-duplicate, 787-791): tc_is_fn_decl is identical to dm_is_fn.
  - Evidence: Both are a DFn-only match returning true, false otherwise.
  - Copy that stays: stage2/compiler/core_cut.kai:475
  - Defence: Identical to dm_is_fn in the same module. The only caller is tc_declares.
- **Claim** (X-identical-kai-36, X1-duplicate, 787-790): tc_is_fn_decl is dm_is_fn
  - Evidence: Same file.
  - Copy that stays: stage2/compiler/core_cut.kai:475
  - Defence: Same file, identical to dm_is_fn.
- **Second judge** (remove, net 6, risk low): tc_is_fn_decl is identical to dm_is_fn in the same file, and its only user is tc_declares.

### 792-801  net 10, risk low, duplicate-logic
- **Claim** (P28-16, X1-duplicate, 792-801): tc_in duplicates dm_has, and tc_has duplicates list_has_sym, both already in this file.
  - Evidence: tc_in is the idx_chain_sym non-empty test of dm_has (line 135). tc_has is a hand-written any(sym_same), which is list_has_sym (line 328).
  - Copy that stays: stage2/compiler/core_cut.kai:328
  - Defence: tc_in is dm_has, and tc_has is list_has_sym with the same sym_same test and short-circuit. Both survivors are in core_cut.kai, and all callers are too.
- **Claim** (X-identical-kai-76, X1-duplicate, 797-800): tc_has duplicates sym_list_has
  - Evidence: Same membership test; core_cut also has list_has_sym at :328.
  - Copy that stays: stage2/compiler/infer_arms_vec.kai:538
  - Defence: Same membership test.
- **Second judge** (remove, net 10, risk low): tc_in equals dm_has. tc_has equals list_has_sym in the same file (same sym_same test, same short circuit). Use the local survivor, not the one in infer_arms_vec.

## `stage2/compiler/core_front.kai`

### 178-185  net 8, risk low, duplicate-logic
- **Claim** (P28-19, X1-duplicate, 178-185): The local `index` lambda in core_front_check is a copy of front_index.
  - Evidence: Both fold `DFn(..., Some(_)) -> idx_prepend_sym(acc, fnid_sym(fid), o)` from idx_empty(). front_index is in the same module.
  - Copy that stays: stage2/compiler/core_front.kai:301
  - Defence: The lambda's fold is identical to front_index, which is in the same module.
- **Second judge** (remove, net 8, risk low): The local index lambda has the same foldl and match as front_index in the same file.

### 325-330  net 5, risk low, duplicate-logic
- **Claim** (P28-21, X1-duplicate, 325-330): pc_bare_impl is a copy of core_cut's pc_bare.
  - Evidence: Both strip exactly DDoc and DAttr recursively. core_cut would need to export pc_bare. decl_bodies.decl_unwrap strips more wrappers, so it is not a drop-in replacement.
  - Copy that stays: stage2/compiler/core_cut.kai:685
  - Defence: Identical to pc_bare. The transitive imports of core_cut do not reach core_front, so there is no cycle. The net counts one new import and one #[doc] on pc_bare.
- **Claim** (X-identical-kai-34, X1-duplicate, 325-329): pc_bare_impl is pc_bare
  - Evidence: core_front does not reach core_cut; move the helper to ast_decl next to decl_transparent_inner.
  - Copy that stays: stage2/compiler/core_cut.kai:684
  - Defence: Identical to pc_bare; move it to ast_decl. Do not substitute decl_transparent_inner, which strips more wrappers.
- **Second judge** (remove, net 5, risk low): pc_bare_impl equals core_cut.pc_bare (DDoc and DAttr only, so decl_unwrap is not a substitute). pc_bare needs pub(pkg) with #[doc], and core_front needs the import. No cycle.

## `stage2/compiler/core_impl_hold.kai`

### 77-86  net 8, risk low, duplicate-logic
- **Claim** (P28-22, X1-duplicate, 77-86): ih_sym and ih_bare copy core_cut's dm_sym_of and pc_bare. The module already imports compiler.core_cut.
  - Evidence: ih_sym matches dm_sym_of (core_cut.kai:130-133) arm for arm, and ih_bare matches pc_bare (685-689). Both originals need pub(pkg).
  - Copy that stays: stage2/compiler/core_cut.kai:685
  - Defence: Arms are identical to dm_sym_of and pc_bare, and core_impl_hold already imports core_cut. Both originals need pub(pkg) and a #[doc]. The pc_bare doc is shared with P28-21.
- **Claim** (X-identical-kai-30, X1-duplicate, 77-80): ih_sym is dm_sym_of
  - Evidence: core_impl_hold already imports core_cut; ast_decl is the better home for the survivor.
  - Copy that stays: stage2/compiler/core_cut.kai:130
  - Defence: Identical; core_cut imported directly.
- **Claim** (X-identical-kai-35, X1-duplicate, 82-86): ih_bare is pc_bare
  - Evidence: core_impl_hold already imports core_cut.
  - Copy that stays: stage2/compiler/core_cut.kai:684
  - Defence: Identical to pc_bare; direct import exists.
- **Second judge** (remove, net 9, risk low): ih_sym equals dm_sym_of and ih_bare equals pc_bare. core_impl_hold already imports core_cut; the two survivors need pub(pkg) with #[doc].

## `stage2/compiler/core_reach.kai`

### 95-98  net 3, risk low, duplicate-logic
- **Claim** (P28-23, X1-duplicate, 95-98): gone_has repeats the body of gone_has_sym.
  - Evidence: gone_has is `match idx_chain_sym(g.ix, precut_sym(d))` with the same arms, so it equals gone_has_sym(g, precut_sym(d)).
  - Copy that stays: stage2/compiler/core_reach.kai:101
  - Defence: The arms match gone_has_sym on precut_sym(d). gone_has stays as a one-line call, because driver_load.kai uses it.
- **Second judge** (remove, net 3, risk low): gone_has can keep its name and become `gone_has_sym(g, precut_sym(d))`. The behavior is identical.

## `stage2/compiler/cover.kai`

### 214-218  net 4, risk low, duplicate-logic
- **Claim** (P31-7, X1-duplicate, 214-218): Private `list_has_int` is one of six copies of the same Int membership test.
  - Evidence: Copies are at cover.kai:214, derive_reach.kai:149, site_ids.kai:111, unwind_clauses.kai:492, infer_apply.kai:611 (pub) and kir_lin_model.kai:311 (pub(pkg), a one-line `any`). A shared copy would sit naturally in util.kai beside `list_has`, which has no Int version today. Import cycles with the two exported copies were not checked.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:311
  - Defence: The body behaves like the other copies. Do not use the proposed survivor: importing kir_lin_model would pull a KIR module into cover.kai. Replace the call at line 212 with any(acc, y => y == l), which needs no import (kir_lin_model already uses any this way).
- **Claim** (X-identical-kai-90, X1-duplicate, 214-217): list_has_int re-implemented
  - Evidence: Int membership; kir_lin_model.list_has_int is the pub(pkg) any() form. Host it in util.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:311
  - Defence: Same membership result; util is a leaf. infer_apply also exports a pub list_has_int, so consolidate the exports to avoid a name clash.
- **Second judge** (remove, net 5, risk low): This is plain Int membership. stdlib list.contains does it with the same order and short circuit and needs no import, which is better than importing the KIR module kir_lin_model into cover.

## `stage2/compiler/default_sites.kai`

### 69-72  net 3, risk low, duplicate-logic
- **Claim** (P31-10, X1-duplicate, 69-72): `clause_head` exists only to be wrapped in `clause_head_word(...)` at four sites, which is exactly `clause_op` in default_wrappers.kai.
  - Evidence: default_wrappers.kai:195-197 defines `clause_op(c) = clause_head_word(h)`. default_sites.kai spells `clause_head_word(clause_head(c))` at lines 54, 55, 77 and 83 and already imports compiler.default_wrappers.
  - Copy that stays: stage2/compiler/default_wrappers.kai:195
  - Defence: clause_head is used only at lines 54, 55, 77 and 83, always inside clause_head_word, which equals clause_op. default_sites already imports default_wrappers. clause_op is private, so it needs pub(pkg) plus a #[doc] line, hence net 3.
- **Second judge** (remove, net 3, risk low): clause_head is used only inside clause_head_word at four sites in default_sites, which is exactly default_wrappers.clause_op. That module is already imported; clause_op needs pub(pkg) with #[doc].

## `stage2/compiler/derive_reach.kai`

### 149-153  net 4, risk low, duplicate-logic
- **Claim** (P31-8, X1-duplicate, 149-153): Second private `list_has_int` copy (see P31-7).
  - Evidence: The body is the same recursion as cover.kai:214-217; only the parameter name differs.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:311
  - Defence: Same behaviour as the other copies. Replace the call at line 95 with any(ps, y => y == i) instead of importing kir_lin_model into derive_reach.
- **Second judge** (remove, net 5, risk low): Same Int membership test as K326, with one call site at line 95. stdlib contains replaces it without importing kir_lin_model.

## `stage2/compiler/desugar_alias.kai`

### 36-42  net 6, risk low, duplicate-logic
- **Claim** (P205-15, X1-duplicate, 36-42): expand_row_labels is the same label expansion as rows.kai expand_label_aliases (lines 155-163).
  - Evidence: Both map `RL(r, [])` to `label_alias(aliases, r) ?? [the label]` and pass parameterised labels through. desugar_alias already imports compiler.rows, so rows' copy can be made pub(pkg).
  - Copy that stays: stage2/compiler/rows.kai:155
  - Defence: Same behaviour as rows.kai expand_label_aliases (flat_map and `||`, `[l]` equals `[RL(r, [])]` in that arm). desugar_alias already imports compiler.rows; exposing that copy costs about a line. The comment at lines 23-28 is also repeated verbatim at 30-35.
- **Second judge** (remove, net 7, risk low): `ls || f` is the same flat_map, and returning [l] equals [RL(r, [])] in that arm. desugar_alias already imports rows; expand_label_aliases needs pub(pkg) with #[doc].

### 499-504  net 6, risk low, duplicate-logic
- **Claim** (P34-19, X1-duplicate, 499-504): label_concat_rls re-implements list_append.
  - Evidence: The body is the textbook append over [RowLabel]. list_append is already used throughout the compiler.
  - Copy that stays: stdlib/core/list.kai:1092
  - Defence: Plain append with the same behaviour as list_append, a core function available without an import. The only callers are two sites in this file.
- **Second judge** (remove, net 7, risk low): label_concat_rls is a plain append, and list_append gives the same result with the same sharing of the second list.

### 506-511  net 5, risk low, duplicate-logic
- **Claim** (P34-20, X1-duplicate, 506-511): name_first_is_upper is one of several private 'does the name start uppercase' helpers.
  - Evidence: modules_homes.name_starts_upper (pub(pkg)) and parse_naming.starts_upper use the same char_at(name, 0) match. parse_types and parse_extern have further variants.
  - Copy that stays: stage2/compiler/modules_homes.kai:403
  - Defence: Identical body to modules_homes.name_starts_upper (pub(pkg)). The import closure of modules_homes does not reach desugar_alias, so there is no cycle. The net figure accounts for the added import line.
- **Second judge** (remove, net 6, risk low): The body is identical to modules_homes.name_starts_upper (pub(pkg)). It needs one import and there is no cycle.

### 907-914  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-55, X1-duplicate, 907-914): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 8, risk low): expand_ta_expr only replaces kind, so a record update `Expr { ...e, kind: ... }` or with_kind is equivalent. It overlaps K156 only in that the same function would be reused there.

## `stage2/compiler/desugar_cell_access.kai`

### 218-287  net 27, risk low, duplicate-logic
- **Claim** (P34-27, X1-duplicate, 218-287): spawn_args_escape_pos, arms_escaping_pos, elems_escaping_pos and fields_escaping_pos are hand-written find_map loops. The ElPlain and ElSpread arms are also identical.
  - Evidence: Each returns the first Some over a list. The same file already uses find_map for this at lines 384 and 387.
  - Copy that stays: stdlib/core/list.kai:845
  - Defence: The four list loops are short-circuiting first-Some traversals, the same as find_map, already used in this file. The walker-catchall baseline names escaping_closure_pos, not these. spawn_arg_escape_pos, first_pos and escaping_closure_opt inside the range must stay.
- **Second judge** (remove, net 27, risk low): All four are first-Some loops with the same order and short circuit as stdlib find_map, each with one external caller. The ElPlain and ElSpread arms stay as two short arms inside the lambda.

### 363-366  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-50, X1-duplicate, 363-366): opt_exprs defined twice
  - Evidence: Identical body; no import cycle.
  - Copy that stays: stage2/compiler/anf_ops.kai:99
  - Defence: Identical; no cycle.
- **Second judge** (remove, net 3, risk low): The two opt_exprs are identical. The anf_ops one needs pub(pkg) with #[doc], and desugar_cell_access needs the import. No cycle.

## `stage2/compiler/desugar_escape.kai`

### 99-189  net 28, risk low, duplicate-logic
- **Claim** (P34-29, X1-duplicate, 99-189): loop_args_escape, args_escape, arms_escape, elems_escape, fields_escape and clauses_escape are hand-written 'any' loops.
  - Evidence: Each is 'if pred(head) true else recurse(rest)'. any() is already used in sibling files, for example desugar_cell_access.kai:164.
  - Copy that stays: stdlib/core/list.kai:47
  - Defence: The six loops are short-circuiting 'any' traversals and any() is core. loop_args_escape keeps its lambda-unwrapping predicate. opt_escapes, block_escapes, stmt_escapes and arm_escapes inside the range must stay.
- **Second judge** (remove, net 28, risk low): All six are short-circuiting 'any' recursions over one list, the same as stdlib any. The per-element matches move into lambdas, and all uses are local to the file.

### 209-216  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-56, X1-duplicate, 209-216): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 7, risk low): specialise_with copies every Expr field and replaces only kind, so a record update or with_kind is equivalent.

## `stage2/compiler/desugar_mangle.kai`

### 325-679  net 300, risk medium, duplicate-logic
- **Claim** (P34-5, X1-duplicate, 325-679): The mangle_* walkers over params, fields, variants, effect/protocol ops, expr, arms, patterns, stmts and handler clauses repeat expand_ta_*. Only the TypeExpr function differs. One shared map over types would replace both copies.
  - Evidence: Renaming the prefixes and context arguments and diffing desugar_alias.kai:813-1117 against desugar_mangle.kai:325-679 leaves only signature differences, plus mangle_typebody. The decl-level walkers also diverge: mangle_one_decl skips DDoc/DAttr and rewrites DEffect's last field to None, while expand_ta_decl keeps it.
  - Copy that stays: stage2/compiler/desugar_alias.kai:813
  - Defence: The duplication is real: after renaming, only the unsubstituted multi-line signatures and mangle_typebody differ, and fuel passes through unchanged, so a closure over the TypeExpr function would work. No callable survivor exists today: the expand_ta_* walkers are private and hard-wired to expand_ta_te, so one copy must first be parameterised (in a shared module, or imported one way) before the other goes. mangle_typebody must stay. The net figure is an estimate.
- **Claim** (X-dups-compiler-1-57, X1-duplicate, 446-453): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 300, risk medium): The walkers from params and rls through expr, pattern, stmt and handler clauses match expand_ta_* arm for arm and differ only in the TypeExpr function, so they can take it as a closure. Keep separate mangle_typebody, mangle_te, mangle_row and the decl-level function, which differ (alias bodies, DFn rows, DEffect module, DDoc/DAttr). No cycle. The Expr field copy at 446-453 is covered by this.
- **Second judge** (remove, net 300, risk medium): A normalised token diff shows the mangle_* and expand_ta_* walkers (params, fields, variants, ops, expr, arms, patterns, stmts, clauses, rows) are identical. Only the TypeExpr function differs. One (TypeExpr) -> TypeExpr parameter serves both and is not a flag helper. mangle_te, expand_ta_te and mangle_typebody stay (alias bodies are handled differently). There is no import cycle. The with_kind copy at 446-453 is absorbed.
- **Second judge** (remove, net 480, risk medium): Compared both copies: params, fields, variants, effect and protocol ops, expr kind, arms, patterns, stmts, clauses and return are identical except for the TypeExpr function, and all are pure. A single map taking f: (TypeExpr) -> TypeExpr needs no flags and fits in ast_map.kai or a new module without a cycle. My draft is 111 lines. It removes about 342 lines in desugar_mangle and 305 in desugar_alias; net allows for closure bindings and formatting. No other claim owns the expand_ta walkers (only a 4-line record-copy overlap). mangle_typebody stays because alias handling differs, and mangle_te and expand_ta_te stay.

## `stage2/compiler/desugar_nursery.kai`

### 881-912  net 15, risk low, duplicate-logic
- **Claim** (P37-2, X1-duplicate, 881-912): The NoLast arm and both '_' fallback arms of rewrite_nursery_call (896-903 and 905-912 are identical) re-implement rewrite_nursery_plain_call. Each can be a one-line call to it.
  - Evidence: Plain call rewrites the callee then the args. The callee here is ESym, a leaf that rewrite_nursery_caps_kind returns unchanged, and prefix followed by last is args_ in the same order, so the brand counter threads identically.
  - Copy that stays: stage2/compiler/desugar_nursery.kai:662
  - Defence: split_last_arg returns NoLast only for []. The callee is ESym, a leaf that the rewrite returns unchanged, and args_ equals prefix plus last, so the brand counter threads in the same order. All three arms reduce to rewrite_nursery_plain_call.
- **Second judge** (remove, net 15, risk low): NoLast means args_ is empty. The callee is an ESym leaf, which rewrites to itself without touching bw. Prefix-then-last threading equals rewriting args_ in order, so all three arms equal rewrite_nursery_plain_call.

## `stage2/compiler/desugar_pos_records.kai`

### 281-283  net 2, risk low, duplicate-logic
- **Claim** (P37-9, X1-duplicate, 281-283): DPRKind is the same record as DPRExpr ({expr, errs}). Its comment is also wrong: it speaks of co-threading 'the kind and an error count', while it holds an expr and an error list.
  - Evidence: Line 99 type DPRExpr = { expr: Expr, errs: [Diagnostic] }; line 283 type DPRKind has the identical fields.
  - Copy that stays: stage2/compiler/desugar_pos_records.kai:99
  - Defence: DPRKind has the same fields as DPRExpr. The note on why dpr_kind is hand-written (the shared mapper has no error channel) is worth one line on dpr_kind.
- **Second judge** (remove, net 4, risk low): DPRKind has the same fields as DPRExpr and is private to the file. Replace the name and drop the type with its stale comment.

### 672-688  net 10, risk low, duplicate-logic
- **Claim** (P37-10, X1-duplicate, 672-688): dpr_ordered_fields repeats dpr_spread_copies (611-627). They differ only in the value chosen for an overridden field (the override itself versus the name of its temporary). Both also build the same column-offset projection expression.
  - Evidence: Same FD walk, find_override and EField(Expr{...src, col: col + 100000 + i}) fallback at lines 623 and 684. A single walker taking a function for the override case would serve both.
  - Copy that stays: stage2/compiler/desugar_pos_records.kai:611
  - Defence: The two walkers differ only in the value for an overridden field, and each has one outside caller (lines 581 and 640). A callback parameter merges them. Both use the same col+100000+i projection, which Perceus last-use ordering depends on, so sharing it is safe if preserved.
- **Second judge** (remove, net 10, risk low): The walks are identical, including the column-offset projection. A single callback (override, index -> Expr) covers the only difference; no flags are needed.

## `stage2/compiler/desugar_record_lit.kai`

### 338-344  net 7, risk low, duplicate-logic
- **Claim** (P37-11, X1-duplicate, 338-344): str_in_list re-implements util.list_has with the arguments swapped.
  - Evidence: util.kai:112 pub fn list_has(names, target) has the same body. compiler.util is already imported at line 3. str_in_list is used only by check_spread_dup_overrides.
  - Copy that stays: stage2/compiler/util.kai:112
  - Defence: Same body as util.list_has with swapped arguments. compiler.util is already imported and the only caller is line 277.
- **Second judge** (remove, net 8, risk low): Same recursion as util.list_has with arguments swapped. compiler.util is already imported and there is one caller.

## `stage2/compiler/desugar_refine_pred.kai`

### 273-386  net 108, risk low, duplicate-logic
- **Claim** (P37-1, X1-duplicate, 273-386): dsg_map_expr_kind and its seven dsg_map_* helpers are a second copy of prc_map_expr_kind and prc_map_* in compiler/ast_map.kai, which is effect-polymorphic and so covers the pure case. Callers (cell_promote, const_pattern, desugar_escape, desugar_var, fwd_inline, refine_coerce and this file) can use prc_map_expr_kind.
  - Evidence: ast_map.kai lines 45-93 and its helpers match arm for arm. The only difference is ESurface: surface_map(sf,f) here versus surface_rebuild(sf, map(surface_children(sf), f)) there. ast_map imports only ast and ast_build, so there is no import cycle. ast_map's header says it exists so that passes do not restate these arms.
  - Copy that stays: stage2/compiler/ast_map.kai:45
  - Defence: Compared every arm and helper with ast_map.kai. The only difference is ESurface: surface_rebuild over surface_children visits the same children in the same order as surface_map (guard then body included). ast_map imports only ast and ast_build, so there is no cycle, and prc_map_expr_kind already has pure callers. I found no bootstrap or design reason in the code or git log. Net is lower than claimed because six caller modules lack 'import compiler.ast_map'. These are compiler passes, so it needs the selfhost gate.
- **Claim** (X-dups-compiler-1-2, X1-duplicate, 273-386): dsg_map_* is a copy of the structural child mapper
  - Evidence: Arms identical to prc_map_* (same diff as above). The helpers are private; only dsg_map_expr_kind has outside callers (refine_coerce, desugar_var, const_pattern, cell_promote, desugar_escape, fwd_inline).
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Same diff result as 1-1. Only dsg_map_expr_kind has outside callers. No import cycle; tools, Makefiles and CI do not name it.
- **Claim** (X-dups-compiler-2-4, X1-duplicate, 273-386): dsg_map_* family duplicates ast_map.kai.
  - Evidence: Arms identical to prc_map_expr_kind. Outside callers of dsg_map_expr_kind (cell_promote, const_pattern, desugar_escape, desugar_var, fwd_inline, refine_coerce) only need a rename and an import.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Identical arms to ast_map. Callers are in cell_promote, const_pattern, desugar_escape, desugar_var, fwd_inline, refine_coerce and line 435 of this file. refine_coerce already imports ast_map, so six new imports. Comments in desugar_pos_records:282 and desugar_nursery:567 name the function. No cycle.
- **Claim** (X-identical-kai-7, X1-duplicate, 359-363): dsg_map_field_exprs duplicates prc_map_field_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:96
  - Defence: Identical to prc_map_field_exprs; no cycle.
- **Claim** (X-identical-kai-6, X1-duplicate, 365-370): dsg_map_elem_exprs duplicates prc_map_elem_exprs
  - Evidence: ast_map.prc_map_* is pub and effect-polymorphic; already reached transitively with no cycle. emit_shared_alias.kai:272-305 holds one more copy.
  - Copy that stays: stage2/compiler/ast_map.kai:28
  - Defence: Identical to pub effect-polymorphic prc_map_elem_exprs; ast_map already in the import closure, no cycle. One import line for this file.
- **Claim** (X-identical-kai-8, X1-duplicate, 372-376): dsg_map_clause_exprs duplicates prc_map_clause_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:22
  - Defence: Identical to prc_map_clause_exprs; no cycle.
- **Claim** (X-identical-kai-9, X1-duplicate, 382-386): dsg_map_return_exprs duplicates prc_map_return_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:113
  - Defence: Identical to prc_map_return_exprs; no cycle.
- **Second judge** (remove, net 107, risk low): prc_map_* matches arm for arm. ESurface goes through surface_children/surface_rebuild, which is equivalent to surface_map for a pure f. ast_map imports only ast and ast_build, so there is no cycle. Six caller files need the import and rename.
- **Second judge** (remove, net 108, risk low): A token diff shows dsg_map_* equals prc_map_* except for the ESurface arm. surface_map and surface_rebuild over surface_children visit the same children in the same order, and all f here are pure. ast_map imports only ast and ast_build, so there is no cycle. Rename the callers in cell_promote, const_pattern, desugar_escape, desugar_var, fwd_inline, refine_coerce and this file, add the imports, and fix the comments that name dsg_map_expr_kind.
- **Second judge** (remove, net 108, risk low): dsg_map_expr_kind and its helpers match prc_map_expr_kind arm for arm. The only difference is ESurface: surface_map versus surface_rebuild over surface_children, which give the same child order and result for pure f. All callers pass pure functions, and ast_map imports only ast and ast_build. About 114 lines go, minus up to 6 new ast_map imports; rename the call sites and update the two comments that name dsg_map_expr_kind.

## `stage2/compiler/desugar_var.kai`

### 39-46  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-59, X1-duplicate, 39-46): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 7, risk low): All six Expr fields are copied with only kind replaced. Write Expr { ...e, kind: lower_vars_kind(e.kind) }, which needs no import.

### 148-154  net 6, risk low, duplicate-logic
- **Claim** (P37-17, X1-duplicate, 148-154): init_args_safe is a hand-written all(es, init_is_safe).
  - Evidence: desugar_record_lit.kai uses the stdlib all() for the same shape. The single caller is line 142.
  - Defence: Core list all() short-circuits the same way and is already used unqualified in desugar_record_lit.kai. The only caller is line 142.
- **Second judge** (remove, net 6, risk low): Core list.all has the same short-circuit order and returns true on empty. There is one call site.

## `stage2/compiler/diag_file.kai`

### 89-95  net 5, risk low, duplicate-logic
- **Claim** (X-identical-kai-52, X1-duplicate, 89-95): diag_impl_first_home is impl_first_fn_home
  - Evidence: Neither imports the other; host in ast_decl.
  - Copy that stays: stage2/compiler/modules_homes.kai:158
  - Defence: Identical; host in ast_decl or import modules_homes, no cycle.
- **Second judge** (remove, net 5, risk low): The bodies are identical. Do not make diag_file (a light leaf) import modules_homes. Instead make the diag_file copy pub with a doc attribute and have modules_homes use it; no cycle results.

## `stage2/compiler/diag_type_text.kai`

### 75-89  net 8, risk low, duplicate-logic
- **Claim** (P40-14, X1-duplicate, 75-89): dump_env_entry and dump_env_loop hand-write an each over the reversed entries.
  - Evidence: The loop at 81-89 only calls dump_env_entry per element, and only dump_env (79) uses it.
  - Defence: dump_env_loop is a plain each over the reversed list, used only by dump_env. dump_env itself is called from driver_dump.kai:248 and stays.
- **Second judge** (remove, net 9, risk low): each over list_reverse(env.entries) performs the same prints in the same order. Both helpers are private with no other users.

### 184-303  net 18, risk low, duplicate-logic
- **Claim** (P40-13, X1-duplicate, 184-303): The four bang_* error builders repeat the same sequence: mk_diag, push, note, help, bump, EBang stub, mk_inferred. They differ only in message, note and help strings.
  - Evidence: Compare 243-271 with 273-301: identical structure and identical tail. 209-241 is the same with conditional text.
  - Defence: The four builders share mk_diag, push, note, help, bump, EBang stub, mk_inferred. The claimed range was wrong (they span 184-303). The saving is modest because the helper needs about eight parameters; the four entry points stay.
- **Second judge** (remove, net 18, risk low): All four share the diag, push, note, help, bump, stub and mk_inferred tail. A flagless helper taking msg, note, help and stub type (TyAny in one case) preserves behaviour.

### 586-599  net 10, risk low, duplicate-logic
- **Claim** (P40-8, W1-passthrough, 586-599): typed_prog_with_decls copies all ten fields by hand instead of using record spread.
  - Evidence: The same file uses spread at 827 (TyEnv { ...sh.seed.env }) and 836-842. TypedProgram { ...tp, decls: ds } gives the same result and does not need updating when a field is added.
  - Defence: Record spread is already used in this file (env_of_parts, tc_shared_extend), so the body can be TypedProgram { ...tp, decls: ds }. Keep the function and its doc; monomorph_pass calls it.
- **Second judge** (remove, net 11, risk low): The body copies every TypedProgram field and replaces decls. `TypedProgram { ...tp, decls: ds }` is equivalent, spread is already used widely in stage2, and the copy type-checks. Keep the pub function itself, which has three callers.

### 601-618  net 10, risk low, duplicate-logic
- **Claim** (P40-2, X1-duplicate, 601-618): prepend_reverse_row_holes and prepend_reverse_op_res are one reverse-prepend copied per element type. One generic prepend_reverse[a] replaces them and the copies in P40-3 to P40-5.
  - Evidence: The bodies at 606-609 and 614-617 are identical apart from names and types. The same body is at 636-639, 644-647, 655-658, 935-938 and 946-949.
  - Copy that stays: stage2/compiler/diag_type_text.kai:601 (rewritten as generic)
  - Defence: The two bodies differ only in element type. Generic functions are already used in the compiler (infer_apply.kai:436 prefix_rev[a]). Callers are infer_decl_check, infer_program and typed_cut. No string-built references found.
- **Second judge** (remove, net 10, risk low): Both are the same reverse-prepend. One generic pub prepend_reverse[a] with a doc attribute replaces them; callers in infer_decl_check, typed_cut and infer_program are renamed.

### 632-659  net 28, risk low, duplicate-logic
- **Claim** (P40-3, X1-duplicate, 632-659): llvm_prepend_reverse, prepend_reverse_holes and prepend_reverse_diags are the same function again, each with its own comment. The llvm_ prefix is also misleading.
  - Evidence: Identical match and recursion bodies. Callers are infer_decl_check.kai:1704-1708, typed_cut.kai:322-328 and infer_program.kai:920-929, which can all call the generic.
  - Copy that stays: stage2/compiler/diag_type_text.kai:601
  - Defence: Same recursion three times; all callers can import the generic from this module. The range starts at 632 (stamp_op_res_fn sits above). The llvm_ name has no dependency on any emitted symbol.
- **Second judge** (remove, net 28, risk low): Three more identical bodies differing only in element type, served by the generic from K401.

### 935-938  net 4, risk low, duplicate-logic
- **Claim** (P40-5, X1-duplicate, 935-938): fmd_rev_prepend is identical to prepend_reverse_decls.
  - Evidence: Same signature shape ([Decl], [Decl]) and same recursion as 945-949.
  - Copy that stays: stage2/compiler/diag_type_text.kai:601
  - Defence: Private copy of prepend_reverse_decls with the same argument order, in the same module.
- **Second judge** (remove, net 5, risk low): Private fmd_rev_prepend is the same reverse-prepend and has one caller.

### 940-950  net 11, risk low, duplicate-logic
- **Claim** (P40-4, X1-duplicate, 940-950): prepend_reverse_decls is another copy of the same reverse-prepend.
  - Evidence: Body 946-949 matches 636-639. Callers are typed_cut.kai:322 and infer_program.kai:920.
  - Copy that stays: stage2/compiler/diag_type_text.kai:601
  - Defence: Identical reverse-prepend. Callers are typed_cut.kai:322 and infer_program.kai:920.
- **Second judge** (remove, net 12, risk low): Same body again. Use the generic and rename the callers in typed_cut and infer_program.

### 1007-1028  net 19, risk low, duplicate-logic
- **Claim** (P40-9, X1-duplicate, 1007-1028): tbl_target and tbl_others are hand-written find and filter over tbl_is_target.
  - Evidence: tbl_target (1007-1015) returns the first match; tbl_others (1017-1028) is filter(mods, m => not tbl_is_target(m, t)). This file already uses filter at 966-967.
  - Defence: stdlib list.find (core/list.kai:83) and filter keep order and behave the same as these two loops. tbl_is_target stays. Only target_bucket_last uses them.
- **Second judge** (remove, net 19, risk low): These are plain find and filter over tbl_is_target, with the same order and short-circuit. Both are private to target_bucket_last.

### 1044-1069  net 23, risk low, duplicate-logic
- **Claim** (P40-6, X1-duplicate, 1044-1069): decl_explicit_module_origin re-implements decl_home_module from diag_file.kai, which this file already imports.
  - Evidence: Same 13 decl arms and 5 wrapper arms. The only divergence is DImpl: this one takes the first member and unwraps it, diag_file.kai:89-96 takes the first bare DFn. Callers are infer_apply.kai:548 and decide_partition_home (1039). Verify the DImpl difference before merging.
  - Copy that stays: stage2/compiler/diag_file.kai:66
  - Defence: Same decl and wrapper arms as diag_file.decl_home_module, which is pub and already imported. The only difference is DImpl: this one unwraps the first member, diag_file takes the first bare DFn. They differ only if a first member is wrapped or is not a DFn, so verify that before merging. Callers: line 1039 and infer_apply.kai:548.
- **Second judge** (remove, net 23, risk low): The arm sets match. DImpl differs only if the first member is not a bare DFn, and the parser admits only fn methods. diag_file is already imported here; infer_apply needs the import.

## `stage2/compiler/doc_attr.kai`

### 135-143  net 4, risk low, duplicate-logic
- **Claim** (P40-26, X1-duplicate, 135-143): doc_item_of lists seven wrapper arms one by one, which is exactly decl_transparent_inner.
  - Evidence: ast_decl.kai:421-430 covers DDerive, DUnstable, DConstructor, DProtoLaws, DImplAxiom, DDoc and DAttr. ast_decl is already imported.
  - Copy that stays: stage2/compiler/ast_decl.kai:421
  - Defence: decl_transparent_inner (ast_decl.kai:421) covers exactly the same seven wrappers, and ast_decl is imported.
- **Second judge** (remove, net 4, risk low): The seven wrapper arms are exactly the set in decl_transparent_inner, and ast_decl is already imported.

### 157-164  net 7, risk low, duplicate-logic
- **Claim** (P40-28, X1-duplicate, 157-164): doc_ref_text is identical to ref_display.
  - Evidence: type_text.kai:44-48 has the same three DeclRef arms producing the same strings.
  - Copy that stays: stage2/compiler/type_text.kai:44
  - Defence: Same three arms as ref_display (type_text.kai, pub(pkg)), with the argument order swapped. type_text is already imported. doc_sym_text stays.
- **Second judge** (remove, net 8, risk low): Identical to type_text.ref_display with argument order swapped. type_text is already imported and there is no cycle.

### 200-216  net 11, risk low, duplicate-logic
- **Claim** (P40-25, X1-duplicate, 200-216): doc_rindex_dot hand-rolls a last index of '.'.
  - Evidence: stdlib string_rfind / last_index_of (core/string.kai:586-595) does this. No compiler file uses them yet, so check that the bootstrap seed can build it.
  - Copy that stays: stdlib/core/string.kai:592
  - Defence: string.last_index_of does the same on byte offsets, matching the slice in doc_unqualify. Its runtime symbol is in stage2/runtime/core_parse.h. The default boot is the previous release reading this tree's stdlib. No compiler file uses it yet, so the boot and seed chain still needs a build check.
- **Second judge** (remove, net 11, risk low): string.last_index_of(s, ".") gives the same byte offset or None. The compiler already uses core string functions such as trim. It does not yet use last_index_of, so a build should confirm it resolves.

## `stage2/compiler/driver_ast_dump.kai`

### 24-28  net 5, risk low, duplicate-logic
- **Claim** (P40-38, X1-duplicate, 24-28): indent_of and emit_line duplicate inf_indent_of and inf_emit_line.
  - Evidence: infer_glue.kai:24-29 has the same bodies, inf_emit_line is pub, and infer_glue is already imported (line 15) but otherwise unused.
  - Copy that stays: stage2/compiler/infer_glue.kai:29
  - Defence: indent_of and emit_line have the same bodies as inf_indent_of and the pub inf_emit_line in infer_glue, already imported with no cycle. Call sites need renaming.
- **Second judge** (remove, net 5, risk low): Identical bodies, and driver_ast_dump already imports infer_glue. Do not rename the callers to inf_emit_line: many lines are 97-100 columns and would reflow, losing the saving. Instead rename the survivor to emit_line (its def and 7 uses in infer_dump) and delete indent_of and emit_line from driver_ast_dump. No other emit_line definition clashes.

## `stage2/compiler/driver_backend.kai`

### 218-263  net 34, risk low, duplicate-logic
- **Claim** (P43-1, X1-duplicate, 218-263): emit_native_modular re-spells native_kir: register_fn_decls, register_variants and the kir_lin_hook(ncore_prune_unreachable(kir_tail_program(kir_inline_program(lower_to_kir(...))))) pipeline. It can be `let nk = native_kir(req, cx, Some(target_mod_name))`, dropping the locals only that pipeline used.
  - Evidence: native_kir (lines 37-81) has the same 11 lower_to_kir arguments including exhaust=true, the same core_mod_names(req.core_mods, []) and req.kir_verify. The only difference is the report argument, which native_kir already takes as a parameter. emit_native in the same file already calls native_kir that way.
  - Copy that stays: stage2/compiler/driver_backend.kai:37
  - Defence: Read native_kir (37-81) against emit_native_modular. The lower_to_kir arguments and the wrapping passes match. The report argument is Some(root_module_name(req.path)), which is target_mod_name. The rest of the body needs only bmode, core_cache, path, perceus_decls, nfns, nvariants and req.edition. emit_native already calls native_kir this way, and git log -S shows no reason for the separate copy.
- **Second judge** (remove, net 34, risk low): emit_native_modular repeats native_kir with the same arguments in the same order, including report=Some(root module), core_mod_names and kir_verify. emit_native already calls it this way. Drop the locals only the pipeline used.

## `stage2/compiler/driver_def.kai`

### 251-422  net 145, risk medium, duplicate-logic
- **Claim** (P43-15, X1-duplicate, 251-422): find_var_at_expr_kind and its seven helpers hand-walk every ExprKind child. xp_positions already enumerates the same children, so find_var_at_expr can fold over it.
  - Evidence: expr_positions.kai calls itself the one exhaustive enumeration that walkers should descend through. driver_def already imports it and uses it in expr_binders (119-125). The arms here add no special behaviour. One difference: xp_positions lists a handle's init before its body, which matters only because var_better is walk-order dependent.
  - Copy that stays: stage2/compiler/expr_positions.kai:92
  - Defence: The helpers are private and xp_positions covers the same children. A plain fold would regress: var_better takes the last reference walked at or before the query. Source order for handle is body, then `with X(init)`, then clauses, but xp_positions yields init before body, so a probe on an init reference would return a body reference. The replacement needs an explicit EHandle arm.
- **Claim** (X-dups-compiler-2-17, X1-duplicate, 251-422): find_var_at_expr_kind and its arm, field, elem and stmt helpers are a plain fold over children. Replace them with a fold over xp_children, keeping the EHandle arm.
  - Evidence: All arms only thread acc through children in source order; patterns and params are not visited. EHandle must stay explicit: xp_positions lists init before body, and var_better lets the later visit win.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: All arms fold acc through children in source order; var_better is applied in find_var_at_expr, which stays. EHandle must stay explicit because xp puts init before body. The find_var_at_* helpers have no users outside this walk. Note that the decl-level walker also calls some of them or find_var_at_expr, so check before deleting each one.
- **Second judge** (remove, net 145, risk medium): xp_positions enumerates the same children in the same order for every arm except EHandle: it yields init before body, while this walk does body, init, clauses, return. var_better lets the last visit win, so keep an explicit EHandle arm in that order and fold xp_children for the rest. expr_positions is already imported, and its exhaustive match still breaks the build on a new constructor.
- **Second judge** (remove, net 145, risk low): The arms are plain child recursion, matching xp_positions order everywhere except EHandle. var_better lets the last visited node win, so the EHandle arm must stay explicit (body, init, clauses, return). A blind xp_children fold, as the first claim proposes, visits init first and would change --def-at answers. The reference cases live in find_var_at_expr and stay. expr_positions is already imported.
- **Second judge** (remove, net 145, risk low): The walk is a pre-order fold in source order, and xp_children gives the same children in the same order for every kind except EHandle. There xp yields init before body, while this code visits body first, and var_better lets the last visit win. So keep a small EHandle arm (or swap the first two children when init is Some). find_var_at_exprs stays; the arm, field, elem, stmt and clause helpers go. driver_def already imports expr_positions.

## `stage2/compiler/driver_dump.kai`

### 169-195  net 9, risk low, duplicate-logic
- **Claim** (P43-19, X1-duplicate, 169-195): mode_lint and mode_lint_json are identical except for run_lint versus run_lint_json.
  - Evidence: Same chk guard and the same six arguments at 173-180 and 187-194.
  - Copy that stays: stage2/compiler/driver_dump.kai:169
  - Defence: run_lint and run_lint_json have identical signatures and effect rows (lint.kai:386 and 433). Both mode functions are in one module, so one helper taking the runner or a flag serves both.
- **Second judge** (remove, net 9, risk low): The two modes differ only in run_lint versus run_lint_json, which have identical signatures and effects. Pass the runner as a function parameter; this is not a flag. The typed parameter eats part of the saving.

## `stage2/compiler/driver_exports.kai`

### 108-126  net 11, risk low, duplicate-logic
- **Claim** (P43-21, X1-duplicate, 108-126): collect_pub_names_for_unstable repeats the per-decl export arms of collect_pub_exports (41-56). A shared per-decl helper could serve both.
  - Evidence: The DFn, DType (with variants), DEffect, DProtocol, DAxiom, DUnit, DExternType and DConst arms are identical. Divergence: the unstable copy recurses into DDerive and DConstructor but not DProtoLaws or DImplAxiom.
  - Copy that stays: stage2/compiler/driver_exports.kai:41
  - Defence: The per-decl arms match and both are in one module. The copy lacks the DProtoLaws and DImplAxiom arms (and nested DUnstable), so sharing widens the unstable set slightly. collect_pub_exports also reverses acc at its end, so a shared helper should be a non-reversing per-decl one, or call it with an empty acc and append.
- **Second judge** (remove, net 11, risk low): The leaf arms are identical. Safe only if collect_pub_exports keeps its five wrapper arms (they recurse through a function that reverses acc, and cover DUnstable, DProtoLaws and DImplAxiom differently) and only its `_` falls through to collect_pub_names_for_unstable.

## `stage2/compiler/driver_front.kai`

### 152-156  net 5, risk low, duplicate-logic
- **Claim** (P46-8, X1-duplicate, 152-156): importer_file is the same function as rs_importer: head of in_progress, or empty string.
  - Evidence: rs_importer (152-157) has identical arms. rs_importer is used at driver_imports.kai:191, importer_file everywhere else.
  - Copy that stays: stage2/compiler/driver_front.kai:153
  - Defence: rs_importer and importer_file have identical arms, same module, no cycle issue. Whole-repo grep: rs_importer has one caller (driver_imports.kai:191), importer_file about eleven. Cheaper to delete rs_importer than importer_file.
- **Second judge** (remove, net 5, risk low): rs_importer and importer_file behave the same. Delete rs_importer, whose only caller is driver_imports.kai:191, and point it at importer_file. Both are compiler-internal.

### 159-178  net 18, risk low, duplicate-logic
- **Claim** (P46-1, X1-duplicate, 159-178): rs_push_in_progress copies all 17 ResolveState fields by hand to change one; a `...rs` spread does it.
  - Evidence: rs_defer, rs_edge, rs_tried and rs_report in the same file already use ResolveState { ...rs, field }.
  - Defence: Hand copy of all 17 fields. The `...rs` spread is already used on ResolveState in this file (rs_defer, rs_edge, rs_tried, rs_report), so the compiler sources already depend on it. Read the body; only in_progress differs. No reason for the long form found.
- **Second judge** (remove, net 18, risk low): Seventeen-field copy to change in_progress. `...rs` record spread is already used on ResolveState in this file, and no comment asks for the spelled-out form.

### 181-202  net 18, risk low, duplicate-logic
- **Claim** (P46-2, X1-duplicate, 181-202): rs_pop_in_progress rebuilds the whole record field by field to change in_progress.
  - Evidence: Same spread syntax is used elsewhere in the file; only `in_progress: rest` differs from the input.
  - Defence: Only in_progress differs from the input (read the body). Spread works inside the match arm. Keep the `[] -> rs` arm.
- **Second judge** (remove, net 18, risk low): Same record copy in the non-empty arm; `ResolveState { ...rs, in_progress: rest }` is equivalent. Keep the [] -> rs arm.

### 213-232  net 18, risk low, duplicate-logic
- **Claim** (P46-3, X1-duplicate, 213-232): rs_mark rebuilds the whole record to change visited.
  - Evidence: Only visited differs; all other 16 fields are copied from rs.
  - Defence: Only visited differs. Spread of the same record is used elsewhere in the file.
- **Second judge** (remove, net 18, risk low): Only visited changes; a spread is equivalent, as used elsewhere in this file.

### 246-265  net 18, risk low, duplicate-logic
- **Claim** (P46-4, X1-duplicate, 246-265): rs_add_module rebuilds the whole record to change rev_modules.
  - Evidence: Only rev_modules differs.
  - Defence: Only rev_modules differs.
- **Second judge** (remove, net 18, risk low): Only rev_modules changes; a spread is equivalent.

### 272-291  net 18, risk low, duplicate-logic
- **Claim** (P46-5, X1-duplicate, 272-291): rs_bind_in rebuilds the whole record to change scopes.
  - Evidence: Only scopes differs.
  - Defence: Only scopes differs. Keep the doc at 267-271, which states the per-owner invariant.
- **Second judge** (remove, net 18, risk low): Only scopes changes; a spread is equivalent.

### 419-444  net 23, risk low, duplicate-logic
- **Claim** (P46-6, X1-duplicate, 419-444): rs_bump_errs is rs_bump_errs_by(rs, 1), written out with all 17 fields.
  - Evidence: Body differs from rs_bump_errs_by (455-474) only in `+ 1` against `+ n`. Single caller, driver_imports.kai:266.
  - Copy that stays: stage2/compiler/driver_front.kai:455
  - Defence: Whole-repo grep: one caller (driver_imports.kai:266); other hits are lane docs. Equal to rs_bump_errs_by(rs, 1). Range widened to take the doc block so it is not left orphaned. The fail-on-missing-module note is already at driver_imports.kai:201-202.
- **Second judge** (remove, net 23, risk low): rs_bump_errs equals rs_bump_errs_by(rs, 1). Its only caller is driver_imports.kai:266, so the function and its doc can go and the caller can pass 1.

### 455-474  net 18, risk low, duplicate-logic
- **Claim** (P46-7, X1-duplicate, 455-474): rs_bump_errs_by rebuilds the whole record to change errs.
  - Evidence: Only errs differs; rs_report just above uses the spread for the same field.
  - Defence: Only errs differs; a spread does it. The function itself stays (driver_imports.kai:333).
- **Second judge** (remove, net 18, risk low): Only errs changes; `ResolveState { ...rs, errs: rs.errs + n }` is equivalent.

## `stage2/compiler/driver_modes.kai`

### 156-180  net 10, risk medium, duplicate-logic
- **Claim** (P49-3, X1-duplicate, 156-180): run_migrate writes the nine-argument run_migrate_scanned call twice; the branches differ only in the flip count and in which migrate function runs.
  - Evidence: Lines 156-167 and 168-180 are identical except migrate_type_flip_count(decls)/migrate_decls(decls) against 0/migrate_decls_renames_only(decls). Both can be bound under one if. The ownership note in the doc about decls being moved needs checking.
  - Defence: The branches differ only in the flip count and the migrate function. The ownership note concerns the separate scan_source parse, which a merge leaves alone. Keep the current evaluation order (scan, count, migrate) and call migrate_flips_types once.
- **Second judge** (remove, net 10, risk medium): The two calls differ only in flip count and migrate function, so one call with those two chosen by `if` suffices. Keep the order scan, count, rewrite: the function doc says ownership of decls is delicate here.

## `stage2/compiler/driver_policy.kai`

### 122-129  net 8, risk low, duplicate-logic
- **Claim** (P49-11, W1-passthrough, 122-129): emit_law_check_notes is a hand-written each(ns, eprint) with one caller.
  - Evidence: grep finds only driver_kinds.kai:204 besides the self-recursion.
  - Defence: pub(pkg) hand-written each with a single caller (driver_kinds.kai:204); an each with a lambda around eprint replaces it in place.
- **Second judge** (remove, net 8, risk low): Hand-written each over eprint with one caller (driver_kinds.kai:204). The call becomes a single each line with the same order and effects.

## `stage2/compiler/dump_decls.kai`

### 16-19  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-53, X1-duplicate, 16-19): decl_ref_text is ref_decl_name
  - Evidence: ref_decl_name is pub(pkg), same two arms, reached by dump_decls.
  - Copy that stays: stage2/compiler/type_text.kai:51
  - Defence: Identical to pub(pkg) ref_decl_name; no cycle.
- **Second judge** (remove, net 4, risk low): Exact copy of ref_decl_name, with no import cycle. Add the type_text import and also delete tools/baselines/symid-written-readers/dump_decls.kai__decl_ref_text, or the symid gate will fail on the stale entry.

## `stage2/compiler/effect_instance.kai`

### 306-310  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-41, X1-duplicate, 306-310): row_labels_of duplicates refine_types.row_labels
  - Evidence: Identical body; refine_types reachable without a cycle.
  - Copy that stays: stage2/compiler/refine_types.kai:42
  - Defence: Identical projection; no cycle.
- **Second judge** (remove, net 3, risk low): Same three-arm projection. refine_types does not reach effect_instance, so there is no cycle. Needs pub plus #[doc] on row_labels and a new import. Other private copies remain. Count excludes the K490 lines.

### 459-463  net 5, risk low, duplicate-logic
- **Claim** (P49-26, X1-duplicate, 459-463): frame_row_labels is the same function as row_labels_of at line 306 of the same file.
  - Evidence: Identical three-arm match over RowExpr. A third private copy is at protos_registry.kai:548. frame_row_labels has one caller, line 455.
  - Copy that stays: stage2/compiler/effect_instance.kai:306
  - Defence: Same three-arm match as row_labels_of at line 306 of the same module; one caller at line 455.
- **Claim** (X-identical-kai-42, X1-duplicate, 459-463): frame_row_labels is a second copy of the row-label projection in effect_instance
  - Evidence: Identical to row_labels_of in the same file.
  - Copy that stays: stage2/compiler/refine_types.kai:42
  - Defence: Identical to row_labels_of in the same file.
- **Second judge** (remove, net 6, risk low): Exact same-file copy of row_labels_of with one caller. Compatible with K487.

## `stage2/compiler/emit_c_dropmask.kai`

### 435-438  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-57, X1-duplicate, 435-438): tcrec_is_dup_callee is pbl_is_dup
  - Evidence: emit_c_dropmask already imports perceus_payer.
  - Copy that stays: stage2/compiler/perceus_payer.kai:450
  - Defence: Identical to pbl_is_dup; direct import.
- **Second judge** (remove, net 4, risk low): Identical to pbl_is_dup, and emit_c_dropmask already imports perceus_payer. Needs pub(pkg) plus a doc on the survivor.

### 445-448  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-59, X1-duplicate, 445-448): tcrec_is_lending_form is ue_lends
  - Evidence: builtin_ref and builtin_is_lending_form both live in core_builtins; host the Expr predicate there.
  - Copy that stays: stage2/compiler/unwind_clauses.kai:470
  - Defence: Identical to ue_lends; host in core_builtins, where both builtins it calls live.
- **Second judge** (remove, net 3, risk low): Identical to ue_lends. unwind_clauses does not reach emit_c_dropmask, so there is no cycle. Needs pub(pkg), a doc and a new import.

### 477-558  net 28, risk low, duplicate-logic
- **Claim** (P52-11, X1-duplicate, 477-558): tcrec_args_raw_read, tcrec_stmts_raw_read, tcrec_elems_raw_read and tcrec_fields_raw_read are hand-written `any` loops.
  - Evidence: Each is `[] -> false; [h, ...rest] -> if pred(h) { true } else { recurse }`. The same compiler already uses `any` (effect_scope.kai:443, emit_c_tcrec_scan.kai:41).
  - Defence: The four are plain short-circuit any loops; stdlib/core/list.kai provides any and the compiler already uses it with capturing closures. stage1 is not affected. I did not build to confirm effect-row inference under the mutual recursion.
- **Second judge** (remove, net 28, risk low): The four loops are short-circuiting left-to-right `any`, which is in stdlib core list. Elements and fields still need a match inside the lambda. Leave the arms and stmt matchers as they are.

## `stage2/compiler/emit_c_tcrec_scan.kai`

### 224-235  net 11, risk low, duplicate-logic
- **Claim** (P211-22, X1-duplicate, 224-235): `trmc_find_ret_let_rhs` is the same function as `tail_find_let` (tail_pos.kai:63-70).
  - Evidence: Both find the `SLet` whose PBind id equals the given LocalId and return its rhs. emit_c_tcrec_scan already uses tail_leaves from tail_pos, so there is no cycle; tail_find_let only needs to be made pub(pkg).
  - Copy that stays: stage2/compiler/tail_pos.kai:63
  - Defence: Body is equivalent to tail_find_let. emit_c_tcrec_scan already imports compiler.tail_pos, so there is no cycle; tail_find_let only needs pub(pkg) (and a #[doc]). The only caller is line 212.
- **Second judge** (remove, net 11, risk low): trmc_find_ret_let_rhs and tail_find_let have the same matching and recursion. tail_pos is already imported by emit_c_tcrec_scan. Make tail_find_let pub(pkg) with a #[doc] and call it at line 212.

## `stage2/compiler/emit_native_core.kai`

### 305-308  net 4, risk low, duplicate-logic
- **Claim** (P55-7, X1-duplicate, 305-308): ncore_runner_syms is a recursive map of r.sym.
  - Evidence: emit_native.kai nemit_owned_syms already writes map(kp.runners, .sym) for the same projection.
  - Defence: Private recursive projection of .sym with one call site (line 274). emit_native.kai:339 already writes map(kp.runners, .sym).
- **Second judge** (remove, net 5, risk low): Its only caller is line 274. map(kp.runners, r => r.sym) gives the same list in the same order.

### 345-357  net 6, risk low, duplicate-logic
- **Claim** (P55-8, X1-duplicate, 345-357): ncore_obtain writes the 'if stats then eprint else ()' block inline although ncore_note(stats, line) does exactly that.
  - Evidence: ncore_note is defined at line 399 and used at line 249.
  - Copy that stays: stage2/compiler/emit_native_core.kai:399
  - Defence: ncore_note(stats, line) has exactly this body. The only difference is that the line string is built even when stats are off, which is negligible.
- **Second judge** (remove, net 8, risk low): Same as ncore_note in the same file. Bind the hit/miss word and call ncore_note. The only difference is that the string is built even when stats is off.

### 475-490  net 12, risk low, duplicate-logic
- **Claim** (P55-6, X1-duplicate, 475-490): ncore_dots is the same character loop as nmod_dots (dots to underscores), and ncore_stems_loop is a hand-written map. ncore_stems can be map(core_names, nmod_stem), with nmod_stem also used at lines 512 and 550.
  - Evidence: Lines 483-490 and 820-827 are identical apart from the function name.
  - Copy that stays: stage2/compiler/emit_native_core.kai:818
  - Defence: ncore_dots is character-for-character the same as nmod_dots, in the same file. ncore_dots is used only at 480, 512 and 550, so nmod_stem covers all of them, and ncore_stems becomes a map.
- **Second judge** (remove, net 13, risk low): ncore_dots is identical to nmod_dots, and the loop is an order-preserving map. Use map(core_names, nmod_stem) and nmod_stem at lines 512 and 550.

### 634-644  net 8, risk low, duplicate-logic
- **Claim** (P55-5, X1-duplicate, 634-644): nmod_fns_of and its accumulator loop are a hand-written order-preserving filter.
  - Evidence: The same file already uses filter for ncore_core_fns and ncore_user_fns (492-496). The replacement is filter(fns, f => mo_eq(f.mo, mo)).
  - Copy that stays: stage2/compiler/emit_native_core.kai:492
  - Defence: Order-preserving filter, equivalent to filter(fns, f => mo_eq(f.mo, mo)). filter is already used in this file. Keeping the one-line comment and a one-line body nets about 8.
- **Second judge** (remove, net 8, risk low): Hand-written order-preserving filter. filter is already used in this file, and the predicate stays the same.

### 646-655  net 10, risk low, duplicate-logic
- **Claim** (P55-4, X1-duplicate, 646-655): nmod_mo_eq re-implements fnreg.mo_eq for Option[String]. The only caller is nmod_fns_of_loop.
  - Evidence: Both bodies compare None/Some the same way. mo_eq is pub and compiler.fnreg is already imported at line 71.
  - Copy that stays: stage2/compiler/fnreg.kai:368
  - Defence: fnreg.mo_eq is pub and has the same truth table. compiler.fnreg is already imported and other modules already call mo_eq. The only caller of nmod_mo_eq is nmod_fns_of_loop, and no string or stage1 list names it.
- **Claim** (X-identical-kai-4, X1-duplicate, 646-655): nmod_mo_eq is same_home
  - Evidence: emit_native_core already reaches type_home; export same_home.
  - Copy that stays: stage2/compiler/type_home.kai:62
  - Defence: Identical. type_home reached transitively, no cycle; needs export and a direct import.
- **Second judge** (remove, net 11, risk low): Same truth table as pub fnreg.mo_eq, and emit_native_core already imports fnreg. same_home is private to type_home, so fnreg is the survivor. The only caller is the filter from K287.

## `stage2/compiler/emit_native_ffi.kai`

### 774-799  net 9, risk low, duplicate-logic
- **Claim** (P55-17, X1-duplicate, 774-799): ffi_params_any_struct and ffi_params_any_unknown hand-write the stdlib any over a kind list.
  - Evidence: Line 286 of the same file already uses any(param_kinds, ffi_is_out), and kir_c_prog_ffi.kai uses any(pks, kcf_is_unknown).
  - Defence: stdlib any short-circuits the same way and is already used in this file (line 286). The two helpers are private, with one caller each, and are not in stage1's handle list.
- **Second judge** (remove, net 10, risk low): stdlib core any short-circuits exactly like both loops. Call any(param_kinds, ffi_is_struct) and any(param_kinds, ffi_is_unknown). Each loop has one caller.

## `stage2/compiler/emit_native_fn.kai`

### 806-867  net 40, risk low, duplicate-logic
- **Claim** (P58-11, X1-duplicate, 806-867): nemit_load_reg_as_real, _bool, _int, _char and _byte are each nemit_load_reg_as_fixed with a constant slot.
  - Evidence: All six bodies are `if nreg_is(ctx,n,S) { nemit_load_reg } else { nemit_unbox_field(ctx, nemit_load_reg(ctx,n), S) }`. The five have one caller each, all in nemit_atom_raw (729-750). Keep one generic function.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:862
  - Defence: All six bodies match apart from the slot. The five have one caller each, in nemit_atom_raw. The raw-promotion reason for per-kind literal helpers does not apply, since these take no scalar payload. Rename the survivor and keep a short note on borrow without decref.
- **Second judge** (remove, net 40, risk low): All five bodies are nemit_load_reg_as_fixed with a constant slot. Their only callers are lines 729-750. Keep a short note on the field shims and fix the comment at line 881 that names them.

## `stage2/compiler/emit_native_fx.kai`

### 160-173  net 12, risk low, duplicate-logic
- **Claim** (P58-22, X1-duplicate, 160-173): nfx_reserve_k repeats nfx_reserve_named with name = kir_resume_reg().
  - Evidence: Same reg_slot < 0 guard, ptr alloca and add_reg(slot 0); only the IR debug name differs ('k.addr'). The call at line 153 can be nfx_reserve_named(ctx, kir_resume_reg()).
  - Copy that stays: stage2/compiler/emit_native_fx.kai:176
  - Defence: Same guard, ptr alloca and add_reg(0) as nfx_reserve_named(ctx, kir_resume_reg()). Only the IR name changes ('__k.addr' instead of 'k.addr'), and I found no .kai, Makefile or .txt consumer of 'k.addr'.
- **Second judge** (remove, net 13, risk low): Same idempotent reserve as nfx_reserve_named(ctx, kir_resume_reg()). Only the LLVM alloca name changes (k.addr to __k.addr), and nothing in the tree matches on it.

### 283-306  net 12, risk low, duplicate-logic
- **Claim** (P58-23, X1-duplicate, 283-306): nfx_reserve_alias inlines the nfx_reserve_named body twice.
  - Evidence: Lines 287-293 and 298-304 are the guard, ptr alloca and add_reg of lines 176-184, differing only in the debug suffix.
  - Copy that stays: stage2/compiler/emit_native_fx.kai:176
  - Defence: Two inline copies of nfx_reserve_named in the same file. The second differs only in the '.cap.addr' debug name. Keep the comment about the capability value.
- **Second judge** (remove, net 12, risk low): Both blocks are the nfx_reserve_named body. The second changes only the alloca name from <a>.cap.addr to <a>.addr, which LLVM uniquifies and nothing greps.

### 540-551  net 2, risk low, duplicate-logic
- **Claim** (P58-24, X1-duplicate, 540-551): nemit_ev_set_op hand-builds the type and argument buffers that ncall_sig3 builds. nemit_op_finish (880-891) does the same.
  - Evidence: ncall_sig3 (emit_native_fn.kai:143-163) pushes three types and three arguments, then calls ncall_finish.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:143
  - Defence: ncall_sig3 is already imported and builds the same buffers. The saving in nemit_ev_set_op is small once formatted; nemit_op_finish gains more.
- **Second judge** (remove, net 6, risk low): ncall_sig3 builds the same buffers and calls ncall_finish. ev_set_op grows by about 2 lines after formatting and op_finish shrinks by about 8. fx already imports emit_native_fn.

### 856-863  net 8, risk low, duplicate-logic
- **Claim** (P58-25, X1-duplicate, 856-863): nemit_perform_push_args is nemit_push_atoms. nemit_vec_rec_vals (emit_native_ops.kai:642-649) is a third copy.
  - Evidence: All three walk a [KVal] and push nemit_atom into a buffer; the copies only bind the handle with `let` first, so check that handle discipline when merging.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:988
  - Defence: Same walk as the pub nemit_push_atoms. The only difference is the let binding, and push_atoms already serves atoms_buf and the calls module with the inline form.
- **Second judge** (remove, net 18, risk low): nemit_perform_push_args and nemit_vec_rec_vals both behave like pub nemit_push_atoms, with the same left-to-right order. Both files import emit_native_fn.

### 941-951  net 10, risk low, duplicate-logic
- **Claim** (P58-26, X1-duplicate, 941-951): The tail of nemit_resume2 repeats the whole body of nemit_resume.
  - Evidence: Lines 941-951 are identical to lines 903-913 (atom k, atom v, ncall_sig2 kaix_cont_resume).
  - Copy that stays: stage2/compiler/emit_native_fx.kai:902
  - Defence: The tail is identical to nemit_resume in the same emission order, so a tail call to nemit_resume(ctx, k, v) is equivalent.
- **Second judge** (remove, net 10, risk low): The tail is exactly nemit_resume(ctx, k, v): same atom order and same call.

## `stage2/compiler/emit_native_ops.kai`

### 270-286  net 15, risk low, duplicate-logic
- **Claim** (P58-31, X1-duplicate, 270-286): nemit_raw_u8cmp is nemit_raw_i32cmp with slot SByte.
  - Evidence: Same icmp, zext_i1_i32 and arity guard as lines 293-308; only the slot and error text differ. nemit_raw_cmp can call nemit_raw_i32cmp(ctx, pred, SByte, cargs).
  - Copy that stays: stage2/compiler/emit_native_ops.kai:293
  - Defence: Identical to nemit_raw_i32cmp with SByte, apart from the internal error text. The only caller is the RwByte arm.
- **Second judge** (remove, net 15, risk low): Same IR as nemit_raw_i32cmp with SByte. Only the internal arity error text differs (u8 vs i32), and no test asserts it. Rename the survivor to a width-neutral name.

### 375-383  net 3, risk low, duplicate-logic
- **Claim** (P58-33, X1-duplicate, 375-383): nfixed_widen repeats the sext/zext choice of nemit_widen_i32_i64.
  - Evidence: Apart from the SUInt64 pass-through, both emit sext or zext to i64 (emit_native_fn.kai:874-879).
  - Copy that stays: stage2/compiler/emit_native_fn.kai:874
  - Defence: Keep the SUInt64 pass-through and delegate the rest to the pub nemit_widen_i32_i64, which emits the same sext or zext.
- **Second judge** (remove, net 4, risk low): The non-UInt64 arm is the same sext/zext as pub nemit_widen_i32_i64, passing 1 or 0 for signed. The IR is identical.

### 413-443  net 28, risk low, duplicate-logic
- **Claim** (P58-29, X1-duplicate, 413-443): nemit_raw_fixed_box and nfixed_box_is_signed re-implement nemit_box_slot: same constructors, same sign or zero widening, same Int128 pass-through.
  - Evidence: nemit_raw_box_prim (61-73) can be nemit_box_slot(ctx, raw_scalar_slot(s), nemit_atom_raw(ctx, a, raw_scalar_slot(s))). raw_scalar_slot (kir_syms.kai:144) maps each RawScalar to the KSlot nemit_box_slot switches on. nemit_box_slot would need pub.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:897
  - Defence: Same symbols, widening and Int128 handling as nemit_box_slot (kir_c_ops_raw already does this via raw_scalar_slot). The replacement must keep the [a] arity check with its error arm, and nemit_box_slot needs pub plus #[doc].
- **Second judge** (remove, net 28, risk low): nemit_box_slot(slot, atom_raw) covers SInt32T (sext), SUInt32 (zext), SUInt64 and SInt128 (direct) with the same ctor symbols. It must become pub with a #[doc]. Apply together with K456.

### 444-463  net 17, risk low, duplicate-logic
- **Claim** (P58-32, X1-duplicate, 444-463): nemit_raw_icmp is nemit_raw_i32cmp with slot SInt64.
  - Evidence: Body is identical to nemit_raw_i32cmp apart from the slot; icmp is width-agnostic.
  - Copy that stays: stage2/compiler/emit_native_ops.kai:293
  - Defence: Identical to nemit_raw_i32cmp with SInt64. The only caller is the RwInt arm. Update the survivor's comment.
- **Second judge** (remove, net 17, risk low): Identical to nemit_raw_i32cmp with SInt64: same signed icmp and zext. Only the internal arity error text differs.

### 505-523  net 7, risk low, duplicate-logic
- **Claim** (P58-30, X1-duplicate, 505-523): nemit_raw_box is the other half of the raw-box copy of nemit_box_slot (see P58-29).
  - Evidence: It calls kaix_real/bool/int/char/byte with the same param types as nemit_box_slot lines 899-904.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:897
  - Defence: The five scalar ctors and parameter types match nemit_box_slot. It merges with P58-29, keeping one arity check.
- **Second judge** (remove, net 7, risk low): For all five callers the sym and param type match what nemit_box_slot picks for the slot. The arity wrapper stays and calls box_slot, dropping the sym and pty parameters.

## `stage2/compiler/emit_native_ops_calls.kai`

### 449-469  net 3, risk low, duplicate-logic
- **Claim** (P61-6, X1-duplicate, 449-469): The else branch of nemit_call_boxed_evf is the general branch with n == 0 and no donor, written a second way.
  - Evidence: nemit_atoms_buf is llvm_buf_new plus nemit_push_atoms (emit_native_fn.kai:981-985), so the first branch with both conditions false does the same build, call and free.
  - Copy that stays: stage2/compiler/emit_native_ops_calls.kai:450
  - Defence: With n == 0 and no donor, the general branch does buf_new, push_atoms, call_boxed and buf_free. That equals nemit_call_freeing over nemit_atoms_buf. ndonate_token runs only when dn is true.
- **Second judge** (remove, net 4, risk low): With n == 0 and no donor the general branch does buf new, push atoms, call_boxed and free, which is exactly nemit_call_freeing over nemit_atoms_buf. The outer if/else can go.

### 599-604  net 4, risk low, duplicate-logic
- **Claim** (P61-8, X1-duplicate, 599-604): Get-named-global-or-add-zeroed block written four times; one helper would serve all.
  - Evidence: Same lookup, llvm_handle_is_null test and llvm_add_global_zeroed at calls 186-191, calls 599-604, emit_native_ops_cons.kai:88-93 and emit_native_fn.kai nemit_eff_label.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:123
  - Defence: The four get-or-add-zeroed blocks are the same apart from the type (ptr or array), so the helper needs a type parameter. emit_native_fn is already imported by both users. Trap: a new Handle-returning helper is not in the frozen stage1 native_handle_fns list, which kaic1 uses to keep handles out of Perceus. Use each result only once (as nemit_names_site already does, unlisted), or stage1 would need editing.
- **Second judge** (remove, net 12, risk low): The same get-or-add-zeroed block appears at least five times (fn:123, ops_calls:186 and 599, ops:688, ops_cons:88), differing only in name and type. One pub helper with a #[doc] in emit_native_fn, which all of them import, replaces them.

## `stage2/compiler/emit_native_ops_cons.kai`

### 25-50  net 19, risk low, duplicate-logic
- **Claim** (P61-10, X1-duplicate, 25-50): nemit_init_buf/nemit_push_inits re-implement nemit_atoms_buf, with four identical match arms over KSlotInit.
  - Evidence: Every arm pushes nemit_atom(ctx, v) and recurses. A map from init to its KVal followed by nemit_atoms_buf does the same.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:981
  - Defence: Same atom order and effects as nemit_atoms_buf over a pure KSlotInit to KVal map. Such an extractor already exists: klc_init_val (pub(pkg), kir_lin_model.kai:150); it could move to kir.kai. nemit_atoms_buf is in the stage1 handle list, and nemit_init_buf there would just become a stale string. There are two callers, lines 178 and 401.
- **Second judge** (remove, net 19, risk low): nemit_atoms_buf(ctx, map(inits, klc_init_val)) pushes the same atoms in the same order. klc_init_val is an existing exhaustive pub(pkg) accessor in kir_lin_model, which imports no emitter, so there is no cycle.

### 285-298  net 5, risk low, duplicate-logic
- **Claim** (P61-12, X1-duplicate, 285-298): nemit_real_slot_word has the same kaix_take_real block in the boxed-register branch and in the wildcard arm.
  - Evidence: Lines 291-292 and 295-296 are identical.
  - Copy that stays: stage2/compiler/emit_native_ops_cons.kai:295
  - Defence: The two kaix_take_real blocks are identical. The stage2 sources already use match guards (kir_lower.kai:602), so 'KVar(n) if nreg_is(..) -> load' lets the wildcard cover the rest. Keep the note that a boxed source is consumed.
- **Second judge** (remove, net 5, risk low): The two boxed arms of nemit_real_slot_word are identical. A guarded arm `KVar(n) if nreg_is(ctx, n, SReal) -> nemit_load_reg(ctx, n)` lets `_` cover both with the same evaluation order. Guards are already used in the compiler, and nreg_is is a pure Bool.

### 583-592  net 7, risk low, duplicate-logic
- **Claim** (P61-15, X1-duplicate, 583-592): init_kind duplicates kir.slot_init_kind, and inits_registered can be nemit_inits_mask(inits) != 0.
  - Evidence: slot_init_kind (kir.kai:124-129) has the same four mappings. nemit_inits_mask (lines 81-82) is variant_slot_mask(map(inits, slot_init_kind)).
  - Copy that stays: stage2/compiler/kir.kai:124
  - Defence: kir.slot_init_kind has the same four mappings, and nemit_inits_mask in the same file computes the same mask. No other users. Keep the one-line note that the mask is registered only when nonzero.
- **Second judge** (remove, net 7, risk low): init_kind has the same mapping as kir.slot_init_kind, which this file already uses in nemit_inits_mask. inits_registered(inits) becomes nemit_inits_mask(inits) != 0 and can keep its name; init_kind is deleted.

## `stage2/compiler/emit_native_proto.kai`

### 319-329  net 9, risk low, duplicate-logic
- **Claim** (P61-20, X1-duplicate, 319-329): nproto_open_init is ndef_open_void_fn with the function name fixed.
  - Evidence: Both do llvm_fn_type_0(void), llvm_add_function, append 'entry', position builder. ndef_open_void_fn is private, so it would move to emit_native_fn.
  - Copy that stays: stage2/compiler/emit_native_def.kai:441
  - Defence: Body is identical to ndef_open_void_fn apart from the name. Neither module imports the other, so the helper can move to emit_native_fn. It returns Unit, so there is no stage1 handle-list issue.
- **Second judge** (remove, net 9, risk low): The body matches ndef_open_void_fn(ctx, "_kai_proto_init_llvm") call for call. The survivor needs pub and #[doc], and emit_native_proto must import emit_native_def, which creates no cycle.

### 529-605  net 64, risk medium, duplicate-logic
- **Claim** (P61-21, X1-duplicate, 529-605): nproto_strip_ty, nproto_unbox_scalar, nproto_scalar_ty, nproto_raw_ret_ty and nproto_box_ret re-implement the KSlot helpers over Ty.
  - Evidence: kslot_of_raw_ty (kir_lower_sig.kai:457) strips Dim/Refine and maps the same nine scalars. nemit_unbox_field (emit_native_fn.kai:205), nslot_type (:464) and nemit_box_ret (emit_native_ops_calls.kai:673, needs exporting) then give identical shims, types and ctors. A third box-ret copy is nthunk_box_ret, emit_native_term.kai:1181. kir_lower_sig does not import emit_native_*.
  - Copy that stays: stage2/compiler/emit_native_ops_calls.kai:673
  - Defence: Compared arm by arm: kslot_of_raw_ty maps the same nine scalars as ty_is_scalar and strips Dim/Refine; nslot_type gives the same widths; nemit_unbox_field the same shims; nemit_box_ret the same ctors and widening. No cycle (nothing there imports emit_native_proto). The self-tail-call trap does not apply, since kslot_of_raw_ty returns KSlot, not Handle. nemit_box_ret must be exported and the israw false branch kept.
- **Second judge** (remove, net 65, risk medium): kir_lower_sig.kslot_of_raw_ty maps the same nine scalars and peels Dim/Refine. With it, nemit_unbox_field, nslot_type and nemit_box_ret produce the same shim symbols, LLVM types and sext/zext widening; ty_is_scalar matches the non-SBoxed set. No import cycle. nemit_box_ret needs pub and #[doc].
- **Second judge** (remove, net 68, risk low): kslot_of_raw_ty plus nemit_unbox_field, nslot_type and nemit_box_ret match the nproto_* helpers case by case: same shims, LLVM types, i32 widening, Dim/Refine peeling and boxed fallback. ty_is_scalar covers the same set. nemit_box_ret must become pub with #[doc], and emit_native_proto needs two imports. Neither target reaches emit_native_proto, so there is no cycle.
- **Second judge** (remove, net 70, risk low): kslot_of_raw_ty followed by nslot_type, nemit_unbox_field or nemit_box_ret gives the same LLVM types, the same kaix_* shims and the same i32 widening for every scalar, including Dim and Refine wrappers. ty_is_scalar covers exactly the non-SBoxed set. nemit_box_ret must become pub with a #[doc]. The native proto module gains imports of kir_lower_sig and emit_native_ops_calls; I checked that kir_lower_sig's transitive imports reach no emit_native module, so there is no cycle. Lines 529-605 go and three call sites are edited.

## `stage2/compiler/emit_native_term.kai`

### 145-154  net 9, risk low, duplicate-logic
- **Claim** (P64-13, X1-duplicate, 145-154): ndi_last_slash re-implements last_slash; ndi_dirname and ndi_basename are written around the private copy.
  - Evidence: last_slash is pub(pkg), returns the index or -1, and is already used by emit_native.kai:482.
  - Copy that stays: stage2/compiler/modules_paths.kai:29
  - Defence: last_slash (modules_paths.kai, pub(pkg)) returns the same index or -1. modules_paths imports only util, diag and chars, so no cycle. Net of one new import line. ndi_basename and ndi_dirname stay (used at line 54).
- **Second judge** (remove, net 9, risk low): last_slash and ndi_last_slash are both byte-indexed (char_at and string_byte_at_int) and return -1 when there is no slash. Importing modules_paths creates no cycle. Only the slash search is merged; ndi_dirname keeps its i <= 0 rule.

### 1025-1053  net 26, risk low, duplicate-logic
- **Claim** (P64-12, X1-duplicate, 1025-1053): nemit_eval_assigns and nemit_store_assigns are body-identical to ntrmc_eval_assigns and ntrmc_store_assigns.
  - Evidence: Compare term 1035-1053 with trmc 452-467: same nemit_reloop_value and nreg_slot_at push, same indexed store. term already imports trmc, so making the trmc pair pub introduces no cycle.
  - Copy that stays: stage2/compiler/emit_native_trmc.kai:452
  - Defence: Bodies are identical to ntrmc_eval_assigns and ntrmc_store_assigns. term already imports trmc, so no cycle. The survivors need pub plus doc. Keep the raw-param invariant from the comment. The range overlaps P64-16, so do not count both.
- **Claim** (X-identical-kai-47, X1-duplicate, 1025-1040): nemit_eval_assigns is ntrmc_eval_assigns
  - Evidence: emit_native_term imports emit_native_trmc; export the trmc copy and keep the unique comment facts there.
  - Copy that stays: stage2/compiler/emit_native_trmc.kai:452
  - Defence: Identical to ntrmc_eval_assigns; direct import. Carry the slot-typing comment facts to the survivor.
- **Claim** (P64-16, C2-history, 1025-1033): Plan labels and regression narrative: 'P3', 'the regression P3 removes', 'the back-edge type mismatch the all-boxed nemit_atom hit'. The same labels occur at lines 25, 163, 270, 866, 908, 934, 1014 and 1063 ('subset 2a', 'Guard #3 (P1)', 'asu "risk #1"').
  - Evidence: These are plan and reviewer labels, not compiler phases; CLAUDE.md of the repo bans narrative in comments.
  - Defence: P3 and the regression narrative are plan history, which the repo bans in comments. Keep the invariant that a raw param alloca must receive a raw value. Overlaps P64-12.
- **Claim** (X-identical-kai-48, X1-duplicate, 1042-1052): nemit_store_assigns is ntrmc_store_assigns
  - Evidence: Identical body; emit_native_term imports emit_native_trmc.
  - Copy that stays: stage2/compiler/emit_native_trmc.kai:460
  - Defence: Identical to ntrmc_store_assigns; direct import.
- **Second judge** (remove, net 27, risk low): Both eval and store pairs are body-identical to the ntrmc_ versions. emit_native_term already imports emit_native_trmc, so there is no cycle. The survivors need pub and #[doc]. The P3 narrative comment goes with the deleted copy.

### 1144-1155  net 12, risk low, duplicate-logic
- **Claim** (P64-11, X1-duplicate, 1144-1155): nthunk_slot_is_raw re-implements nslot_is_raw.
  - Evidence: KSlot is SBoxed, SInt64, SReal, SBool, SInt32, SChar, SByte, SInt32T, SUInt32, SUInt64, SInt128. The only difference is SInt32, which is not a param slot and which nemit_unbox_field passes through anyway.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:448
  - Defence: It differs from nslot_is_raw only on SInt32. SInt32 is the variant-tag register slot (kir.kai:74, KTagOf), and raw_scalar_slot never yields it, so no param carries it. If one ever did, the generic predicate would decref a box that nemit_unbox_field had passed through.
- **Second judge** (remove, net 12, risk low): nslot_is_raw is already imported and public. It differs only for SInt32, the variant-tag register: param slots come from kslot_of_raw_ty, which yields SInt32T and never SInt32.

### 1178-1204  net 25, risk low, duplicate-logic
- **Claim** (P64-10, X1-duplicate, 1178-1204): nthunk_box_ret repeats nemit_box_ret arm for arm; only the widening helper differs (llvm_build_sext/zext against nemit_widen_i32_i64).
  - Evidence: Both map the same nine slots to the same kaix_* constructors with the same types. The comment itself says 'Same shape as nemit_box_ret', and this file already imports emit_native_ops_calls. Needs nemit_box_ret made pub.
  - Copy that stays: stage2/compiler/emit_native_ops_calls.kai:673
  - Defence: Compared arm by arm with nemit_box_ret (emit_native_ops_calls.kai:673): same symbols and types, and nemit_widen_i32_i64 is exactly sext or zext. The only difference is the Console row, and the caller already has it. The import exists, so there is no cycle. Net of the doc line needed to make the survivor pub. Codegen.
- **Second judge** (remove, net 25, risk low): The arms match nemit_box_ret, and nemit_widen_i32_i64(r, 1/0) is exactly llvm_build_sext/zext to i64. emit_native_term already imports ops_calls. The survivor needs pub and #[doc].

## `stage2/compiler/emit_native_trmc.kai`

### 221-228  net 7, risk low, duplicate-logic
- **Claim** (P64-21, X1-duplicate, 221-228): Inlines 'free the _arm_ru token and reset it to null', which is exactly nemit_arm_token_free.
  - Evidence: Same kaix_reuse_free call on nemit_load_reg(ntrmc_armru_reg()) followed by the same null store as lines 137-147.
  - Copy that stays: stage2/compiler/emit_native_trmc.kai:137
  - Defence: Same kaix_reuse_free call on the armru register and the same null store as nemit_arm_token_free in the same module. The emitted IR is identical. Keep the comment at 220.
- **Second judge** (remove, net 7, risk low): The inline reuse_free and null store in ntrmc_cons_step emit the same calls in the same order as nemit_arm_token_free, which is in the same file.

### 484-491  net 7, risk low, duplicate-logic
- **Claim** (P64-22, X1-duplicate, 484-491): A second inline copy of nemit_arm_token_free in nemit_trmc_apply.
  - Evidence: Identical call and null store.
  - Copy that stays: stage2/compiler/emit_native_trmc.kai:137
  - Defence: Identical to nemit_arm_token_free, same module. Keep the comment at 479-483, which explains why the free is needed on this exit.
- **Second judge** (remove, net 7, risk low): Same sequence in nemit_trmc_apply; a call to nemit_arm_token_free emits identical IR. Keep the comment explaining why the token is freed there.

## `stage2/compiler/emit_reuse.kai`

### 493-499  net 5, risk low, duplicate-logic
- **Claim** (X-identical-kai-80, X1-duplicate, 493-499): rd_is_reuse_marker is plt_is_reuse
  - Evidence: emit_reuse already reaches perceus_lend.
  - Copy that stays: stage2/compiler/perceus_lend.kai:278
  - Defence: Identical to plt_is_reuse; no cycle. The comment can move.
- **Second judge** (remove, net 6, risk low): rd_is_reuse_marker and plt_is_reuse are identical predicates over MkReuseVariant and MkReuseCons. emit_reuse can import perceus_lend without a cycle. The survivor needs pub(pkg) and #[doc].

## `stage2/compiler/emit_shared_alias.kai`

### 127-303  net 169, risk medium, duplicate-logic
- **Claim** (P64-9, C3-bloat, 127-182): The same 27-line essay appears twice in a row, followed by a #[doc] that is a dashed, truncated copy of it. It also narrates history (a 'used to hand-roll' audit and a commit hash).
  - Evidence: Lines 127-153 and 155-181 are identical; line 182 is doc("---... Shared structural map over ExprKind. Background ... see…"). Keep about 8 lines: single point of structural recursion, f is one-level.
  - Defence: The essay is duplicated verbatim and the doc string is a truncated copy. The invariant worth keeping (single structural recursion, f applies to direct children only) fits in about 8 lines, plus a one-line doc.
- **Claim** (X-dups-compiler-2-6, C3-bloat, 127-182): The history essay about the shared structural map is pasted twice (from 127 and again from 155), with a garbled #[doc] after it. It cites a commit hash and claims to be the single point of structural recursion, which is false.
  - Evidence: grep shows '# Shared structural map over ExprKind.' and 'Background (Full prerequisite 0.1...)' at both 127/129 and 155/157. Six full copies of the mapper exist in the tree. It goes away with the previous finding.
  - Defence: The essay is pasted twice verbatim, cites a commit hash and describes history. The only durable point (scope-aware passes handle binding nodes themselves) is implied by the ast_map.kai header. Line 182 goes entirely if claim 5 lands; on its own a pub fn still needs a one-line #[doc].
- **Claim** (X-dups-compiler-1-6, C3-bloat, 127-154): The 'Shared structural map' comment block is written twice in a row (127-154 and 155-181)
  - Evidence: The two blocks repeat the same text. It cites commit 7bd5a68 and history, and claims to be the single point of structural recursion although five other copies of the mapper exist.
  - Copy that stays: stage2/compiler/ast_map.kai:1
  - Defence: Verbatim repeat of lines 155-181, so no invariant is lost. Does not overlap 1-1.
- **Claim** (X-comments-history-1, C3-bloat, 127-154): 'Shared structural map' essay pasted twice back to back; drop the first copy
  - Evidence: lines 127-153 are repeated verbatim at 155-181
  - Copy that stays: stage2/compiler/emit_shared_alias.kai:155
  - Defence: Scripted comparison: first copy is identical to 155-181, which stays above the #[doc] and map_expr_kind.
- **Claim** (X-dups-compiler-1-1, X1-duplicate, 155-303): map_expr_kind and its 8 map_* helpers duplicate the prc_map_* family
  - Evidence: Normalised diff against ast_map shows only a variable rename in SAssign and surface_map(sf,f) in place of surface_rebuild(sf,map(surface_children(sf),f)), which is equivalent for pure f. ast_map imports only ast and ast_build, so there is no cycle. Callers (resume_segment, closure_spec*, desugar_*, default_sites, migrate, tycon_pat) switch to prc_map_*.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Diffed all 9 helpers against ast_map: only binder renames, plus surface_map(sf,f) versus surface_rebuild(surface_children), which agree for pure f (read all three in ast_build). ast_map imports only ast and ast_build, so no cycle. External users to rename include closure_spec_emit:708 (map_stmt_exprs), resume_segment, default_sites, migrate and tycon_pat. No tool, Makefile or CI reference to the names. Checked by reading, not compiling.
- **Claim** (X-dups-compiler-2-5, X1-duplicate, 183-303): map_expr_kind and its map_* helpers are one more copy of ast_map.kai. Its doc attribute at line 182 is a garbled banner dump and goes with it.
  - Evidence: Arms identical to prc_map_expr_kind. External users (closure_spec, closure_spec_emit, default_sites, desugar_alias, desugar_mangle, migrate, resume_segment, tycon_pat, plus rewrite_alias in this file) only need renames to prc_map_* and an import.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Identical arms to ast_map (one binder is named eref). The pub symbols are compiler-internal, not stdlib API. Users of map_expr_kind, map_opt_expr, map_stmt_exprs and map_opt_return_exprs are closure_spec, closure_spec_emit, default_sites, desugar_alias, desugar_mangle, migrate, resume_segment, tycon_pat and this file. Only tycon_pat already imports ast_map, so about eight new imports. No cycle.
- **Second judge** (remove, net 170, risk medium): The essay is pasted twice with a garbled #[doc]. map_expr_kind matches prc_map_expr_kind arm for arm; ESurface via surface_map equals surface_rebuild over the mapped children, in the same field order. ast_map creates no cycle. External users of map_expr_kind, map_opt_expr, map_stmt_exprs and map_opt_return_exprs must be renamed, including the selective import in migrate.
- **Second judge** (remove, net 168, risk low): The essay is pasted twice with a garbled #[doc] after it, and map_* equals prc_map_* by token diff (ESurface is equivalent; SAssign differs only by a variable name). Rename the callers in closure_spec, closure_spec_emit, default_sites, desugar_alias, desugar_mangle, migrate (selective import), resume_segment, tycon_pat and rewrite_alias_* and add the ast_map imports. No callers outside stage2/compiler and no cycle. surface_map may become dead once K302 lands too (not counted).
- **Second judge** (remove, net 169, risk low): Lines 127-303 hold a doubled history essay, a garbled #[doc] and a second structural mapper equivalent to prc_map_expr_kind (ESurface differs only in route, same result for pure f). Every external user (map_expr_kind, map_opt_expr, map_stmt_exprs, map_opt_return_exprs) has a public prc_ twin, and ast_map creates no cycle. About 177 lines go, minus up to 8 imports. surface_map stays because other modules use it.

## `stage2/compiler/emit_shared_fv.kai`

### 353-394  net 39, risk low, duplicate-logic
- **Claim** (P67-5, X1-duplicate, 353-394): pat_bindings, pat_bindings_loop and pfield_bindings_loop repeat pat_binders, pat_binders_list and pat_binders_pfields arm for arm. Callers are in fv, lams (418, 465) and unused_diag.kai:208.
  - Evidence: modules_homes.kai:436-470 has the same arms in the same cons order. emit_tcrec_live.kai already imports modules_homes, and modules_homes imports no emit_shared module.
  - Copy that stays: stage2/compiler/modules_homes.kai:438
  - Defence: modules_homes.pat_binders (438-469) matches arm for arm, including cons order and the PList rest on acc1. The import closure of modules_homes reaches no emit_shared or unused_diag module, so no cycle. The one-argument tree_children.pat_binders is not imported directly by fv, lams or unused_diag. Net is 42 minus 3 new imports.
- **Second judge** (remove, net 39, risk low): pat_bindings and its two loops match modules_homes.pat_binders arm for arm with the same accumulation order. No cycle. emit_shared_fv, emit_shared_lams and unused_diag need the import and renamed calls. tree_children.pat_binders is a different, one-argument function.

### 487-488  net 2, risk low, duplicate-logic
- **Claim** (P67-6, X1-duplicate, 487-488): locals_have is the same membership test as local_among in this file.
  - Evidence: Both test whether local_eq holds for any element of a [LocalId]. The only external caller of locals_have is unused_diag.kai:92.
  - Copy that stays: stage2/compiler/emit_shared_fv.kai:149
  - Defence: Same membership test as the pub local_among in this file. The only caller, unused_diag.kai:92, needs a rename only.
- **Second judge** (remove, net 3, risk low): locals_have and local_among are the same short-circuit membership test. locals_have has one caller, unused_diag, which already imports this module.

## `stage2/compiler/emit_shared_rows.kai`

### 58-62  net 4, risk low, duplicate-logic
- **Claim** (P68-9, X1-duplicate, 58-62): entry_row_labels inlines the RowExpr match that row_label_syms implements just above.
  - Evidence: Lines 46-50 and 58-62 have the same three arms.
  - Copy that stays: stage2/compiler/emit_shared_rows.kai:46
  - Defence: Identical three arms to row_label_syms in the same file.
- **Second judge** (remove, net 4, risk low): The inline match in entry_row_labels is identical to row_label_syms just above it.

### 139-142  net 4, risk low, duplicate-logic
- **Claim** (P68-11, X1-duplicate, 139-142): effect_in_row nearly repeats core_types.effect_among.
  - Evidence: core_types.kai:438 is the same recursive membership test with arguments swapped. One difference: it also requires sym_raw(s) >= 0 and compares raw values, while effect_in_row uses sym_same.
  - Copy that stays: stage2/compiler/core_types.kai:438
  - Defence: effect_among differs only for negative raw ids. Derived ids are folded non-negative and core ids are positive, and the add_missing_effects inputs are declared effect ids. core_types is already imported.
- **Second judge** (remove, net 5, risk low): effect_among adds only a guard against unsettled ids. The elements tested here come from core_effect_id and from collected declared effect ids, which are settled. core_types is already imported.

## `stage2/compiler/escapes.kai`

### 41-58  net 13, risk low, duplicate-logic
- **Claim** (P70-24, X1-duplicate, 41-58): esc_hex_digit plus a six-branch esc_hex_letter ladder to produce A-F.
  - Evidence: fmt_writer.kai:401-406 does the same with string_slice("abcdef", d - 10, 1), and kir_c_core.kai:66 with a single slice. One `string_slice("ABCDEF", ...)` branch replaces the ladder.
  - Copy that stays: stage2/compiler/fmt_writer.kai:401
  - Defence: Callers pass only v<16 or v%16, so a single string_slice("ABCDEF", d - 10, 1) gives identical output. stage1 has its own copy.
- **Second judge** (remove, net 19, risk low): The named survivor, fmt_hex_digit, is lowercase and would change behaviour. util.json_hex_digit is uppercase and matches esc_hex_digit over 0-15, and escapes already imports compiler.util. Delete both helpers and call it from esc_hex_render.

## `stage2/compiler/evidence.kai`

### 97-104  net 7, risk low, duplicate-logic
- **Claim** (P88-22, X1-duplicate, 97-104): obl_is_effect_declared copies infer_env.is_effect_declared.
  - Evidence: evidence.kai:97-104 vs infer_env.kai:205-214; evidence.kai already imports compiler.infer_env (line 40). The copy adds a sym_raw(eff) >= 0 guard that must be preserved.
  - Copy that stays: stage2/compiler/infer_env.kai:205
  - Defence: Same walk as infer_env.is_effect_declared, which evidence.kai already imports. Keep the sym_raw >= 0 guard at the two call sites (lines 143 and 566).
- **Second judge** (remove, net 7, risk low): infer_env.is_effect_declared is pub(pkg) and already imported. The only difference is the sym_raw(eff) >= 0 guard, which must be kept at the two call sites.

### 260-494  net 145, risk medium, duplicate-logic
- **Claim** (P70-1, X1-duplicate, 260-494): obl_walk and its helpers (obl_walk2, list, arms, fields, elems, stmts, clauses) hand-roll the ExprKind position walk that compiler.expr_positions provides. Only ECall and EHandle need their own arms; the rest can fold over xp_children.
  - Evidence: expr_positions.kai:1-13 calls itself the single description of sub-expression positions and says walkers keep arms only for special variants. evidence_scan.kai:76 already uses xp_children. The copy ends in '_ -> acc' and has diverged: it omits ELambda and ERegionBlk (see P70-B1).
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: xp_children (expr_positions.kai) keeps the same child order as the hand walk for every shared variant; only ECall and EHandle need their own arms. obl_walk's signature (used by evidence_inject) stays. No cycle, since evidence imports evidence_scan, which already imports expr_positions. The fold changes dump output only by fixing P70-B1. The same commit must delete tools/baselines/walker-catchall/evidence.kai__obl_walk, or that ratchet fails on a stale entry.
- **Second judge** (keep, net 0, risk high): Folding over xp_children changes behaviour. obl_walk skips ELambda and ERegionBlk through `_ -> acc`, while xp visits them. For EHandle it walks init, clauses, return, then body under a pushed frame, whereas xp puts body before clauses, which changes obligation order.
- **Second judge** (remove, net 145, risk medium): Holds only if explicit stop arms are kept for ELambda and ERegionBlk. Today's `_ -> acc` covers ERegionBlk, so the claim's 'only ECall and EHandle' would start collecting obligations inside `region` blocks, changing evidence params (ABI). ECall keeps its classify-then-callee-then-args order. EHandle keeps its own arm: it walks init, clauses, return, then body, pushing a frame for the body only, unlike xp order. Every other position matches xp_positions order. No import cycle. The same commit must delete tools/baselines/walker-catchall/evidence.kai__obl_walk, or the audit fails on a stale entry. The region gap may be a bug, to fix separately.
- **Second judge** (remove, net 153, risk medium): Removable, but not as worded: ECall and EHandle are not the only special arms. The current `_ -> acc` also skips ELambda and ERegionBlk, so both need explicit no-op arms. EHandle must still walk init, clauses and return under the outer stack, then the body under the new frame. All other variants visit children in the same order through xp_children (not through expr_positions roles). I wrote the replacement: about 83 lines (obl_walk, obl_walk_handle, one list helper) for 237, plus 1 import. obl_add/obl_seen/obl_same sit above the walker and stay. Delete tools/baselines/walker-catchall/evidence.kai__obl_walk in the same commit, or the audit fails on a stale entry. Not compiled.

## `stage2/compiler/evidence_inject.kai`

### 125-129  net 4, risk low, duplicate-logic
- **Claim** (P70-12, X1-duplicate, 125-129): obl_display is a hand-written map over the candidate SymIds.
  - Evidence: The body is [f(s), ...obl_display(rest)] with no other logic. evidence.kai:649 renders the same candidate list with map().
  - Defence: It is a plain map over one caller's list; no extra logic.
- **Second judge** (remove, net 5, risk low): obl_display is a plain map of a pure display function with one caller; map(cands, s => inf_tycon_display_ow(tab, owners, s)) gives the same list.

### 304-335  net 13, risk low, duplicate-logic
- **Claim** (P70-10, X1-duplicate, 304-335): Private evi_nth_or, evi_isort/evi_iinsert, evi_isum and evi_count_gt re-implement or wrap stdlib nth, sort, foldl and count. The comment 'the bundle has no Int sort' is false.
  - Evidence: stdlib/core/list.kai:15 has nth, :431 has sort[t: Ord], :70 has sum. The compiler already calls sort(members) at const_pattern.kai:437.
  - Copy that stays: stdlib/core/list.kai:431
  - Defence: stdlib nth, sort and count cover these, and the compiler already calls sort and nth with no extra import, so the 'no Int sort' comment is false. nth returns Option, so wrap it in unwrap_or. I found no existing sum() call in stage2, so inline the foldl rather than rely on the two-bound sum under kaic1.
- **Second judge** (remove, net 13, risk low): nth plus unwrap_or matches evi_nth_or because the index is clamped to the list. sort on Int gives the same result as the insertion sort, and foldl and count can be inlined. These feed only the arity statistics report, and the 'no Int sort' comment is false.

### 337-341  net 5, risk low, duplicate-logic
- **Claim** (P70-11, X1-duplicate, 337-341): evi_has_sym re-implements core_types.effect_among.
  - Evidence: core_types.kai:438-441 is pub(pkg) with the same recursion and the same 'absent id matches nothing' guard. evidence_scan.kai:56 already uses it.
  - Copy that stays: stage2/compiler/core_types.kai:438
  - Defence: effect_among (core_types.kai, pub(pkg)) has the identical guard and recursion. It needs an added import of core_types, with no cycle.
- **Second judge** (remove, net 5, risk low): sym_same is raw equality, so evi_has_sym is exactly core_types.effect_among, including the unsettled guard. It needs an added import of compiler.core_types, which creates no cycle.

## `stage2/compiler/evidence_scan.kai`

### 116-119  net 4, risk low, duplicate-logic
- **Claim** (P70-16, X1-duplicate, 116-119): obl_alias_seen is a hand-written `any` over LocalIds.
  - Evidence: It returns true if local_raw(h) == local_raw(key) for any element. The single caller is line 113, and `any` is already used at line 136.
  - Defence: Equivalent to any() with a local_raw comparison. The replacement must not use local_eq, which rejects the 0 (local_none) key used for bare handlers.
- **Second judge** (remove, net 4, risk low): Exactly any(seen, h => local_raw(h) == local_raw(key)): same short-circuit and same result on the empty list. There is one caller, obl_alias_add. Keep the local_raw comparison, because key can be local_none().

## `stage2/compiler/exhaust.kai`

### 86-93  net 4, risk low, duplicate-logic
- **Claim** (P70-18, X1-duplicate, 86-93): x_rows re-implements the guard test of x_unguarded (None or literal true) across two arms.
  - Evidence: x_unguarded at lines 41-47 is the same predicate. One arm with `if x_unguarded(g)` covers both.
  - Copy that stays: stage2/compiler/exhaust.kai:41
  - Defence: The two arms are exactly x_unguarded(g), same order and result.
- **Second judge** (remove, net 4, risk low): x_unguarded is None or EBool(true), the same test as the arms of x_rows. They collapse to one arm that conses [p] when x_unguarded(g). Same file, same order.

### 481-491  net 11, risk low, duplicate-logic
- **Claim** (P70-21, X1-duplicate, 481-491): xh_take and xh_drop re-implement the list take and drop.
  - Evidence: The compiler already uses stdlib take/drop (import_cycles.kai:92, infer_synth.kai:918). The semantics match for n <= 0 and for short lists.
  - Copy that stays: stdlib/core/list.kai
  - Defence: Private, with one call site each. stdlib take/drop match for n <= 0 and short lists, and the compiler already uses them unimported.
- **Second judge** (remove, net 12, risk low): xh_take and xh_drop behave like core take and drop, including n <= 0 and short lists. Other compiler modules already call take and drop bare. There is one call site each, in x_under.

## `stage2/compiler/extern_fn_types.kai`

### 137-137  net 1, risk low, duplicate-logic
- **Claim** (P70-29, X1-duplicate, 137-137): fn_exports duplicates infer_export.fn_is_c_export_in.
  - Evidence: infer_export.kai:19-20 is pub with the identical body is_some(mint_export(sym_mint(tab, fnid_sym(f)))). ffi_callback_check already uses it.
  - Copy that stays: stage2/compiler/infer_export.kai:19
  - Defence: Body is identical to the pub fn_is_c_export_in. infer_export's imports do not lead back to extern_fn_types (imported only by driver_kinds and driver_mono). The new import eats most of the gain.
- **Second judge** (remove, net 1, risk low): The body is identical to infer_export.fn_is_c_export_in. infer_export does not reach extern_fn_types, so there is no cycle, and its pub names do not collide. One import is added and the two call sites are renamed.

## `stage2/compiler/ffi_layout_check.kai`

### 50-55  net 6, risk low, duplicate-logic
- **Claim** (P73-5, X1-duplicate, 50-55): Private `distinct` re-implements the order-preserving dedup `list_uniq` from compiler.util, which the file already imports. Line 107 can call `list_uniq(map(cs, header_of))`.
  - Evidence: util.kai:128 `pub fn list_uniq(xs: [a]) : [a]` removes later duplicates using `==` and keeps first-occurrence order; `distinct` is only called at line 107 with an empty `seen`.
  - Copy that stays: stage2/compiler/util.kai:128
  - Defence: list_uniq (util.kai:128, pub) keeps first occurrence using ==, which is the same behaviour as distinct with an empty seen. compiler.util is already imported, so no cycle arises. The only call is at line 106.
- **Second judge** (remove, net 6, risk low): distinct with an empty seen list keeps first occurrences using ==, which is what list_uniq does. compiler.util is already imported and there is one call site.

## `stage2/compiler/fmt.kai`

### 610-617  net 7, risk low, duplicate-logic
- **Claim** (P73-14, X1-duplicate, 610-617): The EBlock arm of fmt_fn_body_at_margin is a copy of fmt_block_rest after emitting `{`. It can be `fmt_block_rest(stmts, tail, fmt_emit(s, "{"))`.
  - Evidence: Lines 611-617 emit `{`, newline, indent in, fmt_block_inner, indent out, `}`. fmt_expr.kai:930-936 does newline, indent in, fmt_block_inner, indent out, `}`, and is already used at line 629.
  - Copy that stays: stage2/compiler/fmt_expr.kai:930
  - Defence: The arm is step for step fmt_block_rest after emitting '{'. fmt_block_rest is pub(pkg), already called from fmt.kai:629, so no new cycle. Eight lines become one.
- **Second judge** (remove, net 7, risk low): After emitting the brace, the arm repeats fmt_block_rest step for step: newline, indent in, block_inner, indent out, closing brace. fmt_block_rest is pub(pkg) and fmt.kai already imports fmt_expr and calls it.

## `stage2/compiler/fmt_form.kai`

### 52-62  net 8, risk low, duplicate-logic
- **Claim** (P76-4, X1-duplicate, 52-62): fmt_params is another copy of the separator loop (fmt_pat_list, lines 312-322).
  - Evidence: Same three arms: empty, singleton, head followed by ", " and recursion.
  - Copy that stays: stage2/compiler/fmt_form.kai:312
  - Defence: Same loop. fmt.kai:893 calls it, so keep it as a wrapper over the generic helper from P76-3. The claimed keep_copy fmt_pat_list cannot serve [Param].
- **Second judge** (remove, net 8, risk low): Same three-arm separator loop with ", " and the same emit order. fmt_pat_list is Pattern-typed, so this depends on the generic fmt_sep helper introduced under K372, which is charged there. No existing separator helper was found in fmt_*. fmt_params stays as a short pub(pkg) wrapper.

### 100-110  net 8, risk low, duplicate-logic
- **Claim** (P76-5, X1-duplicate, 100-110): fmt_row_labels is another copy of the separator loop, with " + ".
  - Evidence: Same three arms as fmt_pat_list and fmt_params.
  - Copy that stays: stage2/compiler/fmt_form.kai:312
  - Defence: Same loop with " + ". Callers are in fmt.kai and fmt_form.kai, so keep a wrapper over the generic helper. fmt_pat_list cannot be the survivor.
- **Second judge** (remove, net 8, risk low): Same loop with " + ". It depends on the fmt_sep helper charged to K372. fmt_row_labels stays as a short pub(pkg) wrapper.

### 311-334  net 8, risk low, duplicate-logic
- **Claim** (P76-3, X1-duplicate, 311-334): fmt_pat_list and fmt_pfields are the same emit-each-with-separator loop (also copied as fmt_params and fmt_row_labels); one generic fmt_sep(xs, sep, emit, s) covers all four.
  - Evidence: Lines 312-322 and 324-334 differ only in the element emitter; 52-62 and 100-110 have the same shape.
  - Defence: fmt_pat_list and fmt_pfields have the same three arms and differ only in the emitter. fmt_pat_list is typed [Pattern], so a new generic helper (about 11 lines) plus two wrappers is needed. That makes the net about 8, not 12. The helper is charged here.
- **Second judge** (remove, net 8, risk low): fmt_pat_list and fmt_pfields are the same loop apart from the item emitter. A generic fmt_sep(xs, sep, emit, s), about 10 lines and counted here, covers all four loops without flags and keeps the order of output.

## `stage2/compiler/fmt_layout.kai`

### 470-474  net 5, risk low, duplicate-logic
- **Claim** (P76-6, X1-duplicate, 470-474): anchor_reverse re-implements list_reverse; line 468 can call list_reverse.
  - Evidence: Body is the textbook accumulator reverse; list_reverse is the stdlib extern (stdlib/core/list.kai:1095) and fmt_writer.kai:159 already uses it. The only caller is line 468.
  - Copy that stays: stdlib/core/list.kai:1095
  - Defence: Plain accumulator reverse with one caller (line 468), found by git grep. list_reverse is a core builtin already used across the compiler and known to stage1.
- **Second judge** (remove, net 5, risk low): Called only with an empty accumulator, so it equals list_reverse. It has one call site.

## `stage2/compiler/fmt_shape.kai`

### 167-196  net 18, risk low, duplicate-logic
- **Claim** (P76-8, X1-duplicate, 167-196): fmt_subst_var rebuilds the full Expr record in three arms; the ELambda non-shadowing arm and the `_` arm are identical. A guard `ELambda(ps,_) if fsv_binds(ps,l) -> e` plus `Expr { ...e, kind: ... }` does the same.
  - Evidence: Lines 179-186 and 188-195 are field-for-field equal; refine_pred.kai:62 already uses `Expr { ...e, kind: prc_map_expr_kind(...) }`.
  - Defence: Expr has exactly the six listed fields. The ELambda non-shadowing arm equals the `_` arm. Match guards and `Expr { ...e }` are already used in stage2 (name_uses.kai:520, refine_pred.kai:62).
- **Claim** (X-dups-compiler-1-61, X1-duplicate, 179-186): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Claim** (X-dups-compiler-1-62, X1-duplicate, 188-195): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 20, risk low): The non-shadowing ELambda arm and the wildcard arm are identical. A guarded arm (ELambda(ps,_) if fsv_binds(ps,l) -> e) plus Expr { ...e, kind: ... } yields the same fields, so no anf_ops import is needed.

### 273-294  net 22, risk low, duplicate-logic
- **Claim** (P76-9, X1-duplicate, 273-294): fmt_args_take and fmt_args_drop re-implement the stdlib list take and drop.
  - Evidence: stdlib/core/list.kai:23-45 has the same bodies, including n <= 0 behaviour; the compiler already calls take/drop (import_cycles.kai:92). The only external caller is fmt_expr.kai.
  - Copy that stays: stdlib/core/list.kai:23
  - Defence: Core take and drop have identical bodies, including n <= 0. The compiler already calls them without an import (import_cycles.kai:92). git grep shows the only external caller is fmt_expr.kai.
- **Second judge** (remove, net 22, risk low): Identical to core take and drop, including n <= 0 and n beyond the length. The only external callers are two sites in fmt_expr.

### 777-786  net 10, risk low, duplicate-logic
- **Claim** (P76-13, X1-duplicate, 777-786): fmt_has_slash is a hand-written string_contains(pat, "/").
  - Evidence: The only caller is line 744 with i=0 and n=string_length(pat); string_contains is stdlib/core/string.kai:953.
  - Copy that stays: stdlib/core/string.kai:953
  - Defence: Single caller over the whole string. string_contains is a core extern with runtime support in stage0 and runtime/core_parse.h and is known to stage1. It is not yet used in stage2/compiler, but I found no obstacle.
- **Second judge** (remove, net 10, risk low): A scan of the whole string for '/' equals string_contains(pat, "/"). The character is ASCII, so a byte search is safe. There is one call site.

## `stage2/compiler/fmt_writer.kai`

### 323-338  net 13, risk low, duplicate-logic
- **Claim** (P76-19, X1-duplicate, 323-338): fmt_drain_rest_loop is fmt_drain_close_loop (306-321) with no upper limit.
  - Evidence: The Cmt arm bodies are identical; only the `cl >= limit` stop differs.
  - Copy that stays: stage2/compiler/fmt_writer.kai:306
  - Defence: The loops are identical except for the `cl >= limit` stop. Merging needs a no-limit sentinel or a `limit > 0 and` guard. The guard must be checked against the `close` value passed at fmt_expr.kai:966.
- **Second judge** (remove, net 13, risk low): The loop body is the same minus the cl >= limit stop. fmt_drain_rest can call fmt_drain_close_loop with a sentinel limit larger than any line number, for example the max Int, and prev 0. The limit must not be 0, which would stop at once.

### 345-378  net 8, risk low, duplicate-logic
- **Claim** (P76-20, X1-duplicate, 345-378): fmt_drain_trailing_after and fmt_drain_trailing_between have the same body apart from the predicate on the comment line.
  - Evidence: Both emit "  #" + text and drop the head comment when is_tr and a line condition holds (lines 349-353 and 369-373).
  - Copy that stays: stage2/compiler/fmt_writer.kai:366
  - Defence: Same emit-and-consume body. The sentinels differ: after's limit == 0 is unbounded, while between's from == 0 never matches. A merge must map them explicitly, for example with a shared emit helper.
- **Second judge** (remove, net 8, risk low): The bodies differ only in the predicate, so a helper taking a predicate closure covers both. Neither may simply call the other: limit == 0 means unbounded in one, while from == 0 means never match in the other.

### 380-388  net 3, risk low, duplicate-logic
- **Claim** (P76-21, X1-duplicate, 380-388): A hand-written printable-ASCII table plus string_slice converts a Char to a String, which `"#{c}"` or char_to_string already does.
  - Evidence: fmt_shape.kai:770 uses "#{c}"; stdlib/core/char.kai:126 exports char_to_string. The table is only used at line 388.
  - Defence: The table has one use (git grep). For 32..126, "#{c}" or char_to_string yields the same one-byte string. Only the table definition goes; the branch for non-ASCII stays. Net is 3, not 5.
- **Second judge** (remove, net 3, risk low): In the range 32..126, char_to_string(c) yields the same one-byte string as slicing the table. Only fmt_ascii_table goes; the \u{} branch for other characters must stay.

## `stage2/compiler/fn_index.kai`

### 123-126  net 2, risk low, duplicate-logic
- **Claim** (P76-27, X1-duplicate, 123-126): fnx_ufn_sig_sym repeats the match that efn_sig_of (147-150) implements.
  - Evidence: Both map Some(EFn(_,_,_,sig,_)) -> sig and None -> None; the body can be efn_sig_of(fnx_of_sym(fx, s)).
  - Copy that stays: stage2/compiler/fn_index.kai:147
  - Defence: The match is identical to the private efn_sig_of in the same module, so the body can be efn_sig_of(fnx_of_sym(fx, s)). The claimed line numbers were off.
- **Second judge** (remove, net 2, risk low): fnx_ufn_sig_sym is exactly efn_sig_of(fnx_of_sym(fx, s)), with both in the same file.

## `stage2/compiler/fnreg.kai`

### 229-312  net 70, risk medium, duplicate-logic
- **Claim** (P79-8, X1-duplicate, 229-312): body_has_lambda and its six helpers are a hand-written copy of the shared expression walker.
  - Evidence: expr_positions.xp_exists(e, false, p), already imported and used at line 334, walks every child. The only external-to-the-family caller is line 191. The copy's `_ -> false` arm also skips ERegionBlk and stmt_has_lambda skips SVar, so switching changes classification for region bodies. A region-with-lambda repro printed the right result on both backends with installed kai 0.210.2, so no miscompile was shown.
  - Copy that stays: stage2/compiler/expr_positions.kai:201
  - Defence: Compared both walkers. xp_exists(e,false,p) enters lambdas and clauses. The differences are ERegionBlk, which the copy misses, and SVar/EHandle, which body_is_effectful already excludes at line 170. Switching only disqualifies more (region with lambda). No other callers in the tree. tools/baselines/walker-catchall/fnreg.kai__body_kind_has_lambda must be deleted with it, or the audit fails on a stale entry.
- **Claim** (X-dups-compiler-2-14, X1-duplicate, 236-312): body_has_lambda, body_kind_has_lambda and six any_* helpers hand-roll xp_exists(e, false, is_ELambda).
  - Evidence: fnreg already uses xp_exists at line 333. The hand walker ends in `_ -> false`, so it skips ERegionBlk, EHandle and SVar initialisers. EHandle and SVar are excluded earlier by body_is_effectful. ERegionBlk is the visible gap; a small region-with-lambda program compiled and printed the right result, so no bug is claimed. The swap would add that coverage.
  - Copy that stays: stage2/compiler/expr_positions.kai:200
  - Defence: Not behaviour-identical: xp_exists also sees a lambda inside ERegionBlk, so such a fn would get a boxed rather than raw or mixed signature (codegen change, in the conservative direction). It matches the function's own 'ANYWHERE in its tree' contract, and handlers are already excluded by body_is_effectful at line 170. The only caller is fnreg.kai:191. tools/baselines/walker-catchall/fnreg.kai__body_kind_has_lambda must be deleted in the same commit.
- **Second judge** (keep, net 0, risk medium): Not equivalent. The hand walker returns false for ERegionBlk (also EHandle and SVar inits), while xp_exists enters them. body_is_effectful screens out EHandle and SVar first, but not ERegionBlk, which survives into perceus and lowering. Replacing it would change which fns get raw signatures. The hand walker may have a latent gap there, but fixing it is a behaviour change, not a cleanup.
- **Second judge** (remove, net 70, risk medium): Do NOT replace it with a bare xp_exists(body, false, is_ELambda). That would also enter ERegionBlk and could flip a scalar fn with a lambda inside `region` from a raw to a boxed signature. The exact form is: ELambda -> true; ERegionBlk -> false; otherwise any(xp_children(e), body_has_lambda). The other omissions (EHandle, SVar init) are unreachable at the only caller (fnreg.kai:191), because body_is_effectful returns None first. body_kind_has_lambda has no other user. Delete the walker-catchall baseline file for it in the same commit.
- **Second judge** (remove, net 71, risk medium): A plain xp_exists(e, false, is_ELambda) is not equivalent: the hand walker returns false for ERegionBlk, so region-wrapped lambdas would change from a raw to a boxed signature. Use a 7-line version instead: ELambda -> true, ERegionBlk -> false, `_ -> any(xp_children(e), body_has_lambda)`. The other differences (EHandle, SVar initialisers) cannot reach the only caller, classify_unbox_sig, which first rejects via body_is_effectful any inline handle or var block; ones inside a lambda already return true. body_kind_has_lambda has no other caller. Delete the walker-catchall baseline entry fnreg.kai__body_kind_has_lambda. Not compiled.

### 314-327  net 6, risk low, duplicate-logic
- **Claim** (P79-9, X1-duplicate, 314-327): param_raw_mask and any_param_unboxable are hand recursions for map and any over ty_is_unboxable_t(param_ty(p)).
  - Evidence: `map` and `any` are already used in this file (lines 221 and 345). Each has a single caller, at lines 220-221.
  - Defence: Searched the whole tree: the only callers are lines 220-221 (the other hits are lane docs). They are exactly map and any over ty_is_unboxable_t(param_ty(p)). The package is compiler-internal, not stdlib API.
- **Second judge** (remove, net 6, risk low): These are plain map and any over ty_is_unboxable_t(param_ty(p)), with the same order and short-circuit. Keeping both names as one-liners saves about 6 lines, less than claimed.

### 368-379  net 10, risk low, duplicate-logic
- **Claim** (P79-11, X1-duplicate, 368-379): mo_eq has the same semantics as home_dup.home_eq (equality on two Option[String] homes).
  - Evidence: Both are None/None true, Some(x)/Some(y) x == y, otherwise false. mo_eq callers are in proto_resolve, protos_find_impl and protos_registry. home_eq is used by protos_check.
  - Copy that stays: stage2/compiler/home_dup.kai:58
  - Defence: home_eq (home_dup.kai:58, pub(pkg)) has identical truth table. fnreg already reaches home_dup through infer_state and home_dup does not reach fnreg, so the import adds no cycle. The callers in proto_resolve, protos_find_impl and protos_registry need the import and a rename.
- **Second judge** (remove, net 10, risk low): mo_eq and home_dup.home_eq give the same truth table on Option[String]. proto_resolve, protos_find_impl and protos_registry would import home_dup: no cycle and no pub name collision. The three added imports are subtracted.

### 437-445  net 8, risk low, duplicate-logic
- **Claim** (P79-12, X1-duplicate, 437-445): body_is_proto_dispatch_local is a copy of emit_shared_rows.proto_dispatch_marker_in, justified by an import cycle.
  - Evidence: The bodies are identical. emit_shared_rows.kai has no import of fnreg (its imports are lines 3-17), so fnreg can likely import it, or the function can live in fnreg. A transitive cycle was not ruled out by a build.
  - Copy that stays: stage2/compiler/emit_shared_rows.kai:253
  - Defence: Bodies are identical. I computed the transitive import graph: emit_shared_rows does not reach fnreg, so the cycle reason no longer holds (the comment names emit_shared, which no longer exists as a module). Its only caller is line 168.
- **Claim** (X-identical-kai-62, X1-duplicate, 437-445): body_is_proto_dispatch_local copies proto_dispatch_marker_in; its comment blames a cycle with an emit_shared module that does not exist
  - Evidence: No emit_shared.kai; emit_shared_rows and fnreg do not reach each other, so fnreg can import it.
  - Copy that stays: stage2/compiler/emit_shared_rows.kai:253
  - Defence: Identical to proto_dispatch_marker_in. No emit_shared module exists and fnreg can import emit_shared_rows without a cycle, though it is a low-to-emitter layering step. Only caller is fnreg:168.
- **Second judge** (remove, net 10, risk low): The body is identical to proto_dispatch_marker_in. emit_shared_rows does not reach fnreg in the import graph, so the cycle claimed by the comment does not exist. No pub name collides. One import is added and the call site renamed.

### 458-470  net 13, risk low, duplicate-logic
- **Claim** (P79-14, X1-duplicate, 458-470): string_starts_with_q and starts_with_loop reimplement the core string starts_with.
  - Evidence: stdlib/core/string.kai:58 defines starts_with, and the compiler already calls it (builtins.kai:269, module_table.kai:82, driver_policy.kai:252). The copy is used by emit_native_ops_calls, fn_index, ncore_index and kir_c_ops_calls.
  - Copy that stays: stdlib/core/string.kai:58
  - Defence: Core starts_with is string_has_at(s,prefix,0), the same byte-prefix test, and the compiler already calls it (builtins.kai, module_table.kai). About 20 call sites in other compiler modules need renaming. No use through strings or emitted C.
- **Second judge** (remove, net 13, risk low): The byte loop matches core starts_with (memcmp at offset 0), including an empty prefix and a prefix longer than the string. The other callers are pure renames; outside the compiler the name appears only in docs and a stage1 comment.

### 471-476  net 5, risk low, duplicate-logic
- **Claim** (P79-15, X1-duplicate, 471-476): row_empty duplicates infer_glue.inf_row_empty.
  - Evidence: Both build Row with empty labels, no tail and no alias. fnreg already imports infer_glue. The other users of row_empty are const_pattern.kai:343 and 351.
  - Copy that stays: stage2/compiler/infer_glue.kai:290
  - Defence: inf_row_empty (infer_glue.kai:290, pub(pkg)) builds the same Row. infer_glue does not reach fnreg. const_pattern.kai:343 and 351 need the import.
- **Second judge** (remove, net 5, risk low): row_empty is byte-identical to infer_glue.inf_row_empty. fnreg already imports infer_glue. Callers are fnreg:536 and const_pattern:343,351; const_pattern needs one new import, and no cycle results.

## `stage2/compiler/handler_alias.kai`

### 109-129  net 6, risk low, duplicate-logic
- **Claim** (P79-24, X1-duplicate, 109-129): expr_mentions/positions_mention and expr_reads_local/positions_read are two hand-written any-walks.
  - Evidence: Each is xp_exists(e, false, pred) with a one-line predicate (EName text match, or ELocal id match). xp_exists walks the same positions as xp_positions, per its doc.
  - Copy that stays: stage2/compiler/expr_positions.kai:201
  - Defence: xp_exists(e,false,pred) covers the same positions as xp_positions, including handler clauses and region blocks. The two pub(pkg) names stay as one-liners; only the list recursions and the match go. expr_positions is already imported.
- **Second judge** (remove, net 6, risk low): Both walks are pure any-searches over the positions xp_exists(e,false,p) visits, including lambdas and clauses; expr_positions is already imported. EName and ELocal are leaves, so the results match. The symid baseline key expr_mentions should stay attached to the same function.

### 240-243  net 4, risk low, duplicate-logic
- **Claim** (P79-25, X1-duplicate, 240-243): hc_has duplicates util.list_has.
  - Evidence: Same recursion over [String], and compiler.util is already imported.
  - Copy that stays: stage2/compiler/util.kai:112
  - Defence: Same recursion as util.list_has, and compiler.util is already imported. hc_has is private.
- **Second judge** (remove, net 5, risk low): hc_has behaves exactly like util.list_has, same argument order, and handler_alias already imports util. It is used only in hc_uncovered.

### 318-411  net 86, risk low, duplicate-logic
- **Claim** (P79-26, X1-duplicate, 318-411): holds_handle and its ten helpers are an exhaustive copy of the shared walker.
  - Evidence: xp_exists(e, false, p) with p true on EHandle visits the same children, including lambda bodies and SVar initialisers. expr_positions is already imported. Callers are resume_segment.kai:407 and default_sites.kai:282.
  - Copy that stays: stage2/compiler/expr_positions.kai:201
  - Defence: Compared arm by arm with xe_kind: same children, including lambda bodies, region blocks and SVar initialisers; EHandle returns true before clauses matter. The shared walker is itself exhaustive, so no safety from constructor exhaustiveness is lost. Callers only use holds_handle.
- **Claim** (X-dups-compiler-2-13, X1-duplicate, 318-411): holds_handle and its helper walkers are xp_exists(e, false, is_EHandle).
  - Evidence: expr_positions.kai xp_exists with inline=false walks every position, including lambda, clause and return bodies. holds_handle returns true on EHandle and otherwise ORs all children, the same predicate. pair_holds, call_holds, arms_hold, stmts_hold and the rest are private to this walk.
  - Copy that stays: stage2/compiler/expr_positions.kai:200
  - Defence: xp_exists with inline=false visits every child holds_handle does, including lambda, clause and return bodies, and the result is a Bool so order is irrelevant. All the pair_holds, any_holds and stmts_hold helpers are used only inside this file's walk. holds_handle callers (resume_segment, default_sites) keep the same signature. expr_positions does not reach handler_alias.
- **Second judge** (remove, net 85, risk low): holds_handle and its private helpers match xp_exists(e,false,is_EHandle) arm for arm, including SAssert messages, clauses and surface children. Both are exhaustive, so a new constructor still breaks the build in xe_kind. A small is_handle predicate is needed. Callers in default_sites and resume_segment are unchanged.
- **Second judge** (remove, net 86, risk low): holds_handle is exhaustive and visits exactly the positions xp_exists(e, false, p) does, including SVar init, lambda bodies, handler clauses and region blocks. It is a pure yes/no scan, so it is equivalent to an EHandle predicate. All helpers are used only inside lines 319-411. Keep the holds_handle name for its callers in resume_segment and default_sites. expr_positions is already imported.
- **Second judge** (remove, net 87, risk low): holds_handle is exhaustive and matches xp_exists(e, false, p) position for position, including ELambda, handler clauses, SVar and ERegionBlk. It is pure and short-circuits the same way. handler_alias already imports expr_positions. The ten helpers have no users outside this block; the two external callers use only holds_handle. The replacement is holds_handle plus a small is_handle predicate, about 7 lines for 94.

## `stage2/compiler/home_dup.kai`

### 451-453  net 2, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-87, X1-duplicate, 451-453): hom_with_kind is a synonym of anf_ops.with_kind
  - Evidence: Identical body.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Identical to anf_ops.with_kind; no cycle. Call sites need renaming. Net of function and blank line minus one import.
- **Claim** (P79-31, X1-duplicate, 451-452): hom_with_kind duplicates anf_ops.with_kind.
  - Evidence: Both rebuild Expr with a new kind and the same line, col, ty, mode and site. Private copies also exist in migrate.kai:147 and refine_types.kai:223. anf_ops imports only early modules; no cycle check by build.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Same construction as anf_ops.with_kind (pub). The import graph shows neither home_dup nor anf_ops reaches the other, so there is no cycle. Three call sites need renaming plus one import line.
- **Second judge** (remove, net 2, risk low): Identical to anf_ops.with_kind. anf_ops imports only ast and marks, so there is no cycle. home_dup needs the import; there are two call sites.

## `stage2/compiler/impl_identity.kai`

### 124-139  net 13, risk low, duplicate-logic
- **Claim** (P79-33, X1-duplicate, 124-139): reg_with_target_ids rewrites out the whole ProtocolReg construction that reg_with_impls performs.
  - Evidence: All 11 fields match lines 143-155, so the body is reg_with_impls(reg, map(reg.impls, p => pir_stamp(p, homes))).
  - Copy that stays: stage2/compiler/impl_identity.kai:142
  - Defence: Compared all 11 fields with reg_with_impls, including build_impl_index and pid_with_impls on the same impls list; they are identical.
- **Second judge** (remove, net 13, risk low): After stamping the impls, the construction is identical to reg_with_impls in the same module, including impl_index and ids. The body becomes reg_with_impls(reg, map(reg.impls, ...)).

### 329-336  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-63, X1-duplicate, 329-336): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 6, risk low): expr_renamed copies every Expr field and replaces only kind, which is anf_ops.with_kind(e, kind_renamed(e.kind, rs)). The import creates no cycle.

## `stage2/compiler/import_cycles.kai`

### 40-53  net 8, risk low, duplicate-logic
- **Claim** (P79-36, X1-duplicate, 40-53): index_of_string/index_from, nth_string and dedup_strings reimplement core list operations; index_of_string only forwards to index_from with 0.
  - Evidence: stdlib/core/list.kai has nth (line 15), index_of (line 98) and uniq (line 250). dedup_strings output is sorted at once (line 13), so its reversed order does not matter. nth and index_of return Option, so call sites need an unwrap.
  - Copy that stays: stdlib/core/list.kai:250
  - Defence: Helpers are private; core list has index_of (predicate, Option), nth and uniq, and order does not matter because the result is sorted. No compiler module calls uniq today, so its Eq bound under a kaic1 boot is unverified; hence medium.
- **Second judge** (remove, net 8, risk low): dedup_strings can use util.list_uniq (already imported; order is irrelevant because the result is sorted). nth_string is unwrap_or(nth(..), ""). Keep index_of_string: index_of takes a predicate and a same-named compiler function exists in closure_spec_emit.

### 66-71  net 5, risk low, duplicate-logic
- **Claim** (P79-37, X1-duplicate, 66-71): An inline match lambda repeats chunk_home.
  - Evidence: chunk_home (lines 107-109) returns the same field, so this is map(chunks, chunk_home).
  - Copy that stays: stage2/compiler/import_cycles.kai:107
  - Defence: chunk_home at lines 107-109 does the same single-constructor match, in the same module.
- **Second judge** (remove, net 5, risk low): The inline match lambda is exactly chunk_home in the same file, so map(chunks, chunk_home) is equivalent.

## `stage2/compiler/index_coll.kai`

### 28-35  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-64, X1-duplicate, 28-35): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 6, risk low): The fallback arm copies all Expr fields and replaces kind, which is with_kind (or an Expr record spread). anf_ops imports only ast and marks, so there is no cycle.

## `stage2/compiler/infer_arms_vec.kai`

### 659-672  net 10, risk low, duplicate-logic
- **Claim** (P82-17, X1-duplicate, 659-672): format_ctor_candidates_loop hand-rolls string_join over a map.
  - Evidence: It concatenates `p.cname` items separated by ', ', which is string_join(map(parents, p => concat_all([p, ".", cname])), ", "), both already used in the compiler.
  - Defence: string_join(map(...), ", ") gives identical output, including the empty list, since each item contains a dot and is never empty. Both functions are already used in the compiler. The pub(pkg) wrapper stays for infer_env_exhaust.
- **Second judge** (remove, net 11, risk low): Equivalent to join_with(map(parents, p => concat_all([p, ".", cname])), ", "). No element is empty, so the separator logic matches. util is already imported.

### 827-898  net 18, risk low, duplicate-logic
- **Claim** (P82-20, X1-duplicate, 827-898): Three record-alias rewrite helpers hand-roll list map over arms, patterns and fields.
  - Evidence: rewrite_record_alias_arms, rewrite_record_alias_pat_list and rewrite_record_alias_pfields are element-wise maps with no accumulator; `map` is already used in this file (sym_names).
  - Defence: rewrite_record_alias_arms, _pat_list and _pfields are plain element-wise maps with no accumulator or effect. map is already used in this file. rewrite_record_alias_pat stays.
- **Second judge** (remove, net 18, risk low): The three helpers are plain element-wise maps with a pure rewrite, so list map gives the same output and order. Only the pub(pkg) arms entry needs to keep its name.

### 918-929  net 11, risk low, duplicate-logic
- **Claim** (P82-14, X1-duplicate, 918-929): is_catch_all_pat is identical to pat_is_catch_all_subpat.
  - Evidence: Both return true for PWild, PBind, PHole, recurse through PAs, and return false otherwise (284-292 vs 918-928), in the same file.
  - Copy that stays: stage2/compiler/infer_arms_vec.kai:284
  - Defence: is_catch_all_pat matches pat_is_catch_all_subpat arm for arm in the same file. Its only users are its own recursion and has_catch_all, which can call the other one.
- **Claim** (X-identical-kai-38, X1-duplicate, 918-928): is_catch_all_pat is pat_is_catch_all_subpat
  - Evidence: Same file, identical arms; only an inner comment differs (move it to the survivor).
  - Copy that stays: stage2/compiler/infer_arms_vec.kai:284
  - Defence: Same file, same four arms. The two-line as-pattern comment moves to the survivor.
- **Second judge** (remove, net 12, risk low): is_catch_all_pat and pat_is_catch_all_subpat have identical arms and live in the same file. There is one external use, in has_catch_all.

## `stage2/compiler/infer_call_labels.kai`

### 25-172  net 101, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-18, X1-duplicate, 25-172): collect_call_labels plus six helpers. Only ECall, ELambda, EPipe and EHandle (order) are special; the rest is a fold over xp_children.
  - Evidence: The list, arms, fields, elems, stmts and clauses helpers only thread acc through sub-expressions. xp_positions visits handle init before body, which would change label order, so keep that arm.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: Only ECall (row labels), ELambda (stops), EPipe (collect_pipe_labels) and EHandle (order) differ from a source-order fold. The helpers are used only inside this file's walk. Label order affects typing output, so the EHandle arm must stay.
- **Claim** (P109-31, X1-duplicate, 51-57): The ECall arm inlines the body of collect_pipe_labels.
  - Evidence: `match callee.ty { Some(TyFnT(_,_,row)) -> append_labels(row.labels, acc); else acc }` equals collect_pipe_labels(callee, acc), which this module already calls at line 89.
  - Copy that stays: stage2/compiler/infer_state.kai:48
  - Defence: The inlined match is identical to collect_pipe_labels(callee, acc), already called in this module at line 89. The name says pipe, but the behaviour is the same.
- **Second judge** (remove, net 110, risk medium): Only ECall, ELambda, EPipe and EHandle (body before init) differ from a left fold over xp_children; the statement, arm, field and element order matches otherwise. The ECall inline block equals collect_pipe_labels(callee, acc). Label order matters, so the EHandle arm must stay explicit.
- **Second judge** (remove, net 107, risk low): Keep explicit arms for ECall (the callee row, which is exactly collect_pipe_labels(callee, acc)), ELambda (stop), EPipe, and EHandle. EHandle walks body before init, the reverse of xp order, and label order can matter. Every other variant, ERegionBlk included, is walked in the same order as xp_children, so a fold gives identical results. Exhaustiveness stays enforced by xp_positions. Needs an expr_positions import; no cycle, since the already imported handler_alias imports it.
- **Second judge** (remove, net 130, risk low): Keep explicit arms for ELambda (no descent), ECall (its label read is exactly collect_pipe_labels(callee, acc), which covers the second claim), EPipe, and EHandle with an init (the original collects body before init, while xp_children gives init first, and label order and dedup depend on it). All other variants, including ERegionBlk, match through xp_children. I wrote it: 18 lines including the list helper, for 149, plus 1 import. No cycle: expr_positions imports only ast, ast_build and operators. Not compiled.

### 348-358  net 10, risk low, duplicate-logic
- **Claim** (P85-10, X1-duplicate, 348-358): `range_ids`/`range_ids_loop` is the same half-open int range as `int_range_list` in diag.kai.
  - Evidence: The two bodies are identical: if i >= hi then list_reverse(acc), else recurse with [i, ...acc]. infer_call_labels already imports compiler.diag, so making the diag copy pub(pkg) creates no cycle.
  - Copy that stays: stage2/compiler/diag.kai:310
  - Defence: Bodies are identical to diag.kai int_range_list. The diag copy is private and must become pub(pkg); infer_call_labels already imports compiler.diag. Callers are infer_decl_check:520 and infer_instantiate:943, which must import or already see diag.
- **Claim** (X-identical-kai-51, X1-duplicate, 348-358): range_ids_loop/range_ids duplicate int_range_list_loop/int_range_list
  - Evidence: infer_call_labels already imports diag; export int_range_list and rename callers (infer_decl_check:520, infer_instantiate:943).
  - Copy that stays: stage2/compiler/diag.kai:312
  - Defence: Same loop as int_range_list; diag imported directly. range_ids has two outside callers to rename.
- **Second judge** (remove, net 11, risk low): range_ids is identical to diag.int_range_list. Make that one pub(pkg); infer_decl_check and infer_instantiate already import diag, and diag cannot import the other direction.

## `stage2/compiler/infer_clause_holes.kai`

### 105-109  net 4, risk low, duplicate-logic
- **Claim** (X-identical-kai-54, X1-duplicate, 105-109): handle_eff_text is ref_decl_name
  - Evidence: Same two arms; type_text reachable.
  - Copy that stays: stage2/compiler/type_text.kai:51
  - Defence: Identical to ref_decl_name; no cycle. The comment only names the use.
- **Second judge** (remove, net 5, risk low): Identical to type_text.ref_decl_name, and importing type_text creates no cycle. The pinned baseline tools/baselines/symid-written-readers/infer_clause_holes.kai__handle_eff_text must be deleted with it.

### 690-693  net 2, risk low, duplicate-logic
- **Claim** (P85-11, X1-duplicate, 690-693): `eff_is_cell_effect` is identical to `eff_is_cell`, and its comment says it mirrors it. The comment also has 'legacy' and section-number narration.
  - Evidence: Both are `effect_is(s, CeState) or effect_is(s, CeReader)`. desugar_cell_access imports no infer module, so there is no cycle.
  - Copy that stays: stage2/compiler/desugar_cell_access.kai:25
  - Defence: Body is identical to desugar_cell_access.eff_is_cell. That module imports no infer module, so there is no cycle. One import line is added. Callers are infer_clause_holes:36 and infer_op_calls:125. The note on by-id versus capability dispatch could move to the infer_op_calls site.
- **Second judge** (remove, net 2, risk low): Same expression as desugar_cell_access.eff_is_cell, with no cycle from either infer_clause_holes or infer_op_calls. Both need the import, and the dispatch rationale in the comment should move to the call site.

### 744-764  net 21, risk low, duplicate-logic
- **Claim** (P85-9, X1-duplicate, 744-764): `take_first_tys` and `take_first` are monomorphic copies of the generic `list.take`.
  - Evidence: All three share the body: n <= 0 gives [], else cons the head and recurse. Compiler modules already call `take` (infer_tparam_escape.kai:107, infer_synth.kai:918). Callers of the copies only need renaming.
  - Copy that stays: stdlib/core/list.kai:23
  - Defence: stdlib list.take has the same body and is generic, and the compiler already calls it. Callers (infer_program:1109, infer_synth:779, infer_op_calls:327) only need the name changed. No string-built references found.
- **Second judge** (remove, net 21, risk low): take_first_tys and take_first are identical to the generic list.take, including n <= 0 and short lists. take is already used unqualified in the compiler.

## `stage2/compiler/infer_decl_check.kai`

### 313-369  net 26, risk medium, duplicate-logic
- **Claim** (P88-2, X1-duplicate, 313-369): DTest, DBench and DCheck arms are three copies of the same 16-argument infer_test_body call; they differ only in `ps` ([] vs ps).
  - Evidence: Compare lines 313-330, 332-349 and 351-368. One helper (or binding ps then calling once) covers all three.
  - Copy that stays: stage2/compiler/infer_decl_check.kai:351
  - Defence: Read the arms: identical apart from ps. No or-patterns are used in the repo, so the merge needs a small block_parts(d) helper plus one call, which lowers the net from 34.
- **Second judge** (remove, net 30, risk medium): The three arms differ only in ps. A local closure over the shared arguments, taking (ps, body, line, col), removes the repetition without flags. Effectful closures of this shape run with the installed kai; the compiler change itself is not built.

### 392-443  net 24, risk medium, duplicate-logic
- **Claim** (P88-3, X1-duplicate, 392-443): DProtoLaws, DImplAxiom and DConstructor arms are identical recursive infer_decl calls on `inner`.
  - Evidence: Lines 393-408, 410-425 and 427-442 match. decl_transparent_inner (ast_decl.kai:421) already yields `inner`, but it also unwraps DDerive, DUnstable, DDoc and DAttr, so a merge must keep the set of three.
  - Copy that stays: stage2/compiler/infer_decl_check.kai:393
  - Defence: Three identical recursive calls on inner. The merge must unwrap only these three variants, because decl_transparent_inner unwraps more. The helper costs some of the claimed saving.
- **Second judge** (remove, net 28, risk medium): The three wrapper arms are identical recursive infer_decl calls on inner, so one local closure taking inner serves them. Do not switch to decl_transparent_inner, which also covers DDoc, DAttr and others that currently hit the fallback.

### 1802-1807  net 6, risk low, duplicate-logic
- **Claim** (P88-8, X1-duplicate, 1802-1807): list_has_string re-implements util.list_has.
  - Evidence: util.kai:112 has an identical body and signature. infer_program.kai, the only external user (lines 321, 332, 423), imports compiler.util.
  - Copy that stays: stage2/compiler/util.kai:112
  - Defence: Same body as util.list_has. It is pub(pkg), its only external user is infer_program.kai, which imports compiler.util, and no string-built or emitted use was found.
- **Second judge** (remove, net 7, risk low): list_has_string is identical to util.list_has. infer_program already imports compiler.util; rename its 3 callers and delete the function. No hits outside stage2/compiler except docs.

### 1809-1810  net 2, risk low, duplicate-logic
- **Claim** (P88-9, X1-duplicate, 1809-1810): unique_syms is the same order-preserving SymId dedup as sym_list_unique.
  - Evidence: infer_env_exhaust.kai:418-421 (currently private; infer_decl_check already imports that module).
  - Copy that stays: stage2/compiler/infer_env_exhaust.kai:418
  - Defence: sym_same is sym_raw equality, and both keep first-occurrence order. sym_list_unique must become pub(pkg) and callers pass []; infer_decl_check already imports infer_env_exhaust.
- **Claim** (P91-10, X1-duplicate, 1809-1810): unique_syms duplicates sym_list_unique in infer_env_exhaust: order-preserving SymId dedup.
  - Evidence: sym_list_unique(xs, []) at infer_env_exhaust.kai:418-421 gives the same result. It would need pub(pkg).
  - Copy that stays: stage2/compiler/infer_env_exhaust.kai:418
  - Defence: sym_list_unique is order-preserving and sym_list_has uses sym_same, which is sym_raw equality, the same test unique_syms uses. infer_decl_check already imports infer_env_exhaust, so pub(pkg) is enough. All unique_syms callers are in infer_decl_check.
- **Second judge** (remove, net 2, risk low): Both dedup by sym_raw equality (sym_same) and keep first-occurrence order. Make sym_list_unique pub(pkg) and pass [] at the 5 calls; infer_decl_check already imports infer_env_exhaust.

## `stage2/compiler/infer_dump.kai`

### 152-272  net 82, risk medium, duplicate-logic
- **Claim** (P88-13, X1-duplicate, 152-272): Hand-written child traversal (dump_typed_exprs/arms/fis/elems/subexprs) duplicates expr_positions.xp_children. Only EBlock needs its own arm for the statement headings.
  - Evidence: expr_positions.kai:70-118 visits the same children in the same order and also the ones this copy drops (see bug P88-B1). dump_typed_stmts and dump_typed_stmt stay.
  - Copy that stays: stage2/compiler/expr_positions.kai:70
  - Defence: xp_positions visits the same children in the same order and also handle/region/unit/intrinsic ones. EBlock keeps its own arm for statement headings. infer_env already imports expr_positions, so no cycle. Dump output gains nodes, which test-dump-typed would then inspect for ' : ?'.
- **Second judge** (keep, net 0, risk medium): Not equivalent. dump_typed_subexprs ends in `_ -> ()` and does not descend into ERegionBlk, EHandle, ELitUnit, EIntrinsic or ESurface, while xp_children does. The dump output would change.
- **Second judge** (remove, net 82, risk medium): The claim that only EBlock needs an arm is false. Today's `_ -> ()` also skips EHandle, ERegionBlk, ELitUnit, EIntrinsic and ESurface. A plain fold would change --dump=typed output and could trip test-dump-typed on newly visited ' : ?' nodes. Remove only with explicit no-op arms for those five plus the EBlock arm; all other variants print children in the same order as xp_children. Delete the walker-catchall baseline file for dump_typed_subexprs.
- **Second judge** (remove, net 82, risk low): Removable, but 'only EBlock' is wrong: the current catch-all prints no children for EHandle, ERegionBlk, ELitUnit, EIntrinsic or ESurface, so five no-op arms are needed or --dump-typed output changes. With them, dump_typed_subexprs is 19 lines (was 59) and the arms, fis and elems helpers (43 lines) go; dump_typed_exprs, stmts and stmt stay. The caller passes e instead of e.kind, and 1 import is added. Delete the walker-catchall baseline entry infer_dump.kai__dump_typed_subexprs. Not compiled.

### 308-311  net 2, risk low, duplicate-logic
- **Claim** (X-identical-kai-63, X1-duplicate, 308-311): dump_in_root is mo_is_root
  - Evidence: Plain Option[String] test; can live in the leaf util.
  - Copy that stays: stage2/compiler/resolve_use.kai:31
  - Defence: Identical to mo_is_root; host in util.
- **Second judge** (remove, net 3, risk low): dump_in_root is identical to resolve_use.mo_is_root. Make mo_is_root pub(pkg), import resolve_use in infer_dump (no cycle) and change the 2 calls.

## `stage2/compiler/infer_env.kai`

### 610-622  net 12, risk low, duplicate-logic
- **Claim** (P88-29, X1-duplicate, 610-622): append_tpbinds and append_ints are monomorphic copies of list_append.
  - Evidence: Both bodies are the standard append. Their only external callers are infer_env_schemes.kai:489-490, and list_append is used throughout these modules.
  - Defence: Both are plain appends. list_append is a generic core function already used across these modules; the only callers are infer_env_schemes.kai:489-490.
- **Second judge** (remove, net 12, risk low): Both are monomorphic list concatenations identical to the generic stdlib list_append. Replace the 2 calls in infer_env_schemes (lines 489-490) and delete both functions.

## `stage2/compiler/infer_env_exhaust.kai`

### 584-621  net 24, risk low, duplicate-logic
- **Claim** (P91-5, X1-duplicate, 584-621): find_missing_variants and find_covered_variants are two hand-written filters that differ only in the predicate's polarity.
  - Evidence: The bodies are identical with the branches swapped. All four callers (infer_fuse_arith.kai:950, 956, 1021, 1027) pass [] as acc, so each is filter(needed, v => need_covered(st, arms, v)) or its negation.
  - Defence: Searched all callers: only infer_fuse_arith.kai 950, 956, 1021, 1027, all passing [] as acc. filter and its negation preserve order. Signatures are pub(pkg), so the call sites can be updated.
- **Second judge** (remove, net 26, risk low): Two order-preserving filters differing only in polarity, with acc [] at all 4 calls. Use filter(needed, v => need_covered(...)) and its negation, and drop the acc argument.

### 813-837  net 9, risk low, duplicate-logic
- **Claim** (P91-7, X1-duplicate, 813-837): all_components_are_declared_types and any_arm_is_narrow are hand-written `all` and `any` loops.
  - Evidence: 813-821 is all(comps, c => not list_is_empty(ut_components(env.unions, ut_ty_sym(c)))). 827-837 is any over arms matching PNarrow. stdlib any/all are already used in this file.
  - Copy that stays: stdlib/core/list.kai:55
  - Defence: Searched callers: all_components_at line 809, any_arm_is_narrow from infer_fuse_arith.kai:934. Both behave as all/any with the same short-circuit. Keep the PNarrow trigger comment.
- **Second judge** (remove, net 9, risk low): Short-circuit loops equal to stdlib all and any with a lambda. Same order and same results.

### 839-878  net 8, risk low, duplicate-logic
- **Claim** (P91-8, X1-duplicate, 839-878): arm_pat_empty_list and arm_pat_spread_list are the same unguarded-arm wrapper around a different pattern predicate.
  - Evidence: Lines 840-848 and 869-877 are identical apart from pat_is_empty_list vs pat_is_spread_list. One arm_unguarded_pat(a, pred) helper, or a two-arm match on the guard, replaces both.
  - Defence: The two wrappers differ only in the pattern predicate; callers are 397, 904, 905. The pat_is_* predicates and the as-pattern comment stay.
- **Second judge** (remove, net 12, risk low): The two wrappers are identical except for the pattern predicate. One unguarded-arm helper taking (Pattern) -> Bool replaces both; no flags. Update the 4 uses at lines 397 and 904-905.

### 891-897  net 6, risk low, duplicate-logic
- **Claim** (P91-6, X1-duplicate, 891-897): any_arm re-implements stdlib `any` for [Arm].
  - Evidence: The body is the any recursion. The same file already calls `any` (lines 191, 688). Its five uses in this file can call any(arms, pred).
  - Copy that stays: stdlib/core/list.kai:47
  - Defence: any_arm is private and used only in this file (396, 397, 904, 905). Its body is the same short-circuit recursion as stdlib any, which this module can already call.
- **Second judge** (remove, net 8, risk low): any_arm is exactly stdlib any over [Arm]. Call any at the 5 sites and delete the function.

## `stage2/compiler/infer_env_schemes.kai`

### 64-74  net 9, risk low, duplicate-logic
- **Claim** (P91-21, X1-duplicate, 64-74): remove_ints is a hand-written filter.
  - Evidence: It equals filter(xs, x => not list_has_int(drop, x)). The single caller is at line 356.
  - Defence: Grep shows one external use, line 356. It is an order-preserving filter with list_has_int, which is available from the imported infer_apply.
- **Second judge** (remove, net 10, risk low): remove_ints is an order-preserving filter. Its one external caller (line 356) becomes filter(split.tvars, i => not list_has_int(rk_tvar_ids, i)).

### 516-537  net 19, risk low, duplicate-logic
- **Claim** (P91-15, X1-duplicate, 516-537): param_tys_with_op_binds re-implements param_ty_with_binds mapped over the params. Its comment names a nonexistent param_tys_with_binds (C4).
  - Evidence: The per-element body at 530-533 equals param_ty_with_binds (274-285) with rk = []. So it is map(params, p => param_ty_with_binds(p, binds, rbinds, [], hv)). grep param_tys_with_binds finds only this comment.
  - Copy that stays: stage2/compiler/infer_env_schemes.kai:274
  - Defence: param_ty_with_binds (same module, line 274) with rk=[] has the identical body, so map over params is equivalent. Sole caller is line 494. grep finds param_tys_with_binds only in this comment.
- **Second judge** (remove, net 19, risk low): Same body as param_ty_with_binds with rk = [], mapped over params. Use map at the single caller (line 494) and keep a short note on thunk row ids.

### 647-677  net 8, risk low, duplicate-logic
- **Claim** (P91-23, X1-duplicate, 647-677): add_infer_params_with_binds_loop is a copy of add_infer_params_loop that differs only in how the parameter type is resolved.
  - Evidence: Lines 659-667 match infer_instantiate.kai:993-1002 step for step (env_bind_local, st_set_env, accumulate). One loop taking the per-param resolver would serve both.
  - Copy that stays: stage2/compiler/infer_instantiate.kai:993
  - Defence: The loops are step-for-step the same. The resolvers really differ (st_annot_ty vs explicit binds), so only the loop can be shared, via a resolver closure. infer_env_schemes already imports infer_instantiate, so there is no cycle. The loop there must become pub(pkg).
- **Second judge** (remove, net 8, risk low): The loops are identical except for the per-param resolver, and both resolvers are pure. Make add_infer_params_loop in infer_instantiate take that resolver (a function, not a flag), share it, and delete the copy.

### 949-958  net 3, risk low, duplicate-logic
- **Claim** (P91-22, X1-duplicate, 949-958): ids_share_rep is a hand-written `any`.
  - Evidence: It returns true if any id resolves to TyVarT(rrep). stdlib any with that match as the predicate does the same, and `any` is already used in this file (line 705).
  - Copy that stays: stdlib/core/list.kai:47
  - Defence: Private, one caller (line 926). Same short-circuit as any with a match predicate. Keep the co-class comment above it.
- **Second judge** (remove, net 3, risk low): ids_share_rep is a short-circuit any over ids with the same apply_ty match. Rewrite it with stdlib any.

### 962-969  net 5, risk low, duplicate-logic
- **Claim** (P91-19, X1-duplicate, 962-969): decl_row_concrete_labels repeats the RowExpr-to-labels match of row_expr_labels.
  - Evidence: row_expr_labels (infer_env_exhaust.kai:940-945) returns the same lists, so the body is inf_row_labels_of_rls(row_expr_labels(row), hv); REmpty gives [] either way.
  - Copy that stays: stage2/compiler/infer_env_exhaust.kai:940
  - Defence: row_expr_labels (pub(pkg), module already imported) returns [] or the label list, and inf_row_labels_of_rls([]) is [], so the composition is equivalent.
- **Second judge** (remove, net 5, risk low): The body equals inf_row_labels_of_rls(row_expr_labels(row), hv), and REmpty still gives []. row_expr_labels is in infer_env_exhaust, already imported.

## `stage2/compiler/infer_expect.kai`

### 71-74  net 2, risk low, duplicate-logic
- **Claim** (X-identical-kai-108, X1-duplicate, 71-74): bound_or is rc_bound
  - Evidence: infer_expect already reaches refine_coerce.
  - Copy that stays: stage2/compiler/refine_coerce.kai:149
  - Defence: Identical to rc_bound; no cycle.
- **Second judge** (remove, net 3, risk low): bound_or is identical to refine_coerce.rc_bound. Make rc_bound pub(pkg) and import it (no cycle). Note that bind_read as a whole also equals rc_subst, already pub(pkg), which would save more.

## `stage2/compiler/infer_fuse_arith.kai`

### 691-710  net 2, risk low, duplicate-logic
- **Claim** (P94-5, X1-duplicate, 691-710): `let env2 = env_bind_local(st.env, name, mono(narrow_ty))` is repeated in every branch of check_narrow_pattern. Bind it once before the match.
  - Evidence: Identical lines at 685, 688, 693, 696 and 703.
  - Defence: All branches bind the same env2 from the original st.env, and not_a_component only pushes a diagnostic, so one binding before the match behaves the same. The net saving of 2 assumes the TyUnion arm is already gone (P94-3).
- **Second judge** (remove, net 4, risk low): The same pure env_bind_local line appears in all 5 branches with the same st.env. Bind env2 once before the match.

### 1030-1036  net 3, risk low, duplicate-logic
- **Claim** (P94-6, X1-duplicate, 1030-1036): The missing and covered note construction copies build_nonexhaustive_related. Only the help text differs.
  - Evidence: infer_env_exhaust.kai:632-642 builds the same miss_notes, cov_notes and list_append chain. It is private and would need the help message as a parameter.
  - Copy that stays: stage2/compiler/infer_env_exhaust.kai:625
  - Defence: build_nonexhaustive_related (infer_env_exhaust.kai:625-645) builds the same miss, covered and help list in the same order; only the help text differs. The file already imports infer_env_exhaust. The helper needs pub(pkg) and a help parameter, and its single existing caller must then supply the help text.
- **Second judge** (remove, net 3, risk low): The note construction is identical to build_nonexhaustive_related. Pass help_msg into it as a parameter, move the default help computation to its one caller, and make it pub(pkg) for infer_fuse_arith. Note order is unchanged.

## `stage2/compiler/infer_glue.kai`

### 144-260  net 113, risk low, duplicate-logic
- **Claim** (P94-12, X1-duplicate, 144-260): The inf_map_* family is a second copy of the structural ExprKind mapper in ast_map.kai. A third copy is emit_shared_alias.map_expr_kind.
  - Evidence: ast_map.kai prc_map_expr_kind and its helpers have the same arms. The one difference is ESurface, which uses surface_rebuild over surface_children instead of surface_map. ast_map imports only ast and ast_build, so there is no cycle. About 35 passes already use it. Callers to repoint are infer_unit_tables.kai:46 and 106, infer_fuse_arith.kai:1145 and infer_ops.kai:1202.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: prc_map_expr_kind in ast_map.kai has the same arms. ESurface uses surface_rebuild over surface_children, which is documented as the same child order and is checked arm by arm against surface_map. ast_map imports only ast and ast_build, so there is no cycle. Repoint infer_unit_tables.kai:46 and 106, infer_fuse_arith.kai:1145 and infer_ops.kai:1202. This touches the typer, so selfhost should verify it.
- **Claim** (X-dups-compiler-1-3, X1-duplicate, 144-259): inf_map_* is a copy of the structural child mapper
  - Evidence: Arms identical to prc_map_*. External users: inf_map_expr_kind (infer_unit_tables, infer_fuse_arith) and inf_map_opt_expr (infer_ops).
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Arms match prc_map_* apart from cosmetic differences. Outside users (infer_unit_tables, infer_fuse_arith, infer_ops) can call the prc_ versions. No cycle and no gate names it.
- **Claim** (X-dups-compiler-2-2, X1-duplicate, 144-259): inf_map_* family duplicates ast_map.kai. Point outside callers at prc_map_expr_kind and prc_map_opt_expr.
  - Evidence: Arms identical to prc_map_expr_kind; ast_map's version is effect-polymorphic, so it covers the pure signature. Outside callers: infer_fuse_arith.kai:1145, infer_unit_tables.kai:46 and :106 (expr_kind), infer_ops.kai:1202 (opt_expr). Each needs a rename and an import.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Same script comparison: identical behaviour. Outside callers are only infer_fuse_arith.kai:1145, infer_unit_tables.kai:46 and :106, and infer_ops.kai:1202; each needs a rename and an import (counted). No import cycle.
- **Claim** (X-identical-kai-12, X1-duplicate, 150-154): inf_map_clause_exprs duplicates prc_map_clause_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:22
  - Defence: Identical to prc_map_clause_exprs; no cycle.
- **Claim** (X-identical-kai-10, X1-duplicate, 156-161): inf_map_elem_exprs duplicates prc_map_elem_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:28
  - Defence: Identical to prc_map_elem_exprs; no cycle; one import line.
- **Claim** (X-identical-kai-11, X1-duplicate, 230-234): inf_map_field_exprs duplicates prc_map_field_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:96
  - Defence: Identical to prc_map_field_exprs; no cycle.
- **Claim** (X-identical-kai-13, X1-duplicate, 242-246): inf_map_return_exprs duplicates prc_map_return_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:113
  - Defence: Identical to prc_map_return_exprs; no cycle.
- **Second judge** (remove, net 113, risk low): inf_map_* matches ast_map's prc_map_* arm for arm; surface_map and surface_rebuild over surface_children give the same result for pure f. ast_map imports only ast/ast_build. Rename the calls in infer_unit_tables, infer_fuse_arith and infer_ops, add 3 imports, and update the comment in protos_calls.
- **Second judge** (remove, net 113, risk low): inf_map_* matches prc_map_* arm for arm and in order. The only difference is ESurface: surface_map versus surface_rebuild over mapped surface_children. I checked every SurfaceForm, including MapLit/SetLit spread, MultiMatch guards and EndlessRange, and they rebuild the same value with a pure f. ast_map imports only ast and ast_build, so there is no cycle. Retarget the calls in infer_unit_tables, infer_fuse_arith and infer_ops, add the imports, and update the inf_map comment in protos_calls.kai.
- **Second judge** (remove, net 114, risk low): A normalised diff of inf_map_* against prc_map_* differs only in effect-row annotations, binder names and the ESurface arm. surface_rebuild(sf, map(surface_children(sf), f)) gives the same result as surface_map(sf, f) for every form, and f is pure here. The survivor is exhaustive, so a new constructor still breaks the build, and ast_map imports only ast and ast_build. The only outside callers are in infer_unit_tables, infer_ops and infer_fuse_arith: rename the calls, add 3 imports and fix the comment in protos_calls. surface_map keeps other users. The third copy in emit_shared_alias is not counted.

## `stage2/compiler/infer_handle_walk.kai`

### 892-899  net 6, risk low, duplicate-logic
- **Claim** (P94-24, X1-duplicate, 892-899): is_sig_row spells is_some(sig_row_var_at(...)) as a two-arm match.
  - Evidence: `Some(_) -> true`, `None -> false`.
  - Defence: The two-arm match is is_some(sig_row_var_at(...)). The function itself stays, with callers in infer_fuse_arith and infer_match.
- **Second judge** (remove, net 6, risk low): The two-arm match is is_some(sig_row_var_at(s, rbinds, root)). Keep the is_sig_row name and replace only its body.

## `stage2/compiler/infer_head_dispatch.kai`

### 100-107  net 3, risk low, duplicate-logic
- **Claim** (P97-19, X1-duplicate, 100-107): ty_is_real_head re-implements the Dim/Refine peeling of ty_dispatch_head (lines 126-130).
  - Evidence: The function is equivalent to matching ty_dispatch_head(t) against TyReal.
  - Defence: ty_dispatch_head peels the same TyDimT and TyRefineT wrappers, so matching its result against TyReal is equivalent. The single external caller (infer_ops.kai:965) is unaffected.
- **Second judge** (remove, net 4, risk low): ty_dispatch_head peels exactly Dim and Refine, so the body is a match on ty_dispatch_head(t) for TyReal. Keep the function name.

### 167-184  net 16, risk low, duplicate-logic
- **Claim** (P97-12, X1-duplicate, 167-184): impl_pair_exists repeats the recursion of impl_sym_for (lines 279-295); it is is_some(impl_sym_for(...)).
  - Evidence: Both walk impls calling pir_answers(it, proto, op, recv, args) with identical arguments. Its two callers are infer_tparam_escape.kai:874 and 877.
  - Defence: impl_sym_for in the same module runs the same recursion with the same pir_answers arguments, so is_some(impl_sym_for(...)) is equivalent. The only callers are infer_tparam_escape.kai:874 and 877, and no baseline names the function.
- **Second judge** (remove, net 16, risk low): Same recursion and pir_answers predicate as impl_sym_for, and pir_sym is a total accessor. Change the 2 calls in infer_tparam_escape (874, 877) to is_some(impl_sym_for(...)) and delete the function.

### 444-448  net 5, risk low, duplicate-logic
- **Claim** (P97-16, X1-duplicate, 444-448): Private sym_in re-implements symbol-list membership.
  - Evidence: Same body as sym_list_has (infer_arms_vec.kai:538); core_cut.kai:328 list_has_sym is any(ss, t => sym_same(t, s)), and line 83 of this file already uses that any() form.
  - Defence: Private membership test. any(acc, h => sym_same(h, s)) is equivalent and already used in this module, so no new import or cycle is needed.
- **Claim** (X-identical-kai-77, X1-duplicate, 444-447): sym_in duplicates sym_list_has
  - Evidence: Same membership test; host in ast_ids.
  - Copy that stays: stage2/compiler/infer_arms_vec.kai:538
  - Defence: Same test. Direct import of infer_arms_vec would cycle; host in ast_ids.
- **Second judge** (remove, net 5, risk low): sym_in is the same recursion as pub(pkg) sym_list_has (infer_arms_vec.kai:538): same sym_same, same order. infer_arms_vec does not import infer_head_dispatch directly, but it imports infer_local_mutation, which does. So importing it from there would create a cycle (arms_vec -> local_mutation -> head_dispatch -> arms_vec). The survivor therefore has to be a lower home, or the pub copy moves into infer_head_dispatch (already imported upstream of arms_vec) and the arms_vec one is deleted. That move saves the same 5 lines.

### 763-878  net 25, risk low, duplicate-logic
- **Claim** (P97-18, X1-duplicate, 763-878): field_inits_all_local_origin, both_local_origin, arms_all_local_origin, carrier_args_all_local and any_arg_carries_mutation are hand-written all/any walks with 'if x { true } else { false }' tails.
  - Evidence: all() and any() are already used in this module and in infer_instance_pick.kai; each body is a plain conjunction or disjunction over one list.
  - Defence: Each walk is a plain all or any over one list. stdlib/core/list.kai all and any short-circuit exactly as these do, and the module already uses them. field_init_local and the explanatory comments stay. The only callers are inside rhs_is_local_origin and its helpers.
- **Second judge** (remove, net 25, risk low): The five walks are exactly all/any from stdlib core list.kai:47-60, with the same short-circuit order and pure predicates; both_local_origin is `and`. The unwrap_or(h.ty, TyAny) and carrier test move into the lambda. The estimate counts the lambdas that replace each body.

## `stage2/compiler/infer_holes_json.kai`

### 133-243  net 7, risk low, duplicate-logic
- **Claim** (P97-23, X1-duplicate, 133-243): The match 'Some(x) -> json_str(x), None -> json_null()' is written out repeatedly; one helper would cover it.
  - Evidence: Same shape at lines 91-94, 136-139, 155-158, 240-243 and 253-256.
  - Defence: The Some(x) -> json_str(x) / None -> json_null() match repeats at the doc, name (twice) and row-name sites, and no existing helper was found. tail_var has a different shape. Net saving after adding a helper is about 7.
- **Second judge** (remove, net 8, risk low): The exact Some -> json_str / None -> json_null match appears at infer_holes_json.kai 91, 95, 137, 156 and 241. One private helper of about 5 lines yields identical output. The 253 site wraps a concat and can map first or stay.

## `stage2/compiler/infer_instantiate.kai`

### 940-943  net 1, risk low, duplicate-logic
- **Claim** (P97-32, X1-duplicate, 940-943): st_instantiate_report recomputes the need/start fresh-id computation that instantiate performs on the next line.
  - Evidence: Lines 940-942 are identical to lines 286-288; the ids could be derived from inst.env.fresh - n.
  - Defence: instantiate sets env.fresh = start + n using the identical need/start computation, so start = inst.env.fresh - n. Net saving is 1 line, since a start binding remains.
- **Second judge** (remove, net 2, risk low): instantiate (infer_instantiate.kai:282-291) computes the same n/need/start from the same env and returns fresh = start + n. st_instantiate_report can use start = inst.env.fresh - n and drop the recomputation.

## `stage2/compiler/infer_local_mutation.kai`

### 95-241  net 108, risk medium, duplicate-logic
- **Claim** (P100-1, X1-duplicate, 95-241): collect_local_arrays and its seven collect_local_in_* helpers hand-enumerate every ExprKind position. Only the SLet-with-PBind case is special; the rest could fold over xp_positions, as collect_holds (599-624) in the same file already does. The hand copy also omits ERegionBlk.
  - Evidence: expr_positions.kai:61-66 documents xp_positions as 'the one exhaustive enumeration of ExprKind's positions'. collect_local_arrays_kind ends in '_ -> acc' (line 155) with no ERegionBlk arm, while xp_positions_kind has ERegionBlk(x) -> [XP(XAll, x)].
  - Defence: Only caller is mut_scan (line 57), and no other module uses the collect_local_* helpers. Compared variant by variant with xp_positions_kind: the only child-bearing variant the hand walk omits is ERegionBlk. EHandle visits init before body in xp, which is harmless because the result is used for membership. The rewrite needs explicit EBlock/SLet arms, since rhs_is_local_origin depends on earlier binders; it cannot be a copy of collect_holds' shape. xp_stmt_positions is pub(pkg), and the module already uses expr_positions. The omission has a visible effect on installed kai 0.210.2: a local array mutated inside region { } is rejected with 'effect not handled: Mutable', while the same body without region passes. So the rewrite changes behaviour and should land together with the P100-2 arm.
- **Second judge** (remove, net 105, risk medium): A fold over xp_positions, with explicit handling of EBlock/SLet-PBind, reproduces the walk; the new-constructor build break stays in xp_positions. ERegionBlk survives typing (infer_synth.kai:1186) and the current `_ -> acc` skips it, as does the escape walker. The refactor MUST keep an explicit `ERegionBlk(_) -> acc` arm: otherwise region locals become 'built' while their escapes are never scanned. The handler init/body order differs but the result is only used for membership.
- **Second judge** (remove, net 108, risk medium): Holds only with an explicit ERegionBlk -> acc arm. The escape analysis (collect_escaped_names_kind) also skips region blocks, so folding into them would count region-built arrays as local without seeing their escapes. That would silently drop Mutable demands, a soundness-relevant typing change. Keep statement-by-statement threading for EBlock, since SLet with PBind reads earlier binders, and fold the rest over xp_positions. The EHandle init/body order swap does not matter because neither sees the other's binders. Delete the walker-catchall baseline file in the same commit.
- **Second judge** (remove, net 116, risk medium): Keep a sequential EBlock arm, a collect_local_in_stmt that folds xp_stmt_positions then applies the SLet/PBind rule, and an explicit ERegionBlk -> acc arm: the hand copy skips regions and dropping that would change behaviour. EHandle order becomes init before body, which is harmless: the consumers (tainted_locals, the final filter) use the list as a set, and neither part can see the other's locals. I wrote it: about 32 lines of code for 148. Delete the walker-catchall baseline entry infer_local_mutation.kai__collect_local_arrays_kind. Not compiled.

### 651-664  net 9, risk low, duplicate-logic
- **Claim** (P100-7, X1-duplicate, 651-664): collect_escaped_in_field_inits repeats collect_escaped_in_exprs over the field values: push an ELocal, otherwise recurse.
  - Evidence: Bodies at 401-408 and 659-662 are the same two arms. collect_escaped_names_kind (272) could pass map(fs, value) to collect_escaped_in_exprs.
  - Copy that stays: stage2/compiler/infer_local_mutation.kai:401
  - Defence: Same two arms as collect_escaped_in_exprs (push ELocal, else recurse), in the same module, with one caller at line 272. Passing map(fs, ...) to extract the FI values behaves the same. No existing accessor, so the call site grows by a few lines.
- **Second judge** (remove, net 9, risk low): collect_escaped_in_field_inits (651-664) has the same ELocal-push-else-recurse logic and order as collect_escaped_in_exprs (401). Its only caller (line 272) can map the FI values and call that; the estimate counts the map lambda.

## `stage2/compiler/infer_match.kai`

### 175-192  net 8, risk low, duplicate-logic
- **Claim** (P101-1, X1-duplicate, 175-192): check_match repeats synth_match's post-arm pipeline: apply scrutinee type, ctor repeats, exhaustiveness unless a pattern failed, narrow expansion, record-alias rewrite, EMatch root.
  - Evidence: Lines 175-192 match 99-111 and 120, 131-132 except for the source of 'ty'. One helper taking (ra, rs_, ty, line, col) covers both.
  - Copy that stays: stage2/compiler/infer_match.kai:99
  - Defence: The post-arm pipeline matches synth_match apart from how ty is computed, and both are in the same module. Net saving is smaller than claimed because the helper needs a multi-line signature and two calls.
- **Second judge** (remove, net 8, risk low): check_match and synth_match run an identical post-arm sequence (ctor repeats, exhaustiveness, narrow expansion, record-alias rewrite, root) with the same diagnostic order; only `ty` differs and it is computed purely. One private helper in the same file takes ra, rs_, ty, line and col.

### 512-519  net 3, risk low, duplicate-logic
- **Claim** (P101-2, X1-duplicate, 512-519): The match-guard typing block in synth_arms_loop is a verbatim copy of the one in check_arms_loop.
  - Evidence: Lines 408-415 and 512-519 are identical.
  - Copy that stays: stage2/compiler/infer_match.kai:408
  - Defence: Identical to the guard block in check_arms_loop, same module, same effects. A shared helper costs about 10 lines plus two calls, so the net saving is about 4.
- **Second judge** (remove, net 3, risk low): The guard typing block is verbatim identical in check_arms_loop and synth_arms_loop (same unify label and positions). A helper (s_p, guard) -> InferredOptExpr is not flag-laden; the saving is small.

## `stage2/compiler/infer_name_collisions.kai`

### 549-575  net 17, risk low, duplicate-logic
- **Claim** (P102-2, X1-duplicate, 549-575): report_dup_type_decl rebuilds the same message, help and render as report_dup_name_decl.
  - Evidence: report_dup_name_decl with ES("type","type"," = ...") yields identical text: "type 'X' is already declared in this module (earlier at ...)" and "remove or rename the second 'type X = ...' declaration".
  - Copy that stays: stage2/compiler/infer_name_collisions.kai:145
  - Defence: With ES("type","type"," = ..."), report_dup_name_decl produces the same message, help, severity and render. Single caller at line 498, same module. The call must build a NameSite from the TNC claim, so the net saving is about 20.
- **Second judge** (remove, net 17, risk low): report_dup_name_decl with ES("type","type"," = ...") and NS(NkSym(t), prev_line, prev_col) produces byte-identical message, help and render. The key is ignored by the reporter. Same file.

## `stage2/compiler/infer_program.kai`

### 102-257  net 75, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-20, X1-duplicate, 102-257): cov_expr's structural arms and the cov_arms, cov_fields, cov_elems, cov_stmts and cov_stmt helpers are a fold over children. Keep ELambda, ECall and EHandle (cov_handle).
  - Evidence: Arms at 136-150 and the helpers only thread acc through cov_expr with unchanged w and stack. EHandle goes through cov_handle and stays. cov_exprs or cov_opt may remain for cov_handle.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: Structural arms and helpers only thread acc through cov_expr with unchanged w and stack, in source order. ELambda, ECall and EHandle stay; cov_handle still uses cov_clauses, cov_opt and cov_pair or cov_expr, so keep whichever it calls.
- **Second judge** (remove, net 90, risk medium): cov_expr's structural arms visit children in the same order as xp_positions (if, match guard then body, range, block, index-assign, region, surface). Keeping ELambda, ECall and EHandle and folding the rest leaves diagnostics unchanged. cov_arms, cov_fields, cov_elems, cov_stmts, cov_stmt and cov_pair then die; cov_opt and cov_clauses stay for cov_handle. xp_positions keeps the exhaustiveness check.
- **Second judge** (remove, net 104, risk low): xp_children yields the same children in the same order for every non-special variant (ESurface, guard before body, stmts before tail, SIndexAssign a,i,v), and diagnostics accumulate the same way. Keep ELambda (resets stack and entry), ECall (head_errs) and EHandle (cov_handle), with a catch-all folding xp_children through cov_exprs. cov_exprs, cov_clauses and cov_opt stay. cov_arms, fields, elems, stmts, stmt and pair become dead. expr_positions imports only ast, ast_build and operators, so there is no cycle. Three ExprKind arms stays under the walker-catchall audit threshold.
- **Second judge** (remove, net 105, risk low): Apart from ELambda, ECall and EHandle, cov_expr visits exactly the children in xp_positions, in the same order (guard then body, statements then tail), threading the same accumulator. Those arms can become cov_exprs(w, xp_children(e), stack, acc). cov_arms, cov_fields, cov_elems, cov_stmts, cov_stmt and cov_pair die. cov_exprs, cov_opt and cov_clauses stay because cov_handle and ECall use them. expr_positions imports only ast, ast_build and operators, so no cycle. The walker-catchall audit stays green with three explicit arms.

## `stage2/compiler/infer_refine_coerce.kai`

### 227-235  net 8, risk low, duplicate-logic
- **Claim** (P106-8, X1-duplicate, 227-235): prepend_reverse_tys and prepend_reverse_exprs are two more monomorphic copies of reverse-onto. list_append(list_reverse(tys), arg_tys) or one generic helper covers both.
  - Evidence: Same bodies as each other and as the prepend_reverse_holes/diags/decls family in diag_type_text.kai.
  - Copy that stays: stage2/compiler/diag_type_text.kai:654
  - Defence: Each helper has one use, in coerce_args_done. No generic reverse-onto exists in stage2 or stdlib core. The cited diag_type_text copy is typed to Diagnostic and cannot be reused, so the replacement is list_append(list_reverse(xs), acc), which gives the same result with a small extra pass over argument lists.
- **Second judge** (remove, net 9, risk low): Both helpers are pure reverse-onto, used only at infer_refine_coerce.kai:223-224. list_append(list_reverse(xs), acc) gives the same list on those same lines.

## `stage2/compiler/infer_root_defaults.kai`

### 143-150  net 8, risk low, duplicate-logic
- **Claim** (P107-2, X1-duplicate, 143-150): first_some(xs, f) re-implements stdlib list find_map.
  - Evidence: stdlib/core/list.kai:845 find_map has the same semantics. The compiler already uses it in default_sites.kai:88 and 232.
  - Copy that stays: stdlib/core/list.kai:845
  - Defence: Same semantics as list find_map, which the compiler already calls unqualified (default_sites.kai:88, desugar_cell_access.kai:384). The other first_some functions (protos_derive_check, cont_crossing, option) have different types and do not depend on this one.
- **Second judge** (remove, net 9, risk low): first_some (infer_root_defaults.kai:143) is identical to stdlib find_map (core/list.kai:845), which other compiler modules already call. It has one caller.

## `stage2/compiler/infer_row_kinds.kai`

### 332-353  net 19, risk low, duplicate-logic
- **Claim** (P108-1, X1-duplicate, 332-353): unbound_row_names re-inlines body_type_exprs and field_type_exprs. It can be unbound_rows_tes(body_type_exprs(b), []).
  - Evidence: Lines 228-250 collect the same TypeExprs for TBSum and TBRecord and return [] otherwise.
  - Copy that stays: stage2/compiler/infer_row_kinds.kai:228
  - Defence: body_type_exprs (lines 227-236, same file) collects the same TypeExprs in the same order. For other bodies unbound_rows_tes([], []) returns [], matching the current `_` arm.
- **Second judge** (remove, net 19, risk low): body_type_exprs and field_type_exprs in the same file return exactly the lists unbound_row_names rebuilds, and [] for other bodies. unbound_rows_tes(body_type_exprs(b), []) is equivalent.

### 514-535  net 15, risk low, duplicate-logic
- **Claim** (P108-2, X1-duplicate, 514-535): collect_union_rows_loop is a near copy of collect_unions_loop. The rows can be a map over collect_unions, turning UI(s, comps, l, c) into UnionRow(TyCon(s, []), comps, l, c).
  - Evidence: Both loops are identical except for the constructor built (lines 494-511 against 517-535).
  - Copy that stays: stage2/compiler/infer_row_kinds.kai:490
  - Defence: The loops differ only in the row built. UnionRow is positional (infer_index.kai:195), so map over collect_unions is equivalent, with one extra list pass. The three callers of collect_union_rows are unaffected. About 16 net lines, not 18.
- **Second judge** (remove, net 15, risk low): collect_union_rows_loop matches collect_unions_loop in filtering, unwrapping, order and component computation. Mapping UI(s,comps,l,c) to UnionRow(TyCon(s,[]),comps,l,c) over collect_unions gives the same result, at the cost of one intermediate list.

### 686-716  net 11, risk low, duplicate-logic
- **Claim** (P108-3, X1-duplicate, 686-716): unit_tparam_lookup and shape_tparam_lookup are the same loop with a different kind predicate. One helper taking the predicate is enough.
  - Evidence: The bodies differ only in tb_is_unit against tb_is_shape and the recursive name.
  - Copy that stays: stage2/compiler/infer_row_kinds.kai:688
  - Defence: The two loops differ only in tb_is_unit against tb_is_shape, and both predicates are pub(pkg) functions that can be passed as values. The callers are all in this file (lines 169, 177, 669).
- **Second judge** (remove, net 14, risk low): The two lookups differ only in tb_is_unit versus tb_is_shape (both (TBinder) -> Bool). One helper taking the predicate, with call sites at lines 169, 177 and 669, behaves identically and needs no flags.

### 915-925  net 9, risk low, duplicate-logic
- **Claim** (P108-10, X1-duplicate, 915-925): subst_seed_kind_theories copies every Subst field by hand. Use Subst { ...s, kind_theories: kts }.
  - Evidence: Record spread is used elsewhere, for example TyEnv { ...env, ... } at line 779. Every other field is s.<same>.
  - Copy that stays: stage2/compiler/infer_row_kinds.kai:905
  - Defence: dpr_spread_block lowers a spread to a let of the source plus field reads, the same as the hand copy. The file already uses spread (line 777), so bootstrap supports it. No comment or commit found that asks for the explicit form.
- **Second judge** (remove, net 9, risk low): A field-by-field Subst copy that changes only kind_theories; Subst { ...s, kind_theories: kts } is equivalent. The array fields are shared by reference either way.

### 942-952  net 10, risk low, duplicate-logic
- **Claim** (P108-11, X1-duplicate, 942-952): subst_add_unit_kind rebuilds all nine fields to change one. Use a record spread.
  - Evidence: Only unit_var_kinds differs.
  - Copy that stays: stage2/compiler/infer_row_kinds.kai:905
  - Defence: Only unit_var_kinds differs. The spread lowers to the same field reads (desugar_pos_records.kai:489-560).
- **Second judge** (remove, net 10, risk low): Rebuilds all nine Subst fields to prepend to unit_var_kinds; a record spread, already used by the compiler for other records, is equivalent.

### 982-992  net 10, risk low, duplicate-logic
- **Claim** (P108-12, X1-duplicate, 982-992): subst_extend rebuilds all fields to change slots. Use a record spread.
  - Evidence: Only slots differs.
  - Copy that stays: stage2/compiler/infer_row_kinds.kai:905
  - Defence: Only slots differs. The spread lowers to the same field projections, so the array aliasing behaviour is unchanged.
- **Second judge** (remove, net 10, risk low): Only slots changes, and array_grow/array_set happen before the literal, so the spread keeps the documented in-place aliasing behaviour.

### 1024-1034  net 10, risk low, duplicate-logic
- **Claim** (P108-13, X1-duplicate, 1024-1034): subst_row_extend rebuilds all fields to change row_slots. Use a record spread.
  - Evidence: Only row_slots differs.
  - Copy that stays: stage2/compiler/infer_row_kinds.kai:905
  - Defence: Only row_slots differs. Same spread lowering; keep the v < 0 guard outside the replaced range.
- **Second judge** (remove, net 10, risk low): Only row_slots changes; the array mutation precedes construction, so a record spread is equivalent.

### 1045-1055  net 10, risk low, duplicate-logic
- **Claim** (P108-14, X1-duplicate, 1045-1055): subst_fresh_row rebuilds all fields to change row_fresh. Use a record spread.
  - Evidence: Only row_fresh differs.
  - Copy that stays: stage2/compiler/infer_row_kinds.kai:905
  - Defence: Only row_fresh differs. Same spread lowering.
- **Second judge** (remove, net 10, risk low): Only row_fresh changes; Subst { ...s, row_fresh: id + 1 } is equivalent.

## `stage2/compiler/infer_row_scc.kai`

### 53-56  net 4, risk low, duplicate-logic
- **Claim** (P108-16, X1-duplicate, 53-56): zip_index duplicates an identical private copy and can be map_indexed(ds, (i, d) => (i, d)).
  - Evidence: const_pattern.kai:393-396 has the same body. stdlib list has map_indexed (line 119).
  - Copy that stays: stdlib/core/list.kai:119
  - Defence: Used only at lines 36 and 43. map_indexed is core stdlib and called unqualified throughout the compiler (18 matches), so map_indexed(cands, (i, d) => (i, d)) works. const_pattern's private copy is separate.
- **Claim** (X-identical-kai-89, X1-duplicate, 53-56): zip_index defined twice
  - Evidence: Same name and body; host one in ast_decl.
  - Copy that stays: stage2/compiler/const_pattern.kai:393
  - Defence: Identical; no cycle.
- **Second judge** (remove, net 4, risk low): zip_index(ds, 0) equals map_indexed(ds, (i, d) => (i, d)) from core list, on the same call-site lines. The second private copy in const_pattern.kai:393 can go the same way but is not counted here.

### 128-131  net 4, risk low, duplicate-logic
- **Claim** (P108-17, X1-duplicate, 128-131): zip_decls re-implements stdlib zip_with with a tuple constructor.
  - Evidence: stdlib/core/list.kai:354 zip_with also stops at the shorter list.
  - Copy that stays: stdlib/core/list.kai:354
  - Defence: Used only at lines 101 and 118. stdlib zip (list.kai:557) gives Pair values, which tuple patterns match, and infer_decl_check.kai:756 already calls it unqualified.
- **Second judge** (remove, net 4, risk low): stdlib zip_with (core/list.kai:354) with (d,t) => (d,t) has the same stop-at-shorter semantics and order as zip_decls. The two calls are in one file.

### 149-153  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-39, X1-duplicate, 149-153): row_labels duplicates refine_types.row_labels
  - Evidence: Same REmpty/RClosed/ROpen projection; refine_types is reached without a cycle (export it).
  - Copy that stays: stage2/compiler/refine_types.kai:42
  - Defence: Identical; refine_types in import closure, no cycle. Export and import.
- **Second judge** (remove, net 5, risk low): Identical 5-line match. A better survivor than the claimed one is effect_instance.row_labels_of (lines 306-310), because infer_row_scc already imports that module. It only needs pub(pkg) and a #[doc]. The claimed refine_types copy would add an import into the refinement module. protos_registry has a private fn of the same name but does not import effect_instance.

### 163-166  net 4, risk low, duplicate-logic
- **Claim** (P108-18, X1-duplicate, 163-166): zip_tes is another hand-written zip that zip_with replaces.
  - Evidence: Same shape as zip_decls and zip_rows.
  - Copy that stays: stdlib/core/list.kai:354
  - Defence: Used only at line 160 with p.fst and p.snd, which plain stdlib zip provides directly.
- **Second judge** (remove, net 5, risk low): Core list.zip truncates at the shorter list in the same way and yields Pair, which the caller already reads with .fst and .snd. infer_decl_check.kai:756 uses the same shape.

### 224-232  net 8, risk low, duplicate-logic
- **Claim** (P108-19, X1-duplicate, 224-232): zip_rows and zip_rows_same are zip_with applied to a tuple constructor and to rows_same.
  - Evidence: Both are two-list walks that stop at the shorter list, as stdlib zip_with does.
  - Copy that stays: stdlib/core/list.kai:354
  - Defence: Each is used once in settle_rounds. zip replaces zip_rows and zip_with(rows, next, rows_same) replaces zip_rows_same. Both already compile in the compiler (infer_fuse_arith.kai:633).
- **Second judge** (remove, net 10, risk low): zip_rows is list.zip (the (d, r) pattern works on Pair) and zip_rows_same is zip_with(rows, next, rows_same). Both truncate the same way and rows_same is pure.

## `stage2/compiler/infer_sig_respell.kai`

### 38-40  net 2, risk low, duplicate-logic
- **Claim** (P109-1, X1-duplicate, 38-40): Private all_some re-implements core option.collect ([Option[a]] to Option[[a]]); its three call sites could use it.
  - Evidence: all_some folds and_then/map then reverses. stdlib/core/option.kai:135 `pub fn collect(os: [Option[a]]) : Option[[a]]` has the same signature. No compiler module calls collect today, so check that the name resolves unambiguously.
  - Copy that stays: stdlib/core/option.kai:135
  - Defence: No defence found. all_some and option.collect give the same result. A user program calling collect on [Option[Int]] resolves and runs on installed 0.210.2, despite the result.collect homonym. No compiler module defines collect, and the compiler already uses the homonyms map and and_then on Option. git log -S shows nothing requiring a private copy. Not verified on the optional kaic1 boot path.
- **Second judge** (remove, net 3, risk low): all_some gives the same result as core option.collect over an already evaluated list. A small program confirmed that unqualified collect resolves to the Option version, including over a map result. No compiler fn named collect shadows it. Rename the three call sites.

## `stage2/compiler/infer_stage_hint.kai`

### 68-72  net 5, risk low, duplicate-logic
- **Claim** (P109-2, X1-duplicate, 68-72): find_stage_param is a hand-written `find` over the list.
  - Evidence: Equivalent to find(sps, sp => local_eq(sp.id, l)); infer_sig_respell.kai uses find this way. Single caller at line 64.
  - Defence: Grep shows a single caller at line 64. The body is exactly find with local_eq, and infer_sig_respell already uses find.
- **Second judge** (remove, net 6, risk low): This is a first-match search identical to core list.find(sps, sp => local_eq(sp.id, l)), with the same short circuit. It has one caller.

## `stage2/compiler/infer_state.kai`

### 88-94  net 7, risk low, duplicate-logic
- **Claim** (P109-4, X1-duplicate, 88-94): append_op_arities is list_append written for [OpEffArity].
  - Evidence: Body is the standard append recursion. Only external caller is infer_env_schemes.kai:400.
  - Defence: Plain append, with one external caller (infer_env_schemes:400); list_append is already used in this file. docs/lane-experience-issue-1025-bug3 and 1036 show ASAN crashes surfacing here, but the fixes were in compiler lowering, not a need for this function. Moving to the runtime primitive changes RC paths in the self-compiled binary, so selfhost should be run.
- **Second judge** (remove, net 8, risk low): Plain append, equal to the generic list_append. The only caller is infer_env_schemes.kai:400.

### 128-137  net 7, risk low, duplicate-logic
- **Claim** (P109-7, X1-duplicate, 128-137): labels_empty duplicates list_is_empty. Its doc is also false ('typer entry point invoked by the driver').
  - Evidence: Body is `[] -> true; _ -> false`. infer_sig_respell.kai:94 already uses list_is_empty on [RowLabel]. Callers of labels_empty are only infer_state, infer_handle_walk and infer_unify_rows.
  - Copy that stays: list_is_empty (stdlib list)
  - Defence: Identical to util.list_is_empty. util.kai has no imports, so there is no cycle, but infer_state and infer_unify_rows each need `import compiler.util`, which is netted out. Callers found only in infer_state, infer_handle_walk and infer_unify_rows; the doc line is wrong.
- **Second judge** (remove, net 7, risk low): Same as util.list_is_empty. util imports nothing, so there is no cycle. infer_state and infer_unify_rows need the import added (infer_handle_walk already has it). The count covers those two lines, and the false doc goes away with the fn.

### 200-224  net 18, risk low, duplicate-logic
- **Claim** (P109-8, X1-duplicate, 200-224): subst_with_rigid and subst_with_rigid_rows copy all nine Subst fields to change one.
  - Evidence: Record spread is used throughout this file (InferState { ...st, x }), so Subst { ...s, rigid: rs } and Subst { ...s, rigid_rows: ids } suffice.
  - Defence: Searched the Subst definition and its aliasing comment (infer_row_kinds:845-900) and git log: no reason for full copies. Spread is used on InferState and TyEnv, so the syntax is available. The new record shares the same arrays either way. This is unifier hot-path code with Array fields, so check RC and selfhost.
- **Second judge** (remove, net 20, risk low): Each function copies all nine fields to change one. Record spread, already used in this file, keeps the same array references, so the aliasing contract is unchanged. A small program confirmed spread on a record with an Array field.

### 342-352  net 10, risk low, duplicate-logic
- **Claim** (P109-11, X1-duplicate, 342-352): Full Subst field copy to change only row_fresh.
  - Evidence: Equivalent to Subst { ...s, row_fresh: need }.
  - Defence: Only row_fresh differs. Same search as P109-8: no comment or commit justifies the full copy over spread. The comment above about the need counter stays.
- **Second judge** (remove, net 10, risk low): An 11-line full copy that changes only row_fresh. Subst { ...s, row_fresh: need } is equivalent.

### 386-396  net 10, risk low, duplicate-logic
- **Claim** (P109-12, X1-duplicate, 386-396): Full Subst field copy to change only unit_fresh.
  - Evidence: Equivalent to Subst { ...s, unit_fresh: need }.
  - Defence: Only unit_fresh differs. Same search as P109-8: spread expresses it and no reason for the full copy was found.
- **Second judge** (remove, net 10, risk low): An 11-line full copy that changes only unit_fresh. Record spread is equivalent.

### 405-444  net 20, risk low, duplicate-logic
- **Claim** (P109-13, X1-duplicate, 405-444): advance_row_fresh and advance_unit_fresh each copy the whole Subst to bump one counter.
  - Evidence: Lines 409-419 and 430-440 are identical except for which counter gets + n.
  - Defence: Each full Subst literal changes one counter. Same search as P109-8. Spread on st.sub gives the same record; the functions and their comments stay.
- **Second judge** (remove, net 20, risk low): Both advance functions rebuild all nine fields to bump one counter. A spread inside st_set_sub is equivalent, and the n <= 0 guard stays.

### 820-827  net 8, risk low, duplicate-logic
- **Claim** (P109-23, X1-duplicate, 820-827): Walker.check_body is a second slot with the same signature and implementation as check_against.
  - Evidence: walker() installs check_expr_against and check_body_against_ret, which only forwards to check_expr_against (infer_synth.kai:589-597). check_body users are w_check_body at infer_coalesce.kai:97 and infer_match.kai:416.
  - Copy that stays: stage2/compiler/infer_state.kai:813
  - Defence: The only installer, walker(), sets check_body to check_body_against_ret, which only forwards to check_expr_against. The other constructor is the panic stub. git log shows the slot came with the walker split and has not diverged. Must go together with P109-24 and P109-28.
- **Second judge** (remove, net 9, risk low): The installed check_body_against_ret only calls check_expr_against, so the check_body slot duplicates check_against. Count the slot (8 lines) and the installer line in infer_synth. Apply together with K1033. check_body_against_ret itself stays because infer_decl_check calls it.

### 858-868  net 11, risk low, duplicate-logic
- **Claim** (P109-24, X1-duplicate, 858-868): w_check_body is a synonym of w_check_against (also drop its panic stub at 885-887).
  - Evidence: Same parameters and result, and both reach check_expr_against. Two callers: infer_coalesce.kai:97 and infer_match.kai:416.
  - Copy that stays: stage2/compiler/infer_state.kai:848
  - Defence: Both reach check_expr_against. Callers are infer_coalesce:97 and infer_match:416 only. The stub at 885-887 goes too but is outside this range. Same change as P109-23.
- **Second judge** (remove, net 14, risk low): w_check_body behaves the same as w_check_against. Its only callers are the ?? right-hand side and match arms, not function bodies. Count the fn (11 lines) and the panic stub (3). Apply together with K1031.

## `stage2/compiler/infer_tparam_escape.kai`

### 408-420  net 13, risk low, duplicate-logic
- **Claim** (P112-4, X1-duplicate, 408-420): ty_list_dischargeable is the same function as label_args_dischargeable.
  - Evidence: Both walk two [Ty] in step with ty_dischargeable(apply_ty(s,ah), apply_ty(s,bh), s) and return false on a length mismatch; 359-363 is the `and` of 416-417. label_args_dischargeable is already pub(pkg) and used by infer_decl_check.kai:1625.
  - Copy that stays: stage2/compiler/infer_tparam_escape.kai:350
  - Defence: Same module, same signature shape and same effects. Both apply_ty each pair, call ty_dischargeable, short-circuit, and return false on a length mismatch. The three calls in dischargeable_heads can use label_args_dischargeable, with no import involved.
- **Second judge** (remove, net 14, risk low): Same arity handling, same apply_ty then ty_dischargeable per pair, and the same short circuit as label_args_dischargeable in the same file.

## `stage2/compiler/infer_unify_rows.kai`

### 121-196  net 28, risk medium, duplicate-logic
- **Claim** (P112-14, X1-duplicate, 121-196): Three find_remove_label_* walkers differ only in the predicate on the head label.
  - Evidence: find_remove_label_unifiable, _concrete and _tyvar_args share signature, the `seen` accumulator, label_concat and the FindRemove result; only the condition changes. One walker taking a predicate replaces them.
  - Copy that stays: stage2/compiler/infer_unify_rows.kai:121
  - Defence: The three walkers are identical apart from the condition on h. All are private with a single caller (find_remove_label_tiers), and the module already passes `same` as a function value, so one walker with a predicate preserves behaviour. It is on the unification path, so measure the closure cost, and keep the tier-2 gating rationale.
- **Second judge** (remove, net 28, risk medium): The three walkers are identical apart from the head test, and all are private with their callers in find_remove_label_tiers. One walker taking a hit predicate (not a flag) works. Keep the order same, then tyvar, then unify, and keep the rationale comments.

### 204-224  net 13, risk low, duplicate-logic
- **Claim** (P112-15, X1-duplicate, 204-224): labels_args_unify_concrete is the same pairwise walk as labels_args_unify with a different leaf predicate.
  - Evidence: Both apply_ty each pair, call ty_eq_shape_concrete or ty_unifiable_shallow, recurse, and return false on unequal length (compare 1072-1092).
  - Copy that stays: stage2/compiler/infer_unify_rows.kai:1072
  - Defence: Same pairwise walk as labels_args_unify with another leaf predicate, in the same module. The leaf predicates differ on purpose, so the survivor must take the predicate as a parameter while the pub(pkg) name stays for its external callers.
- **Second judge** (remove, net 13, risk low): Same pairwise walk with arity rejection and apply_ty on both sides; only the leaf predicate differs. A helper taking that predicate serves both. labels_args_unify is pub(pkg) with outside callers, so it stays as a thin 3-argument wrapper.

## `stage2/compiler/infer_unit_tables.kai`

### 803-808  net 6, risk low, duplicate-logic
- **Claim** (P115-4, X1-duplicate, 803-808): `label_concat` is plain list append specialised to [Label].
  - Evidence: The body is `[] -> b; [h, ...rest] -> [h, ...label_concat(rest, b)]`. The same file already calls the generic `list_append` (line 292). Its callers in other modules would switch to it.
  - Copy that stays: list_append (generic, used at stage2/compiler/infer_unit_tables.kai:292)
  - Defence: Plain append, the same behaviour as the core builtin list_append, which needs no import and so creates no cycle. The same file already calls list_append. About nine call sites in infer_unify_rows, infer_state, infer_program and infer_fuse_arith need renaming.
- **Second judge** (remove, net 7, risk low): Plain append specialised to [Label], equal to list_append. All uses are direct calls that can be renamed.

## `stage2/compiler/infer_unit_validate.kai`

### 302-433  net 70, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-22, X1-duplicate, 302-433): validate_unit_refs_kind spells out every variant. Keep ELitUnit, EBlock (statement type annotations) and EHandle (order) and concatenate over xp_children for the rest, dropping the arm, field and elem helpers.
  - Evidence: Those arms and helpers only append the diagnostics of each child in source order. ELitUnit validates the unit and the stmt walker validates annotations, so those stay.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: Outside ELitUnit, EBlock (statement annotations) and EHandle (order), the arms and helpers only append child diagnostics in source order. No comment or audit requires the explicit enumeration here. Searched the compiler, tools and baselines; only validate_unit_refs_decl is pinned.
- **Second judge** (remove, net 105, risk medium): xp_children covers the same children in the same order for all the other variants, and it is itself an exhaustive match, so a new constructor still breaks the build. Keep ELitUnit, EBlock (annotations) and EHandle explicit, because xp yields init before body and would reorder diagnostics. opt_expr, clauses and stmts stay. The expr_list, arms, fields and elems helpers go.
- **Second judge** (remove, net 92, risk low): Keep ELitUnit (unit checks), EBlock (let and var type annotations) and EHandle, which visits body before init while xp visits init first, so diagnostic order needs the arm. Everything else becomes validate_unit_refs_expr_list(xp_children(e), ...), which concatenates identically. The function has to take the Expr instead of the kind, and its only caller is validate_unit_refs_expr. The arms, fields and elems helpers die. expr_list, opt_expr, clauses and opt_return are still used.
- **Second judge** (remove, net 103, risk low): validate_unit_refs_kind matches xp order for every variant except EHandle, where init and body swap. Keep ELitUnit (unit checks), EBlock (SLet/SVar type annotations) and EHandle (diagnostic order), and concatenate over the children for the rest. The expr_list, arms, fields and elems helpers have no other caller. The stmts, clauses, opt_expr and opt_return helpers stay.

## `stage2/compiler/json_derive.kai`

### 141-156  net 15, risk low, duplicate-logic
- **Claim** (P115-24, X1-duplicate, 141-156): jd_lower is one of three copies of an ASCII lowercaser. The 'module precedes it in the bundle' reason no longer applies with per-module imports.
  - Evidence: The same per-character loop is in layout_derive.kai:155 (ld_lower) and protos_derive_binser.kai:262-278 (string_to_lower_ascii, pub(pkg)). Neither protos_derive_binser's imports nor its pub(pkg) helper depend directly on json_derive. Moving it to util avoids any cycle.
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:262
  - Defence: Same loop as string_to_lower_ascii in protos_derive_binser, which does not import json_derive. protos_derive_check already uses the survivor to compare these shim names, so they must agree anyway. The bundle-order reason no longer holds with per-module imports.
- **Claim** (X-identical-kai-22, X1-duplicate, 141-155): jd_lower re-implements string_to_lower_ascii; its comment (module precedes protos in the bundle) no longer holds
  - Evidence: string_to_lower_ascii is pub(pkg) with the same loop; importing it or moving it to util creates no cycle.
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:262
  - Defence: Same loop. The bundle-order comment is stale: stage2/Makefile states both kaic1 and kaic2 compile modularly by import graph. Importing protos_derive_binser makes no cycle.
- **Second judge** (remove, net 17, risk low): Covers both claims. jd_lower is an ASCII A-Z fold, identical to core to_lower(String), which is backed by kai_core_string_to_lower_ascii and already used unqualified in migrate_tparams. It is a better survivor than the binser copy and needs no new import.

### 640-653  net 8, risk low, duplicate-logic
- **Claim** (P115-28, X1-duplicate, 640-653): The json_bind_object guard with Ok and Err arms is written twice, differing only in the Ok body.
  - Evidence: Lines 292-305 and 640-654 are identical except jd_tower(...) versus jd_sum_read_tag(...). One helper taking the Ok body would serve both.
  - Copy that stays: stage2/compiler/json_derive.kai:292
  - Defence: The two guard and match blocks are identical apart from the Ok body. After paying for a helper the net saving is smaller than claimed.
- **Second judge** (remove, net 8, risk low): The guard, Ok arm and Err arm are identical apart from the Ok body. A helper taking that body expression builds the same AST, and the builders are effect-free.

### 658-669  net 10, risk low, duplicate-logic
- **Claim** (P115-29, X1-duplicate, 658-669): The json_bind_field and json_path_field node/path builders are spelled out three times for different keys.
  - Evidence: Lines 356-367 (key = wire), 658-669 (key = "tag") and 719-724 (jd_value_node and jd_value_path, key = "value") differ only in the key string.
  - Copy that stays: stage2/compiler/json_derive.kai:719
  - Defence: The builders differ only in the key string (wire, "tag", "value"). Parameterising jd_value_node and jd_value_path by key emits the same AST.
- **Second judge** (remove, net 20, risk low): The field node and path pair is built identically at the tag site (658-669), the wire site (355-367) and jd_value_node/path. Parameterising the two value helpers by key lets both the tag and wire sites use them. The AST is the same. Some value call sites may wrap.

### 845-849  net 5, risk low, duplicate-logic
- **Claim** (P115-30, X1-duplicate, 845-849): jd_count_shapes re-implements list_length.
  - Evidence: It is an accumulator length count, and the same file already uses list_length (line 53).
  - Copy that stays: list_length (used at stage2/compiler/json_derive.kai:53)
  - Defence: An accumulator length with one caller; core list_length does the same and is already used in this file.
- **Second judge** (remove, net 5, risk low): A plain length count with one caller, passing acc 0. list_length is equivalent.

## `stage2/compiler/json_shape.kai`

### 92-100  net 4, risk low, duplicate-logic
- **Claim** (P115-33, X1-duplicate, 92-100): jd_count re-implements list_length. jd_arity and jd_sole_arg (line 44) also run a no-op identity `map` over targs.
  - Evidence: TyName is `TyName(DeclRef, [TypeExpr])` (ast.kai:398), so `map(targs, (a: TypeExpr) => a)` returns the same list.
  - Copy that stays: list_length (used at stage2/compiler/json_derive.kai:53)
  - Defence: jd_count is list_length, and map with the identity function returns the same elements. git log shows both arrived with the original derive and records no reason.
- **Second judge** (remove, net 5, risk low): jd_count is list_length, with one caller in jd_arity. The identity map over targs on that line, and in jd_sole_arg, can go in place.

## `stage2/compiler/kind_resolve.kai`

### 512-515  net 4, risk low, duplicate-logic
- **Claim** (P118-7, X1-duplicate, 512-515): mod_imports_of is the same lookup of an owner's names in [ModImports] as imports_of_owner and ts_imports_of (type_scope.kai:97). One shared helper would serve all three.
  - Evidence: The three bodies are identical apart from parameter names.
  - Copy that stays: stage2/compiler/modules_segments.kai:116
  - Defence: The bodies are identical, but both other copies are private. The shared pub(pkg) helper belongs in ast_ids, where ModImports is defined and which all three import. Do not import modules_segments from kind_resolve.
- **Second judge** (remove, net 8, risk low): mod_imports_of, imports_of_owner and ts_imports_of are identical first-match lookups. modules_segments does not reach kind_resolve, and type_scope already imports it. Keep one pub(pkg) helper with #[doc], ideally next to ModImports in ast_ids.

## `stage2/compiler/kind_theory.kai`

### 96-101  net 6, risk low, duplicate-logic
- **Claim** (P118-12, X1-duplicate, 96-101): kind_is_atomic has the same body as kind_is_first_order. Its one use (line 143) can call the latter, or the one predicate can be renamed.
  - Evidence: Both test thy == Module or Composition or HindleyMilner. kind_is_atomic is used only in afv_loop.
  - Copy that stays: stage2/compiler/kind_theory.kai:89
  - Defence: Identical predicate over the same three theories, with one private use at line 143. The kind_is_first_order doc describes the slot verdict while this one serves formation, but nothing makes them differ today. kind_is_first_order can be called directly.
- **Second judge** (remove, net 6, risk low): kind_is_atomic has the same body as kind_is_first_order, in the same module, with one use at line 143. Both docs describe the same property: no products or exponent arithmetic.

## `stage2/compiler/kinds.kai`

### 150-160  net 8, risk low, duplicate-logic
- **Claim** (P119-4, X1-duplicate, 150-160): sym_all_digits and kc_all_digits are two private all-digits scans. Move one to util and use it from both.
  - Evidence: Same predicate over a string suffix; kc_all_digits compares codes 48..57, sym_all_digits uses ch_is_digit.
  - Copy that stays: stage2/compiler/kir_c_core.kai:107
  - Defence: ch_is_digit is '0'..'9', the same as 48..57, and both return true on an empty suffix. kir_c_core already imports util, so one helper there can serve both; the net removal is larger than the claimed 0.
- **Second judge** (remove, net 8, risk low): Both scans accept bytes 48..57 and return true on an empty suffix (ch_is_digit is '0'..'9'). One util helper taking a start index serves both, and both modules already import util. The net counts the new documented helper.

### 509-537  net 12, risk low, duplicate-logic
- **Claim** (P119-2, X1-duplicate, 509-537): slot_kind_scan and slot_name_scan are two hand-written scans for ':'. string_index_of_char plus string_slice does both, and util is already imported.
  - Evidence: The same file uses string_index_of_char for ':' at line 333.
  - Copy that stays: stage2/compiler/util.kai:96
  - Defence: string_index_of_char (util, already imported) plus string_slice gives the same result, including the no-colon and empty cases, which return the whole string. Keep the two pub functions and their docs.
- **Second judge** (remove, net 12, risk low): string_index_of_char plus string_slice gives the same result: split at the first ':', or the whole string when there is none. util is already imported, and the two scans have no other callers.

## `stage2/compiler/kir_c_fn.kai`

### 25-39  net 14, risk low, duplicate-logic
- **Claim** (P121-5, X1-duplicate, 25-39): kc_fx_prim is an arm-for-arm copy of kc_prim_fx, the list of effect primitives.
  - Evidence: Both list KpUnwFiber through KpSegRequest with `_ -> false`. A new effect primitive must be added to both.
  - Copy that stays: stage2/compiler/kir_c_ops.kai:95
  - Defence: The twelve arms are identical and kir_c_fn already imports kir_c_ops. The survivor is private, so it needs pub plus a #[doc] line, giving a net of 14.
- **Claim** (X-identical-kai-5, X1-duplicate, 25-39): kc_fx_prim and kc_prim_fx are the same 12-op predicate under swapped names; adding an op to only one would route it to the wrong printer
  - Evidence: kir_c_fn already imports kir_c_ops; both uses of kc_fx_prim are in kir_c_fn.
  - Copy that stays: stage2/compiler/kir_c_ops.kai:95
  - Defence: Same 12 constructors. kir_c_fn imports kir_c_ops directly; kc_fx_prim is used only at lines 46 and 52.
- **Second judge** (remove, net 14, risk low): The two 12-arm predicates are identical. kir_c_fn already imports kir_c_ops, so make kc_prim_fx pub with #[doc] and delete kc_fx_prim.

### 146-149  net 4, risk low, duplicate-logic
- **Claim** (P121-7, X1-duplicate, 146-149): kc_nth re-implements the stdlib list nth.
  - Evidence: stdlib/core/list.kai:15 has `pub fn nth(xs: [a], i: Int) : Option[a]`. kc_nth is the same walk specialised to [KParam].
  - Copy that stays: stdlib/core/list.kai:15
  - Defence: stdlib nth has the same body and is already used unimported in many compiler modules. No other fn nth is defined in the compiler.
- **Claim** (X-identical-kai-67, X1-duplicate, 146-149): kc_nth is klo_nth
  - Evidence: Nth KParam; host in kir.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:665
  - Defence: Identical; host in kir, which defines KParam.
- **Second judge** (remove, net 5, risk low): kc_nth is exactly core list nth, which the compiler already calls unqualified (tail_report, migrate, reuse_kept). Use nth at the two callers, with no new import.

### 352-355  net 3, risk low, duplicate-logic
- **Claim** (P121-9, X1-duplicate, 352-355): kc_storage inlines the KFnNormal test that kc_fn_is_plain already provides.
  - Evidence: Lines 352-355 `match f.kind { KFnNormal -> true _ -> false }` are identical to the body of kc_fn_is_plain (lines 382-385).
  - Copy that stays: stage2/compiler/kir_c_fn.kai:382
  - Defence: kc_fn_is_plain in the same file has the identical match. The condition becomes a single call.
- **Second judge** (remove, net 3, risk low): The inline KFnNormal match equals kc_fn_is_plain in the same file, and short-circuit order is unchanged.

### 420-424  net 4, risk low, duplicate-logic
- **Claim** (P121-10, X1-duplicate, 420-424): kc_raw_slot is a copy of the pub kc_slot_is_raw.
  - Evidence: Both are `SBoxed -> false; _ -> true`. kir_c_ops_util imports nothing from kir_c_fn, so it can be imported.
  - Copy that stays: stage2/compiler/kir_c_ops_util.kai:54
  - Defence: The body is identical to pub kc_slot_is_raw. kir_c_ops_util does not import kir_c_fn. It needs one new import, and the other kc_fn_has_armru it brings stays unused there, which compiles.
- **Second judge** (remove, net 5, risk low): kc_raw_slot is identical to nslot_is_raw and kc_slot_is_raw. kir_c_fn already imports emit_native_fn, so calling nslot_is_raw needs no new import.

## `stage2/compiler/kir_c_fx_locals.kai`

### 11-19  net 9, risk low, duplicate-logic
- **Claim** (P121-11, X1-duplicate, 11-19): kfx_push_all and kfx_collect hand-write flat_map(f.blocks, .stmts).
  - Evidence: kir_box_fold.kai:23 does exactly `flat_map(f.blocks, .stmts)`. All three callers use the result as an ordered statement list.
  - Copy that stays: stage2/compiler/kir_box_fold.kai:23
  - Defence: The two helpers concatenate block statements in order, which is flat_map(f.blocks, .stmts), already used that way in kir_box_fold. The three uses keep the same order.
- **Second judge** (remove, net 9, risk low): kfx_collect with an empty accumulator yields the statements in block and statement order, which is flat_map(f.blocks, .stmts). That form is already used in kir_box_fold. All three callers pass [].

### 48-53  net 5, risk low, duplicate-logic
- **Claim** (P121-12, X1-duplicate, 48-53): kfx_term_is_step and kfx_blocks_have_step duplicate the pub ntrmc_blocks_have_step.
  - Evidence: emit_native_trmc.kai:149-157 matches the same KTrmcStep arm over the blocks, and kir_c_ops_util.kai already imports and uses it.
  - Copy that stays: stage2/compiler/emit_native_trmc.kai:149
  - Defence: ntrmc_blocks_have_step is pub and matches the same KTrmcStep arm. emit_native_trmc imports no kir_c module, so there is no cycle. One new import, so net 5. This range sits inside P121-13, so do not count it twice.
- **Claim** (X-identical-kai-102, X1-duplicate, 48-51): kfx_term_is_step is ntrmc_term_is_step
  - Evidence: Pure KTerm predicate; move into kir.
  - Copy that stays: stage2/compiler/emit_native_trmc.kai:154
  - Defence: Identical predicate; kir defines KTerm.
- **Second judge** (remove, net 5, risk low): The same any-block-ends-in-KTrmcStep test as the pub ntrmc_blocks_have_step. emit_native_trmc does not reach kir_c_fx_locals. The net counts one new import and covers two callers.

## `stage2/compiler/kir_c_fx_trmc.kai`

### 170-179  net 5, risk low, duplicate-logic
- **Claim** (P121-20, X1-duplicate, 170-179): The SlotReal and SlotEnum arms of kfx_slot_value are copies of kc_real_word and kc_enum_word.
  - Evidence: kir_c_ops_cons.kai:11-21 has the same match arms and the same kaix_take_real and kaix_take_enum calls. Those two would need to be pub.
  - Copy that stays: stage2/compiler/kir_c_ops_cons.kai:11
  - Defence: The arms match kc_real_word and kc_enum_word exactly. kir_c_ops_cons imports no fx module, so there is no cycle. Two #[doc] lines for pub and one import reduce the net to about 5.
- **Second judge** (remove, net 5, risk low): The SlotReal and SlotEnum arms produce the same C text as kc_real_word and kc_enum_word. kir_c_ops_cons does not reach kir_c_fx_trmc. The net counts two #[doc]+pub additions and one import.

## `stage2/compiler/kir_c_ops_cons.kai`

### 30-35  net 4, risk low, duplicate-logic
- **Claim** (P121-26, X1-duplicate, 30-35): kc_init_atom matches four identical arms to extract the value of a slot init, which klc_init_val already does.
  - Evidence: kir_lin_model.kai:150-155 is the pub(pkg) extractor (a third copy is kg_init at kir_tail_region.kai:51). The function becomes `kc_atom(cx, klc_init_val(it))`.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:150
  - Defence: All four arms apply kc_atom to the payload, which klc_init_val extracts. It is pub(pkg) in the same package and kir_lin_model imports no kir_c module. One new import, so net about 5.
- **Second judge** (remove, net 4, risk low): kc_init_atom can be kc_atom(cx, klc_init_val(it)). klc_init_val is pub(pkg), keeps the exhaustive match, and kir_lin_model creates no cycle.

### 194-201  net 8, risk low, duplicate-logic
- **Claim** (P121-28, X1-duplicate, 194-201): kc_init_mask recomputes variant_slot_mask(map(inits, slot_init_kind)) and hardcodes the slot cap 16.
  - Evidence: emit_shared_syms.kai:142-157 computes the same sum with `i >= raw_slot_cap() -> 0`, and raw_slot_cap() is 16 (type_home.kai:140). This file already imports from emit_shared_syms.
  - Copy that stays: stage2/compiler/emit_shared_syms.kai:157
  - Defence: variant_slot_mask(map(inits, slot_init_kind)) behaves the same, including returning 0 above 16 slots (raw_slot_cap is 16). It only needs the name added to the existing selective import of emit_shared_syms.
- **Second judge** (remove, net 9, risk low): variant_slot_mask(map(inits, slot_init_kind)) computes the same value, including 0 above the cap (raw_slot_cap() is 16). emit_native_ops_cons already does this. Only the selective import needs extending.

## `stage2/compiler/kir_c_ops_raw.kai`

### 33-37  net 5, risk low, duplicate-logic
- **Claim** (P121-29, X1-duplicate, 33-37): kc_is_div re-implements binop_is_division.
  - Evidence: operators.kai:81 is the pub(pkg) `/` and `%` predicate, and this file already imports compiler.operators.
  - Copy that stays: stage2/compiler/operators.kai:81
  - Defence: binop_is_division is pub(pkg), has the same arms, and compiler.operators is already imported.
- **Second judge** (remove, net 5, risk low): kc_is_div is identical to binop_is_division, and kir_c_ops_raw already imports operators.

### 39-42  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-101, X1-duplicate, 39-42): kc_trapless is ndiv_trapless; the two backends' trap-safety rule can drift
  - Evidence: Pure KVal predicate; move the survivor into kir.
  - Copy that stays: stage2/compiler/emit_native_ops.kai:194
  - Defence: Identical trap rule; move to kir so both backends share it, keeping the comment.
- **Second judge** (remove, net 3, risk low): The bodies are identical, and this is a trap-safety rule that both backends must share. emit_native_ops does not reach kir_c_ops_raw, though moving the predicate to kir_syms would be cleaner.

## `stage2/compiler/kir_c_ops_util.kai`

### 53-57  net 5, risk low, duplicate-logic
- **Claim** (X-identical-kai-100, X1-duplicate, 53-57): kc_slot_is_raw is nslot_is_raw, doc included
  - Evidence: kir_c_ops_util already imports emit_native_fn.
  - Copy that stays: stage2/compiler/emit_native_fn.kai:448
  - Defence: Identical to nslot_is_raw; direct import. kc_slot_is_raw is pub but used only in this file.
- **Second judge** (remove, net 6, risk low): kc_slot_is_raw and nslot_is_raw are identical, doc included, and kir_c_ops_util already imports emit_native_fn. The only external use is within the same file.

## `stage2/compiler/kir_c_ops_vec.kai`

### 51-54  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-103, X1-duplicate, 51-54): kc_tail is nvec_tail
  - Evidence: Pure [KVal] tail; host in kir.
  - Copy that stays: stage2/compiler/emit_native_vec.kai:210
  - Defence: Identical tail function; host in kir.
- **Second judge** (remove, net 3, risk low): kc_tail is identical to nvec_tail, with no cycle from emit_native_vec. Core drop(xs, 1) would also do it without coupling the C printer to the native vec module.

### 172-175  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-104, X1-duplicate, 172-175): kc_elem_slot is nfixed_elem_slot
  - Evidence: Host in kir_syms beside raw_scalar_slot.
  - Copy that stays: stage2/compiler/emit_native_vec.kai:457
  - Defence: Identical; raw_scalar_slot lives in kir_syms.
- **Second judge** (remove, net 3, risk low): kc_elem_slot and nfixed_elem_slot are identical, including the Int128 case. They can share the emit_native_vec import with K3512, or move to kir_syms.

## `stage2/compiler/kir_c_prog.kai`

### 58-61  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-105, X1-duplicate, 58-61): kcg_is_normal is kc_fn_is_plain
  - Evidence: Pure KFn predicate; host in kir.
  - Copy that stays: stage2/compiler/kir_c_fn.kai:382
  - Defence: Identical KFn predicate; host in kir.
- **Second judge** (remove, net 4, risk low): The predicate is identical. kir_c_prog is deliberately decoupled from kir_c_fn (KcFnPrinters), so move one documented copy to kir_c_core, which both import.

### 77-80  net 3, risk low, duplicate-logic
- **Claim** (P124-2, X1-duplicate, 77-80): kcg_boxed_params and kcg_n_list rebuild the 'void or N times KaiValue *' list that kcp_params_text(kcp_boxed_tys(n)) already builds.
  - Evidence: proto.kai:59-61: kcp_params_text returns 'void' for [] and otherwise joins with ', '; kcp_boxed_tys(n) yields n copies of 'KaiValue *'. kir_c_prog already imports kir_c_prog_proto (the helpers would need pub).
  - Copy that stays: stage2/compiler/kir_c_prog_proto.kai:59
  - Defence: kcg_boxed_params has one caller (170) and kcg_n_list only serves it. kcp_params_text(kcp_boxed_tys(n)) gives the same string, including 'void' for 0. kir_c_prog already imports kir_c_prog_proto. Both kcp helpers would need pub plus #[doc], which lowers the net gain.
- **Second judge** (remove, net 3, risk low): kcp_params_text(kcp_boxed_tys(n)) yields the same text, 'void' for 0 and a comma-joined list otherwise. kir_c_prog already imports kir_c_prog_proto. The net counts the #[doc]+pub additions.

### 313-329  net 15, risk low, duplicate-logic
- **Claim** (P124-1, X1-duplicate, 313-329): kcg_default_defs repeats kcg_default_globals line for line, differing only by the 'static ' prefix. kcg_default_extern (295-311) is a third variant of the same pair of declarations.
  - Evidence: Compared 108-124 with 313-329: same esym/ops destructuring, same nfx_op_base()+len(ops) and nfx_node_slots() sizes, same aligned(16). One function with a storage-qualifier parameter covers both.
  - Copy that stays: stage2/compiler/kir_c_prog.kai:108
  - Defence: No reason found to keep two copies. kcg_default_globals (108) and kcg_default_defs (313) differ only by 'static '. Each has one caller: line 268 (single TU) and line 452 (modular). The storage difference is real and must stay as a parameter, which costs a couple of lines. kcg_default_extern is a third variant without the alignment attribute; leave it.
- **Second judge** (remove, net 15, risk low): kcg_default_defs differs from kcg_default_globals only by the 'static ' prefix, so one linkage string parameter covers both with identical output. kcg_default_extern has a different shape and stays.

## `stage2/compiler/kir_c_prog_ffi.kai`

### 72-90  net 16, risk low, duplicate-logic
- **Claim** (P55-18, X1-duplicate, 72-90): kcf_is_unit, kcf_is_unknown, kcf_is_struct and kcf_is_out are copies of js_is_unit, ffi_is_unknown, ffi_is_struct and ffi_is_out. Make the last three pub(pkg) and use them.
  - Evidence: The bodies are identical single-constructor matches, and kir_c_prog_ffi.kai already imports compiler.emit_native_ffi (line 3).
  - Copy that stays: stage2/compiler/emit_native_ffi.kai:783
  - Defence: The bodies are identical. js_is_unit is already pub(pkg) and even used in kir_c_prog_ffi.kai:477, and the module imports emit_native_ffi, so there is no cycle. The other three need pub(pkg), a form stage2 already uses. Keep kcf_boxed_count.
- **Claim** (P124-6, X1-duplicate, 72-75): kcf_is_unit is identical to js_is_unit, which this same file already imports and calls at line 477.
  - Evidence: Both are match k { KFfiUnit -> true; _ -> false }. js_is_unit is pub(pkg) and compiler.emit_native_ffi is imported at line 3. kir_ffi_kinds.kai:86 is a third copy.
  - Copy that stays: stage2/compiler/emit_native_ffi.kai:195
  - Defence: Same match body as js_is_unit (pub(pkg), emit_native_ffi.kai:195). This file already imports it and calls it at line 477. The seven kcf_is_unit call sites just get renamed. No difference in behaviour.
- **Claim** (X-identical-kai-99, X1-duplicate, 72-75): kcf_is_unit is is_unit_kind
  - Evidence: Export is_unit_kind; no cycle.
  - Copy that stays: stage2/compiler/kir_ffi_kinds.kai:86
  - Defence: Identical to is_unit_kind; no cycle.
- **Claim** (X-identical-kai-98, X1-duplicate, 77-80): kcf_is_unknown is ffi_is_unknown
  - Evidence: kir_c_prog_ffi already imports emit_native_ffi.
  - Copy that stays: stage2/compiler/emit_native_ffi.kai:796
  - Defence: Identical to ffi_is_unknown; direct import.
- **Claim** (X-identical-kai-97, X1-duplicate, 82-85): kcf_is_struct is ffi_is_struct
  - Evidence: kir_c_prog_ffi already imports emit_native_ffi.
  - Copy that stays: stage2/compiler/emit_native_ffi.kai:783
  - Defence: Identical to ffi_is_struct; direct import.
- **Claim** (X-identical-kai-96, X1-duplicate, 87-90): kcf_is_out is ffi_is_out
  - Evidence: kir_c_prog_ffi already imports emit_native_ffi.
  - Copy that stays: stage2/compiler/emit_native_ffi.kai:330
  - Defence: Identical to ffi_is_out; direct import.
- **Second judge** (remove, net 16, risk low): The four predicates match js_is_unit, ffi_is_unknown, ffi_is_struct and ffi_is_out arm for arm, and emit_native_ffi is already imported. Delete 4 functions (about 20 lines) and add pub(pkg) with #[doc] on the three private ones. Count the Unit predicate only here, not again in K841.

### 402-413  net 5, risk low, duplicate-logic
- **Claim** (P124-7, X1-duplicate, 402-413): kcf_value_names, kcf_boxed_arg_names and kcf_unpack_slots are the same index recursion with a different per-element string; kcf_boxed_arg_names is identical to kcp_arg_names. kcf_boxed_param_list (117-122) is one more copy.
  - Evidence: proto.kai:56-57 and ffi.kai:405-406 both produce ["a0", ...] with the same recursion. One helper taking the prefix, or a map over an index list, replaces the set.
  - Copy that stays: stage2/compiler/kir_c_prog_proto.kai:56
  - Defence: kcf_boxed_arg_names is identical to kcp_arg_names, and proto does not import ffi, so there is no cycle. kcf_value_names (caller 391) and kcf_unpack_slots (caller 424) differ only in the per-element string, so one private helper covers them. The real gain is small after the helper, the pub and the #[doc]. The output strings must stay byte-identical.
- **Second judge** (remove, net 5, risk low): kcf_boxed_arg_names equals kcp_arg_names exactly, and kcf_boxed_param_list is a map of 'KaiValue *' over it. kir_c_prog_proto can be imported without a cycle, at the cost of a doc and an import line. kcf_value_names and kcf_unpack_slots use different strings and need not merge.

## `stage2/compiler/kir_c_prog_proto.kai`

### 17-34  net 17, risk low, duplicate-logic
- **Claim** (P124-8, X1-duplicate, 17-34): kcp_strip plus kcp_slot re-implement kslot_of_raw_ty, the Ty to KSlot mapping that peels dimension and refinement wrappers. kcp_strip is also a copy of nproto_strip_ty (emit_native_proto.kai:534).
  - Evidence: kir_lower_sig.kai:455-469 is pub and lists the same nine scalar arms, recurses through TyDimT/TyRefineT and defaults to SBoxed. A mapping change there (its comment says it must cover the mask-raw set) would have to be repeated here. kir_c_prog_proto would need to import kir_lower_sig; no direct cycle found.
  - Copy that stays: stage2/compiler/kir_lower_sig.kai:455
  - Defence: The nine scalar arms, the dimension and refinement peeling and the SBoxed default match kslot_of_raw_ty (kir_lower_sig.kai:455) exactly, and that function is pub. Neither module reaches the other transitively, so adding the import is acyclic. kcp_strip is used only by kcp_slot.
- **Claim** (X-identical-kai-79, X1-duplicate, 17-21): kcp_strip is nproto_strip_ty
  - Evidence: Both import emit_shared_proto; host there or beside Ty.
  - Copy that stays: stage2/compiler/emit_native_proto.kai:534
  - Defence: Identical to nproto_strip_ty; host in emit_shared_proto. The raw-return codegen note there stays with the survivor.
- **Second judge** (remove, net 17, risk low): kcp_strip plus kcp_slot has the same Dim/Refine peeling and scalar table as the pub kslot_of_raw_ty, with the same SBoxed default. A selective import of kir_lower_sig closes no cycle. Two call sites are renamed.

### 108-113  net 5, risk low, duplicate-logic
- **Claim** (X-identical-kai-72, X1-duplicate, 108-113): kcp_row_sym is pimpl_fnptr_sym; both backends must register the same symbol
  - Evidence: Both import emit_shared_proto, home of PimplRow and pimpl_csym; host it there.
  - Copy that stays: stage2/compiler/emit_native_proto.kai:421
  - Defence: Identical. emit_shared_proto can see user_boxed_adapter_sym, pimpl_csym and pimpl_row_needs_adapter.
- **Second judge** (remove, net 5, risk low): kcp_row_sym and pimpl_fnptr_sym have identical bodies, and the C and native backends must register the same symbol. Move one pub copy to emit_shared_proto, where pimpl_csym and pimpl_row_needs_adapter already live and which both files import.

## `stage2/compiler/kir_dump.kai`

### 85-91  net 7, risk low, duplicate-logic
- **Claim** (P124-12, X1-duplicate, 85-91): kir_join_names is a hand-written join with ', ', which join_with/string_join already provide.
  - Evidence: The same file uses join_with at lines 362 and 370 and string_join at 318. The only callers are lines 82 and 360.
  - Defence: Callers are only lines 82 and 360. join_with/string_join produce the same text for non-empty names (register and binder names), and this file already uses both.
- **Second judge** (remove, net 8, risk low): join_with(order, ", ") gives the same text, because install-order entries are effect names and never empty (the only case where the acc=="" test would differ). util is already imported and there is one call site.

### 214-230  net 8, risk low, duplicate-logic
- **Claim** (P124-14, X1-duplicate, 214-230): kir_dump_fn repeats the whole signature concatenation of kir_dump_fn_sig_pub before adding the blocks.
  - Evidence: Lines 217-225 match lines 199-206 item for item (kind kw, 'fn ', sym, params, ret, stateful and donor marks).
  - Copy that stays: stage2/compiler/kir_dump.kai:196
  - Defence: The items from the kind keyword to the donor mark are identical to kir_dump_fn_sig_pub (lines 197-207) in the same file. kir_dump_fn is that result wrapped in a newline, ' {', the blocks and '}'.
- **Second judge** (remove, net 8, risk low): kir_dump_fn's concatenation is exactly "\n", then kir_dump_fn_sig_pub(nm, f), then " {\n", the blocks and "}\n", with the same nine signature parts in the same order. The output is byte-identical.

### 538-562  net 14, risk low, duplicate-logic
- **Claim** (P124-13, X1-duplicate, 538-562): kir_dump_cases, kir_dump_assigns and kir_dump_vals are each the same accumulate-with-separator loop around a per-element format. kir_dump_op_thunks (112-118), kir_dump_slots (155-161), kir_dump_inits (474-480) and kir_dump_finits (489-495) repeat it too.
  - Evidence: Each has 'let sep = if acc == "" { "" } else { ", " }' and then recurses; each equals string_join(map(xs, f), ", ").
  - Defence: These are private accumulate-with-separator loops equal to string_join(map(..), ", "), since no element formats to an empty string. The output feeds the .kir.expected goldens and the modular cache key, so it must stay byte-identical, which it does.
- **Second judge** (remove, net 30, risk low): All the listed loops are join(map(xs, fmt), ", "). Every rendered element is non-empty, so the acc=="" separator test behaves the same. Net counts the small per-element formatters that remain for cases, assigns and finits. Dump text must stay byte-identical, since goldens and cache keys use it.

## `stage2/compiler/kir_inline.kai`

### 47-64  net 17, risk low, duplicate-logic
- **Claim** (P124-17, X1-duplicate, 47-64): kvs_program copies all sixteen KProgram fields by hand to change only fns.
  - Evidence: kir_nullary.kai:18, kir_sroa.kai:19 and kir_box_fold.kai:18 use 'KProgram { ...kp, fns: ... }' for the same operation.
  - Defence: All 16 KProgram fields are listed and only fns changes. The sibling passes kir_nullary, kir_sroa, kir_box_fold and kir_rc_pairs already use 'KProgram { ...kp, fns: ... }', so the build handles the spread.
- **Second judge** (remove, net 17, risk low): The sixteen-field copy changes only fns, so KProgram { ...kp, fns: ... } is equivalent. kir_nullary and kir_sroa already use that form on KProgram.

### 523-540  net 17, risk low, duplicate-logic
- **Claim** (P124-18, X1-duplicate, 523-540): kin_program repeats the same hand-written sixteen-field KProgram copy to replace fns.
  - Evidence: Every field except fns is kp.<same field>; the record spread used by the sibling passes does this in one line.
  - Defence: Same hand-written 16-field copy changing only fns, then passed to kvs_program. The record spread is equivalent.
- **Second judge** (remove, net 17, risk low): Same hand-written KProgram copy replacing only fns (fns2). The record spread is equivalent and already used on KProgram elsewhere.

### 656-659  net 4, risk low, duplicate-logic
- **Claim** (P124-20, X1-duplicate, 656-659): kin_region_some re-implements is_some. kvs_site_rewritten (441-444) is the same pattern over kvs_cell_of_site.
  - Evidence: match r { Some(_) -> true; None -> false }; stdlib core has pub fn is_some.
  - Copy that stays: stdlib/core/option.kai:10
  - Defence: Same as core is_some, which the compiler already uses in many modules (infer_*, fmt, kir_lower_fns). Three call sites (564, 683, 805) get renamed.
- **Second judge** (remove, net 4, risk low): kin_region_some is exactly core is_some, which the compiler already calls bare. Two call sites are renamed. kvs_site_rewritten is outside the cited range and names a concept.

### 799-802  net 4, risk low, duplicate-logic
- **Claim** (P124-21, X1-duplicate, 799-802): kin_prepend_rev and kin_prepend_rev_b in kir_inline_beta are identical.
  - Evidence: Both are 'match xs { [] -> acc; [x, ...rest] -> f(rest, [x, ...acc]) }' over [KBlock]. Count the removal once across the two files.
  - Copy that stays: stage2/compiler/kir_inline_beta.kai:628
  - Defence: Identical to kin_prepend_rev_b (kir_inline_beta.kai:628). kir_inline already imports kir_inline_beta, so there is no cycle. The survivor must become pub(pkg) with a #[doc] line, which lowers the net gain.
- **Claim** (P127-6, X1-duplicate, 799-802): kin_prepend_rev is identical to kin_prepend_rev_b in kir_inline_beta.kai.
  - Evidence: Both are (xs: [KBlock], acc: [KBlock]) with the same two arms. kir_inline imports beta, so beta's copy can be made pub(pkg).
  - Copy that stays: stage2/compiler/kir_inline_beta.kai:628
  - Defence: Identical to kin_prepend_rev_b, reachable through the existing import. Two call sites (lines 795 and 875).
- **Claim** (X-identical-kai-110, X1-duplicate, 799-802): kin_prepend_rev is kin_prepend_rev_b
  - Evidence: kir_inline already imports kir_inline_beta.
  - Copy that stays: stage2/compiler/kir_inline_beta.kai:628
  - Defence: Identical; direct import of kir_inline_beta.
- **Second judge** (remove, net 4, risk low): kin_prepend_rev and kin_prepend_rev_b are identical tail recursions. kir_inline already imports kir_inline_beta, so only pub(pkg) and a doc line are needed on the survivor.

### 905-908  net 4, risk low, duplicate-logic
- **Claim** (P127-5, X1-duplicate, 905-908): kin_entry_label is identical to kin_beta_entry in kir_inline_beta.kai.
  - Evidence: Both are `match f.blocks { [b, ..._] -> b.label; [] -> "" }`. kir_inline already imports kir_inline_beta, so one pub(pkg) copy serves both.
  - Copy that stays: stage2/compiler/kir_inline_beta.kai:730
  - Defence: Body identical to kin_beta_entry. kir_inline already imports kir_inline_beta, and pub(pkg) there needs no doc attribute (kin_lbl has none). Only two call sites in kir_inline.
- **Claim** (X-identical-kai-111, X1-duplicate, 905-908): kin_entry_label is kin_beta_entry
  - Evidence: kir_inline already imports kir_inline_beta.
  - Copy that stays: stage2/compiler/kir_inline_beta.kai:730
  - Defence: Identical to kin_beta_entry; direct import.
- **Second judge** (remove, net 4, risk low): kin_entry_label and kin_beta_entry are identical (first block label, or ""). Export the beta one with a doc line; the import already exists.

## `stage2/compiler/kir_lin.kai`

### 57-61  net 5, risk low, duplicate-logic
- **Claim** (P127-14, X1-duplicate, 57-61): kls_first3 reimplements the stdlib list take(xs, 3).
  - Evidence: stdlib/core/list.kai:23 defines `pub fn take(xs: [a], n: Int)`. The only caller is kls_label.
  - Defence: take(xs, 3) returns the same elements, and compiler modules already call take (import_cycles.kai, infer_synth.kai). Corrected range: the function starts at line 57.
- **Second judge** (remove, net 5, risk low): kls_first3 returns the same list as core take(xs, 3) for every length, and take is already used bare in the compiler. There is one call site.

### 62-69  net 8, risk low, duplicate-logic
- **Claim** (P127-15, X1-duplicate, 62-69): kls_sort and kls_insert repeat the string insertion sort ni_sort and ni_insert in ncore_index.kai.
  - Evidence: ncore_index.kai:154-163 has the same string_lt insertion. A shared copy would belong in compiler.util.
  - Copy that stays: stage2/compiler/ncore_index.kai:154
  - Defence: kls_insert and ni_insert are identical and both folds give the same order. The survivor must move to compiler.util, which kir_lin already imports; importing ncore_index from kir_lin would be an odd dependency. stdlib sort_by is another option. kls_sort is used only inside kir_lin.
- **Second judge** (remove, net 8, risk low): Both are insertion sorts using string_lt, so their output is identical. The shared copy should go in util, not be imported from ncore_index (which would drag cache modules into kir_lin). Net counts both files minus the new documented util helper.

### 295-299  net 4, risk low, duplicate-logic
- **Claim** (P127-13, X1-duplicate, 295-299): klin_slot_of is the same [(String, Bool)] association lookup as kls_const_in in kir_lin_model.kai.
  - Evidence: The bodies are identical apart from names. kls_const_in would need pub(pkg).
  - Copy that stays: stage2/compiler/kir_lin_model.kai:451
  - Defence: Identical association lookup over [(String, Bool)]. kir_lin already imports kir_lin_model. kls_const_in would need pub(pkg) and preferably a name that is not about constants.
- **Second judge** (remove, net 4, risk low): klin_slot_of and kls_const_in are the same first-match lookup over [(String, Bool)], and kir_lin already imports kir_lin_model. Export it with a doc line, preferably under a neutral name.

### 566-570  net 4, risk low, duplicate-logic
- **Claim** (P127-12, X1-duplicate, 566-570): klin_param is the same nth-param lookup as klo_nth (kir_lin_model.kai:665-669) and kin_param_at (kir_inline_beta.kai:353-356).
  - Evidence: All three are [KParam], Int -> Option[KParam] with `if i == 0 { Some(p) } else { recurse i - 1 }`. kir_lin imports kir_lin_model, and stdlib core/list.kai also has nth.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:665
  - Defence: Same behaviour as klo_nth and as the stdlib nth, which the compiler already calls (infer_instantiate.kai). Using nth needs no new export.
- **Claim** (X-identical-kai-66, X1-duplicate, 566-569): klin_param is klo_nth
  - Evidence: kir_lin already imports kir_lin_model.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:665
  - Defence: Identical to klo_nth; direct import.
- **Second judge** (remove, net 4, risk low): klin_param is identical to klo_nth, including negative and out-of-range indexes giving None. kir_lin already imports kir_lin_model; add pub(pkg) and a doc line.

## `stage2/compiler/kir_lin_model.kai`

### 784-789  net 6, risk low, duplicate-logic
- **Claim** (P127-17, X1-duplicate, 784-789): klo_ends reimplements the stdlib ends_with.
  - Evidence: stdlib/core/string.kai:60-62 defines ends_with, and compiler code already uses it (driver_core_load.kai:227). klo_ends is used only for the "_borrow" and "_b" suffix tests.
  - Defence: stdlib ends_with is equivalent: the runtime string_has_at returns false for a negative offset (core_parse.h:552), matching the length guard. The compiler already calls ends_with.
- **Second judge** (remove, net 6, risk low): Core ends_with calls string_has_at at len(s)-len(suffix). The runtime rejects a negative offset, so a suffix longer than the string is false, as in klo_ends.

## `stage2/compiler/kir_lower.kai`

### 323-326  net 2, risk low, duplicate-logic
- **Claim** (X-identical-kai-112, X1-duplicate, 323-326): regs_of_names is prelude_fill
  - Evidence: Identity-index fill; kir_lower already reaches resolve_state.
  - Copy that stays: stage2/compiler/resolve_state.kai:63
  - Defence: Identical to prelude_fill; no cycle.
- **Second judge** (remove, net 3, risk low): regs_of_names and prelude_fill are the same idx_prepend(n, n) fold. Put one documented helper in infer_index, which defines idx_prepend and is imported by both, rather than importing resolve_state into kir_lower.

### 375-378  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-107, X1-duplicate, 375-378): body_locals_loop is dump_minted
  - Evidence: Fold of binder_minted into LocalNames; host in local_names.
  - Copy that stays: stage2/compiler/infer_dump.kai:56
  - Defence: Identical fold; local_names is the natural host.
- **Second judge** (remove, net 4, risk low): body_locals_loop and dump_minted are identical and are fed the same three keys, so KIR naming and the dump must agree. A single function in a neutral module such as local_names (no cycle with handler_alias) serves both without infer_dump and kir_lower importing each other.

### 507-512  net 4, risk low, duplicate-logic
- **Claim** (P130-10, X1-duplicate, 507-512): lid_has re-implements emit_shared_fv.local_among.
  - Evidence: emit_shared_fv.kai:148 has the same signature and recursion over local_eq, and kir_lower.kai already imports emit_shared_fv. Callers of lid_has are in kir_lower_reuse, _arms and lid_uniq_go.
  - Copy that stays: stage2/compiler/emit_shared_fv.kai:148
  - Defence: Identical recursion to emit_shared_fv.local_among, and there is no cycle. kir_lower_reuse does not import emit_shared_fv, so add one import. kir_lower_arms needs one only if P130-12 is not applied. kir_lower's own lid_uniq_go also uses it.
- **Second judge** (remove, net 4, risk low): lid_has and local_among are identical, including local_eq argument order. kir_lower already imports emit_shared_fv; kir_lower_reuse and kir_lower_arms need one import line each.

### 615-618  net 4, risk low, duplicate-logic
- **Claim** (P130-9, X1-duplicate, 615-618): name_in_list re-implements util.list_has.
  - Evidence: util.kai:112 list_has has the same body. kir_lower.kai imports util and already calls list_has at line 613. name_in_list is used at kir_lower.kai:409 and kir_lower_exits.kai:71.
  - Copy that stays: stage2/compiler/util.kai:112
  - Defence: Same behaviour as util.list_has (pub), with the same argument order. kir_lower and kir_lower_exits both import util. No tools baseline or string reference names name_in_list.
- **Second judge** (remove, net 4, risk low): name_in_list and util.list_has behave the same. Its callers, kir_lower and kir_lower_exits, already import util.

## `stage2/compiler/kir_lower_arms.kai`

### 221-224  net 4, risk low, duplicate-logic
- **Claim** (P130-14, X1-duplicate, 221-224): arm_guarded is option.is_some.
  - Evidence: Body is Some -> true, None -> false. The file already uses is_some (line 420). Callers: arms.kai:419 and kir_lower_stmts.kai:1130, 1137, 1138.
  - Copy that stays: stdlib/core/option.kai:10
  - Defence: Exactly option.is_some from auto-loaded core, already used in this file. Update arms:419 and stmts 1130, 1137 and 1138. parse_control's arm_guarded is an unrelated function.
- **Second judge** (remove, net 4, risk low): arm_guarded is exactly option.is_some, which kir_lower_arms already calls. The four call sites (arms 419; stmts 1130, 1137, 1138) pass an Option[Expr] guard, so is_some reads the same. parse_control's arm_guarded is an unrelated function.

### 666-675  net 10, risk low, duplicate-logic
- **Claim** (P130-12, X1-duplicate, 666-675): nested_alias_binders repeats binders_minus. Its only call (lines 644-647) is exactly pat_decon_alias_binders(p, st.ctor_ix).
  - Evidence: binders_minus at kir_lower_bind.kai:236-243 has the same filter. pat_decon_alias_binders (bind.kai:233) is binders_minus(pat_alias_binders, pat_direct_alias_slots), matching the arguments `pat_alias_binders(...)` and `slots = pat_direct_alias_slots(p, st.ctor_ix)`. It is pub(pkg) and arms already imports the module.
  - Copy that stays: stage2/compiler/kir_lower_bind.kai:233
  - Defence: nested_alias_binders(all, direct) equals binders_minus, and the call equals pat_decon_alias_binders(p, st.ctor_ix), which is pub(pkg) and already imported. The `slots` let at line 643 becomes dead too. Move the two-line comment at 666-667 to the call site: it states the RC ordering invariant (dup nested binders before the token takes the shell).
- **Second judge** (remove, net 10, risk low): nested_alias_binders is binders_minus using lid_has, which has the same membership semantics. The only call equals the pub(pkg) pat_decon_alias_binders(p, st.ctor_ix), in an already imported module. `slots` has no other use. Keep the two-line ownership comment at the call.

## `stage2/compiler/kir_lower_bind.kai`

### 245-249  net 4, risk low, duplicate-logic
- **Claim** (P130-11, X1-duplicate, 245-249): binder_among is a third copy of the LocalId membership test.
  - Evidence: Same body as lid_has (kir_lower.kai:508) and local_among (emit_shared_fv.kai:148). Its only caller is binders_minus.
  - Copy that stays: stage2/compiler/emit_shared_fv.kai:148
  - Defence: Same membership test (if/true/else versus or). The only caller is binders_minus. Net assumes local_among survives, which costs one import of emit_shared_fv; calling lid_has would cost none but conflicts with P130-10.
- **Second judge** (remove, net 4, risk low): binder_among matches pub local_among in emit_shared_fv, including short-circuit. kir_lower_bind needs one new import. emit_shared_fv does not reach kir_lower_bind, so there is no cycle.

## `stage2/compiler/kir_lower_exits.kai`

### 146-197  net 7, risk low, duplicate-logic
- **Claim** (P133-20, X1-duplicate, 146-197): raw_let_slot (lines 146-159) and raw_mode_let_slot (185-197) repeat the same real/int/char/byte/fixed type-to-slot cascade. They differ only in the final else (Some(SBool) vs None). A single helper returning Option[KSlot] would serve both.
  - Evidence: Side-by-side read of the two if chains.
  - Defence: The real/int/char/byte/fixed cascades are identical and in the same module. They differ only in the fallback (SBool versus None), which a helper returning Option[KSlot] preserves. No existing helper does this: border_slot_of has a different fallback and includes bool.
- **Second judge** (remove, net 7, risk low): The real/int/char/byte/fixed cascade is identical and in the same order. A typed_raw_slot(Option[Ty]) : Option[KSlot] helper serves both without flags: `?? SBool` in raw_let_slot, used directly in raw_mode_let_slot.

## `stage2/compiler/kir_lower_fns.kai`

### 175-239  net 14, risk low, duplicate-logic
- **Claim** (P136-4, X1-duplicate, 175-239): The DTest, DBench and DCheck arms repeat the same enc / lower_fn / KRunner / recurse sequence.
  - Evidence: The three arms differ only in the RunnerKind, the params ([] or ps), the KRunnerKind and which dead counter is bumped. One helper covers all three.
  - Copy that stays: stage2/compiler/kir_lower_fns.kai:215
  - Defence: The three arms differ only in RunnerKind, params, KRunnerKind and a dead counter. A file-local helper covers them with no import issue. Codegen path, so medium risk.
- **Second judge** (remove, net 14, risk low): The DTest, DBench and DCheck arms make the same 11-argument lower_fn call and differ only in params. A helper taking enc, decl, params and body returns the KFn with no flags. KRunner construction and counters stay in the arms. Real saving is about half the claimed 28.

### 266-269  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-55, X1-duplicate, 266-269): type_ref_label is ref_decl_name
  - Evidence: Same two arms; type_text reachable.
  - Copy that stays: stage2/compiler/type_text.kai:51
  - Defence: Identical to ref_decl_name; no cycle.
- **Second judge** (remove, net 4, risk low): type_ref_label is byte-for-byte ref_decl_name (type_text.kai:51, pub(pkg)). It needs one import, and type_text does not reach kir_lower_fns.

## `stage2/compiler/kir_lower_forms.kai`

### 82-181  net 42, risk medium, duplicate-logic
- **Claim** (P136-17, X1-duplicate, 82-181): lower_fixed_vec_get, lower_fixed_vec_get_dyn and lower_fixed_vec_get_at are one read with two flags (raw, dyn).
  - Evidence: All three match [v, i], derive elem and n the same way, lower v boxed, choose the index atom and call fixed_vec_get_prim(v.mode, raw, dyn, elem, n). Only the result slot differs (SBoxed or kslot_of_raw_ty).
  - Copy that stays: stage2/compiler/kir_lower_forms.kai:154
  - Defence: The three functions share match, elem/n derivation, evaluation order and prim; only the raw flag, the dyn flag and the result slot differ. All are in one file, so lower_fixed_vec_get_at can take a raw flag. Keep the comments on boxed versus inline base.
- **Second judge** (remove, net 42, risk medium): lower_fixed_vec_get and _dyn are lower_fixed_vec_get_at with the boxed result (raw=false, SBoxed slot). The helper already takes dyn; one raw Bool passes straight into fixed_vec_get_prim and picks the slot. Elem, length and lowering order are identical.

## `stage2/compiler/kir_lower_match.kai`

### 880-893  net 11, risk low, duplicate-logic
- **Claim** (P136-24, X1-duplicate, 880-893): lit_atom is a byte-identical copy of pt_lit_atom.
  - Evidence: Lines 89-97 and 885-893 have the same arms (EInt, EBool, EChar, EStr, EReal, EFixed, _ -> KUnitV). Both are in the same file, so there is no import obstacle.
  - Copy that stays: stage2/compiler/kir_lower_match.kai:89
  - Defence: The arms of lit_atom and pt_lit_atom are identical, in the same file. lit_atom is pub(pkg) but grep finds uses only here (lines 875, 877). The typer-invariant note can move to pt_lit_atom.
- **Second judge** (remove, net 11, risk low): lit_atom is byte-identical to pt_lit_atom in the same file and is used only at lines 875 and 877. Move the short note about non-literals yielding unit to the survivor.

### 895-902  net 8, risk low, duplicate-logic
- **Claim** (P136-25, X1-duplicate, 895-902): lit_bind_whole duplicates lm_bind_whole.
  - Evidence: Both bind PBind/PAs with ls_let(st, b, SBoxed, KLitOp(scrv), KAt(p.line, p.col)); lm_bind_name is exactly that call.
  - Copy that stays: stage2/compiler/kir_lower_match.kai:491
  - Defence: lm_bind_name is exactly ls_let(st, b, SBoxed, op, KAt), so lit_bind_whole behaves the same as lm_bind_whole, in the same file. A fix for P136-B2 in lm_bind_whole would then also reach this path; check that.
- **Second judge** (remove, net 9, risk low): lit_bind_whole equals lm_bind_whole in the same file: lm_bind_name is ls_let with SBoxed and KAt(p.line, p.col).

### 967-971  net 5, risk low, duplicate-logic
- **Claim** (P130-13, X1-duplicate, 967-971): rec_has_discriminating_field is identical to any_field_discriminating in kir_lower_bind.kai.
  - Evidence: Both recurse over [PField] with psub_is_discriminating. any_field_discriminating is pub(pkg) and match.kai already calls functions from that module.
  - Copy that stays: stage2/compiler/kir_lower_bind.kai:54
  - Defence: Identical to any_field_discriminating (pub(pkg) in kir_lower_bind), which kir_lower_match already imports. Callers are at lines 962 and 1013.
- **Second judge** (remove, net 6, risk low): rec_has_discriminating_field is identical to pub(pkg) any_field_discriminating in kir_lower_bind, which kir_lower_match already imports.

### 996-1000  net 5, risk low, duplicate-logic
- **Claim** (P136-27, X1-duplicate, 996-1000): rec_emit_whole_arm repeats lm_emit_catchall_arm, as does the `_` arm of lit_emit_arm (857-861).
  - Evidence: All three do bind-whole, ls_seal(KBr(body_lbl)), LMArm(reopen(st2, body_lbl), body_lbl).
  - Copy that stays: stage2/compiler/kir_lower_match.kai:478
  - Defence: Same bind, seal and reopen, and same LMArm result as lm_emit_catchall_arm, once the bind helpers are unified. One caller (line 993). The lit_emit_arm '_' arm can use it too.
- **Second judge** (remove, net 10, risk low): rec_emit_whole_arm and the `_` arm of lit_emit_arm do the same bind, seal and reopen as lm_emit_catchall_arm, in the same file and with the same KIR positions. The corresponding bind_whole copies then lose their callers.

### 1035-1042  net 8, risk low, duplicate-logic
- **Claim** (P136-26, X1-duplicate, 1035-1042): rec_bind_whole is a third copy of the same catch-all bind.
  - Evidence: Its body is identical to lit_bind_whole (lines 898-902).
  - Copy that stays: stage2/compiler/kir_lower_match.kai:491
  - Defence: Body identical to lit_bind_whole and equivalent to lm_bind_whole. The only use is line 997.
- **Claim** (X-identical-kai-45, X1-duplicate, 1035-1042): rec_bind_whole is lit_bind_whole
  - Evidence: Same file; its comment already says it mirrors lit_bind_whole.
  - Copy that stays: stage2/compiler/kir_lower_match.kai:898
  - Defence: Same file, identical to lit_bind_whole.
- **Second judge** (remove, net 9, risk low): rec_bind_whole is identical to lit_bind_whole and lm_bind_whole. Point it at lm_bind_whole.

## `stage2/compiler/kir_lower_raw.kai`

### 68-199  net 34, risk medium, duplicate-logic
- **Claim** (P139-10, X1-duplicate, 68-199): Five copies of the same peel-Dim/Refine-then-test-constructor pair (real, int, bool, char, byte), plus kir_fixed_raw_slot_t, all re-derive what kslot_of_raw_ty computes.
  - Evidence: kir_lower_sig.kai:457-470 kslot_of_raw_ty maps every one of these types with the same Dim/Refine peeling. Moved into this module, each predicate becomes a comparison on its slot.
  - Copy that stays: stage2/compiler/kir_lower_sig.kai:457
  - Defence: The predicates repeat the peeling in kslot_of_raw_ty. It can move to kir_lower_raw (needs only Ty and KSlot) with no cycle. KSlot has no Eq derive, so each predicate still needs a match. kir_ty_is_fixed_raw must test the four fixed slots, because SBoxed would no longer mean 'not fixed'. The estimate of 50 lines is high.
- **Claim** (P139-4, C4-false-comment, 80-92): kir_ty_is_int comment says Int is raw-promoted only for let-binder RHS and EVar reads, NEVER Int arith or bit-ops. It also narrates the 'np-real lane'.
  - Evidence: Lines 255-256 promote Int arith, 289 bit ops, 283-286 field reads and vec_get.
  - Defence: False: Int arithmetic, bit ops and field reads are promoted (lines 255-289). The use-after-free and fresh-box trap is also stated in the module header. Keep a short synopsis.
- **Second judge** (remove, net 34, risk medium): kslot_of_raw_ty peels Dim and Refine the same way, so each of the five predicates equals a test of its slot. There is no cycle: kir_lower_sig does not reach kir_lower_raw, though moving the mapping down into raw would layer better. Keep the fixed-width filter. The kir_ty_is_int comment saying Int arithmetic is never raw is false, since kir_kind_is_raw raw-lowers Int + - *; fix it.

## `stage2/compiler/kir_lower_reuse.kai`

### 261-267  net 5, risk low, duplicate-logic
- **Claim** (P139-14, X1-duplicate, 261-267): The RNDrop arm of rn_direct_acct inlines the body of rn_proj_drop.
  - Evidence: Both do ls_fresh_reg, KLet(greg, SBoxed, KProj(donor, i)), then KRC(KDrop(KVar(greg))).
  - Copy that stays: stage2/compiler/kir_lower_reuse.kai:356
  - Defence: The arm emits exactly what rn_proj_drop (line 356, same module) emits: fresh register, KProj, KDrop, in the same order.
- **Second judge** (remove, net 5, risk low): The RNDrop arm emits exactly what rn_proj_drop emits (fresh register, KProj let, KDrop), and it is in the same module.

### 686-705  net 12, risk low, duplicate-logic
- **Claim** (P139-15, X1-duplicate, 686-705): lower_consumed_pad repeats lower_pad_begin's pad-open block.
  - Evidence: Lines 605-624 and 687-704 both take a fresh register, emit KPrim(KpPadOpen, map(regs, ..)), and return PadB(Some(outer), unw_with_pad(.. reg: pr, regs, pushed: outer.pushed, flight: outer.flight)).
  - Copy that stays: stage2/compiler/kir_lower_reuse.kai:605
  - Defence: The pad-open block matches lower_pad_begin's, differing only in how regs is computed, and both are in one module. A shared helper taking x, outer, regs and st preserves behaviour; lp_disjoint and each caller's regs stay where they are.
- **Second judge** (remove, net 12, risk low): The pad-open block (fresh register, KpPadOpen, UnwPadOpen keeping pushed and flight) is identical in both functions. Only the computed regs differ, and that passes as a plain value to one helper.

### 940-949  net 6, risk low, duplicate-logic
- **Claim** (P139-18, X1-duplicate, 940-949): emit_reuse_leaf_dups has the same body as emit_direct_dups.
  - Evidence: Both recurse with ls_emit(st, KRC(KDup(KVar(ls_reg_of(st, n))), pos)) (901-904 and 944-948). Its two callers in kir_lower_ctors.kai can call emit_direct_dups.
  - Copy that stays: stage2/compiler/kir_lower_reuse.kai:901
  - Defence: The body equals emit_direct_dups (line 901), and its two callers are in kir_lower_ctors.kai. The comment explaining why the dup balances the donor's decref cascade is a real RC invariant and must move to the survivor or the call sites.
- **Second judge** (remove, net 8, risk low): emit_reuse_leaf_dups has the same body as emit_direct_dups over [LocalId]. Point the two calls in kir_lower_ctors at the survivor and keep a short note about the fresh-alloc path.

### 1065-1075  net 9, risk low, duplicate-logic
- **Claim** (P139-19, X1-duplicate, 1065-1075): trmc_drop_nth re-implements drop_at (drop the n-th Expr).
  - Evidence: closure_spec_emit.kai:205 `pub(pkg) fn drop_at(xs: [Expr], n: Int)` gives the same result; the only caller is kir_lower_calls.kai:664 with i=0 and acc=[].
  - Copy that stays: stage2/compiler/closure_spec_emit.kai:205
  - Defence: trmc_drop_nth(cargs, hole, 0, []) and drop_at(cargs, hole) agree for in-range, out-of-range and negative indexes. The only caller is kir_lower_calls.kai:664. closure_spec_emit imports no kir_lower module, so there is no cycle. The import costs one line.
- **Second judge** (remove, net 9, risk low): trmc_drop_nth(xs, hole, 0, []) equals drop_at(xs, hole), including out-of-range and negative indexes, which keep everything. There is one caller (kir_lower_calls:664), and closure_spec_emit imports no kir_lower module, so there is no cycle.

## `stage2/compiler/kir_lower_scalar.kai`

### 53-54  net 2, risk low, duplicate-logic
- **Claim** (P139-24, X1-duplicate, 53-54): LRes2([KVal], LowerSt) has the same shape as LResMany.
  - Evidence: kir_lower.kai:202 `pub type LResMany = LResMany([KVal], LowerSt)`; LRes2 is used only by lower_fixed_vec_elems in kir_lower_forms.kai.
  - Copy that stays: stage2/compiler/kir_lower.kai:202
  - Defence: LRes2 has the same shape as LResMany (kir_lower.kai:202). It appears only in scalar (definition) and kir_lower_forms.kai.
- **Second judge** (remove, net 3, risk low): LRes2 has the same shape as pub LResMany from kir_lower. Its uses are only in lower_fixed_vec_elems and its caller.

### 122-135  net 5, risk low, duplicate-logic
- **Claim** (P139-26, X1-duplicate, 122-135): border_slot_of re-derives the type-to-raw-slot mapping of kslot_of_raw_ty, differing in the SReal fallback.
  - Evidence: kir_lower_sig.kai:457-470 maps the same types to the same slots; border_slot_of only needs to map None/SBoxed to SReal.
  - Copy that stays: stage2/compiler/kir_lower_sig.kai:457
  - Defence: Same type-to-slot mapping as kslot_of_raw_ty, including Dim and Refine peeling; only None and SBoxed map to SReal. kir_lower_sig is already imported. The function itself must stay, since walk, stmts, exits and litraw call it.
- **Second judge** (remove, net 5, risk low): border_slot_of equals kslot_of_raw_ty with SBoxed and None mapped to SReal, for every Ty including peeled and fixed-width ones. A short match replaces the cascade with no flag.

## `stage2/compiler/kir_lower_sig.kai`

### 49-54  net 3, risk low, duplicate-logic
- **Claim** (P139-31, X1-duplicate, 49-54): ls_ctor_tag repeats ctor_tag_of over st.ctor_ix.
  - Evidence: Both match ctor_ix_row(..) with Some(row) -> ctor_row_tag(row), None -> 0 (50-54 and 362-365). ls_ctor_tag can call ctor_tag_of(st.ctor_ix, c).
  - Copy that stays: stage2/compiler/kir_lower_sig.kai:362
  - Defence: Identical match to ctor_tag_of (line 362) in the same module. The pub ls_ctor_tag stays as a one-line call.
- **Second judge** (remove, net 3, risk low): ls_ctor_tag is ctor_tag_of(st.ctor_ix, c) spelled out, in the same module. Keep the public ls_ctor_tag as a one-line delegation.

### 408-427  net 16, risk low, duplicate-logic
- **Claim** (P139-35, X1-duplicate, 408-427): lower_params and lower_params_idx are lower_params_sig_idx with empty type and mask lists; the acc parameter is always [].
  - Evidence: param_slot_for([], []) is SBoxed, giving the same KParam. Callers: line 489 and kir_lower_fns.kai:552, both passing [].
  - Copy that stays: stage2/compiler/kir_lower_sig.kai:492
  - Defence: param_slot_for with an empty mask returns SBoxed, and both builders produce the same KParam. Callers are sig:489 and fns:552, both with []. lower_params can stay as a one-line call to lower_params_sig_idx, deleting lower_params_idx.
- **Second judge** (remove, net 17, risk low): param_slot_for([], []) is SBoxed, so lower_params_sig_idx with empty lists builds the same KParams in the same order. The only external caller (kir_lower_fns:552) passes acc=[], so lower_params_idx and the acc parameter can go.

### 626-636  net 11, risk low, duplicate-logic
- **Claim** (P139-38, X1-duplicate, 626-636): kir_extern_handler_c_symbol re-implements handler_alias.extern_handler_c_symbol, returning "" where that returns None.
  - Evidence: handler_alias.kai:298-304 has the identical match on EIntrinsic(InExternHandler, [a]) / EStr non-triple / strip_string_quotes, and this file already imports compiler.handler_alias.
  - Copy that stays: stage2/compiler/handler_alias.kai:298
  - Defence: Same match as handler_alias.extern_handler_c_symbol (pub(pkg), module already imported). `?? ""` at the two call sites reproduces the behaviour, including an empty string literal.
- **Second judge** (remove, net 12, risk low): Same match and same strip_string_quotes as handler_alias.extern_handler_c_symbol, which is already imported. option.unwrap_or(..., "") at the two call sites keeps behaviour exactly.

## `stage2/compiler/kir_lower_stmts.kai`

### 840-1015  net 27, risk low, duplicate-logic
- **Claim** (P142-7, X1-duplicate, 840-1015): The arm-finishing sequence (lower_arm_rc, tcp_seed_after_arm_rc, ls_set_arm_tok(lower_branch_into(match_arm_scr_drop))) is written four times. One helper would serve all of them.
  - Evidence: Copies at 840-850, 934-944, 990-1000 and 1005-1015 differ only in the input state name. Each restores the arm_tok of the state before lower_arm_rc.
  - Copy that stays: stage2/compiler/kir_lower_stmts.kai:934
  - Defence: The four sequences (840-850, 934-944, 990-1000, 1005-1015) are the same when parameterised by the state before lower_arm_rc, whose arm_tok each restores. All are in one module, so there is no import cycle. The guard path at 1137-1142 has a different shape and stays. The net after the helper signature is about 14. The code orders RC operations, hence medium risk.
- **Claim** (P142-6, X1-duplicate, 945-959): In `lower_one_group`, the non-catch-all single-arm branch rebuilds `[Arm(p, g, body)]` (which is `group`) and makes the same `lower_group_chain` call as the `_` arm.
  - Evidence: Lines 946-958 pass the same arguments as line 961: scrv, join, lcont, lbl, ldef, owned, sd, mscr0, pend0, reopen(st, lbl).
  - Copy that stays: stage2/compiler/kir_lower_stmts.kai:961
  - Defence: [Arm(p, g, body)] is group, and the other arguments match the call on line 961. A guarded match arm ([Arm(p, _, body)] if var_arm_is_tag_catchall(p) ->) with fall-through to _ removes the copy. Guarded arms are already used in stage2/compiler (guard_iface.kai), so the syntax is accepted there. A plain one-line call in the else branch would wrap, so use the guard form.
- **Second judge** (remove, net 27, risk low): The four sites (default, lone catch-all, chain catch-all, chain subtest) run the same calls with guarded=false and take arm_tok from the pre-rc state, so one flag-free helper fits. The guarded path at line 1137 stays. The lone non-catch-all branch rebuilds `group` and can fold into `_` with a pattern guard.

## `stage2/compiler/kir_sroa.kai`

### 98-101  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-109, X1-duplicate, 98-101): sr_defines is bf_defines
  - Evidence: KStmt defines-name test; host in kir.
  - Copy that stays: stage2/compiler/kir_box_fold.kai:70
  - Defence: Identical KStmt test; host in kir.
- **Second judge** (remove, net 3, risk low): sr_defines and bf_defines are identical. kir_box_fold does not import kir_sroa, so there is no cycle. The count includes the added import and #[doc].

## `stage2/compiler/kir_tail_exit.kai`

### 256-257  net 1, risk low, duplicate-logic
- **Claim** (P145-8, X1-duplicate, 256-257): kt_has re-implements util list_has.
  - Evidence: any(xs, y => y == x) over [String]. list_has is pub; the file needs only import compiler.util.
  - Copy that stays: stage2/compiler/util.kai:112
  - Defence: Same behaviour as list_has, and util does not reach kir_tail_exit, so no cycle. The file does not import compiler.util, so the new import offsets one of the two removed lines (function and blank).
- **Second judge** (remove, net 1, risk low): Same membership test as util.list_has. util is a leaf module, so there is no cycle. The saving after adding the import is marginal.

### 258-261  net 3, risk low, duplicate-logic
- **Claim** (P145-9, X1-duplicate, 258-261): kt_find is the same block-by-label lookup as klc_find (sr_block_succs in kir_sroa_flow.kai:123 does it a third time).
  - Evidence: Identical recursion: if b.label == l then Some(b) else recurse. klc_find is private and needs to be shared, for example from compiler.kir.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:46
  - Defence: Identical recursion to klc_find, and kir_lin_model does not reach kir_tail_exit. Sharing needs klc_find exported with a #[doc], or moved to compiler.kir, plus an import, so the net is about 2-3 lines. klc_block takes a LinCfg and cannot be used as is. sr_block_succs returns successors and is not the same function.
- **Second judge** (remove, net 4, risk low): Same first-match lookup by label. The one caller (line 83) can use core find(blocks, b => b.label == l). Do not import kir_lin_model for this.

## `stage2/compiler/kir_tail_region.kai`

### 36-36  net 1, risk low, duplicate-logic
- **Claim** (P145-10, X1-duplicate, 36-36): kg_has re-implements list_has.
  - Evidence: Same body, and the file already imports compiler.util.
  - Copy that stays: stage2/compiler/util.kai:112
  - Defence: Same behaviour as list_has, and compiler.util is already imported.
- **Second judge** (remove, net 2, risk low): Same behaviour as list_has, and util is already imported in kir_tail_region.

### 51-57  net 7, risk low, duplicate-logic
- **Claim** (P127-19, X1-duplicate, 51-57): kg_init is a second copy of klc_init_val (the atom inside a KSlotInit).
  - Evidence: Both match SIBoxed, SIInt64, SIReal and SIEnum to v. klc_init_val is already pub(pkg), and kir.kai would be a neutral home.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:150
  - Defence: Identical to klc_init_val, which is already pub(pkg) with a doc. kir_lin_model does not import the tail modules, so there is no cycle. Net is the 7 lines less one import line. kir.kai would be a more neutral home.
- **Claim** (P145-11, X1-duplicate, 51-56): kg_init is identical to pub(pkg) klc_init_val.
  - Evidence: Both return v for SIBoxed, SIInt64, SIReal and SIEnum. grep 'SIReal(v) -> v' finds exactly these two.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:148
  - Defence: Arm for arm the same as pub(pkg) klc_init_val. kir_lin_model does not reach kir_tail_region. The cost is one import, which the trailing blank line offsets.
- **Second judge** (remove, net 7, risk low): Identical four-arm match to the already pub(pkg) klc_init_val. kir_lin_model does not reach kir_tail_region, so one import suffices.

## `stage2/compiler/kir_tail_report.kai`

### 74-75  net 1, risk low, duplicate-logic
- **Claim** (P145-16, X1-duplicate, 74-75): kr_has re-implements list_has.
  - Evidence: any(xs, y => y == x) over [String].
  - Copy that stays: stage2/compiler/util.kai:112
  - Defence: Same behaviour as list_has. The file does not import compiler.util, so the import offsets one of the two removed lines.
- **Second judge** (remove, net 1, risk low): Same behaviour as list_has. It needs a new import of the leaf util module, so the saving is marginal.

## `stage2/compiler/law_checks.kai`

### 268-272  net 5, risk low, duplicate-logic
- **Claim** (P145-18, X1-duplicate, 268-272): lc_te_empty re-implements list_is_empty.
  - Evidence: [] -> true, _ -> false. The file already imports compiler.util.
  - Copy that stays: stage2/compiler/util.kai:120
  - Defence: Same as list_is_empty, compiler.util is already imported, and grep finds no use outside law_checks.kai.
- **Second judge** (remove, net 5, risk low): Identical to list_is_empty, and law_checks already imports util.

## `stage2/compiler/layout_derive.kai`

### 47-72  net 8, risk low, duplicate-logic
- **Claim** (P145-24, X1-duplicate, 47-72): The AST-building helpers ld_var, ld_call, ld_ty and ld_param are copies of the jd_ ones.
  - Evidence: ld_var and jd_var are identical; ld_call/jd_call and ld_ty/jd_ty differ only in names; ld_param differs in Option wrapping. Both modules already share compiler.derive_reach, a natural home.
  - Copy that stays: stage2/compiler/json_derive.kai:41
  - Defence: ld_var, ld_call and ld_ty match the jd_ versions; ld_param differs only in wrapping ptype in Some. derive_reach reaches neither module, so it can host them. The pub(pkg) and #[doc] lines reduce the net. ld_int, ld_lib, ld_prim and ld_byte_arr in the range stay.
- **Claim** (X-identical-kai-24, X1-duplicate, 47-50): ld_var is jd_var
  - Evidence: Both modules import derive_reach, home of derive_ctor_id; host the helper there.
  - Copy that stays: stage2/compiler/json_derive.kai:41
  - Defence: Identical to jd_var; hosting in derive_reach or importing json_derive creates no cycle. Net saving is tiny.
- **Second judge** (remove, net 8, risk low): ld_var, ld_call and ld_ty match jd_var, jd_call and jd_ty exactly, and json_derive does not import layout_derive. ld_param differs (TypeExpr against Option), so its callers would need Some. The count includes the import and docs. A shared builder module would be a cleaner home.

### 153-168  net 15, risk low, duplicate-logic
- **Claim** (P145-25, X1-duplicate, 153-168): ld_lower duplicates string_to_lower_ascii (and jd_lower), justified by an obsolete bundle-order comment.
  - Evidence: Loop bodies are identical. The comment says this module precedes `protos` in the bundle, but modules now resolve by import and protos_derive_binser does not import layout_derive.
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:262
  - Defence: The loop is identical to string_to_lower_ascii (pub(pkg)). protos_derive_binser does not reach layout_derive, even transitively. The stage2 Makefile has kaic1 compile from main.kai by imports, so the bundle-order comment is obsolete.
- **Claim** (X-identical-kai-23, X1-duplicate, 153-167): ld_lower re-implements string_to_lower_ascii under the same stale bundle-order comment
  - Evidence: Same loop as string_to_lower_ascii; no import cycle.
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:262
  - Defence: Same loop and same stale bundle comment; no cycle.
- **Second judge** (remove, net 16, risk low): Same loop as the pub(pkg) string_to_lower_ascii. protos_derive_binser does not import layout_derive or its importers, so there is no cycle, and the bundle-order comment is obsolete.

### 464-472  net 6, risk low, duplicate-logic
- **Claim** (P145-28, X1-duplicate, 464-472): layout_order_name and layout_is_unsigned_head hand-write is_some with a match.
  - Evidence: Both are 'Some(_) -> true, None -> false' and can be is_some(layout_order_of(u)) and is_some(layout_width_of(n)).
  - Copy that stays: stdlib/core/option.kai:10
  - Defence: Both are plain is_some, which the compiler already uses (for example in kir_tail). The claimed range was too long: layout_is_signed_head at 474-477 is not a duplicate and stays.
- **Second judge** (remove, net 6, risk low): Keep both named predicates, but make each body a one-line is_some(...), which has identical semantics.

## `stage2/compiler/lint.kai`

### 184-192  net 8, risk low, duplicate-logic
- **Claim** (P148-24, X1-duplicate, 184-192): prepend_tagged_loop has the same body as dc_tag in lint_idiom.
  - Evidence: lint_idiom.kai:289-292 is identical apart from names. lint.kai already imports lint_idiom, so one pub(pkg) helper serves both.
  - Copy that stays: stage2/compiler/lint_idiom.kai:289
  - Defence: Same body as dc_tag. lint.kai already imports lint_idiom, so no cycle. dc_tag needs pub(pkg) and a #[doc] line.
- **Second judge** (remove, net 9, risk low): Same accumulator body as dc_tag. lint already imports lint_idiom. prepend_tagged keeps its list_reverse and calls dc_tag, which needs pub(pkg) and #[doc].

### 303-335  net 25, risk low, duplicate-logic
- **Claim** (P148-23, X1-duplicate, 303-335): opt_list, stmt_expr_list and lint_exprs re-implement xp_stmt_positions plus lint_positions.
  - Evidence: expr_positions.kai:158-170 yields the same subexpressions in the same order for every Stmt variant. lint_idiom.kai:742 already uses it. lint.kai:238 can call lint_positions(xp_stmt_positions(s), ...). lint_positions (322-327) stays.
  - Copy that stays: stage2/compiler/expr_positions.kai:158
  - Defence: xp_stmt (expr_positions.kai:160-168) yields the same subexpressions in the same order for all seven Stmt variants. lint.kai already imports the module, and the three helpers have no other users. lint_positions stays.
- **Claim** (P202-26, X1-duplicate, 303-308): `opt_list` is defined both here and in resume_scan.kai:60-63.
  - Evidence: Both map Some(x) -> [x] and None -> [] over Option[Expr]. Sharing needs one of them made pub(pkg).
  - Copy that stays: stage2/compiler/resume_scan.kai:60
  - Defence: Identical private opt_list in both files. No option-to-list helper exists in option.kai or util.kai. lint can import resume_scan without a cycle, since none of its importers or dependencies leads back to lint. This costs one import line and couples lint to a codegen pass, so the value is small.
- **Second judge** (remove, net 25, risk low): xp_stmt yields the same expressions in the same order for every Stmt variant, and lint_positions ignores the position kind. opt_list, stmt_expr_list and lint_exprs have no other callers in lint.kai.

## `stage2/compiler/lint_idiom.kai`

### 165-173  net 9, risk low, duplicate-logic
- **Claim** (P148-27, X1-duplicate, 165-173): arity_one and is_unary (94-102) are the same one-element test.
  - Evidence: Identical bodies over different element types; one generic helper or a `[_]` pattern covers both.
  - Copy that stays: stage2/compiler/lint_idiom.kai:94
  - Defence: Same one-element test. A `[_]` pattern or dropping the check (Some has fixed arity) replaces it; the only caller is line 160.
- **Second judge** (remove, net 9, risk low): is_unary and arity_one are the same one-element test in one file. One generic function over [a] serves both.

## `stage2/compiler/lint_redundant.kai`

### 341-356  net 6, risk low, duplicate-logic
- **Claim** (P148-25, X1-duplicate, 341-356): wraps_some/mo_is_some_ctor repeat is_some_ctor from lint_idiom.
  - Evidence: lint_idiom.kai:158-163 does the same ESym/Some test, adding an arity check that the constructor already guarantees. The import already exists.
  - Copy that stays: stage2/compiler/lint_idiom.kai:158
  - Defence: Same Some test; the extra arity check is always true for Some. lint_redundant already imports lint_idiom. wraps_some stays, and is_some_ctor needs pub(pkg) plus a doc, so the net saving is about 6.
- **Second judge** (remove, net 6, risk low): The only difference is the arity check. Lint runs only on programs that typecheck (lint_checked), where Some always has one argument. lint_redundant already imports lint_idiom; is_some_ctor needs pub(pkg) and #[doc].

## `stage2/compiler/live_fns.kai`

### 38-41  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-37, X1-duplicate, 38-41): lf_is_fn is dm_is_fn
  - Evidence: live_fns already imports core_cut.
  - Copy that stays: stage2/compiler/core_cut.kai:475
  - Defence: Identical; direct import of core_cut exists.
- **Second judge** (remove, net 4, risk low): Identical DFn predicate, and live_fns already imports core_cut. dm_is_fn needs pub(pkg) and #[doc].

## `stage2/compiler/migrate.kai`

### 68-75  net 4, risk low, duplicate-logic
- **Claim** (P151-9, X1-duplicate, 68-75): scan_decl lists the seven annotation wrappers by hand instead of using decl_transparent_inner.
  - Evidence: ast_decl.kai:421-430 unwraps the same seven constructors; migrate_sites.kai and local_names.kai already use it.
  - Copy that stays: stage2/compiler/ast_decl.kai:421
  - Defence: decl_transparent_inner unwraps exactly the same seven constructors, and ast_decl is already imported (no cycle). scan_decl then matches fewer than 8 constructors, so the now-stale tools/baselines/walker-catchall/migrate.kai__scan_decl entry must be deleted or that gate fails.
- **Second judge** (remove, net 4, risk low): scan_decl's seven wrapper arms are exactly the set decl_transparent_inner handles, each recursing on inner. A `_ -> match` with None -> [] is equivalent, and ast_decl is already imported.

### 83-86  net 4, risk low, duplicate-logic
- **Claim** (P151-11, X1-duplicate, 83-86): sum_ints/add2 are the same functions as sum_flips/add_int in the same file.
  - Evidence: Line 83 reduce(ns,0,add2) and line 720 reduce(ns,0,add_int); add2 and add_int are both a + b.
  - Copy that stays: stage2/compiler/migrate.kai:717
  - Defence: sum_ints/add2 and sum_flips/add_int are identical private functions in the same file. Callers only need renaming.
- **Second judge** (remove, net 4, risk low): sum_ints/add2 are identical to sum_flips/add_int in the same file. Only call sites need renaming.

### 99-106  net 4, risk low, duplicate-logic
- **Claim** (P151-10, X1-duplicate, 99-106): decl_flip_count repeats the same seven-wrapper unwrap.
  - Evidence: Same constructor list as ast_decl.kai:421-430 and lines 68-74.
  - Copy that stays: stage2/compiler/ast_decl.kai:421
  - Defence: Same seven constructors and same recursion as decl_transparent_inner. decl_flip_count keeps enough arms for its walker-catchall entry to stay.
- **Second judge** (remove, net 4, risk low): decl_flip_count has the same seven wrappers, each recursing on inner, with fallback 0. decl_transparent_inner covers them exactly.

### 147-149  net 2, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-86, X1-duplicate, 147-149): Private with_kind re-implements the pub anf_ops.with_kind
  - Evidence: Identical body. Either import anf_ops or inline the record spread at the call sites (the latter avoids any import-cycle question).
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Body identical to pub anf_ops.with_kind. anf_ops imports only ast and marks, so no cycle. Net counts function and blank line, minus one import.
- **Claim** (X-dups-compiler-2-26, X1-duplicate, 147-149): Private with_kind duplicates the pub with_kind in anf_ops.kai.
  - Evidence: Both bodies build Expr with the new kind and copy line, col, ty, mode and site.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Same body as anf_ops.with_kind. migrate does not import anf_ops yet, so one import is added. anf_ops does not reach migrate, and no other anf_ops pub fn name collides with one in migrate.
- **Second judge** (remove, net 2, risk low): The body is byte-identical to the pub anf_ops.with_kind. anf_ops imports only ast and marks, so there is no cycle. The saving is net of the new import.

### 275-359  net 45, risk medium, duplicate-logic
- **Claim** (P151-13, X1-duplicate, 275-359): mig_expr and its helpers (mig_fields, mig_elems, mig_arms, mig_clauses, mig_hreturn) hand-write the structural map that map_expr_kind provides. Only ECall, ELambda params and let/var annotations in blocks need their own arms. The comment at 314-316 is implementation narration.
  - Evidence: map_expr_kind (emit_shared_alias.kai:183) is already imported and used by qualify_expr at line 192. One difference: it also recurses into ERegionBlk, which mig_expr skips.
  - Copy that stays: stage2/compiler/emit_shared_alias.kai:183
  - Defence: map_expr_kind (already imported) maps every child mig_expr maps, including handle clauses and return. ECall, ELambda params and SLet/SVar annotations need their own arms. It additionally recurses into ERegionBlk, a behaviour change that looks like a fix. No invariant found that needs the hand-written walk. The stale walker-catchall entry for mig_expr must be deleted.
- **Second judge** (remove, net 45, risk medium): map_expr_kind (already imported and used by qualify_expr) covers every composite arm. Keep only ECall, ELambda params and let/var annotations as post-map arms. The one extra recursion, ERegionBlk, is unreachable because migrate sees parser output and only region.kai/infer build that node. Children are still rewritten before the node.

### 444-449  net 6, risk low, duplicate-logic
- **Claim** (P151-14, X1-duplicate, 444-449): flatten_reps and cat_reps re-implement flat_map (also at line 59, reduce(map(...), [], cat_reps)).
  - Evidence: reduce(map(xs,f), [], list_append) is flat_map(xs,f), which migrate_sites.kai uses. All uses of cat_reps are inside migrate.kai.
  - Defence: cat_reps is pub(pkg) but used only in migrate.kai. The history note (docs/lane-experience-issue-1047.md) says kaic1 rejects type parameters on bundle functions, which explains the monomorphic helper. It does not block calling core flat_map, which migrate_sites.kai already does.
- **Second judge** (remove, net 7, risk low): reduce(map(xs,f),[],list_append) is flat_map with the same order and a pure f. cat_reps has no users outside migrate.kai, and flat_map is already used by the compiler.

### 470-474  net 2, risk low, duplicate-logic
- **Claim** (P151-15, X1-duplicate, 470-474): mig_manuals plus cat_manuals is flat_map(reps, rep_manual).
  - Evidence: cat_manuals is list_append, used only by this reduce over map.
  - Defence: flat_map(reps, rep_manual) preserves order and result. cat_manuals has no other user.
- **Second judge** (remove, net 3, risk low): mig_manuals is exactly flat_map(reps, rep_manual). cat_manuals has no other use.

## `stage2/compiler/module_table.kai`

### 187-195  net 9, risk low, duplicate-logic
- **Claim** (P151-27, X1-duplicate, 187-195): mt_by_name (with me_name) is the same index build as mtabs_index at lines 429-435.
  - Evidence: Both fold the list with idx_prepend(ix, entry name, entry). ms_scope_table at line 180 can call mtabs_index(mt, idx_empty()).
  - Copy that stays: stage2/compiler/module_table.kai:429
  - Defence: Both fold in list order with idx_prepend keyed by the entry name, in the same module. me_name has no other user.
- **Second judge** (remove, net 9, risk low): mt_by_name(mt, ix) builds the same index in the same order as mtabs_index, in the same file. me_name is used only by mt_by_name.

### 354-364  net 9, risk low, duplicate-logic
- **Claim** (P151-28, X1-duplicate, 354-364): home_path_loop hand-writes string replace of '__' with '.'.
  - Evidence: stdlib/core/string.kai:199 has replace(s, from, to), and the compiler already calls it (parse_lexical.kai:163).
  - Defence: split/join replace does the same non-overlapping left-to-right substitution ("___" gives "._" both ways). The compiler already calls replace. tools/baselines/symid-allow has an entry for home_path_loop's == test that must be removed or updated.
- **Second judge** (remove, net 9, risk low): string_join(string_split(home, "__"), ".") matches the loop, including non-overlapping left-to-right matching ('___' gives '._') and the empty string. home_path can stay as a one-liner.

### 381-386  net 5, risk low, duplicate-logic
- **Claim** (P151-29, W1-passthrough, 381-386): me_lookup_export is me_has_export returning the input name wrapped in Some.
  - Evidence: Single caller at modules.kai:343; the body is list_has(exports, fname) then Some(fname) or None.
  - Defence: Single caller (modules.kai:343) and it returns the input name, so me_has_export suffices; both branches there build the same EModCall. docs/stdlib-layout.md:140 names me_lookup_export and needs updating.
- **Second judge** (remove, net 9, risk low): me_lookup_export is me_has_export returning Some(fname). Its one caller (modules.kai:343) then builds the same EModCall as the preceding if branch, so both collapse into one me_has_export test with rqc_unexported in the else.

## `stage2/compiler/modules.kai`

### 114-121  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-65, X1-duplicate, 114-121): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 6, risk low): The field-by-field rebuild of e with a new kind is a record spread `Expr { ...e, kind }`, a form already used in the compiler, and needs no new import.

### 200-265  net 63, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-8, X1-duplicate, 200-265): The structural arms of rqc_kind can be one `_ -> prc_map_expr_kind(e.kind, x => rqc_expr(x, locals, mt, fx, file))`.
  - Evidence: Every arm from line 201 to 265 passes the same scope to every child. prc_map_expr_kind is effect-polymorphic, so Console + File is fine.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Every arm from the 'Every other form' comment down passes the same locals, mt, fx and file to each child in the same order. prc_map_expr_kind is effect-polymorphic. The kept EField, ELambda, EMatch, EHandle and EBlock arms stay under the audit limit. No cycle.
- **Second judge** (remove, net 100, risk medium): The structural arms match prc_map_expr_kind (effect-polymorphic, same child order, so same diagnostic order; its exhaustive match still breaks on a new constructor). Keep the EField, ELambda, EMatch, EHandle and EBlock arms. rqc_fields_init, rqc_field_init, rqc_list_elems and rqc_list_elem then die. ast_map import creates no cycle.
- **Second judge** (remove, net 99, risk medium): Keep EField, ELambda, EMatch, EHandle and EBlock. The other arms match prc_map_expr_kind one for one, including leaves, argument order and surface_rebuild. Its row variable accepts the Console + File closure, and surface_lower already passes an effectful f. rqc_fields_init, rqc_field_init, rqc_list_elems and rqc_list_elem also die (about 40 lines). Risk is a new per-node closure and a changed reuse shape in a function with past use-after-free history, so it needs selfhost and ASAN. The ast_map header saying f is pure should be corrected.
- **Second judge** (remove, net 101, risk low): The structural arms rebuild the same shape in the same argument order as prc_map_expr_kind, including ESurface through surface_rebuild, so diagnostics keep their order. The mapper is effect-polymorphic, and decl_map_exprs already passes rqc_expr, with Console + File, into a mapper of the same style. rqc_fields_init, rqc_field_init, rqc_list_elems and rqc_list_elem become dead; rqc_expr_list and rqc_expr_opt have other users. EField, ELambda, EMatch, EHandle and EBlock stay explicit. Not typechecked here.

## `stage2/compiler/modules_homes.kai`

### 68-79  net 12, risk low, duplicate-logic
- **Claim** (P154-7, X1-duplicate, 68-79): pae_take and pae_drop re-implement stdlib take and drop (and seg_take and seg_drop). The stated reason, that stage 1 has no core, no longer holds.
  - Evidence: stdlib/core/list.kai:23-43 has the same n<=0 and empty-list behaviour. stage2 already calls take/drop (typed_cut.kai:490,993,1036). Callers of pae_* are in core_front, desugar_mangle, driver_scope and pub_access.
  - Copy that stays: stdlib/core/list.kai:23
  - Defence: Same n<=0 and empty-list behaviour as stdlib take and drop. typed_cut.kai already calls take and drop, and no local definition of either exists in stage2/compiler, so the 'no core' justification is dead. Searched the whole tree: the only code callers are core_front, desugar_mangle, driver_scope and pub_access (the other hits are lane docs).
- **Second judge** (remove, net 12, risk low): pae_take/pae_drop give the same results as core take/drop for all n. The stage-1 comment is stale, since stage2 sources already call take/drop (import_cycles, infer_synth). Rename the call sites.

## `stage2/compiler/modules_paths.kai`

### 187-202  net 15, risk low, duplicate-logic
- **Claim** (P154-16, X1-duplicate, 187-202): dots_to_slashes and its loop hand-roll replace(s, ".", "/") character by character.
  - Evidence: stdlib/core/string.kai:199 has replace, already used by the compiler (parse_lexical.kai:163, 318). The only caller is module_to_path.
  - Copy that stays: stdlib/core/string.kai:199
  - Defence: replace(mod, ".", "/") does the same and the compiler already uses replace. The only caller is module_to_path at line 179, so the call can be inlined and both functions go.
- **Second judge** (remove, net 15, risk low): Splitting on '.' and joining with '/' equals the per-char loop for module paths. The single caller is at line 179.

### 287-296  net 10, risk low, duplicate-logic
- **Claim** (P154-15, X1-duplicate, 287-296): join_with_arrow re-implements string_join(xs, " -> ").
  - Evidence: Its only caller is format_cycle_chain. It differs only if the first element is empty, and import paths are never empty.
  - Copy that stays: stage2/compiler/util.kai:44
  - Defence: Equals string_join(closed, " -> ") except when the first element is empty, which cannot happen for import paths. The only caller is format_cycle_chain, which stays; other hits are lane docs.
- **Second judge** (remove, net 11, risk low): Same as string_join(xs, " -> "). The only difference is for an empty leading element, which a module name cannot be. One caller.

## `stage2/compiler/modules_qualtype.kai`

### 184-191  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-66, X1-duplicate, 184-191): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 6, risk low): qualtype_expr is a field-by-field copy replacing only kind. A record spread is equivalent.

### 215-289  net 62, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-9, X1-duplicate, 215-289): qualtype_expr_kind restates the structural arms. Keep ERecordLit and the type, stmt and arm arms above, and fall through to prc_map_expr_kind.
  - Evidence: Lines 215-261 and 272-289 apply qualtype_expr to each child and nothing else; only ERecordLit (262-271) is special in this range.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Apart from ERecordLit, the arms in range only apply qualtype_expr to children. The type-bearing arms (EBlock, EMatch, EVariantsOf, ELambda, EHandle) sit above and stay; six kept arms is under the audit limit. No cycle.
- **Second judge** (remove, net 62, risk medium): The remaining structural arms match prc_map_expr_kind, and qualtype is pure. Keep EBlock, EMatch, EVariantsOf, ELambda, EHandle and ERecordLit. Importing ast_map creates no cycle.
- **Second judge** (remove, net 80, risk low): Keep EBlock, EMatch, EVariantsOf (prc treats it as a leaf), ELambda, EHandle and ERecordLit, then fall through to prc_map_expr_kind. The remaining arms are identical and the walker is pure. qualtype_expr_opt, qualtype_expr_list, qualtype_list_elems and qualtype_list_elem lose their last callers. Six explicit ExprKind arms stays under the catch-all audit limit of 8. The written-reader baseline for this function concerns the kept ERecordLit arm.
- **Second judge** (remove, net 80, risk low): The pure structural arms are identical to prc_map_expr_kind. Keep EBlock, EMatch, EVariantsOf, ELambda, EHandle and ERecordLit, which do type or qualifier work. qualtype_expr_opt, qualtype_expr_list, qualtype_list_elems and qualtype_list_elem then lose their only callers. ast_map imports only the AST modules, so there is no cycle.

### 295-303  net 4, risk low, duplicate-logic
- **Claim** (P154-21, X1-duplicate, 295-303): qualtype_expr_list and qualtype_list_elems are hand-written list maps.
  - Evidence: The sibling pass in modules.kai:394-430 writes the same two as es | (h => ...).
  - Defence: The functions are needed, but their bodies can be one-line pipes, as the sibling walk in modules.kai does. Behaviour is the same and both are private. This is a small stylistic gain.
- **Second judge** (remove, net 15, risk low): qualtype_expr_list and qualtype_list_elems are plain list maps used only by the K1252 structural arms. With K1252 applied they, and qualtype_list_elem and qualtype_expr_opt, are dead and can be deleted. Applied alone, converting to map saves only about 4 lines.

## `stage2/compiler/modules_segments.kai`

### 290-311  net 22, risk low, duplicate-logic
- **Claim** (P154-8, X1-duplicate, 290-311): seg_take and seg_drop are stdlib take and drop under other names, a third copy next to pae_take and pae_drop.
  - Evidence: The bodies match stdlib/core/list.kai:23-43. Callers also include cover, effect_scope, missing_export, qual_head, block_scope and type_scope*, which need renaming.
  - Copy that stays: stdlib/core/list.kai:23
  - Defence: seg_take and seg_drop behave like stdlib take and drop. They are used only in stage2/compiler (cover, effect_scope, missing_export, qual_head, block_scope, type_scope, type_scope_check, modules_segments), with no string-built or Makefile uses. All call sites need renaming.
- **Second judge** (remove, net 23, risk low): seg_take/seg_drop are identical to core take/drop, including n<=0. The many call sites across the compiler are one-token renames.

## `stage2/compiler/monomorph.kai`

### 87-257  net 145, risk medium, duplicate-logic
- **Claim** (P157-5, X1-duplicate, 87-257): A hand-written 170-line ExprKind walker, with a six-function leak_or_* family, finds the first leaking node. It re-enumerates the positions that expr_positions.xp_children provides, and the leak_or_* helpers are option.or_else.
  - Evidence: expr_positions.kai:120 xp_children lists every child exhaustively; monomorph_instances.kai:135 already folds over it. stdlib/core/option.kai:74 has or_else. The copy has drifted (P157-B3). Order changes only for a handler, where init comes before body.
  - Defence: xp_positions is documented as the one exhaustive ExprKind enumeration and its arms cover every case this walker handles, plus ERegionBlk, EIntrinsic and ESurface. monomorph already reaches expr_positions through monomorph_mangle, and expr_positions imports only ast, ast_build and operators, so no cycle. Order differs only for handlers (init before body), affecting which leak is reported first. A short first-hit loop over xp_children replaces it.
- **Second judge** (unsure, net 0, risk medium): xp_children is not equivalent here. It visits the EHandle init before the body, which changes the first reported leak, and it also enters EIntrinsic, ESurface and ERegionBlk, which the walker skips. Since a None result means no diagnostic, this could create new errors. count_tyvar_in_expr does visit those nodes, so it may be a fix, but no evidence shows it is safe.
- **Second judge** (remove, net 150, risk medium): find_map over xp_children replaces the kind walker, the leak_or_* family and the per-shape finders. It is not identical as claimed: the current `_ -> None` skips EIntrinsic, ERegionBlk and ESurface, which count_tyvar_in_kind does visit, and EHandle visits body before init. Either keep small arms to preserve that (already deducted) or accept newly reported leaks as a deliberate fix. The same commit must delete the walker-catchall baseline entry monomorph.kai__find_first_leak_in_kind, or the audit fails as stale.
- **Second judge** (remove, net 145, risk medium): A first-leak search over xp_positions_kind replaces the walker and the leak_or_* family. It is not byte-identical. The current `_ -> None` skips EIntrinsic, ESurface and ERegionBlk, and EHandle order would change unless kept explicit. The difference only shows when the internal leak invariant is already broken. The substitution mapper and count_spec_leaks both enter those nodes, so visiting them only adds detection. The same commit must delete tools/baselines/walker-catchall/monomorph.kai__find_first_leak_in_kind, or the audit fails on a stale entry.

### 415-451  net 6, risk low, duplicate-logic
- **Claim** (P157-7, X1-duplicate, 415-451): synthesize_inst_for_decl's helper and synthesize_inst_for_value build the same RCS record from (fid, split, bindings, line, col).
  - Evidence: Lines 414-427 and 439-452 differ only in the source of line and col.
  - Defence: The two RCS constructions differ only in line and col. extract_bindings_from_ret with ret_ty None adds nothing, so a small shared helper covers both. No other users.
- **Second judge** (remove, net 6, risk low): Both sites build the identical collect_subst_tys -> RCS record from (fid, split, bindings, line, col). A same-file helper with no flags covers both.

## `stage2/compiler/monomorph_discover.kai`

### 450-455  net 6, risk low, duplicate-logic
- **Claim** (P157-8, X1-duplicate, 450-455): mt_in_acc is byte-for-byte tuple_in (lines 51-56) under another name.
  - Evidence: Both are `[] -> false; [h, ...rest] -> if tuple_eq(h, t) { true } else { recurse }`. Callers: line 444 for mt_in_acc, line 135 for tuple_in.
  - Copy that stays: stage2/compiler/monomorph_discover.kai:51
  - Defence: Body identical to tuple_in in the same file; one caller.
- **Second judge** (remove, net 7, risk low): mt_in_acc is identical to tuple_in in the same file, with one caller at line 444.

### 457-750  net 245, risk medium, duplicate-logic
- **Claim** (P157-9, X1-duplicate, 457-750): discover_new_tuples_kind, _arms, _fields, _elems, _stmts and _clauses hand-enumerate every ExprKind child. A fold over xp_children does the same, keeping the special ECall arm that skips an ESym callee and keeping discover_new_tuples_args.
  - Evidence: expr_positions.kai xp_positions_kind lists the same leaves and children. monomorph_instances.kai:134-135 already walks calls this way. Risk: xp puts a handler's init before its body, which changes tuple discovery order and so instance numbering.
  - Defence: The xp_positions arms cover the same leaves and children, and expr_positions does not import discover. The ESym-callee skip in ECall and discover_new_tuples_args must stay. Handler init/body order changes instance numbering and possibly diagnostic order; emitted specs are sorted by name (spec_sort).
- **Claim** (X-dups-compiler-2-19, X1-duplicate, 460-749): discover_new_tuples_kind and its args, arms, fields, elems, stmts and clauses helpers are a fold over children. Only ECall (skips an ESym callee) is special, plus EHandle if visit order must be preserved.
  - Evidence: Read every arm and helper: each calls discover_new_tuples_expr on each child with unchanged insts, polys, existing and sm. xp_positions puts handle init before body, which can change the order instances are recorded.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: Every arm except ECall (skips an ESym callee) is a source-order fold; EHandle order (body before init) must be kept since it decides instance recording order. discover_new_tuples_args is also called at lines 379 and 402, so that helper stays. Monomorphisation, hence high risk.
- **Second judge** (remove, net 250, risk medium): A fold over xp_positions_kind visits the same children in the same order, including surface, intrinsic and region nodes. It needs special arms for ECall (skip an ESym callee) and EHandle (xp puts init before body, and tuple order matters). Keep discover_new_tuples_args, which has external uses. expr_positions import creates no cycle.
- **Second judge** (remove, net 242, risk medium): Union of both claims. Keep the ECall arm (skips an ESym callee), discover_new_tuples_args, and an EHandle arm, because xp puts init before body and tuple accumulation order drives spec emission order. All other variants have the same child set and order as xp_children. The arms, fields, elems, stmts and clauses helpers have no other callers. The walker is pure and the import makes no cycle. Verify with selfhost byte identity.
- **Second judge** (remove, net 245, risk medium): Every arm is a left-to-right fold over the same children. Build the child list from xp_positions_kind and feed the existing discover_new_tuples_args. Keep the ECall skip of an ESym callee. Keep an EHandle arm too, because xp visits init before body and discovery order decides the order in which specialisations are emitted. The arms, fields, elems, stmts and clauses helpers have no other caller; args has three and stays. It adds a per-node list allocation on the specialisation path, so check selfhost and compile memory.

### 756-840  net 20, risk low, duplicate-logic
- **Claim** (X-dups-compiler-2-35, X1-duplicate, 756-840): Three field-by-field Expr rebuilds. Use the record spread.
  - Evidence: Sites 756-763, 778-785, 833-840.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: All three literals copy all five fields from callee or e; record spread is equivalent. Monomorphisation.
- **Claim** (X-dups-compiler-1-67, X1-duplicate, 778-785): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; spread is equivalent. Monomorphisation path.
- **Claim** (X-dups-compiler-1-68, X1-duplicate, 833-840): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes (e.ty is only read as an argument); spread is equivalent.
- **Second judge** (remove, net 20, risk low): All three are field-by-field Expr rebuilds changing only kind (spec_callee, retarget_self_calls_expr, the None arm of rewrite_callsites_expr_sm). Record spread is equivalent.

## `stage2/compiler/monomorph_mangle.kai`

### 278-283  net 6, risk low, duplicate-logic
- **Claim** (P157-19, X1-duplicate, 278-283): ty_at re-implements list nth with an Option result.
  - Evidence: stdlib/core/list.kai:15 `pub fn nth(xs: [a], i: Int) : Option[a]`; ty_at has one caller at line 180.
  - Defence: Same behaviour as core list.nth, which compiler code already calls (infer_local_mutation.kai:1057). One caller.
- **Second judge** (remove, net 6, risk low): ty_at is identical to core list.nth, including out-of-range and negative indices, with a single caller. parse_state.ty_at is a different function and stays.

### 312-321  net 7, risk low, duplicate-logic
- **Claim** (P157-20, X1-duplicate, 312-321): op_scan_children is a fold over XPos. var_op_children (402-406) is the same fold again; both are foldl over xp_children.
  - Evidence: Both recurse over [XP(_, c), ...rest] threading acc.
  - Defence: Both helpers are left folds over XPos children, expressible as foldl over xp_children, the pattern monomorph_instances already uses. Line range corrected; var_op_children at 402-406 is the other copy. Costs one extra list allocation.
- **Second judge** (remove, net 14, risk low): op_scan_children and var_op_children are plain left folds over xp_positions children. foldl over xp_children keeps the order and the accumulation, and both recursive scanners are pure. expr_positions is already imported. Both helpers go.

## `stage2/compiler/monomorph_pass.kai`

### 318-323  net 6, risk low, duplicate-logic
- **Claim** (P157-27, X1-duplicate, 318-323): prepend_leaks is list_append(list_reverse(xs), acc).
  - Evidence: One caller at line 264; the same idiom is written inline at line 274.
  - Defence: Equivalent to list_append(list_reverse(xs), acc), already written inline a few lines below; one caller.
- **Second judge** (remove, net 6, risk low): prepend_leaks yields reverse(xs) ++ acc, the same as list_append(list_reverse(xs), acc), which the same call already uses for violations. Its only caller is in monomorph_pass.

## `stage2/compiler/monomorph_subst.kai`

### 20-136  net 114, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-4, X1-duplicate, 20-136): mono_map_* is a copy of the structural child mapper
  - Evidence: Arms identical to prc_map_*. External users of mono_map_expr_kind: monomorph_discover, monomorph_polys, and monomorph_subst.kai:377.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Same diff result. Callers in monomorph_discover, monomorph_polys and monomorph_subst rename to prc_map_expr_kind. No cycle. Sits on the monomorphisation path.
- **Claim** (X-dups-compiler-2-3, X1-duplicate, 20-136): mono_map_* family duplicates ast_map.kai.
  - Evidence: Arms identical to prc_map_expr_kind. Outside callers of mono_map_expr_kind: monomorph_discover.kai:797 and :877, monomorph_polys.kai:392, plus line 377 in this file.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Identical arms to ast_map. Callers are monomorph_subst:377, monomorph_discover:797 and :877, monomorph_polys:392, so three files need a new import. The comments at monomorph_subst:362 and monomorph_discover:459 name mono_map_expr_kind and need renaming. No cycle. Risk is high because it is monomorphisation.
- **Claim** (P160-6, C1-restates, 44-55): Multi-line comments explain that leaf arms have no sub-expression and that composite arms apply f to each one, which the arms themselves show.
  - Evidence: Each commented arm is `-> k` or a direct `map(args_, f)`, and line 23 already heads the leaf group.
  - Defence: Private comments that restate the arms. No invariant beyond what `-> k` and map(args_, f) show. Keep the short 'Composites' header as the pair of 'Leaves'.
- **Claim** (X-identical-kai-15, X1-duplicate, 110-114): mono_map_field_exprs duplicates prc_map_field_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:96
  - Defence: Identical to prc_map_field_exprs; no cycle.
- **Claim** (X-identical-kai-14, X1-duplicate, 116-121): mono_map_elem_exprs duplicates prc_map_elem_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:28
  - Defence: Identical to prc_map_elem_exprs; no cycle; one import line.
- **Claim** (X-identical-kai-16, X1-duplicate, 123-127): mono_map_clause_exprs duplicates prc_map_clause_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:22
  - Defence: Identical to prc_map_clause_exprs; no cycle.
- **Claim** (X-identical-kai-17, X1-duplicate, 132-136): mono_map_return_exprs duplicates prc_map_return_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:113
  - Defence: Identical to prc_map_return_exprs; no cycle.
- **Second judge** (remove, net 114, risk low): mono_map_* matches prc_map_* in ast_map arm for arm with a pure f. The only difference is ESurface: surface_map versus surface_rebuild over surface_children, which have the same child order and guard handling. ast_map imports only ast and ast_build, so there is no cycle. Rename the calls in subst, discover and polys and add the imports.
- **Second judge** (remove, net 114, risk low): mono_map_expr_kind and its 8 helpers match prc_map_expr_kind variant for variant. The only difference is surface_map versus surface_rebuild over surface_children, the same traversal with a pure f. Point the 4 call sites (monomorph_subst, monomorph_polys, two in monomorph_discover) at prc_map_expr_kind and add the ast_map import to 3 files. The helpers have no outside users, and ast_map imports only ast and ast_build. The lane retro records this as a mirror left over from modularisation, flagged for consolidation.
- **Second judge** (remove, net 114, risk low): mono_map_expr_kind and its helpers match ast_map arm for arm. The only textual difference is ESurface, which uses surface_map instead of surface_rebuild over surface_children, the form every other prc_map user already relies on. The four call sites are in monomorph_subst, monomorph_discover (two) and monomorph_polys, all internal to the package, and each needs only a rename and an import. surface_map has other users and stays. The comments at 44-55 go with the function.

### 144-166  net 8, risk low, duplicate-logic
- **Claim** (P160-7, X1-duplicate, 144-166): stp_ids and sup_ids are hand-written accumulate-and-reverse maps that extract the first field of each pair.
  - Evidence: Both are equivalent to `map(ps, p => match p { STP(i, _) -> i })` (or SUP). The file already uses `map` throughout.
  - Defence: stp_ids and sup_ids are private, have one caller each, and are order-preserving projections equal to map.
- **Second judge** (remove, net 8, risk low): stp_ids and sup_ids are order-preserving maps (accumulate, then reverse) used only here. map with a match lambda is equivalent. The formatted lambdas cost more than claimed, so the saving is about 8.

### 456-600  net 138, risk low, duplicate-logic
- **Claim** (P160-1, X1-duplicate, 456-600): count_tyvar_in_kind and its seven sum_count_tyvar_* / count_tyvar_in_stmt helpers hand-walk every ExprKind to sum over direct sub-expressions. This repeats expr_positions.xp_positions_kind. A foldl over xp_positions_kind(k) calling count_tyvar_in_expr replaces the whole block.
  - Evidence: expr_positions.kai:63-66 calls xp_positions 'the one exhaustive enumeration of ExprKind's positions'. Its arms (lines 70-117) and xp_stmt, xp_arms, xp_clauses cover the same children as lines 456-600, including ESurface through surface_children, the SAssert message, and EHandle init, clauses and return. expr_positions imports only ast, ast_build and operators, so there is no cycle.
  - Defence: Compared arm by arm with xp_positions_kind: same children, including surface_children, assert message, handle init, clauses and return. Order and roles do not affect a sum. expr_positions imports only ast, ast_build and operators, so no cycle. git grep shows the helpers are private and used only here. The only cost is list allocation during the leak walk. foldl over xp_children(e) is enough.
- **Second judge** (remove, net 143, risk low): xp_positions_kind covers every child the hand walk visits, including statements, assert messages, guards, handler init, clauses, return and surface children. An Int sum does not depend on order. The helpers have no other users, and expr_positions imports only ast, ast_build and operators. The shared fold stays exhaustive, so a new constructor still breaks the build.
- **Second judge** (remove, net 140, risk low): count_tyvar_in_kind visits exactly the xp_positions children, including EIntrinsic, ESurface, ERegionBlk and every EHandle part, and the sum does not depend on order. A foldl over xp_children calling count_tyvar_in_expr is exactly equivalent. The seven sum_count_tyvar_* and count_tyvar_in_stmt helpers are referenced only inside this block. count_tyvar_in_unit, count_tyvar_in_units and sum_count_tyvar_tys stay. It only runs on the leak error path.
- **Second judge** (remove, net 140, risk low): count_tyvar_in_kind and its helpers sum over exactly the positions xp_positions_kind lists, including lambda, clause and return bodies, and addition makes order irrelevant. count_tyvar_in_expr can fold directly over xp_children with its acc. Its only outside caller is count_spec_leaks, which runs only on the internal leak path, so allocation cost does not matter. count_tyvar_in_ty and the type, row and unit counters stay.

## `stage2/compiler/mutate_splice.kai`

### 28-38  net 7, risk low, duplicate-logic
- **Claim** (P160-15, G1-dead, 28-38): tok_at repeats toks_from (40-46): the same scan, returning the head in place of the suffix. It can be the head of toks_from.
  - Evidence: Both match `t.line == line and t.col == col` over the same token list.
  - Defence: Same predicate and traversal as toks_from, so tok_at can be its head. Both are private to the module. parse_state.tok_at is an unrelated function.
- **Second judge** (remove, net 7, risk low): tok_at and toks_from run the same scan with the same match condition and order. tok_at can be a match on the head of toks_from, which gives identical results for its three callers (lines 142, 311, 382).

## `stage2/compiler/mutation_carriers.kai`

### 237-240  net 4, risk low, duplicate-logic
- **Claim** (P160-23, X1-duplicate, 237-240): any_carrier is a hand-written `any`.
  - Evidence: Equivalent to any(stored, s => carrier_has(known, s)). The file already uses `any` at lines 155 and 416.
  - Defence: Private hand-written any with one caller at line 229. any is in stdlib/core/list.kai and already used in this file.
- **Second judge** (remove, net 4, risk low): any_carrier is any(stored, s => carrier_has(known, s)) with the same short-circuit and a single caller.

### 291-294  net 4, risk low, duplicate-logic
- **Claim** (P160-22, X1-duplicate, 291-294): ob_has is the same LocalId membership test as tt_has in the same file.
  - Evidence: ob_has recurses with `local_eq(h, l) or ob_has(rest, l)`. tt_has is `any(ls, h => local_eq(h, l))`.
  - Copy that stays: stage2/compiler/mutation_carriers.kai:416
  - Defence: Same LocalId membership test as tt_has in the same file, both short-circuiting. ob_has has a single external call, at line 280.
- **Second judge** (remove, net 5, risk low): ob_has and tt_has are the same local_eq membership test with the same argument order, in the same file. It has one call site.

## `stage2/compiler/name_report.kai`

### 69-80  net 8, risk low, duplicate-logic
- **Claim** (P160-24, X1-duplicate, 69-80): nr_candidates and nr_cand_loop hand-roll a comma-separated join of `h.name`.
  - Evidence: Equivalent to join_with(map(homes, h => concat_all([h, ".", name])), ", "). join_with is already used at line 41.
  - Defence: join_with over mapped names gives the same string, including empty for no homes. nr_candidates itself must stay because it has two callers (lines 56 and 241); only its body and nr_cand_loop go.
- **Second judge** (remove, net 9, risk low): This is a comma join of h.name. Every element contains a dot, so the acc == "" test cannot misfire. join_with is string_join, already used in this file, and gives the same result for empty and single lists.

### 205-209  net 4, risk low, duplicate-logic
- **Claim** (P160-25, X1-duplicate, 205-209): nr_non_core is a hand-written filter.
  - Evidence: Equivalent to filter(homes, h => not list_has(core, h)). `filter` is already used at line 107.
  - Defence: Private, one caller at line 196, identical to filter with a negated list_has.
- **Claim** (X-identical-kai-83, X1-duplicate, 205-209): nr_non_core is nt_drop_cores
  - Evidence: name_report already imports scope_view.
  - Copy that stays: stage2/compiler/scope_view.kai:1121
  - Defence: Identical to nt_drop_cores; direct import.
- **Second judge** (remove, net 4, risk low): nr_non_core is identical to nt_drop_cores in scope_view, which name_report already imports. Make nt_drop_cores pub(pkg) with a doc.

## `stage2/compiler/name_uses.kai`

### 672-677  net 3, risk low, duplicate-logic
- **Claim** (P163-9, X1-duplicate, 672-677): nus_intro_kind repeats unit_intro_kind (lines 606-611) over an extended registry.
  - Evidence: Both match kind_of_introducer(reg, intro) with Some(k) -> k and None -> measure_kind_name(). The body can be unit_intro_kind(KReg(list_append(kis, nus_base_kis())), intro).
  - Defence: The match is identical to unit_intro_kind (lines 606-611) in the same module, so the body can call it with the extended KReg. The comment above at 668-671 carries an invariant and stays.
- **Second judge** (remove, net 3, risk low): nus_intro_kind equals unit_intro_kind(KReg(list_append(kis, nus_base_kis())), intro), with the same fallback to measure. unit_intro_kind is in the same file.

### 682-742  net 27, risk low, duplicate-logic
- **Claim** (P163-10, X1-duplicate, 682-742): unit_sites_for, unit_sites_own, unit_sites_in and unit_sites_pub_foreign are each a hand-written accumulate-and-reverse filter.
  - Evidence: usf_loop, uso_loop, usi_loop and usp_loop differ only in the predicate. The stdlib `filter` (core/list.kai:459) is already used by compiler modules such as name_report.kai and kir_lin.kai. ush_loop (dedupe) would stay.
  - Defence: The four loops differ only in the predicate. stdlib filter preserves order and is already used by compiler modules (name_report.kai:107). unit_sites_homes and ush_loop, inside the range, stay. The pub functions are compiler-internal and keep their signatures.
- **Second judge** (remove, net 27, risk low): The four accumulate-and-reverse loops are order-preserving filters with pure predicates and no other users. The public functions keep their names and call filter.

### 756-807  net 12, risk low, duplicate-logic
- **Claim** (P163-11, X1-duplicate, 756-807): unit_sites_all_alias, unit_sites_any_alias, unma_matching and unit_sites_of_kind re-implement all, any and filter.
  - Evidence: Each is a plain list recursion with one predicate. stdlib core/list.kai has any (line 47), all (line 55) and filter; parse_atoms.kai already uses any.
  - Defence: all, any and filter in core/list.kai behave the same, including empty lists and short-circuiting. unma_matching's reversal is harmless because only the count of distinct homes is used. No alias accessor exists, so each lambda needs a match, and the saving is below 20.
- **Second judge** (remove, net 12, risk low): all_alias and any_alias are all and any, including the empty-list results. The other two are filters. unma_matching returns reversed order, but its only consumer takes a distinct-home count. A small is_alias accessor or a match lambda is needed, which is counted.

## `stage2/compiler/ncore_index.kai`

### 110-114  net 5, risk low, duplicate-logic
- **Claim** (P163-26, X1-duplicate, 110-114): list_drop1 re-implements stdlib drop(xs, 1).
  - Evidence: stdlib core/list.kai:35 drop(xs, n), already used in parse_atoms.kai:362. The single caller is line 102.
  - Defence: stdlib drop(xs, 1) behaves the same, returning [] on an empty list. drop is already used by parse_atoms.kai:362. list_drop1 is private with one caller.
- **Second judge** (remove, net 5, risk low): list_drop1(xs) is drop(xs, 1) from core list, including the empty case. drop is already used unqualified across the compiler, and there is one call site.

### 153-164  net 11, risk low, duplicate-logic
- **Claim** (P163-27, X1-duplicate, 153-164): ni_sort / ni_sort_into / ni_insert is a second copy of the string insertion sort in kir_lin.kai (kls_sort / kls_insert), and stdlib also has sort.
  - Evidence: kir_lin.kai:62-68 has the same string_lt insertion; import_cycles.kai and const_pattern.kai call stdlib sort on lists. Line 23 can call sort.
  - Defence: Ord for String is a plain total order by == and <, and sort is already applied to strings in compiler code (import_cycles.kai). The result only feeds the core-object cache key and object env, so any ordering difference would cost at most a cache miss.
- **Second judge** (remove, net 12, risk low): Stdlib sort on [String] is already used in the compiler (import_cycles). Ord String compares with < and ==, and the keys are KAI_ environment entries, so the order matches the string_lt insertion sort. Use sort directly rather than importing kir_lin into the cache-key module. The order feeds a cache key, so a difference would only cause a cache miss.

## `stage2/compiler/parse_extern.kai`

### 148-155  net 8, risk low, duplicate-logic
- **Claim** (P166-4, X1-duplicate, 148-155): `same_texts` reimplements `==` on [String]; the two uses in out_return_problem can compare the lists directly.
  - Evidence: The body is element-wise list equality. The same file already compares a list with `targs == []` (line 245), and a scratch program comparing two [String] with `==` under kai 0.210.2 printed `eq`. Only caller is line 114.
  - Defence: same_texts is element-wise list equality with a single caller line (114). The bootstrap path also supports ==: stage1 lowers it to kai_op_eq_v, and the stage0 runtime's kai_op_eq recurses structurally over cons cells. The same file already uses targs == [] at line 245. No other references found.
- **Second judge** (remove, net 9, risk low): == on [String] is structural: the runtime kai_op_eq recurses through cons cells (stage0/runtime.h), and a small run with the installed kai gave the expected true/false results for equal, shorter, empty and different lists. same_texts has only the two uses in out_return_problem.

### 187-192  net 4, risk low, duplicate-logic
- **Claim** (P166-6, X1-duplicate, 187-192): `row_labels(RowExpr)` is another copy of a helper also found in infer_env_exhaust (pub(pkg) `row_expr_labels`), infer_row_scc and refine_types.
  - Evidence: parse_extern.kai:187-191, infer_env_exhaust.kai:940-944, infer_row_scc.kai:149 and refine_types.kai:42 are the same three-arm match. Reuse from the parser wants the helper moved to a low module (for example next to RowExpr) rather than importing inference.
  - Copy that stays: stage2/compiler/infer_env_exhaust.kai:940
  - Defence: The four copies (parse_extern, infer_env_exhaust, infer_row_scc, refine_types) are the same three-arm match. The named keep_copy is not usable where it is, because importing inference from the parser inverts the layering. It only works if the helper moves to ast.kai next to RowExpr (line 438) as pub(pkg).
- **Claim** (X-identical-kai-43, X1-duplicate, 187-191): row_labels is another copy of the projection (found by grep, not in the mechanical group)
  - Evidence: Read lines 187-191: same three arms.
  - Copy that stays: stage2/compiler/refine_types.kai:42
  - Defence: Same three arms; refine_types already in the parser's closure, no cycle.
- **Second judge** (remove, net 4, risk low): The copies are identical, but the proposed survivor infer_env_exhaust reaches parse_extern through its imports, so it would create a cycle. Use refine_types.row_labels instead, which is already in parse_extern's import closure: make it pub(pkg) with a doc and add the import.

### 203-213  net 7, risk low, duplicate-logic
- **Claim** (P166-5, X1-duplicate, 203-213): `is_fixed_width_ffi_name` repeats the fixed-width boundary name list (U8..I64, F32) held by `ffi_fixed_ty_named` in scalar_ty, with a near-identical comment. It can be `is_some(ffi_fixed_ty_named(name)) or is_size_scalar_name(name)`.
  - Evidence: scalar_ty.kai:62-77 lists the same nine names; parse_extern already imports compiler.scalar_ty. ffi_fixed_ty_named is private, so it needs pub(pkg).
  - Copy that stays: stage2/compiler/scalar_ty.kai:65
  - Defence: The nine names match ffi_fixed_ty_named (scalar_ty.kai:64-77) exactly, and parse_extern already imports scalar_ty, so is_some(ffi_fixed_ty_named(name)) or is_size_scalar_name(name) behaves the same. It needs pub(pkg) on the survivor; is_some is in stdlib core. One function classifies and the other maps to a Ty, but I found no reason to keep two name lists.
- **Second judge** (remove, net 8, risk low): ffi_fixed_ty_named accepts exactly U8..U64, I8..I64 and F32, so is_some of it plus is_size_scalar_name is the same set. scalar_ty is already imported. Expose the function with a doc.

### 223-227  net 4, risk low, duplicate-logic
- **Claim** (X-identical-kai-84, X1-duplicate, 223-227): is_upper_first is name_starts_upper
  - Evidence: Identical body; move the survivor beside chars.ch_is_upper so the parser does not import modules_homes.
  - Copy that stays: stage2/compiler/modules_homes.kai:403
  - Defence: Identical; chars imports nothing, so it can host the survivor.
- **Second judge** (remove, net 4, risk low): is_upper_first is byte-identical to name_starts_upper. modules_homes is already in parse_extern's transitive imports and does not reach parse_extern, so there is no cycle. One import is added.

## `stage2/compiler/parse_fns.kai`

### 181-182  net 2, risk low, duplicate-logic
- **Claim** (P166-3, X1-duplicate, 181-182): `fail_d` is defined identically in parse_fns, parse_decls (line 19) and parse_type_decls (line 425). One pub(pkg) definition would serve all three.
  - Evidence: All three read `fn fail_d(p: Parser, msg: String) : PDecl / Console = err_d(p_error_here(p, msg))`. parse_decls already imports parse_fns. The shared copy needs pub(pkg) and a home all three import, such as parse_state next to err_d.
  - Copy that stays: stage2/compiler/parse_type_decls.kai:425
  - Defence: The three one-liners are identical, but the proposed keep_copy is wrong: parse_type_decls imports parse_fns, so parse_fns cannot use a copy that lives there without a cycle. Either make the parse_fns copy (these lines) pub(pkg), which both other modules already import, and delete the other two; or move it to parse_state next to err_d, where p_error_here also lives. The net saving for the group is small.
- **Second judge** (remove, net 3, risk low): The three definitions are identical. The named survivor in parse_type_decls is wrong, since it imports parse_fns and the reverse would cycle. Keep the parse_fns copy as pub(pkg) with a doc; parse_decls and parse_type_decls already import parse_fns.

### 577-583  net 7, risk low, duplicate-logic
- **Claim** (P166-2, X1-duplicate, 577-583): Private `opt_type_params` is a copy of `parse_opt_type_params` in the same file. Its two callers (protocol declaration and protocol op) can call the pub one.
  - Evidence: Lines 356-361 and 577-582 have identical bodies (`if p_at(p, TkLbracket) { parse_type_params_loop(p_advance_nl(p), []) } else { PTParams { p: p, r: Some([]) } }`). grep -w shows opt_type_params used only at 666 and 718.
  - Copy that stays: stage2/compiler/parse_fns.kai:356
  - Defence: The body is identical to the pub parse_opt_type_params at line 356 of the same file. A grep -w over .kai, Makefile, sh, txt, py and md files (stage0 and stage1 excluded) finds only the callers at lines 666 and 718, and both can call the pub one.
- **Second judge** (remove, net 8, risk low): opt_type_params has the same body as parse_opt_type_params in the same file. Its two callers can use the public one.

## `stage2/compiler/parse_lexical.kai`

### 544-623  net 60, risk low, duplicate-logic
- **Claim** (X-dups-compiler-2-15, X1-duplicate, 544-623): arg_has_placeholder spells out every variant. Keep the EPlaceholder, SfInterp, ELambda and EHandle arms and use `_ -> any(xp_children(e), arg_has_placeholder)`.
  - Evidence: All other arms and the arm, field, elem and stmt helpers just OR the children. xp_exists alone does not fit because it would enter handle bodies and SfInterp holes.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: Apart from EPlaceholder, SfInterp, ELambda and EHandle, every arm ORs the direct children that xp_children yields, including surface children. The helpers are used only by this walk. No cycle. The only cost is that xp_children allocates a list per node.
- **Second judge** (remove, net 65, risk low): Keeping the EPlaceholder, SfInterp, ELambda and EHandle arms, any(xp_children(e), arg_has_placeholder) visits exactly the same children as the other arms. The predicate is pure and the *_has_placeholder helpers have no callers outside this block. expr_positions is already in the import closure without a cycle, and xp_positions_kind stays exhaustive.
- **Second judge** (remove, net 71, risk low): xp_children covers the same positions for every arm not kept explicit. Replacement keeps EPlaceholder, SfInterp, ELambda and EHandle and falls back to any(xp_children(e), ...). The seven helpers (either_, call_, opt_, arm_, field_, elem_, stmt_has_placeholder) are used nowhere else. expr_positions imports only ast, ast_build and operators, so there is no cycle. Formatted copy: 1041 -> 970. The only change is a list allocation per node. xp_exists cannot replace it because it enters EHandle bodies. Not compiled.
- **Second judge** (remove, net 71, risk low): Keep the EPlaceholder, ESurface(SfInterp), ELambda and EHandle arms, then `_ -> any(xp_children(e), arg_has_placeholder)`. xp_children (stage2/compiler/expr_positions.kai) covers the same children in every remaining variant. The predicate is pure, so visit order does not matter. subst_placeholder_expr, just below, already uses the shared mapper with the same three barriers. No import cycle (expr_positions imports only ast, ast_build, operators). xp_exists cannot replace it, because it cannot stop at EHandle or SfInterp. Trade-off: xp_children allocates lists per node in the parser. Count measured after kai fmt. Equivalence established by reading, not by a compiler typecheck.

### 854-864  net 9, risk low, duplicate-logic
- **Claim** (P169-8, X1-duplicate, 854-864): cmp_op_of_tok is a second TokKind to BinOp table; bin_node already gets the same mapping through binop_of_text(op_of_tok(k)).
  - Evidence: op_of_tok (646-666) plus operators.binop_of_text (operators.kai:39) map <, <=, !=, >, >=, == to the same constructors. cmp_op_of_tok is unwrap_or of that with BoEq; its one caller is parse_types.kai:156.
  - Copy that stays: stage2/compiler/parse_lexical.kai:753
  - Defence: refine_cmp is the only user and is reached only under is_cmp_tok (parse_types.kai:133-134), so the differing BoEq fallback is never observable. The replacement is unwrap_or(binop_of_text(op_of_tok(k)), BoEq) and needs `import compiler.operators` in parse_types. The only argument for keeping it is that the direct table avoids a round trip through strings, and bin_node already makes that round trip.
- **Second judge** (remove, net 9, risk low): The only caller, refine_cmp, is guarded by is_cmp_tok. On those tokens binop_of_text(op_of_tok(k)) gives the same BinOp, so unwrap_or(.., BoEq) covers the dead default. Needs the operators import in parse_types.

## `stage2/compiler/parse_state.kai`

### 759-780  net 21, risk low, duplicate-logic
- **Claim** (P169-5, X1-duplicate, 759-780): nd_decl/nd_decls re-implement symtab.decl_bodies: the same Decl walk to fn, test, bench, check, const and impl bodies through the same wrappers, only tagging each body with depth 1.
  - Evidence: The arms of nd_decl match decl_bodies one for one; decl_bodies lists the empty cases explicitly, while nd_decl hides them behind `_ -> acc`. parse_state already imports compiler.symtab. nest_first_over can seed nd_scan from program_bodies(ds); reverse the list to keep the current 'last declaration first' order.
  - Copy that stays: stage2/compiler/symtab.kai:503
  - Defence: The nd_decl arms match symtab.decl_bodies case for case, and symtab is already imported. nd_decls prepends, so `map(list_reverse(program_bodies(ds)), e => ND(e, 1))` gives the same stack order, including impl methods. The only caller is nest_first_over. No reason found for keeping a separate walk.
- **Second judge** (remove, net 21, risk low): Same Decl walk as symtab.decl_bodies, and parse_state already imports symtab. Order must be preserved: nd_decls conses, so the last body is scanned first and that picks the diagnostic location. Use foldl over program_bodies(ds) that conses ND(e,1), not a plain map.

## `stage2/compiler/parse_stmt.kai`

### 743-750  net 4, risk low, duplicate-logic
- **Claim** (P169-6, X1-duplicate, 743-750): with_param_msg re-writes expected_name_msg with what = "a parameter".
  - Evidence: Both are `if is_reserved_word(src,t) { reserved_name_msg(src,t,what) } else { expected }`. The single call at line 754 can be expected_name_msg(p.src, t, "a parameter", "expected parameter name in `with` clause").
  - Copy that stays: stage2/compiler/parse_state.kai:279
  - Defence: Same logic as expected_name_msg with fixed arguments, one caller, and parse_state is already imported. The net saving is smaller than 8 because the replacement call at line 754 carries both strings and will wrap. The message text must stay identical.
- **Second judge** (remove, net 4, risk low): with_param_msg equals expected_name_msg(p.src, t, "a parameter", "expected parameter name in `with` clause"), so the diagnostics are the same. It has one call site.

## `stage2/compiler/parse_type_decls.kai`

### 121-126  net 5, risk low, duplicate-logic
- **Claim** (P172-1, X1-duplicate, 121-126): parse_type_decl inlines the optional `[...]` type-parameter parse instead of calling parse_opt_type_params(p1).
  - Evidence: parse_fns.kai:356-361 has the same body (p_at TkLbracket, parse_type_params_loop(p_advance_nl(p), []), else PTParams r: Some([])). This file already imports parse_fns and calls parse_opt_type_params at line 769.
  - Copy that stays: stage2/compiler/parse_fns.kai:356
  - Defence: parse_opt_type_params (parse_fns.kai:356-361) has the same TkLbracket test, p_advance_nl and empty-list fallback. parse_fns is already imported and the file calls it at line 768. No difference found that would justify the inline copy.
- **Second judge** (remove, net 5, risk low): The inline block is exactly parse_opt_type_params(p1). parse_type_decls already imports parse_fns.

### 233-241  net 7, risk low, duplicate-logic
- **Claim** (X-identical-kai-46, X1-duplicate, 233-241): bracket_delta is spec_depth
  - Evidence: parse_type_decls already reaches parse_lexical; export spec_depth.
  - Copy that stays: stage2/compiler/parse_lexical.kai:1001
  - Defence: Identical to spec_depth; no cycle; export and import.
- **Second judge** (remove, net 8, risk low): bracket_delta and spec_depth have identical arms. Export spec_depth with #[doc] and import parse_lexical; parse_lexical does not import parse_type_decls.

### 429-429  net 1, risk low, duplicate-logic
- **Claim** (P172-7, X1-duplicate, 429-429): at_upper_ident duplicates parse_fns' private is_upper_name.
  - Evidence: parse_fns.kai:575 `fn is_upper_name(p, t) = tk_is(t.kind, TkIdent) and is_upper_ident(p.src, t)` has an identical body; parse_fns is imported.
  - Copy that stays: stage2/compiler/parse_fns.kai:575
  - Defence: The body is identical to is_upper_name (parse_fns.kai:575), and parse_fns is already imported. It needs pub(pkg) and probably a doc line there, so the net is about 1 line with the blank.
- **Second judge** (remove, net 1, risk low): Identical one-liner to is_upper_name in parse_fns, which is already imported. After adding pub(pkg) and #[doc], only about 1 line is saved.

### 707-711  net 4, risk low, duplicate-logic
- **Claim** (P172-2, X1-duplicate, 707-711): extern_opaque_c repeats the body of parse_opt_type_params.
  - Evidence: Lines 707-711 match parse_fns.kai:357-360 exactly.
  - Copy that stays: stage2/compiler/parse_fns.kai:356
  - Defence: Same body as parse_opt_type_params, reachable from this module, with the same effect row and result type.
- **Second judge** (remove, net 4, risk low): The type-parameter block is exactly parse_opt_type_params(p), and parse_fns is already imported.

## `stage2/compiler/parse_types.kai`

### 321-325  net 5, risk low, duplicate-logic
- **Claim** (P173-3, X1-duplicate, 321-325): row_label_name_is_upper is another copy of the 'first char is uppercase' helper.
  - Evidence: kinds.kai:654-657 word_is_upper has an identical body (char_at 0, ch_is_upper). desugar_alias.kai:506 name_first_is_upper and parse_extern.kai:223 is_upper_first are further copies. parse_types already imports compiler.kinds; the helper needs pub.
  - Copy that stays: stage2/compiler/kinds.kai:654
  - Defence: Identical to word_is_upper (kinds.kai:654-657), and parse_types already imports compiler.kinds. The survivor needs pub and a doc line. With the trailing blank line removed too, the net is about 5.
- **Second judge** (remove, net 5, risk low): row_label_name_is_upper is identical to kinds.word_is_upper (char_at 0 plus ch_is_upper), and parse_types already imports kinds. Needs an export with #[doc].

## `stage2/compiler/perceus.kai`

### 31-49  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-69, X1-duplicate, 31-49): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Claimed range was only the tail; the literal starts at line 31. Only kind changes, so spread is equivalent. Mechanical edit, but in the Perceus RC pass.
- **Second judge** (remove, net 4, risk low): Only kind changes; every other field is copied from e. A record spread Expr { ...e, kind: .. } is equivalent, is already used in the compiler and needs no import.

### 69-76  net 7, risk low, duplicate-logic
- **Claim** (P174-5, X1-duplicate, 69-76): A hand-written Expr literal that is exactly mk_expr(EMark(MkDup), line, col).
  - Evidence: ast_build.kai:237-238 mk_expr builds {kind, line, col, ty: None, mode: MUnknown, site: 0}, field for field what lines 69-76 write. ast_build is already imported.
  - Copy that stays: stage2/compiler/ast_build.kai:237
  - Defence: mk_expr (ast_build.kai:237-238) sets ty None, mode MUnknown and site 0, the same fields as the literal. ast_build is imported and mk_expr is pub(pkg).
- **Second judge** (remove, net 7, risk low): ty None, mode MUnknown and site 0 are exactly mk_expr(EMark(MkDup), line, col). ast_build is already imported.

### 179-262  net 80, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-10, X1-duplicate, 179-262): The trailing arms of pcs_rewrite_expr's match thread identical arguments to every child. One prc_map_expr_kind fallback replaces them.
  - Evidence: Leaves, EIntrinsic, ESurface, ECall, EField, EIndex, EBinop, EUnop, EIf, ERecordLit, EList, ERange, EPipe, EDispatchPipe, ELitUnit and EBang all call pcs_rewrite_expr with the same scope, uses, skip_set, force_set, bmap and move_last_set. prc_map_expr_kind accepts the Console effect. It visits children in the same order.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: The trailing arms and the expr_list, fields and elems helpers thread identical arguments to every child in source order. Two conditions: the ESym, EOp, EName, EMark, EStr and ERegionBlk arms above must also fold into the fallback, or pcs_rewrite_kind keeps 11 arms plus '_' and fails tools/walker-catchall-audit.sh; and its line in tools/perceus-position-baseline.txt must be deleted in the same commit. Perceus, hence high risk.
- **Second judge** (remove, net 140, risk medium): The tail arms match ast_map.prc_map_expr_kind arm for arm and in evaluation order, and that fold is exhaustive. The figure includes the private helpers that become dead (rewrite_expr_opt, expr_list, fields_init, field_init, list_elems, list_elem). Needs import compiler.ast_map, which makes no cycle. Trade-off: a new binder-introducing constructor would fall through silently in this pass.
- **Second judge** (remove, net 158, risk low): The arms from ERegionBlk to EBang only thread the same arguments in the same order, which is what prc_map_expr_kind does. The pcs_rewrite_expr_opt, _expr_list, _fields_init, _field_init, _list_elems and _list_elem helpers then die too. Formatted copy: 622 -> 464, with the ast_map import. The ESym, EOp, EName, EMark and EStr arms must go as well, or walker-catchall-audit flags the new catch-all. The perceus.kai line in perceus-position-baseline.txt must be deleted. Both audits were checked on a scratch copy. Not compiled.
- **Second judge** (remove, net 160, risk medium): Every trailing arm (ERegionBlk through EBang) passes identical arguments to every child in the same order, so one `_ -> prc_map_expr_kind(...)` is equivalent; the mapper is effect-polymorphic, so Console fits. No cycle: ast_map imports only ast and ast_build. The ESym/EOp/EName/EMark/EStr identity arms must also go, or walker-catchall-audit fails (8 or more constructors plus a catch-all). The same commit must delete the `perceus.kai pcs_rewrite_kind` line in tools/perceus-position-baseline.txt, or that ratchet fails as stale. The 160 includes the six helpers just past the cited range (rewrite_expr_opt, expr_list, fields_init, field_init, list_elems, list_elem), which become dead. Adds some stack frames per AST level. Measured after fmt, not typechecked.

### 532-542  net 8, risk low, duplicate-logic
- **Claim** (P174-7, X1-duplicate, 532-542): pcs_occurs_outside_top_dups is a hand-written `any` over the list.
  - Evidence: It returns true at the first e where (not pcs_is_dup_read(e, b)) and pcs_var_occurs(e, b), which is list `any` (stdlib/core/list.kai:47). The file already uses the list `count` helper at line 518.
  - Copy that stays: stdlib/core/list.kai:47
  - Defence: This is a short-circuiting `any` (stdlib/core/list.kai:47), which other compiler modules already use. The lambda form takes about 2 lines in place of 11. No baseline or audit refers to this function by name.
- **Second judge** (remove, net 8, risk low): Equivalent to any(es, e => not pcs_is_dup_read(e, b) and pcs_var_occurs(e, b)), with the same short-circuit order.

### 577-600  net 9, risk low, duplicate-logic
- **Claim** (P174-8, X1-duplicate, 577-600): pcs_var_occurs_list, _fields and _elems are hand-written `any` recursions.
  - Evidence: Each walks a list, ORing pcs_var_occurs over the element's expression (lines 577-580, 587-592, 594-600). `any` with a small lambda or match covers all three.
  - Copy that stays: stdlib/core/list.kai:47
  - Defence: All three are plain `any` recursions with the same short-circuit order. pcs_var_occurs_opt (582-585) inside the range stays. Only pcs_var_occurs itself is pinned in tools/baselines/walker-catchall. The ListElem match inside the lambda should stay exhaustive.
- **Second judge** (remove, net 9, risk low): The _list, _fields and _elems recursions are plain short-circuit any over the same predicate, and core list.any covers them. _opt stays.

## `stage2/compiler/perceus_arm.kai`

### 108-453  net 36, risk low, duplicate-logic
- **Claim** (X-dups-compiler-2-30, X1-duplicate, 108-453): Six field-by-field Expr rebuilds. Use the record spread.
  - Evidence: Sites 108-115, 187-194, 227-234, 235-242, 263-282, 446-453.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: All six literals copy all five fields from body or blk; record spread is equivalent. The 263-282 site saves less because the kind call wraps. Perceus.
- **Second judge** (remove, net 36, risk low): Six rebuilds (lines 108, 187, 227, 235, 263, 446) copy every field but kind from one source Expr, so a record spread is equivalent. The literals with site 0 or MBoxed are not part of this.

### 635-646  net 1, risk low, duplicate-logic
- **Claim** (P175-4, X1-duplicate, 635-646): pcs_atsc_arms and pcs_atsc_arms_rest differ only in the empty-list result. pcs_atsc_arms can be `[] -> false; _ -> pcs_atsc_arms_rest(..)`.
  - Evidence: The cons arms at lines 637-639 and 644-645 are textually identical.
  - Copy that stays: stage2/compiler/perceus_arm.kai:641
  - Defence: The rewrite '[] -> false; _ -> pcs_atsc_arms_rest(..)' behaves the same, and both are private to this file. It only turns a 5-line function into 4, so net 1, not 6. The empty-list results differ on purpose and must stay.
- **Second judge** (remove, net 1, risk low): pcs_atsc_arms is the rest function with a false result for the empty list. `[] -> false; _ -> pcs_atsc_arms_rest(..)` behaves the same.

## `stage2/compiler/perceus_borrow.kai`

### 98-1017  net 55, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-28, X1-duplicate, 98-1017): Six Expr literals copy line, col, ty, mode and site field by field. Use `Expr { ...e, kind: k }`.
  - Evidence: Sites 98-105, 552-559, 682-689, 731-738, 957-964, 1010-1017; all five fields come from one source expression. The record spread is already used in cover.kai and refine_types.kai.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read all six literals: line, col, ty, mode and site all come from one source Expr (e or a), and Expr has only those five fields plus kind. Record spread is already used in refine_types. About seven lines saved per 8-line literal, less where the kind expression wraps. Perceus, hence high risk.
- **Claim** (X-dups-compiler-1-70, X1-duplicate, 98-105): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Claim** (P175-19, X1-duplicate, 278-282): pcs_has_int re-implements list contains for [Int].
  - Evidence: stdlib/core/list.kai:188 `pub fn contains(xs: [a], x: a) : Bool`, already used in the compiler (perceus_lend.kai:81, perceus_payer.kai:704). pcs_has_int is used in perceus_borrow, perceus_linear and emit_c_dropmask.
  - Copy that stays: stdlib/core/list.kai:188
  - Defence: core list.contains (list.kai:188) does the same recursive == walk with the same results for [Int], and the compiler already uses it (perceus_lend.kai:81, perceus_payer.kai:704). The users of pcs_has_int in perceus_borrow, perceus_linear and emit_c_dropmask can all switch. No outside user in the tree.
- **Claim** (X-identical-kai-68, X1-duplicate, 292-298): pcs_any_arg_is_lambda is pms_any_lambda
  - Evidence: perceus_borrow already imports perceus_reads.
  - Copy that stays: stage2/compiler/perceus_reads.kai:442
  - Defence: Identical to pms_any_lambda; direct import.
- **Claim** (P175-17, W1-passthrough, 300-300): pcs_name_in_expr is a same-argument rename of pcs_read_outside_lambda.
  - Evidence: Body is `pcs_read_outside_lambda(nm, e)` (perceus_reads.kai:168). Callers are in perceus_borrow and perceus_linear.
  - Defence: Same-argument alias of pcs_read_outside_lambda (perceus_reads.kai:168). The callers in perceus_borrow and perceus_linear already import perceus_reads. No outside user in the tree.
- **Claim** (X-passthrough-53, W1-passthrough, 300-300): pcs_name_in_expr is an alias of pcs_read_outside_lambda, and its name hides that lambda bodies are excluded.
  - Evidence: Body is pcs_read_outside_lambda(nm, e); the target is pub(pkg) in perceus_reads.kai:168. About six callers to rename.
  - Defence: Alias of pcs_read_outside_lambda; perceus_linear already imports perceus_reads. The survivor's name is more precise.
- **Claim** (P175-20, C2-history, 315-322): Debugging history ('the desugar_interp self-host infinite recursion') inside an invariant comment.
  - Evidence: Lines 320-321. The invariant at 316-322 stands without it.
  - Defence: Only the parenthetical '(the desugar_interp self-host infinite recursion)' is history. The higher-order and lambda invariant around it is needed.
- **Claim** (X-dups-compiler-1-71, X1-duplicate, 552-559): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Claim** (X-identical-kai-116, X1-duplicate, 670-673): pop_is_coercion is prc_is_unit_coercion
  - Evidence: perceus_borrow already imports perceus_reads.
  - Copy that stays: stage2/compiler/perceus_reads.kai:163
  - Defence: Identical to prc_is_unit_coercion; direct import.
- **Claim** (X-dups-compiler-1-72, X1-duplicate, 682-689): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Claim** (P175-18, W1-passthrough, 832-832): pcs_param_consumes only forwards to pcs_consumes_expr and has one caller.
  - Evidence: The only caller is line 818. The arguments are identical and in the same order.
  - Defence: One caller (line 818) with identical arguments. The comment at 825-831 is needed and must move to pcs_consumes_expr.
- **Claim** (X-passthrough-54, W1-passthrough, 832-832): pcs_param_consumes forwards to pcs_consumes_expr.
  - Evidence: Single caller at line 818; same parameters.
  - Defence: Forwards to pcs_consumes_expr with one caller. The traversal comment above applies to the target and stays.
- **Claim** (X-dups-compiler-1-73, X1-duplicate, 957-964): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Claim** (X-dups-compiler-1-74, X1-duplicate, 1010-1017): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Second judge** (remove, net 55, risk low): Union only, since line 98 is claimed twice. Six kind-only Expr literals can use spread; the ones at 973 and 1043 differ (ty None, MUnknown) and stay. pcs_has_int equals list contains. pcs_any_arg_is_lambda equals pms_any_lambda (export it; perceus_reads is already imported). pcs_name_in_expr is a pure alias to rename at its callers.
- **Second judge** (remove, net 57, risk low): All six literals copy every Expr field except kind, so the record spread is equivalent. pcs_has_int equals core contains on [Int], but its call sites in emit_c_dropmask and perceus_linear need renaming too. pcs_any_arg_is_lambda is identical to pms_any_lambda, which needs pub(pkg). pcs_name_in_expr is a pure alias, also called from perceus_linear, which already imports perceus_reads. Formatted copy of perceus_borrow: 1176 -> 1119 (claim said 72). Not compiled.
- **Second judge** (remove, net 55, risk medium): Accepted: the six Expr literals copy every non-kind field from the same source, so record spread is equivalent; pcs_has_int equals list `contains` (already used on [Int] in perceus_payer); pcs_any_arg_is_lambda is identical to pms_any_lambda (make that one pub(pkg); perceus_borrow already imports perceus_reads). Call sites in perceus_linear and emit_c_dropmask also need renaming. Rejected: pcs_name_in_expr, a two-line pub(pkg) alias. It is arguably a named wrapper and not worth counting, though its name does hide the lambda exclusion. Measured after fmt, not typechecked.

## `stage2/compiler/perceus_decl.kai`

### 875-878  net 3, risk low, duplicate-logic
- **Claim** (P70-30, X1-duplicate, 875-878): pcs_is_ffi_opaque_record copies extern_type_reg.is_opaque_phantom_record and hardcodes the '__ffi_handle' literal (found while checking extern_type_reg).
  - Evidence: extern_type_reg.kai:49-52 is the same single-field name test via ffi_opaque_phantom_field(). Reuse needs that helper made pub(pkg). desugar_refine_pred.kai:76 repeats the literal as the producer.
  - Copy that stays: stage2/compiler/extern_type_reg.kai:49
  - Defence: Same predicate as is_opaque_phantom_record, and extern_type_reg does not import perceus_decl. Cost is making it pub(pkg) with a doc and adding one import.
- **Second judge** (remove, net 3, risk low): Same one-field __ffi_handle test as extern_type_reg.is_opaque_phantom_record. Export it with #[doc] and import it; no import path from extern_type_reg back to perceus_decl was seen.

### 966-969  net 4, risk low, duplicate-logic
- **Claim** (P175-21, X1-duplicate, 966-969): pcap_has is identical to pcs_has_sym in the same file.
  - Evidence: Lines 855-858 and 967-970 have the same body `(sym_raw(s) >= 0 and sym_same(h, s)) or recurse`. Other variants of SymId membership exist in core_cut.kai:328 and effect_scope.kai:442.
  - Copy that stays: stage2/compiler/perceus_decl.kai:855
  - Defence: Body identical to pcs_has_sym (lines 854-857) in the same file, both private, with no other users in the tree.
- **Claim** (X-identical-kai-117, X1-duplicate, 966-969): pcap_has is pcs_has_sym
  - Evidence: Same file; both carry the sym_raw(s) >= 0 guard.
  - Copy that stays: stage2/compiler/perceus_decl.kai:854
  - Defence: Same file, identical including the sym_raw guard.
- **Second judge** (remove, net 5, risk low): pcap_has is identical to pcs_has_sym in the same file, including the sym_raw >= 0 guard.

## `stage2/compiler/perceus_exit_drops.kai`

### 23-679  net 65, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-29, X1-duplicate, 23-679): Six field-by-field Expr rebuilds. Use the record spread.
  - Evidence: Sites 23-30, 55-62, 379-386, 430-437, 598-605, 672-679.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: All six literals copy all five non-kind fields from one source (e, t1, a or tail). Record spread is equivalent. Line saving is higher than claimed. Perceus.
- **Claim** (P178-10, X1-duplicate, 23-30): Hand-written Expr rebuilds that keep every field but kind, repeated at 56-63, 371-372 (ppd_rekind), 380-386, 431-437, 599-604 and 672-679. All equal with_kind.
  - Evidence: anf_ops.kai:30 `with_kind(e, kind)` copies line, col, ty, mode and site exactly.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: anf_ops.with_kind copies exactly line, col, ty, mode and site. anf_ops reaches neither perceus file (import closure checked), so there is no cycle. It needs one new import line, offset by the other rebuild sites.
- **Claim** (X-dups-compiler-1-75, X1-duplicate, 23-30): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Claim** (P178-3, C4-false-comment, 36-39): The comment says handles whose last use is in the tail OR read once get a drop here. The code only drops handles read >= 2 times that also appear in the tail.
  - Evidence: pcs_fed_needs_drop (112-114) is `pcs_read_count >= 2 and pcs_name_in_tail`. The comment at 107-111 says a read-once handle needs no drop.
  - Defence: False. pcs_fed_needs_drop requires read_count >= 2 and a mention in the tail, so read-once handles get no drop. Keep a short 'complementary to the normal exit drop, never doubled' note.
- **Claim** (P178-6, X1-duplicate, 115-118): pcs_fed_make_drops is ppd_drops(names, 0, 0).
  - Evidence: ppd_drops (461-464) builds the same list through ppd_drop_stmt, which is identical to pcs_make_drop_stmt.
  - Copy that stays: stage2/compiler/perceus_exit_drops.kai:461
  - Defence: ppd_drops(names,0,0) builds the same statements: ppd_drop_stmt uses mk_expr/mk_local (ty None, MUnknown, site 0), the same values pcs_make_drop_stmt writes.
- **Claim** (P178-11, X1-duplicate, 218-237): The PVariantRecord and PRecord arms each inline a PField-to-pattern lambda that duplicates prc_pfield_pat.
  - Evidence: perceus_reads.kai:70 `fn prc_pfield_pat(f) = match f { PField(_, p, _) -> p }`. It is private and would need pub(pkg); perceus_reads is already imported.
  - Copy that stays: stage2/compiler/perceus_reads.kai:70
  - Defence: Both lambdas equal prc_pfield_pat, which perceus_reads already passes as a value to map (lines 48-49). It only needs pub(pkg), and the module is already imported. Each arm collapses to one line.
- **Claim** (X-dups-compiler-1-76, X1-duplicate, 379-386): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes (new ELocal); mechanical edit in memory-management code.
- **Claim** (P178-7, X1-duplicate, 496-503): ppd_drop_stmt re-implements pcs_make_drop_stmt.
  - Evidence: pcs_make_drop_stmt (perceus_payer.kai:218) builds SExprStmt(ECall(EMark(MkDrop), [ELocal b])) with ty None, MUnknown and site 0, the same values mk_expr gives. perceus_payer is already imported.
  - Copy that stays: stage2/compiler/perceus_payer.kai:218
  - Defence: Field-for-field identical to perceus_payer.pcs_make_drop_stmt (pub(pkg), already imported). Its only caller is ppd_drops.
- **Claim** (P178-13, C3-bloat, 556-578): A 23-line essay on post-tail drops. The facts to keep are: a tail-read binding cannot be dropped before the tail; it runs only on bindings with no drop; self-call tails go to ppd_plant to keep TCO; borrowed slots decline the hoist.
  - Evidence: Those four constraints fit in about 12 lines. The rest narrates the leak and its shape.
  - Defence: Bloated, but it holds real invariants that must survive: the two passes never release one binding twice, no wrap around a self-call tail (TCO), and the borrowed-slot hoist decline. The narrative of the leak and its shape can go.
- **Claim** (P178-12, W1-passthrough, 580-589): ptd_tail_exit_drops only forwards the same six arguments to ptd_expr.
  - Evidence: The body is `ptd_expr(e, self_name, uses, move_last_set, forced, self_bpos)`. ptd_expr can be the pub(pkg) entry; the external callers are perceus_decl.kai:147 and 383.
  - Defence: Pure forwarder. docs/formal (README and .lean files) cite ptd_tail_exit_drops by name, so keep that public name and fold ptd_expr into it rather than exporting ptd_expr. Callers are perceus_decl 147 and 383.
- **Claim** (X-dups-compiler-1-77, X1-duplicate, 598-605): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Second judge** (remove, net 65, risk low): Union of repeated claims. The kind-only rebuilds, including ppd_rekind, can use spread or with_kind. pcs_fed_make_drops equals ppd_drops(names,0,0), since both drop statements build the same node. The two PField lambdas equal prc_pfield_pat (export it). The comment at 36-39 is also false: pcs_fed_needs_drop excludes read-once handles, so fix it.
- **Second judge** (remove, net 65, risk low): The six rebuilds become record spreads. pcs_fed_make_drops(x) equals ppd_drops(x, 0, 0): pcs_make_drop_stmt and ppd_drop_stmt build the same node (ty None, mode MUnknown, site 0). The two PField lambdas are prc_pfield_pat, which needs pub(pkg). Formatted copy: 819 -> 754 (claim said 98). Keeping ppd_rekind is fine, since switching it to with_kind saves about 2 lines. The comments at 35-38 and 81-84 are indeed false ('or read once'), because pcs_fed_needs_drop requires at least 2 reads and a tail use. Fix them in the same change. Not compiled.
- **Second judge** (remove, net 67, risk medium): All the rebuilds keep line, col, ty, mode and site from one source: use spread, and replace ppd_rekind with anf_ops.with_kind (anf_ops imports only ast and marks, and marks does not reach perceus, so no cycle). pcs_fed_make_drops(x) builds nodes identical to ppd_drops(x, 0, 0): ty None, MUnknown, site 0, same order. The two PField lambdas equal prc_pfield_pat (make it pub(pkg); the module is already imported). The comment at 36-39 is wrong (only handles read at least twice and used in the tail get a drop); that is a rewrite worth 0 lines. Measured after fmt, not typechecked.

### 751-765  net 11, risk low, duplicate-logic
- **Claim** (P178-8, X1-duplicate, 751-765): ptd_is_drop_of and ptd_args_read re-implement ppd_drop_name and ppd_sole_var.
  - Evidence: Both match ECall(EMark(MkDrop), [ELocal x]). ptd_has_drop can compare ppd_drop_name(s) (477-494) with nm.
  - Copy that stays: stage2/compiler/perceus_exit_drops.kai:477
  - Defence: ptd_is_drop_of and ptd_args_read match the same shape as ppd_drop_name and ppd_sole_var (ECall(EMark(MkDrop),[ELocal])). ptd_has_drop can compare the Option. Behaviour is identical; it guards against a double drop, hence medium.
- **Second judge** (remove, net 16, risk low): ptd_is_drop_of and ptd_args_read accept exactly what ppd_drop_name and ppd_sole_var accept (SExprStmt, MkDrop call, single ELocal). ptd_has_drop can match on ppd_drop_name and compare with local_eq, in the same file.

## `stage2/compiler/perceus_lend.kai`

### 249-257  net 6, risk low, duplicate-logic
- **Claim** (P178-19, X1-duplicate, 249-257): plt_rebuilds and plt_expr (308-316) hand-copy every Expr field to swap the kind, which is with_kind.
  - Evidence: anf_ops.kai:30 with_kind copies the same five fields.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: The rebuild equals with_kind. anf_ops has no cycle with perceus_lend (closure checked); one import line is added.
- **Claim** (X-dups-compiler-1-78, X1-duplicate, 250-257): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Second judge** (remove, net 7, risk low): plt_rebuilds only swaps kind on a six-field Expr. `Expr { ...e, kind: ... }` (already used in refine_types.kai) is identical and needs no new import.

### 284-301  net 16, risk low, duplicate-logic
- **Claim** (P178-15, X1-duplicate, 284-301): plt_has_back_edge and its arm/opt helpers are the same walk as ppd_has_self_call.
  - Evidence: Both cover ECall(self), EIf then/else, EMatch arms and EBlock tail, else false. ppd_has_self_call is pub(pkg) at perceus_exit_drops.kai:506, and exit_drops does not import perceus_lend.
  - Copy that stays: stage2/compiler/perceus_exit_drops.kai:506
  - Defence: Same walk arm for arm as ppd_has_self_call. exit_drops does not reach perceus_lend (closure checked); lend needs a new import. The helpers have no other callers. The 'only a tail self-call becomes a goto' comment should move to the call site.
- **Second judge** (remove, net 17, risk low): plt_has_back_edge and its two helpers match ppd_has_self_call arm for arm (ECall via is_self_callee, EMatch, EIf, EBlock tail). The survivor is pub(pkg) and perceus_exit_drops does not reach perceus_lend, so there is no cycle. Keep plt_is_self, still used at line 365, and keep the one-line rationale comment at the call site.

### 309-316  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-79, X1-duplicate, 309-316): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Second judge** (remove, net 7, risk low): plt_expr is the same kind-only copy, replaceable by the record spread with identical field values.

### 411-429  net 15, risk low, duplicate-logic
- **Claim** (P178-18, X1-duplicate, 411-429): plt_borrow and prs_wrap_owned_borrow (462-480) are identical except for the mark. perceus_borrow.kai around 970 has a third inline copy.
  - Evidence: Both build ECall(EMark(m), [a]) with the callee's ty None/MUnknown, outer ty and mode from a, and site 0. One helper taking the Mark covers them.
  - Copy that stays: stage2/compiler/perceus_lend.kai:462
  - Defence: Bodies identical except MkBorrow vs MkOwnedBorrow. One helper taking the Mark covers both; prs_wrap_owned_borrow is also called from perceus_borrow 230-234, so update those or keep a one-line wrapper. RC marks, hence medium.
- **Second judge** (remove, net 30, risk low): plt_borrow and prs_wrap_owned_borrow differ only in the Mark. The inline block in pcs_wrap_borrow_kind (perceus_borrow) builds the same value as plt_borrow(scr), and perceus_borrow already imports perceus_lend. A helper taking the mark is plain data, not a flag. The count includes the third copy.

### 523-527  net 4, risk low, duplicate-logic
- **Claim** (P178-20, X1-duplicate, 523-527): prs_has_pos duplicates list_has_int, which this file already imports.
  - Evidence: prs_has_pos is a recursive Int membership test. Line 20 imports infer_apply.{list_has_int}, used at 395 and 622. The only caller is line 494.
  - Copy that stays: stage2/compiler/infer_apply.kai:611
  - Defence: Same recursive Int membership as list_has_int, which this file already imports. One caller.
- **Second judge** (remove, net 5, risk low): prs_has_pos is the same short-circuit Int membership as infer_apply.list_has_int, which perceus_lend already imports selectively.

### 637-640  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-58, X1-duplicate, 637-640): prt_is_dup is pbl_is_dup
  - Evidence: perceus_lend already imports perceus_payer.
  - Copy that stays: stage2/compiler/perceus_payer.kai:450
  - Defence: Identical to pbl_is_dup; direct import.
- **Second judge** (remove, net 5, risk low): prt_is_dup and pbl_is_dup have identical bodies. perceus_lend already imports perceus_payer; make pbl_is_dup pub(pkg).

### 705-712  net 8, risk low, duplicate-logic
- **Claim** (P178-22, X1-duplicate, 705-712): pcs_unwrap_dup_callee is the same dup-peeling as perceus_borrow.pcs_strip_dup_wrap. The borrow copy should go, since perceus_borrow already imports perceus_lend.
  - Evidence: perceus_borrow.kai:488 pcs_strip_dup_wrap matches ECall(EMark(MkDup), [inner]) -> inner, else e. Making this one pub(pkg) removes about 10 lines there.
  - Copy that stays: stage2/compiler/perceus_lend.kai:706
  - Defence: Same behaviour as perceus_borrow.pcs_strip_dup_wrap (488-498). The copy to delete is the borrow one: make this pub(pkg). Its users, perceus_borrow 228 and perceus_linear 207, both already import perceus_lend. removable_lines counts the borrow copy, not the cited range.
- **Second judge** (remove, net 11, risk low): pcs_strip_dup_wrap and pcs_unwrap_dup_callee peel exactly a one-argument MkDup call, else return the input. Delete the borrow copy, make the lend one pub(pkg), and rename callers in borrow and linear; both already import lend.

### 714-719  net 4, risk low, duplicate-logic
- **Claim** (P178-21, X1-duplicate, 714-719): pcs_is_unit_coercion duplicates prc_is_unit_coercion in perceus_reads.
  - Evidence: Both are `match builtin_ref(f) { Some(b) -> builtin_is_unit_coercion(b); None -> false }`. perceus_reads is imported here; its copy needs pub(pkg).
  - Copy that stays: stage2/compiler/perceus_reads.kai
  - Defence: Body identical to prc_is_unit_coercion in perceus_reads (needs pub(pkg)). Move the 'result is no fresh value' reason to the call site.
- **Second judge** (remove, net 5, risk low): pcs_is_unit_coercion is identical to prc_is_unit_coercion in perceus_reads, which perceus_lend imports. Make the latter pub(pkg) and move the one-line comment to it.

## `stage2/compiler/perceus_linear.kai`

### 156-156  net 1, risk low, duplicate-logic
- **Claim** (P178-28, D1-impossible, 156-156): The EList arm and pcs_consumers_linear_elems (247-256, about 10 more lines) are redundant with the `_` arm.
  - Evidence: xp_positions_kind(EList) is xp_elems, which yields XP(XAll, inner) for plain and spread elements (expr_positions.kai:175-184). pcs_consumers_linear_ps checks every inline position, giving the same conjunction.
  - Defence: Equivalent: xp_elems yields XP(XAll, x) for plain and spread, XAll is inline, so the _ arm gives the same conjunction. The helper pcs_consumers_linear_elems at 247-256 (about 10 more lines, no other caller) goes with it. Memory-safety analysis, hence medium.
- **Second judge** (remove, net 12, risk low): xp_elems yields XAll for both ElPlain and ElSpread, xrole_inline(XAll) is true, and pcs_consumers_linear_ps short-circuits in the same order. The arm and pcs_consumers_linear_elems have no other use.

### 586-615  net 24, risk low, duplicate-logic
- **Claim** (P178-16, X1-duplicate, 586-615): pcs_body_has_tail_self_call, pcs_bhtsc_kind and pcs_bhtsc_arms are a third copy of ppd_has_self_call.
  - Evidence: The arms are identical to perceus_exit_drops.kai:506-520 and 549-554. perceus_linear already imports perceus_exit_drops.
  - Copy that stays: stage2/compiler/perceus_exit_drops.kai:506
  - Defence: Identical arms to ppd_has_self_call, and perceus_linear already imports perceus_exit_drops. Its in-file callers just rename.
- **Second judge** (remove, net 32, risk low): pcs_body_has_tail_self_call, pcs_bhtsc_kind and pcs_bhtsc_arms reproduce ppd_has_self_call with the same arms and short-circuit order. perceus_linear already imports perceus_exit_drops. The call sites at 579 and 709 only swap argument order.

## `stage2/compiler/perceus_payer.kai`

### 183-448  net 41, risk low, duplicate-logic
- **Claim** (X-dups-compiler-2-31, X1-duplicate, 183-448): Four field-by-field Expr rebuilds. Use the record spread.
  - Evidence: Sites 183-190, 198-205, 206-213, 441-448.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: All four literals copy all five fields from body or alt; record spread is equivalent. Perceus.
- **Claim** (P181-7, X1-duplicate, 218-245): pcs_make_drop_stmt hand-expands three Expr records that are exactly mk_expr.
  - Evidence: ast_build.kai:237-238 defines mk_expr(k, line, col) with ty: None, mode: MUnknown, site: 0. The file already imports ast_build and uses mk_expr at lines 433 and 573.
  - Copy that stays: stage2/compiler/ast_build.kai:237
  - Defence: All three records use ty None, mode MUnknown, site 0, exactly mk_expr. ast_build is already imported. stage1 has its own separate pcs_make_drop_stmt.
- **Second judge** (remove, net 45, risk low): pcs_wrap_with_exit and pbl_entry_drop copy position, type, mode and site from an existing Expr, so the spread is equivalent. pcs_make_drop_stmt builds exactly mk_expr and mk_local (ty None, MUnknown, site 0); ast_build is already imported. ppd_drop_stmt in exit_drops is the same function again.

### 605-607  net 3, risk low, duplicate-logic
- **Claim** (P181-9, X1-duplicate, 605-607): pbp_rekind is byte for byte the body of pbl_rekind in the same file.
  - Evidence: Lines 499-500 and 605-606 build the same record from (e, k).
  - Copy that stays: stage2/compiler/perceus_payer.kai:499
  - Defence: pbp_rekind and pbl_rekind have identical signature and body in the same file.
- **Second judge** (remove, net 4, risk low): pbp_rekind and pbl_rekind are identical private functions in the same file.

### 676-680  net 5, risk low, duplicate-logic
- **Claim** (P181-10, X1-duplicate, 676-680): ppm_guard_mentions is identical to pbl_guard_mentions.
  - Evidence: Lines 494-498 and 676-680 have the same signature and body.
  - Copy that stays: stage2/compiler/perceus_payer.kai:494
  - Defence: ppm_guard_mentions and pbl_guard_mentions are identical private functions in the same file.
- **Claim** (X-identical-kai-118, X1-duplicate, 676-679): ppm_guard_mentions is pbl_guard_mentions
  - Evidence: Same file.
  - Copy that stays: stage2/compiler/perceus_payer.kai:494
  - Defence: Same file, identical.
- **Second judge** (remove, net 5, risk low): ppm_guard_mentions and pbl_guard_mentions are identical private functions in the same file.

## `stage2/compiler/perceus_read_walk.kai`

### 273-276  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-119, X1-duplicate, 273-276): prt_is_raw is pbp_is_raw
  - Evidence: perceus_read_walk already reaches perceus_payer.
  - Copy that stays: stage2/compiler/perceus_payer.kai:593
  - Defence: Identical to pbp_is_raw; no cycle.
- **Second judge** (remove, net 4, risk low): prt_is_raw equals pbp_is_raw. perceus_payer does not reach read_walk, so read_walk can import it once it is pub(pkg); the net allows for the added import.

### 559-563  net 4, risk low, duplicate-logic
- **Claim** (X-identical-kai-60, X1-duplicate, 559-563): reuse_lends_first is ue_lends
  - Evidence: Same body; host in core_builtins.
  - Copy that stays: stage2/compiler/unwind_clauses.kai:470
  - Defence: Identical body; host in core_builtins.
- **Second judge** (remove, net 4, risk low): reuse_lends_first and ue_lends are identical. No cycle either way for read_walk to use one copy; core_builtins, which both import, is a cleaner home than unwind_clauses.

## `stage2/compiler/perceus_reads.kai`

### 361-365  net 4, risk low, duplicate-logic
- **Claim** (P181-14, X1-duplicate, 361-365): psr_is duplicates pcs_is_bare in the same file.
  - Evidence: Both are `match e.kind { ELocal(u) -> local_eq(u, nm); _ -> false }`.
  - Copy that stays: stage2/compiler/perceus_reads.kai:182
  - Defence: psr_is matches pcs_is_bare in the same file.
- **Second judge** (remove, net 5, risk low): psr_is is identical to pcs_is_bare in the same file.

### 410-524  net 10, risk low, duplicate-logic
- **Claim** (P181-15, X1-duplicate, 410-524): pms_has is identical to pbr_has; pms_holds (410-413) is the same Int membership loop again.
  - Evidence: Lines 305-308, 410-413 and 521-524 are the same recursion; perceus_payer.kai:704 already uses `contains`.
  - Copy that stays: stage2/compiler/perceus_reads.kai:305
  - Defence: pbr_has (305), pms_holds (410) and pms_has (521) are the same private Int membership loop. pbr_has, or the core contains already used at perceus_payer.kai:704, covers both copies.
- **Claim** (X-identical-kai-93, X1-duplicate, 521-524): pms_has is list_has_int (second copy in the same file)
  - Evidence: Same Int membership.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:311
  - Defence: Same Int membership.
- **Second judge** (remove, net 10, risk low): pbr_has, pms_holds and pms_has are the same Int membership loop in one file. Keep pbr_has and delete the other two; no import is needed.

## `stage2/compiler/perceus_reuse.kai`

### 77-366  net 35, risk low, duplicate-logic
- **Claim** (X-dups-compiler-2-33, X1-duplicate, 77-366): Three field-by-field Expr rebuilds. Use the record spread.
  - Evidence: Sites 77-84, 324-331, 359-366.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: All three literals copy all five fields from e or body; record spread is equivalent. Perceus reuse.
- **Claim** (X-dups-compiler-1-80, X1-duplicate, 77-84): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in memory-management code.
- **Claim** (P181-8, X1-duplicate, 162-190): pcs_mk_scr and pcs_mk_call write out Expr records that mk_expr builds.
  - Evidence: Every record has ty: None, mode: MUnknown, site: 0, identical to mk_expr. Needs an import of compiler.ast_build.
  - Copy that stays: stage2/compiler/ast_build.kai:237
  - Defence: The records are field for field what mk_expr builds. It needs one new import of compiler.ast_build, which perceus_payer and perceus_reads already import, so no cycle. Keep the comment at 159-161.
- **Claim** (P181-24, C2-history, 244-251): Narrates 'the original lexical-predicate failure mode' and 'lexer-level heuristics'.
  - Evidence: No such predicate exists now; the durable reason is that Some(d) -> Some(false) must not reuse across different types.
  - Defence: The lexical-predicate narrative is history. Keep the Some(false) over Maybe[Int] trap and the conservative rule for unresolved types.
- **Second judge** (remove, net 35, risk low): The kind-only rebuilds are equivalent to the spread, and pcs_mk_scr and pcs_mk_call build exactly mk_expr records (ty None, MUnknown, site 0). ast_build must be imported (counted). The comment at 244-251 also narrates an old failure mode and can be trimmed.

## `stage2/compiler/perceus_spread_move.kai`

### 74-78  net 4, risk low, duplicate-logic
- **Claim** (P181-13, X1-duplicate, 74-78): psm_is duplicates pcs_is_bare.
  - Evidence: Same body as perceus_reads.kai:182-185, and the module already imports perceus_reads.
  - Copy that stays: stage2/compiler/perceus_reads.kai:182
  - Defence: psm_is matches pcs_is_bare; perceus_spread_move already imports perceus_reads.
- **Second judge** (remove, net 5, risk low): psm_is is identical to the pub(pkg) pcs_is_bare, and perceus_spread_move already imports perceus_reads.

## `stage2/compiler/pipe_fusion.kai`

### 516-552  net 18, risk low, duplicate-logic
- **Claim** (P181-29, X1-duplicate, 516-552): bind_all_acc repeats hoist_lambdas_acc (264-295): the same loop minting a name, an SLet and a local reference.
  - Evidence: They differ only in the bind predicate (ELambda versus not reads_free) and the name prefix (__fusev_ versus __fuser_).
  - Copy that stays: stage2/compiler/pipe_fusion.kai:264
  - Defence: Loops differ only in the bind predicate and name prefix, both in the same file. A merged helper needs those two parameters; emitted names are preserved if the prefix is passed.
- **Claim** (P181-28, W1-passthrough, 516-519): pipe_fusion_bind_all only forwards to bind_all_acc with empty accumulators.
  - Evidence: Single caller, pipe_fusion_stepped.
  - Defence: One caller (line 498) and no use beyond seeding accumulators. Minor; the comment at 516-517 should move to bind_all_acc.
- **Second judge** (remove, net 18, risk low): bind_all_acc and hoist_lambdas_acc are the same loop. Only the name prefix and the hoist predicate differ (ELambda versus not reads_free), both passable as plain parameters with the same order and names. The forwarder goes with it.

## `stage2/compiler/proto_ids.kai`

### 236-272  net 11, risk low, duplicate-logic
- **Claim** (P184-14, X1-duplicate, 236-272): pid_op_disp/pid_op_in/pid_stands_for duplicate pid_op_disp_at/pid_op_at/pid_stands_at, differing only in the arity test.
  - Evidence: pid_op_in (lines 239-247) and pid_op_at (lines 258-267) have the same walk; pid_stands_for and pid_stands_at differ by 'and disp_arity(d) == arity'. One walk taking Option[Int] arity covers both.
  - Copy that stays: stage2/compiler/proto_ids.kai:258
  - Defence: The two walks differ only in the arity test. Both public entry points can stay and share one walk with Option[Int]. pid_stands_at has another user (same_op_apart), so it is the helper that must survive.
- **Second judge** (remove, net 12, risk low): pid_op_in and pid_op_at differ only in the match test on DispInfo. One walk taking a predicate serves both pub entry points, with the same negative-proto guard and first-match order.

## `stage2/compiler/proto_resolve.kai`

### 194-205  net 5, risk low, duplicate-logic
- **Claim** (P184-10, X1-duplicate, 194-205): pk_row re-inlines pk_home to compute the root-or-module home of the protocol.
  - Evidence: Lines 198-202 compare owner to st_module_id(root) and build None or Some(owner name), the same body as pk_home(t, s, root) at lines 71-78.
  - Copy that stays: stage2/compiler/proto_resolve.kai:71
  - Defence: The inline owner-against-root expression is the same as pk_home in the same module, so pk_home(t, s, root) replaces it.
- **Second judge** (remove, net 9, risk low): The inline home computation in pk_row is exactly pk_home(t, s, root) from the same file, and it is pure.

## `stage2/compiler/proto_unresolved.kai`

### 127-128  net 2, risk low, duplicate-logic
- **Claim** (P184-16, X1-duplicate, 127-128): probe_of is the same function as protos.bare_param_probe (and protos_calls.prc_mk_ty with EUnit).
  - Evidence: Both build Expr { kind: EUnit, line: at.line, col: at.col, ty: Some(p), mode: MUnknown, site: 0 }. proto_unresolved can reach protos (through protos_calls) if the helper is made pub(pkg).
  - Copy that stays: stage2/compiler/protos.kai:725
  - Defence: Identical to bare_param_probe and to prc_mk_ty with EUnit. proto_unresolved already imports protos_calls, so making prc_mk_ty pub(pkg) needs no new import and creates no cycle.
- **Second judge** (remove, net 2, risk low): probe_of and protos.bare_param_probe are byte-identical, and protos_calls.prc_mk_ty with EUnit builds the same record. proto_unresolved already imports protos_calls, so making prc_mk_ty pub(pkg) with a #[doc] drops probe_of without a new import or cycle. The gain is small.

## `stage2/compiler/protos.kai`

### 676-689  net 11, risk low, duplicate-logic
- **Claim** (P184-17, X1-duplicate, 676-689): reg_without_impls copies all eleven ProtocolReg fields by hand to replace one; record update expresses it as ProtocolReg { ...reg, impls: [] }.
  - Evidence: Every field except impls is 'x: reg.x'. The same record-update form is used in proto_ids.kai:40 and protos_registry.kai:269.
  - Defence: All other fields are copied unchanged. Record update is already used in stage2 (proto_ids, protos_registry), so the bootstrap chain accepts it.
- **Second judge** (remove, net 11, risk low): All 11 fields are copied and only impls changes. ProtocolReg { ...reg, impls: [] } is equivalent, and record spread is already used widely in the compiler. reg_without_impls has one caller.

## `stage2/compiler/protos_calls.kai`

### 28-137  net 108, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-5, X1-duplicate, 28-137): proto_map_* is a copy of the structural child mapper
  - Evidence: Arms identical to prc_map_*; the single outside use is protos_calls.kai:306. The header comment says it was 'copied verbatim from the inf_map_* family in compiler/infer.kai', but that family now lives in infer_glue.kai.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Same diff result (proto_map_opt_expr is written opt | f, which is equivalent). One outside use in the same file. Lines 28-29 are the stale header comment and go with it.
- **Claim** (P184-1, X1-duplicate, 30-137): The proto_map_* functor family is a verbatim copy of inf_map_* (and matches ast_map.prc_map_expr_kind). The single use at line 306 can call inf_map_expr_kind.
  - Evidence: The comment at 30-31 says 'copied verbatim from the inf_map_* family'. inf_map_expr_kind is pub(pkg) at infer_glue.kai:163 with the same arms, and protos_calls.kai already imports compiler.infer_glue (line 17). prc_map_expr_kind (ast_map.kai:35) is a third copy and differs only in rebuilding ESurface through surface_children. proto_map_* has no caller outside this block and line 306. The comment also names compiler/infer.kai, not the current home infer_glue.kai.
  - Copy that stays: stage2/compiler/infer_glue.kai:163
  - Defence: Compared with inf_map_* (infer_glue.kai): the arms match, including ESurface via surface_map, and the arm helper is identical. infer_glue is already imported, so there is no cycle. grep finds no proto_map_ user outside the block and the call near line 306, and nothing in tools or Makefiles refers to it. The replacement is a one-name change.
- **Claim** (X-dups-compiler-2-1, X1-duplicate, 30-137): proto_map_* family (expr_kind plus arm, clause, elem, field, opt, return and stmt helpers) is a verbatim copy of ast_map.kai. Replace the call at line 306 with prc_map_expr_kind.
  - Evidence: Bodies diffed by reading them: same arms as prc_map_expr_kind. The only difference is surface_map vs surface_rebuild(map(surface_children)), and ast_build.kai:52-201 agree on every SurfaceForm variant for a pure f. All proto_map_* names are used only in this file. The comment at lines 30-31 says it was copied verbatim from another family. ast_map imports only ast and ast_build, so there is no cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Compared arm by arm by script with ast_map.kai: all 42 arms match apart from surface_map versus surface_rebuild(map(surface_children)), which ast_build.kai shows are equivalent for a pure f, plus binder names. proto_map_* is used only in this file (single outside entry at line 306). ast_map imports only ast and ast_build, so there is no cycle. The comment says it was copied verbatim. Searched compiler/ and tools for callers.
- **Claim** (X-identical-kai-20, X1-duplicate, 38-42): proto_map_clause_exprs duplicates prc_map_clause_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:22
  - Defence: Identical to prc_map_clause_exprs; no cycle.
- **Claim** (X-identical-kai-18, X1-duplicate, 44-49): proto_map_elem_exprs duplicates prc_map_elem_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:28
  - Defence: Identical to prc_map_elem_exprs; no cycle; one import line.
- **Claim** (X-identical-kai-19, X1-duplicate, 51-55): proto_map_field_exprs duplicates prc_map_field_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:96
  - Defence: Identical to prc_map_field_exprs; no cycle.
- **Claim** (X-identical-kai-21, X1-duplicate, 62-66): proto_map_return_exprs duplicates prc_map_return_exprs
  - Evidence: Identical body; canonical is pub and reachable without a cycle.
  - Copy that stays: stage2/compiler/ast_map.kai:113
  - Defence: Identical to prc_map_return_exprs; no cycle.
- **Second judge** (remove, net 108, risk low): proto_map_* matches inf_map_* arm for arm, including ESurface through surface_map and the evaluation order. infer_glue.inf_map_expr_kind is pub(pkg) and already imported. The only external use in the family is the call at line 306; prc_map_expr_kind would also serve.
- **Second judge** (remove, net 108, risk low): proto_map_* matches prc_map_expr_kind arm for arm. The only difference is surface_map against surface_rebuild over surface_children, which gives the same result. The single external use is line 306 and f is pure there. Delete lines 30-138, import ast_map and change one call. ast_map imports only ast and ast_build, so there is no cycle. Not compiled.
- **Second judge** (remove, net 109, risk low): The proto_map_* family has one outside use, at line 306. It matches infer_glue.inf_map_expr_kind arm for arm, including surface_map and ERegionBlk, and infer_glue is already imported. Use inf_map_expr_kind as the survivor: no new import and a literal match. prc_map_expr_kind also works but rebuilds ESurface through surface_rebuild. No string or table references to proto_map_* found.

### 140-154  net 9, risk low, duplicate-logic
- **Claim** (P184-18, X1-duplicate, 140-154): resolve_protocol_calls copies every TypedProgram field by hand to replace only decls.
  - Evidence: Nine of ten fields are 'x: typed.x'; TypedProgram { ...typed, decls: ... } is equivalent.
  - Defence: Only decls changes; a record update is equivalent.
- **Second judge** (remove, net 10, risk low): Every TypedProgram field is passed through except decls, so TypedProgram { ...typed, decls: map(...) } is equivalent.

## `stage2/compiler/protos_check.kai`

### 351-510  net 120, risk low, duplicate-logic
- **Claim** (P187-6, X1-duplicate, 351-510): The BinSerialize body, fields, variants and payload walkers copy the Ord ones at lines 97-251. A single function listing (label, kind, type) for each member of a TypeBody, folded with the per-protocol `_one` check, would replace both.
  - Evidence: validate_derive_binser_{body,fields,variants,payload} differ from validate_derive_ord_* only in the extra `params` argument of the Ord side and in which `_one` they call. Labels ('field', 'variant', 'V payload #i') are identical.
  - Defence: Read both walker families: same traversal order, labels ('field', 'variant', 'V payload #i') and error accumulation. They differ only in the Ord 'params' argument and which _one is called, and all live in one module, so there is no cycle. The two _one functions must stay distinct.
- **Second judge** (remove, net 180, risk low): The BinSerialize body, fields, variants and payload walkers have the same traversal, labels, kind strings and error order as the Ord ones; only the params argument to _one differs. One pure member enumerator (label, kind, TypeExpr) folded with each _one needs no flags. The net is estimated after writing the enumerator and two folds.
- **Second judge** (remove, net 278, risk low): The Ord and BinSerialize walkers differ only in the _one check they call (Ord also passes the bound params). Wrote a DMember type, derive_members and derive_payload_members, plus one foldl per protocol: formatted copy 805 -> 527. This removes both walker sets, so it saves more than the claimed 120. Visit order and error accumulation are the same. The symid-written-readers baseline entries for validate_derive_ord_variants and validate_derive_binser_variants must move to the new helper. Not compiled.
- **Second judge** (remove, net 233, risk low): The Ord and BinSerialize body, fields, variants and payload walkers differ only in which `_one` check they call. One derive_members(tab, body) listing (label, kind, TypeExpr), folded by each, preserves labels, order and error accumulation with no flags; both `_one` functions stay. Both payload messages have fixtures (derive_generic_concrete_no_impl, derive_binserialize_sum_payload). The 233 includes the Ord side (about lines 97-251), outside the cited range, so do not count it again elsewhere. Measured on a prototype after fmt, not typechecked.

### 669-677  net 5, risk low, duplicate-logic
- **Claim** (P187-7, X1-duplicate, 669-677): The same four wrapper-unwrapping arms (DUnstable, DProtoLaws, DImplAxiom, DConstructor) are repeated in four walkers. One helper that returns the inner decl of a non-derive wrapper would serve all of them.
  - Evidence: Identical arm sets at lines 81-88, 337-344, 669-676 and 701-708. decl_unwrap in decl_bodies.kai cannot be used as is because it also strips DDerive, so the helper must stop at DDerive. Net saving is about 24 lines across the four sites; counted here for this range only.
  - Defence: The four wrapper arms are identical at the four walkers. No new helper is needed: ast_decl.decl_transparent_inner (already imported) can serve after the explicit DDerive arm. It also unwraps DDoc and DAttr, which slightly widens behaviour, so check that when applying.
- **Second judge** (remove, net 9, risk low): The same four arms appear in four walkers of protos_check. A new small helper covering exactly DUnstable, DProtoLaws, DImplAxiom and DConstructor keeps behaviour. It must not be decl_transparent_inner, which also peels DDerive, DDoc and DAttr. The net counts the helper and its doc.

## `stage2/compiler/protos_derive.kai`

### 299-314  net 8, risk low, duplicate-logic
- **Claim** (P187-15, X1-duplicate, 299-314): cmp_call_min and cmp_call_max are the same expression built twice.
  - Evidence: Lines 299-306 and 307-314 are identical; one `cmp_call` binding serves min_body and max_body.
  - Defence: The two expressions are identical. Sharing the node is consistent with a_var, b_var and zero, which are already shared between the min and max bodies.
- **Second judge** (remove, net 8, risk low): cmp_call_min and cmp_call_max are identical immutable expressions. One binding can serve both bodies, as `zero`, a_var and b_var already do.

### 455-473  net 17, risk low, duplicate-logic
- **Claim** (P187-17, X1-duplicate, 455-473): derive_ord_sum_pat_subs is the same function as derive_binser_sum_pat_subs.
  - Evidence: Same signature and body (vargs, prefix, i, line, col), binding prefix+i for each payload.
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:505
  - Defence: Body and signature match derive_binser_sum_pat_subs. protos_derive already imports protos_derive_binser, so no cycle. The survivor needs pub(pkg) plus a doc line; that cost is charged here once.
- **Claim** (X-identical-kai-25, X1-duplicate, 455-472): derive_ord_sum_pat_subs is derive_binser_sum_pat_subs
  - Evidence: protos_derive already imports protos_derive_binser; export the binser copy.
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:505
  - Defence: Identical apart from the recursive name; direct import already exists. pub(pkg) needs no doc.
- **Second judge** (remove, net 17, risk low): derive_ord_sum_pat_subs is identical to derive_binser_sum_pat_subs, including parameter order. protos_derive already imports protos_derive_binser, so the survivor only needs pub(pkg) and a #[doc].

### 609-655  net 18, risk low, duplicate-logic
- **Claim** (P187-19, X1-duplicate, 609-655): The record and sum arms of derive_show_impl repeat the same make_derived_impl call with identical params and return type; only body_expr differs. Param literals are also spelled field by field.
  - Evidence: Lines 613-631 and 635-652 are identical. A small derive_param helper also exists twice already as jd_param (json_derive.kai:97) and ld_param (layout_derive.kai:67).
  - Defence: The two make_derived_impl calls are identical apart from body_expr. A small private helper preserves the '_ -> derived_none()' case.
- **Second judge** (remove, net 18, risk low): The record and sum arms of derive_show_impl differ only in body_expr. Select the body first and call make_derived_impl once, keeping the `_` path returning derived_none. No flags are needed.

### 736-746  net 11, risk low, duplicate-logic
- **Claim** (P187-20, X1-duplicate, 736-746): derive_sum_pat_subs is derive_binser_sum_pat_subs with the prefix fixed to "a".
  - Evidence: Identical recursion building PBind(prefix + i).
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:505
  - Defence: Same recursion with the prefix fixed to 'a'; one external use (line 728). Survivor visibility cost is already charged to P187-17. The comment at line 455 that names it goes with P187-17.
- **Second judge** (remove, net 11, risk low): derive_sum_pat_subs equals derive_binser_sum_pat_subs with prefix "a". It has one external call site, and the survivor is importable once made pub(pkg), as in K1543.

### 787-848  net 22, risk low, duplicate-logic
- **Claim** (P187-21, X1-duplicate, 787-848): The record and sum arms of derive_eq_impl repeat the same make_derived_impl call and two Param literals.
  - Evidence: Lines 791-816 and 819-844 differ only in body_expr.
  - Defence: The two arms differ only in body_expr. A helper costs some of the saving, so the net is about 30.
- **Second judge** (remove, net 22, risk low): The two arms of derive_eq_impl repeat identical params, return type and make_derived_impl call; only the body differs.

### 916-932  net 16, risk low, duplicate-logic
- **Claim** (P187-23, X1-duplicate, 916-932): derive_eq_sum_pat_subs is a fourth copy of the payload-binder builder, with the prefix argument moved first.
  - Evidence: Body matches derive_binser_sum_pat_subs. Used by the Eq and Hash generators.
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:505
  - Defence: Same payload-binder builder with the prefix argument first. Callers (lines 888, 904 and 1052, the last for Hash) need their arguments reordered. No import cycle.
- **Second judge** (remove, net 17, risk low): derive_eq_sum_pat_subs is the same binder builder with prefix as the first argument. Swapping the argument order at its three external call sites onto derive_binser_sum_pat_subs preserves behaviour.

### 944-990  net 18, risk low, duplicate-logic
- **Claim** (P187-24, X1-duplicate, 944-990): The record and sum arms of derive_hash_impl repeat the same make_derived_impl call.
  - Evidence: Lines 948-966 and 969-987 differ only in body_expr.
  - Defence: The two arms differ only in body_expr; params and return type are identical.
- **Second judge** (remove, net 18, risk low): The record and sum arms of derive_hash_impl repeat the same call and Param; only the body differs.

## `stage2/compiler/protos_derive_binser.kai`

### 198-223  net 11, risk low, duplicate-logic
- **Claim** (P187-27, X1-duplicate, 198-223): derive_binser_shim rebuilds the Array[Byte], Result[BinCursor[T], String] and (buf, pos) params that make_binser_impl builds at lines 141-175.
  - Evidence: Lines 198-222 match 141-149 and 160-174. Two helpers (result type, from params) would serve both.
  - Defence: The types and the buf/pos params are identical to those in make_binser_impl, in the same module. After the cost of the two helpers the net is about 11 lines, not 20.
- **Second judge** (remove, net 11, risk low): derive_binser_shim builds the same byte array, Result[BinCursor[T], String] and (buf, pos) params as make_binser_impl, in the same file. A small signature helper keeps the two in step without flags.

## `stage2/compiler/protos_derive_check.kai`

### 423-427  net 5, risk low, duplicate-logic
- **Claim** (P190-3, X1-duplicate, 423-427): last_head is stdlib last with an empty-string default.
  - Evidence: stdlib/core/list.kai:587 is last(xs) : Option[a], already used in stage2 (tail_report.kai:32 as unwrap_or(last(..), ..)). The only caller of last_head is line 443.
  - Defence: One caller (line 443). unwrap_or(last(path), "") behaves the same, including the empty list. No other reference in the tree.
- **Second judge** (remove, net 6, risk low): last_head(path) equals unwrap_or(last(path), "") using stdlib last, which the compiler already uses. It has one call site.

### 1199-1205  net 7, risk low, duplicate-logic
- **Claim** (P190-2, X1-duplicate, 1199-1205): first_some re-implements stdlib find_map.
  - Evidence: stdlib/core/list.kai:845 is find_map(xs, f). It is already used in stage2 (default_sites.kai:88, desugar_cell_access.kai:384). Other local first_some copies are at infer_root_defaults.kai:143 and cont_crossing.kai:327.
  - Defence: Same semantics as stdlib find_map (first Some, short-circuit), which stage2 already uses, so the bootstrap path handles it. The other first_some copies are private to their own modules. Callers are lines 1171 and 1181.
- **Second judge** (remove, net 8, risk low): first_some has the same order and short-circuit behaviour as stdlib find_map, which the compiler already uses. Its two external call sites are a plain rename.

## `stage2/compiler/protos_find_impl.kai`

### 82-85  net 4, risk low, duplicate-logic
- **Claim** (P190-13, X1-duplicate, 82-85): Private list_any re-implements stdlib any.
  - Evidence: stdlib/core/list.kai:47 is any(xs, p). protos_derive_check.kai:153 already uses it. list_any has one caller, line 44.
  - Defence: Private, one caller (line 44), same short-circuit behaviour as stdlib any, which the same package already uses. The list_any_* names elsewhere are unrelated functions.
- **Second judge** (remove, net 5, risk low): The private list_any is identical to stdlib any, with the same short-circuit behaviour. It has one call site in protos_find_impl.

### 237-264  net 25, risk low, duplicate-logic
- **Claim** (P190-12, X1-duplicate, 237-264): find_impl_by_recv has the same body as find_impl_for with the parameters reordered. Delete it and call find_impl_for.
  - Evidence: Lines 253-263 and 401-411 both test pir_of_proto, prc_label_is and pir_serves and return the first hit. The only external caller of find_impl_by_recv is protos.kai:861.
  - Defence: The body is identical to find_impl_for with parameters reordered. The only caller is protos.kai:861, and docs mentions are historical lane notes. The note on why the lookup is receiver-only is worth moving, shortened, to that call site.
- **Second judge** (remove, net 25, risk low): The match and predicate are identical to find_impl_for. The single caller (protos.kai:861) needs its arguments reordered. Keep a short form of the soundness note.

### 281-305  net 15, risk low, duplicate-logic
- **Claim** (P190-14, X1-duplicate, 281-305): pcof_matching and pcof_rest are two hand-written filters with opposite predicates. Use filter over mo_eq and drop pcof_rest.
  - Evidence: The bodies differ only in which branch keeps po. pcof_rest is used only at line 278. pcof_matching is also used at protos_calls.kai:569, so it stays with a one-line body.
  - Defence: The two filters are exact complements over mo_eq, so filter preserves order and result. pcof_matching must stay for protos_calls.kai:569. pcof_rest has no other user. The lambda still needs a POR destructure, so the net saving is a little under the claim.
- **Second judge** (remove, net 15, risk low): Both are stable, pure filters with opposite predicates, so two core filter calls preserve order. No POR home accessor exists, so a small helper is counted. pcof_matching stays because protos_calls.kai:569 uses it.

## `stage2/compiler/protos_impls.kai`

### 393-399  net 4, risk low, duplicate-logic
- **Claim** (P190-23, X1-duplicate, 393-399): vdv_provided is a hand-written any over providers.
  - Evidence: It is equivalent to any(providers, p => refs_same(tab, p, head)). Callers are protos_check.kai:270 and 526.
  - Defence: Exactly any(providers, p => refs_same(tab, p, head)). pub(pkg) only, with two callers in protos_check.kai (270 and 526). The doc line goes with the function.
- **Second judge** (remove, net 4, risk low): The body is exactly a short-circuiting any(providers, p => refs_same(tab, p, head)). The named pub function and its doc stay; only the body changes.

### 755-760  net 2, risk low, duplicate-logic
- **Claim** (P190-24, X1-duplicate, 755-760): lower_impls_loop spells out five arms that each peel one wrapper, plus a fallthrough. One decl_transparent_inner arm covers them.
  - Evidence: decl_transparent_inner (ast_decl.kai:421) handles DDerive, DUnstable, DProtoLaws, DImplAxiom and DConstructor.
  - Defence: Equivalent to one decl_transparent_inner arm, since DDoc/DAttr are stripped before lowering. Six lines become four, so the net saving is 2, not 3.
- **Second judge** (remove, net 2, risk low): decl_transparent_inner covers the five wrappers plus DDoc and DAttr. Both of the extra two are stripped right after parse (ast_decl.kai comments on DDoc/DAttr; doc_strip_collect/all), so behaviour is unchanged.

### 828-840  net 12, risk low, duplicate-logic
- **Claim** (P190-25, X1-duplicate, 828-840): A ProtocolReg is rebuilt by copying all eleven fields to change impls. A record update does the same.
  - Evidence: protos_registry.kai:269 and 273 already use ProtocolReg { ...reg, ids: ... }.
  - Defence: All fields except impls are copied unchanged. Record update is already used on ProtocolReg in protos_registry.kai:269 and 273, so the bootstrap compiler supports it.
- **Second judge** (remove, net 12, risk low): Ten fields are copied unchanged. A record spread changing impls is equivalent and already used at protos_registry.kai:269.

## `stage2/compiler/protos_registry.kai`

### 157-169  net 8, risk low, duplicate-logic
- **Claim** (P193-1, X1-duplicate, 157-169): collect_proto_decls rebuilds ProtocolReg field by field to change two fields; `ProtocolReg { ...reg, tparams: ..., origins: ... }` does it.
  - Evidence: Lines 158-168 copy 9 unchanged fields. The same file already uses the spread form at lines 269 and 273.
  - Defence: Read the code: only tparams and origins change. The same file already uses `ProtocolReg { ...reg, ... }` (reg_with_ids, reg_with_walked), so spread needs no new language support. No reason found for the field-by-field form.
- **Second judge** (remove, net 8, risk low): Only tparams and origins change; a record spread is equivalent.

### 206-218  net 8, risk low, duplicate-logic
- **Claim** (P193-2, X1-duplicate, 206-218): register_proto_ops rebuilds ProtocolReg field by field to change only ops and op_names.
  - Evidence: Lines 208-217 copy unchanged fields; record spread is used at lines 269 and 273.
  - Defence: Only ops and op_names change; the rest are straight copies, and record spread is already used in this file.
- **Second judge** (remove, net 12, risk low): Only ops and op_names change; the spread fits on one line.

### 250-262  net 11, risk low, duplicate-logic
- **Claim** (P193-3, X1-duplicate, 250-262): reg_with_impl_index copies every field to set impl_index; one spread line suffices.
  - Evidence: Only impl_index differs from reg; compare reg_with_ids at line 269.
  - Defence: Only impl_index differs. Its single caller is protos.kai:630. The function stays and only the body collapses.
- **Second judge** (remove, net 11, risk low): Only impl_index changes; a record spread is equivalent.

### 286-298  net 6, risk low, duplicate-logic
- **Claim** (P193-4, X1-duplicate, 286-298): reg_with_scope copies seven unchanged fields instead of spreading reg.
  - Evidence: ops, impls, op_names, tparams, origins, impl_index and ids are copied unchanged; only dkeys, cores, imports and root change.
  - Defence: dkeys, cores, imports and root change and the rest are copied. Its single caller is protos.kai:576, and spread gives the same value.
- **Second judge** (remove, net 6, risk low): Four fields change and seven are copied; a multi-line spread is equivalent.

### 344-347  net 4, risk low, duplicate-logic
- **Claim** (X-identical-kai-56, X1-duplicate, 344-347): protos_registry.ref_text is ref_decl_name
  - Evidence: protos_registry already imports type_text; ref_text has many external callers that need renaming.
  - Copy that stays: stage2/compiler/type_text.kai:51
  - Defence: Identical and type_text imported directly. About 20 call sites in 12 files must be renamed and some gain an import, so the net saving is small.
- **Second judge** (remove, net 6, risk low): Identical to type_text.ref_decl_name, which protos_registry already imports. Callers such as protos_check and protos_derive_binser need a type_text import. The other ref_text functions in infer_env and resolve_names are separate.

### 548-553  net 4, risk low, duplicate-logic
- **Claim** (X-identical-kai-40, X1-duplicate, 548-553): row_labels_of duplicates refine_types.row_labels
  - Evidence: Identical body; refine_types reachable without a cycle.
  - Copy that stays: stage2/compiler/refine_types.kai:42
  - Defence: Identical projection; no cycle.
- **Second judge** (remove, net 4, risk low): Identical three-arm match. refine_types is already in protos_registry's transitive imports, so there is no cycle or new dependency. The count includes pub(pkg), the doc and the import.

## `stage2/compiler/pub_access_decl.kai`

### 17-19  net 3, risk low, duplicate-logic
- **Claim** (P193-13, X1-duplicate, 17-19): compiler.ast_build, ast_decl and ast_ids are imported twice.
  - Evidence: Lines 17-19 repeat lines 14-16 verbatim.
  - Copy that stays: stage2/compiler/pub_access_decl.kai:14
  - Defence: Verbatim repeat of the imports on lines 14-16. No tool depends on the duplication.
- **Claim** (X-dups-compiler-1-38, G1-dead, 17-19): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/pub_access_decl.kai:14
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 17-19 repeat the imports at lines 14-16 exactly.

## `stage2/compiler/qual_head.kai`

### 336-339  net 4, risk low, duplicate-logic
- **Claim** (P196-14, X1-duplicate, 336-339): qh_sub_decls is identical to qh_decls.
  - Evidence: Both are `[] -> []; [d, ...rest] -> [qh_decl(d, mt), ...self(rest, mt)]`, in the same file.
  - Copy that stays: stage2/compiler/qual_head.kai:37
  - Defence: Body is identical to qh_decls in the same file. Grep across stage2 shows qh_sub_decls has one external caller at line 233, which can call qh_decls.
- **Second judge** (remove, net 5, risk low): qh_sub_decls has the same body as qh_decls in the same file and has one external call site.

### 342-362  net 10, risk low, duplicate-logic
- **Claim** (P196-15, X1-duplicate, 342-362): The two arms of qh_expr build the same Expr and differ only in the input kind.
  - Evidence: Lines 345-352 and 354-361 are the same seven-field rebuild around prc_map_expr_kind(k, qh_expr). Bind k per arm and rebuild once with `Expr { ...e, kind: ... }`.
  - Defence: The two arms differ only in the kind passed to the map. Expr has six other fields, and `Expr { ...e, kind: }` is already used in refine_pred.kai, so bootstrap accepts it.
- **Claim** (X-dups-compiler-1-81, X1-duplicate, 345-352): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: kind is mapped from head.kind but every other field comes from e, so spreading e is still equivalent.
- **Claim** (X-dups-compiler-1-82, X1-duplicate, 354-361): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.
- **Second judge** (remove, net 11, risk low): The arms differ only in the input kind. Expr has exactly the six copied fields, so a small kind match followed by one spread is equivalent.

## `stage2/compiler/refine_coerce.kai`

### 215-218  net 4, risk low, duplicate-logic
- **Claim** (P196-21, X1-duplicate, 215-218): rc_any_mentions is a hand-written any(ts, rc_mentions).
  - Evidence: stdlib/core/list.kai:47 provides any, and this file already calls it (line 478). rc_carries at 48-51 is the same pattern.
  - Copy that stays: stdlib/core/list.kai:47
  - Defence: Private, with two callers at lines 210-211. It is the same short-circuit walk as stdlib any, which this file already uses.
- **Second judge** (remove, net 5, risk low): Exactly any(ts, rc_mentions) with the same short-circuit. any is already used in this file.

### 593-596  net 4, risk low, duplicate-logic
- **Claim** (P196-20, X1-duplicate, 593-596): rv_none re-implements stdlib is_none.
  - Evidence: stdlib/core/option.kai:18 `pub fn is_none(o: Option[a]) : Bool`. rv_none is used only by rv_same.
  - Copy that stays: stdlib/core/option.kai:18
  - Defence: Private and used only by rv_same. It is the same as core is_none, which other compiler modules already call.
- **Second judge** (remove, net 5, risk low): Identical to core is_none, which is already used elsewhere in the compiler; two call sites.

## `stage2/compiler/refine_entail.kai`

### 357-377  net 12, risk low, duplicate-logic
- **Claim** (P196-29, X1-duplicate, 357-377): parse_escape_atom repeats the whole escape table of parse_class_escape.
  - Evidence: Lines 343-352 and 365-374 map the same characters to the same masks. parse_escape_atom can map BClass(m,i) and BFirst(m,i,_) from parse_class_escape to PCA(m,i). A fix to the f/v bug would otherwise be needed twice.
  - Copy that stays: stage2/compiler/refine_entail.kai:337
  - Defence: I compared the two tables arm by arm and they match, as does the i >= end guard. Both functions are private in one module, so parse_escape_atom can map the BClass/BFirst result to PCA.
- **Second judge** (remove, net 12, risk low): The bounds check and escape table match arm for arm. Projecting BFirst and BClass from parse_class_escape to PCA gives the same results.

## `stage2/compiler/refine_types.kai`

### 69-77  net 9, risk low, duplicate-logic
- **Claim** (P199-2, X1-duplicate, 69-77): types_take and types_drop re-implement the core list take and drop.
  - Evidence: stdlib/core/list.kai:23-45 take and drop have the same behaviour for n<=0 and short lists. The compiler already calls them (import_cycles.kai:92, infer_synth.kai:918-936).
  - Copy that stays: stdlib/core/list.kai:23
  - Defence: stdlib/core/list.kai take/drop return the same results for n<=0 and short lists. The compiler already calls them unqualified (import_cycles.kai, infer_synth.kai), so they are reachable. The only users are lines 65, 96 and 456 of this file.
- **Second judge** (remove, net 10, risk low): The n <= 0 and empty-list cases match core take and drop, and no compiler function shadows those names.

## `stage2/compiler/refinements.kai`

### 419-432  net 14, risk low, duplicate-logic
- **Claim** (P199-15, X1-duplicate, 419-432): assert_span_prefix_loop hand-rolls starts_with.
  - Evidence: Its callers (lines 384 and 411) can use starts_with(span, prefix) from stdlib/core/string.kai:58. The compiler already uses it, e.g. call_site_check.kai:124.
  - Copy that stays: stdlib/core/string.kai:58
  - Defence: starts_with gives the same result here: the prefixes are ASCII and a short string returns false. The compiler already uses it (call_site_check.kai:124, builtins.kai:269). The only callers of the loop are in this file.
- **Second judge** (remove, net 15, risk low): Both prefixes are ASCII literals and the start index is always 0, so starts_with is equivalent. Only two call sites reach the loop.

### 464-473  net 9, risk low, duplicate-logic
- **Claim** (X-identical-kai-27, X1-duplicate, 464-473): expr_pred_is_scalar_lit is is_scalar_lit
  - Evidence: refinements already imports resolve_names.
  - Copy that stays: stage2/compiler/resolve_names.kai:838
  - Defence: Identical to is_scalar_lit; direct import exists.
- **Claim** (X-dups-compiler-2-25, X1-duplicate, 464-473): expr_pred_is_scalar_lit is identical to resolve_names.is_scalar_lit. Make the latter pub(pkg) and use it.
  - Evidence: Both have the arms EInt, EReal, EIntLit, EDecimalLit, EFixed, EBool, EChar returning true and `_ -> false`. refinements.kai:9 already imports compiler.resolve_names.
  - Copy that stays: stage2/compiler/resolve_names.kai:838
  - Defence: Bodies are identical and refinements.kai already imports resolve_names, so no new edge. Making the survivor pub(pkg) requires adding a #[doc] line. Grep shows no other definitions or users.
- **Second judge** (remove, net 9, risk low): Identical to resolve_names.is_scalar_lit, and refinements already imports resolve_names. The count includes the doc needed when exporting it.

## `stage2/compiler/region.kai`

### 50-57  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-83, X1-duplicate, 50-57): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; spread is equivalent. Region pass.
- **Second judge** (remove, net 7, risk low): The `Some(rm)` arm only replaces kind. `Expr { ...e, kind: ... }` (already used in refine_types) or anf_ops.with_kind copies the same fields, and anf_ops does not reach region. The spread form needs no import.

### 58-65  net 4, risk low, duplicate-logic
- **Claim** (X-dups-compiler-1-84, X1-duplicate, 58-65): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; spread is equivalent. Region pass.
- **Second judge** (remove, net 7, risk low): Same field-by-field copy in the `None` arm. kind is still computed from e.kind with rw_expr, and line, col, ty, mode and site are unchanged.

## `stage2/compiler/region_yield.kai`

### 169-182  net 11, risk low, duplicate-logic
- **Claim** (P199-22, X1-duplicate, 169-182): ry_add_callee_effects and ry_add_label_effects copy lint_idiom's add_callee_effects, add_row_effects and add_label_effects.
  - Evidence: The bodies are identical (lint_idiom.kai:554-573). Reuse needs a pub(pkg) export; the outer walkers differ and should stay.
  - Copy that stays: stage2/compiler/lint_idiom.kai:554
  - Defence: The bodies match lint_idiom's add_callee_effects and add_label_effects. lint_idiom does not reach region_yield, so importing it makes no cycle. Cost is a pub(pkg) export with its doc and one import. The outer walkers differ and stay.
- **Claim** (X-identical-kai-73, X1-duplicate, 176-181): ry_add_label_effects is add_label_effects
  - Evidence: Label-to-SymId fold; host next to Label.
  - Copy that stays: stage2/compiler/lint_idiom.kai:566
  - Defence: Identical fold; hosting beside Label creates no cycle.
- **Second judge** (remove, net 11, risk low): ry_add_callee_effects and ry_add_label_effects match lint_idiom's versions, including accumulation order. lint_idiom does not reach region_yield, so there is no cycle. The survivors need pub(pkg) and a #[doc], and region_yield needs one import.

## `stage2/compiler/resolve.kai`

### 113-118  net 1, risk low, duplicate-logic
- **Claim** (P199-24, X1-duplicate, 113-118): chk_expr rebuilds by hand the Expr that the imported at(k, x) builds. chk_expr_named (lines 467-471) does the same.
  - Evidence: resolve_names.kai:221-222 at() is the same record literal, and resolve.kai already calls it at line 365.
  - Copy that stays: stage2/compiler/resolve_names.kai:221
  - Defence: at() in resolve_names.kai builds the identical record and resolve.kai already imports and calls it.
- **Second judge** (remove, net 2, risk low): resolve_names.at(k, x) builds exactly this Expr. resolve.kai already imports it and calls it. It applies to both chk_expr and chk_expr_named.

## `stage2/compiler/resolve_env.kai`

### 459-467  net 4, risk low, duplicate-logic
- **Claim** (P199-31, X1-duplicate, 459-467): near_binds repeats rs_rungs_call's not-recording guard, and takes a fits parameter that its only caller passes as s => true.
  - Evidence: rs_rungs_call (lines 429-430) returns RsCall(RcNone, None) when not recording. near_binds can match on it directly. Its single caller is line 452.
  - Copy that stays: stage2/compiler/resolve_env.kai:429
  - Defence: rs_rungs_call already returns RsCall(RcNone, None) when not recording, so near_binds can match on it. near_binds has one caller (line 452), which passes s => true.
- **Second judge** (remove, net 5, risk low): near_binds can match on rs_rungs_call(rs, name, sv_near_rungs(), _s => true). When not recording that returns RcNone, which gives false as before. The only caller passes an accept-all predicate, so the fits parameter goes too.

## `stage2/compiler/resolve_names.kai`

### 560-574  net 8, risk low, duplicate-logic
- **Claim** (P202-20, X1-duplicate, 560-574): `last_segment_loop` hand-rolls a last-'.' search that stdlib `last_index_of` provides, and tailgraph has another last-segment helper.
  - Evidence: stdlib/core/string.kai:592 last_index_of; tailgraph.kai:258-259 tg_last_segment returns the same result through split and last.
  - Copy that stays: stdlib/core/string.kai:592
  - Defence: last_index_of returns the string_rfind offset used with string_slice, and last_segment returns the same results for no dot and for a trailing dot. string_rfind is a registered builtin. The replacement still needs a match of about 6 lines, so the net saving is about 8, not 12. last_index_of has no compiler caller yet, so bootstrap is not compile-verified.
- **Second judge** (remove, net 15, risk low): core string last_index_of returns a byte offset, and the hand loop is also byte-based (char_at is byte-at). No dot returns the whole path, and a trailing dot returns an empty string, in both. It is a prelude function, so there is no import or cycle. The compiler has not called it before, so confirm with selfhost.

## `stage2/compiler/resolve_program.kai`

### 209-222  net 4, risk low, duplicate-logic
- **Claim** (P202-8, X1-duplicate, 209-222): The two arms of `local_overflow` repeat the same build, render and push diagnostic sequence; only message and position differ.
  - Evidence: Lines 212-215 and 219-222 are identical apart from line and col. Choosing (msg, line, col) in the match and reporting once removes one copy.
  - Defence: The two arms differ only in the message and position. Choosing (msg, line, col) with a tuple let, which the compiler already uses (for example infer_clause_holes.kai:526), and reporting once behaves the same.
- **Second judge** (remove, net 4, risk low): The two arms differ only in msg, line and col. Selecting a (msg, l, c) tuple and then running mk_diag, render, push and mark_err once keeps the order and the diagnostics.

### 485-501  net 16, risk low, duplicate-logic
- **Claim** (P202-6, X1-duplicate, 485-501): `is_compiler_synth_name` hand-rolls `starts_with(n, "__")` with nested char_at matches.
  - Evidence: It returns true exactly when the first two characters are '_'. stdlib/core/string.kai:58 has starts_with, already used in compiler modules (builtins.kai:269).
  - Copy that stays: stdlib/core/string.kai:58
  - Defence: Equivalent to starts_with(n, "__") (stdlib/core/string.kai:58). starts_with is already called in compiler modules (builtins.kai:269), so scope and bootstrap are fine. The two callers are at lines 512 and 519.
- **Second judge** (remove, net 16, risk low): A test for two leading '_' bytes with length at least 2 is exactly starts_with(n, "__"), which the compiler already uses. A one-line body can keep the concept name.

### 699-702  net 4, risk low, duplicate-logic
- **Claim** (P202-7, X1-duplicate, 699-702): `rst_is_sym` is `is_some` rewritten.
  - Evidence: Some -> true, None -> false; same as stdlib/core/option.kai:10.
  - Copy that stays: stdlib/core/option.kai:10
  - Defence: Identical to is_some (option.kai:10), which is already used across the compiler. Only the selftest gates use rst_is_sym.
- **Second judge** (remove, net 5, risk low): rst_is_sym is identical to option is_some, which the compiler already uses. It has two in-file test callers.

## `stage2/compiler/resolve_state.kai`

### 160-164  net 5, risk low, duplicate-logic
- **Claim** (P202-11, X1-duplicate, 160-164): `rs_sym_or_none` is `unwrap_or(o, sym_none())`. The match in `rs_decl_owner_sym` (lines 131-134) is the same thing again.
  - Evidence: Both map Some(s) -> s and None -> sym_none(). unwrap_or is already used in the compiler (resolve_program.kai:652). The only caller of rs_sym_or_none is line 145.
  - Copy that stays: stdlib/core/option.kai:50
  - Defence: Both matches are unwrap_or(o, sym_none()), and sym_none() is a pure constructor so eager evaluation is harmless. unwrap_or is widely used in the compiler. The callers are inside this file.
- **Second judge** (remove, net 8, risk low): Both matches are unwrap_or(o, sym_none()). sym_none() is a trivial pure value, so eager evaluation changes nothing. There is one call to rs_sym_or_none, plus the match in rs_decl_owner_sym.

### 301-328  net 23, risk low, duplicate-logic
- **Claim** (P202-10, X1-duplicate, 301-328): `rs_has_rung` and `rs_same_rung` hand-write membership and nullary-variant equality over SvRung.
  - Evidence: `any(rungs, r => r == SvCores)` does the same. SvRung has only nullary variants (scope_view.kai:198), and == on such a sum without derive works in a scratch program on installed kai 0.210.2. The only use is rs_builtin_call at line 295.
  - Defence: SvRung has only nullary variants. The compiler already compares a derive-less nullary sum with == (build_target.kai:53, Target), so the bootstrap path handles it. rs_has_rung has one use, at line 295, and `any` is in scope. Not compile-verified on this exact expression.
- **Second judge** (remove, net 23, risk low): The only use is rs_has_rung(rungs, SvCores). any(rungs, r => match r { SvCores -> true; _ -> false }) behaves the same with the same short-circuit. SvRung is a nullary sum, not an AST, and rs_same_rung has no other caller.

### 392-396  net 5, risk low, duplicate-logic
- **Claim** (P202-13, X1-duplicate, 392-396): `ru_raw` is `map(ids, sym_raw)` written by hand.
  - Evidence: Single caller at line 369.
  - Defence: It is map(ss, sym_raw), private, with a single caller in ru_of. No ordering or effect difference.
- **Second judge** (remove, net 5, risk low): ru_raw is map(ids, sym_raw) with the same order and a single call site.

### 562-566  net 5, risk low, duplicate-logic
- **Claim** (P202-12, X1-duplicate, 562-566): `ch_scope_names` is `map(bs, ch_name)` written by hand, although `ch_name` exists at line 461.
  - Evidence: ch_name returns the String of a ChBind, and ch_scope_names collects exactly that field in order.
  - Copy that stays: stage2/compiler/resolve_state.kai:461
  - Defence: It collects the same field that ch_name (line 461) returns, in the same order, so map(bs, ch_name) is equivalent. It is private to the module.
- **Second judge** (remove, net 5, risk low): ch_scope_names is map(bs, ch_name), and ch_name exists in the same file. Both call sites are local.

## `stage2/compiler/resume_scan.kai`

### 18-23  net 6, risk low, duplicate-logic
- **Claim** (P202-23, X1-duplicate, 18-23): `rs_children` is identical to `xp_children` in expr_positions, which this file already imports.
  - Evidence: expr_positions.kai:120-125 is `map(xp_positions(e), px => match px { XP(_, c) -> c })`. grep shows rs_children is used only inside resume_scan (lines 29, 119, 124, 204).
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: Body identical to xp_children (expr_positions.kai:120), which is already imported. grep shows rs_children is used only inside resume_scan.kai.
- **Second judge** (remove, net 7, risk low): rs_children is identical to xp_children in expr_positions, which is already imported. A search shows its only callers are inside resume_scan.kai.

### 98-193  net 24, risk low, duplicate-logic
- **Claim** (P202-24, X1-duplicate, 98-193): Four hand-written 'first Some over a list' loops: rs_find_k_in (98-104), rs_find_ref_in (127-133), rs_unsplittable_in (151-157) and rs_deep_k_in (187-193). Each is stdlib `find_map`.
  - Evidence: Each body is [] -> None; on the head's Some return it, else recurse. find_map is in stdlib/core/list.kai:845 and already used by desugar_cell_access.kai:384. rs_find_k_in has one external caller (resume_split.kai:66).
  - Copy that stays: stdlib/core/list.kai:845
  - Defence: All four loops are exactly find_map (list.kai:845), with the same short-circuit order, and find_map is already used by the compiler. rs_find_k_in is also called from resume_split.kai:66 and by rs_has_k_in, so keep it as a one-line wrapper or update those callers.
- **Claim** (P202-25, X1-duplicate, 106-118): `rs_has_k` and the lambda arm of `rs_closes_over` spell out `is_some` as a two-arm match. `rs_has_k_in` (lines 221-224) does the same.
  - Evidence: Each is Some(_) -> true, None -> false.
  - Copy that stays: stdlib/core/option.kai:10
  - Defence: Both matches are is_some. rs_has_k itself stays, since many callers use it; only its body and the lambda arm of rs_closes_over shrink. rs_has_k_in lies outside the range.
- **Second judge** (remove, net 24, risk low): The four loops are find_map with the same left-to-right short-circuit, and find_map is already used in the compiler. The is_some matches are exact. rs_find_k_in has a caller in resume_split, which can keep the one-line wrapper.

## `stage2/compiler/rows.kai`

### 44-51  net 8, risk low, duplicate-logic
- **Claim** (P205-14, X1-duplicate, 44-51): row_labels_concat re-implements list_append for [RowLabel] and has no caller outside this file.
  - Evidence: Body is `[] -> b; [h, ...rest] -> [h, ...row_labels_concat(rest, b)]`. Word search of the tree finds uses only at lines 40, 41 and 49.
  - Copy that stays: stdlib/core/list.kai:1092
  - Defence: Identical to list_append. The only callers are lines 40-41 and itself; no baseline or other file names it. It is a compiler-internal pub, not stdlib API. The doc line 45 and the fn go together.
- **Second judge** (remove, net 9, risk low): row_labels_concat is list_append on [RowLabel] with the same order. Its only callers are the two in fuse_row_arg. It is a compiler-internal pub, not stdlib API.

## `stage2/compiler/scope_view.kai`

### 343-351  net 4, risk low, duplicate-logic
- **Claim** (P205-21, X1-duplicate, 343-351): sv_climb is the rung walk of sv_climb_fit with an accept-all predicate; only the exhausted case differs.
  - Evidence: Both call sv_on_rung per rung and answer SvSym or SvAmbig in the same order (list_reverse). sv_nearest already calls sv_climb_fit with `_s => true`. sv_climb can do the same and map SvNone to sv_unreached(cands).
  - Copy that stays: stage2/compiler/scope_view.kai:306
  - Defence: Equivalent: with an accept-all predicate sv_climb_fit walks the same rungs, and SvNone occurs only on exhaustion, so it can map to sv_unreached(cands). It is the main bare-name lookup path (3 callers) and would add a filter and reverse per rung. No reason for the separate copy was found.
- **Second judge** (remove, net 4, risk low): sv_climb equals sv_nearest, mapping SvNone to sv_unreached(cands). Ambiguity order matches, and SvNone only arises when the rungs are exhausted. It adds a small filter allocation per rung on a resolution path.

### 660-663  net 4, risk low, duplicate-logic
- **Claim** (P205-24, X1-duplicate, 660-663): fv_pick_loop is a hand-written reverse-onto-accumulator.
  - Evidence: Equivalent to list_append(list_reverse(picks), acc). Single external use, at line 655.
  - Defence: Equals list_append(list_reverse(picks), acc), with one external use at line 654. No ordering or baseline dependency found.
- **Second judge** (remove, net 5, risk low): fv_pick_loop(picks, acc) equals list_append(list_reverse(picks), acc), and it has one call site.

### 665-668  net 4, risk low, duplicate-logic
- **Claim** (P205-25, X1-duplicate, 665-668): fv_ids is map(names, st_module_id) written by hand, with an accumulator every outside caller passes as [].
  - Evidence: Callers at lines 464 and 598 pass [].
  - Defence: map(names, st_module_id); both outside callers pass [].
- **Second judge** (remove, net 5, risk low): fv_ids(names, []) equals map(names, st_module_id). Both outside callers pass [] for the accumulator.

### 696-760  net 30, risk low, duplicate-logic
- **Claim** (P205-26, X1-duplicate, 696-760): Many sw_expr arms only recurse into children with the same scope, which the final `_` arm already does through prc_map_expr_kind.
  - Evidence: ast_map.kai:60-90 rebuilds ECall, EIndex, EBinop, EUnop, EIf, EList, ERange, EPipe, EDispatchPipe, EBang and EIntrinsic identically to these arms. EName, ESym, EField, EMatch, ELambda, ERecordLit, EVariantsOf, EBlock and EHandle must stay.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: The listed arms rebuild exactly what prc_map_expr_kind does with the same closure, and the callbacks are pure. They total 30 lines; ELitUnit (line 741) is equally redundant, for 31. Nine or more ExprKind arms remain, so the walker-catchall pin for sw_expr still matches.
- **Claim** (X-dups-compiler-2-12, X1-duplicate, 696-760): sw_expr_kind arms for ECall, EIndex, EBinop, EUnop, EIf, EList, ERange, EPipe, EDispatchPipe, EBang, ELitUnit and EIntrinsic do exactly what the existing `_ -> prc_map_expr_kind` tail at line 761 does.
  - Evidence: Each arm calls sw_expr or sw_exprs with unchanged sh, lf, tyf and hdf and rebuilds the same node. sw_elems (823-838) does the same per element. Keep EName, ESym, EField, EMatch, ELambda, ERecordLit, EVariantsOf, EBlock and EHandle.
  - Copy that stays: stage2/compiler/scope_view.kai:761
  - Defence: The listed arms rebuild the same node with unchanged sh, lf, tyf and hdf, which the existing prc_map_expr_kind tail does through the same sw_re. sw_elems is used only by EList. sw_expr is already pinned in the walker-catchall baseline and still matches nine constructors.
- **Second judge** (remove, net 47, risk low): The ECall, EIndex, EBinop, EUnop, EIf, EList, ERange, EPipe, EDispatchPipe, EBang, ELitUnit and EIntrinsic arms recurse with the same scope, exactly as prc_map_expr_kind does in the existing `_` tail. The match is already non-exhaustive. Dropping the EList arm also leaves sw_elems (lines 823-839) dead, and it is included in the count. sw_exprs is counted under K2019.

### 811-821  net 7, risk low, duplicate-logic
- **Claim** (P205-30, X1-duplicate, 811-821): sw_fis re-implements mapping prc_map_field_exprs over record fields.
  - Evidence: FI(f, x) -> FI(f, sw_expr(x, ...)) matches ast_map.kai:96-100. Single use, in the ERecordLit arm.
  - Copy that stays: stage2/compiler/ast_map.kai:96
  - Defence: Same as mapping prc_map_field_exprs over the fields; single use in the ERecordLit arm. The inline replacement wraps to a few more lines, so the net is about 7, not 10.
- **Second judge** (remove, net 9, risk low): sw_fis has one caller (scope_view.kai:722) and equals map(fis, fi => prc_map_field_exprs(fi, ..)). ast_map is already imported, order is the same and the closures are pure.

### 823-839  net 15, risk low, duplicate-logic
- **Claim** (P205-28, X1-duplicate, 823-839): sw_elems re-implements the list-element map that prc_map_expr_kind already applies to EList.
  - Evidence: Only use is the EList arm at line 724. ast_map.kai:71 maps each element through prc_map_elem_exprs.
  - Copy that stays: stage2/compiler/ast_map.kai:71
  - Defence: Same as prc_map_elem_exprs over the list; only used by the EList arm, which goes with P205-26. No other caller.
- **Second judge** (remove, net 15, risk low): One caller (:724). The pub prc_map_elem_exprs does the same ElPlain/ElSpread match and keeps it exhaustive, so mapping it over the elements behaves the same.

### 878-905  net 27, risk low, duplicate-logic
- **Claim** (P205-31, X1-duplicate, 878-905): sw_pat_names, sw_pats_names and sw_pfield_names re-implement modules_homes.pat_binder_names.
  - Evidence: pat_binders (modules_homes.kai:438-469) covers the same pattern kinds (PBind, PAs, PNarrow, PList with rest, PVariant, PVariantRecord, PRecord, PSurface) and pat_binder_names (472-473) returns the written names prepended to acc. Only order differs, and `sh` is a shadow set. modules_homes does not import scope_view.
  - Copy that stays: stage2/compiler/modules_homes.kai:472
  - Defence: pat_binder_names covers the same pattern kinds and yields the same order (the claim says order differs; it does not). modules_homes does not transitively import scope_view; one import line is needed. tools/baselines/symid-written-readers/scope_view.kai__sw_pat_names must be deleted in the same change.
- **Second judge** (remove, net 27, risk low): pat_binder_names covers the same pattern kinds (PList rest, PAs, PNarrow, PSurface) and yields the same order, with an exhaustive match. modules_homes and its direct imports do not import scope_view (transitive ast/index imports not all opened). The cost is two extra list allocations.

### 968-978  net 10, risk low, duplicate-logic
- **Claim** (P205-32, X1-duplicate, 968-978): The SAssert, SExprStmt, SIndexAssign and SAssign arms of sw_stmt equal prc_map_stmt_exprs.
  - Evidence: ast_map.kai:122-125 rebuilds those four variants the same way. SLet, SVar and SUse differ and stay.
  - Copy that stays: stage2/compiler/ast_map.kai:119
  - Defence: Those four arms match prc_map_stmt_exprs; replace with one `_` arm while SLet, SVar and SUse stay. The walker-catchall audit counts only ExprKind and Decl, so a catch-all over Stmt does not trip it.
- **Second judge** (remove, net 10, risk low): The SAssert, SExprStmt, SIndexAssign and SAssign arms equal prc_map_stmt_exprs with sw_expr, in the same evaluation order. A new Stmt constructor still breaks the build in that exhaustive fold. SLet, SVar and SUse arms stay.

### 1089-1102  net 13, risk low, duplicate-logic
- **Claim** (P205-33, X1-duplicate, 1089-1102): nt_on_picks is an order-preserving filter written as a recursive accumulator.
  - Evidence: Equivalent to filter(homes, h => nt_picked(picks, name, h)). Single caller, nt_contested_in.
  - Defence: Order-preserving filter with a single caller. Keep the order note from lines 1087-1088.
- **Second judge** (remove, net 13, risk low): nt_on_picks is exactly filter(homes, h => nt_picked(picks, name, h)), order preserved, with a single call in nt_contested_in.

### 1121-1125  net 5, risk low, duplicate-logic
- **Claim** (P205-34, X1-duplicate, 1121-1125): nt_drop_cores is a hand-written filter.
  - Evidence: Equivalent to filter(homes, h => not list_has(core, h)). Single caller.
  - Defence: Plain filter with a single caller; no other reference in the tree.
- **Second judge** (remove, net 6, risk low): nt_drop_cores is filter(homes, h => not list_has(core, h)), with a single caller.

## `stage2/compiler/site_ids.kai`

### 90-99  net 5, risk low, duplicate-logic
- **Claim** (P208-3, X1-duplicate, 90-99): sic_kids re-inlines xp_children (map of xp_positions over XP(_, c) -> c) before wrapping in SicAt.
  - Evidence: expr_positions.kai:120-125 defines pub(pkg) xp_children with that exact body, and site_ids already imports expr_positions.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: expr_positions.kai:120-125 xp_children is pub(pkg) with the same body, and site_ids already imports that module, so there is no cycle. It becomes map(xp_children(e), c => SicAt(c, false)).
- **Second judge** (remove, net 5, risk low): sic_kids inlines xp_children, which is pub(pkg) in the already imported expr_positions. map(xp_children(e), c => SicAt(c, false)) is equivalent.

### 111-115  net 5, risk low, duplicate-logic
- **Claim** (P208-6, X1-duplicate, 111-115): Private list_has_int re-implements integer list membership that already exists as pub(pkg)/pub helpers and as stdlib list.contains.
  - Evidence: grep finds list_has_int in kir_lin_model.kai:311 (pub(pkg)), infer_apply.kai:611 (pub), cover.kai:214, unwind_clauses.kai:492 and derive_reach.kai:149. stdlib/core/list.kai:188 has contains.
  - Copy that stays: stdlib/core/list.kai:188
  - Defence: Core list.contains is structural == with short-circuit, identical for Int, and other compiler modules already call it unqualified. The only other `contains` in the compiler is private to package_id. The one use is at site_ids.kai:80.
- **Claim** (X-identical-kai-94, X1-duplicate, 111-114): list_has_int re-implemented
  - Evidence: Same Int membership; host in util.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:311
  - Defence: Same Int membership.
- **Second judge** (remove, net 5, risk low): The single use can be any(seen, s => s == e.site) or contains(seen, e.site), with the same short-circuit result. No new import of kir_lin_model or infer_apply is needed.

### 147-155  net 7, risk low, duplicate-logic
- **Claim** (P208-4, X1-duplicate, 147-155): ftc_bad spells out xp_children(e) inline.
  - Evidence: Same body as expr_positions.kai:120-125. The line becomes list_append(xp_children(e), rest).
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: The inline map is the body of xp_children, already visible through the import. walker-catchall-audit and the baselines show nothing that depends on the inline form.
- **Second judge** (remove, net 7, risk low): The inline map over xp_positions is exactly xp_children(e), so next = list_append(xp_children(e), rest).

### 289-297  net 7, risk low, duplicate-logic
- **Claim** (P208-5, X1-duplicate, 289-297): wec_expr spells out xp_children(e) inline, the third copy in this file.
  - Evidence: Same body as expr_positions.kai:120-125.
  - Copy that stays: stage2/compiler/expr_positions.kai:120
  - Defence: Same body as xp_children, which the module already imports.
- **Second judge** (remove, net 7, risk low): Same inline copy of xp_children in wec_expr; the replacement is identical.

## `stage2/compiler/spawn_capture.kai`

### 55-58  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-115, X1-duplicate, 55-58): param_ids defined twice
  - Evidence: spawn_capture already imports mutation_carriers.
  - Copy that stays: stage2/compiler/mutation_carriers.kai:332
  - Defence: Identical; direct import. resolve_names already exports a different param_ids, so the exported survivor needs a new name.
- **Second judge** (remove, net 3, risk low): Identical to mutation_carriers.param_ids, which spawn_capture already imports. It needs pub(pkg) plus #[doc]. resolve_names has a one-argument pub(pkg) param_ids, but no current importer of both uses the bare name; rename if the build reports ambiguity.

### 263-267  net 5, risk low, duplicate-logic
- **Claim** (P208-10, X1-duplicate, 263-267): display_args is a hand-written map of carrier_display_arg with a single caller.
  - Evidence: The body is [] -> [] and [t, ...rest] -> [f(t), ...recurse]. The only caller is carrier_head at line 258, which can use map(targs, t => carrier_display_arg(tab, t)).
  - Defence: Hand-written map with one caller (line 258) and no other reference in the tree. map(targs, t => carrier_display_arg(tab, t)) behaves the same.
- **Second judge** (remove, net 5, risk low): display_args is map(targs, t => carrier_display_arg(tab, t)) with one caller.

## `stage2/compiler/spawn_row.kai`

### 213-219  net 6, risk low, duplicate-logic
- **Claim** (P208-15, X1-duplicate, 213-219): spawn_thunk_arg is a hand-written list last.
  - Evidence: The body returns None for [], Some(a) for [a] and recurses otherwise, the same as stdlib list.last (stdlib/core/list.kai:587), which the compiler already uses (default_wrappers.kai:292). Callers: spawn_row.kai 206 and 227, fiber_cross.kai:72. The name documents 'the thunk is the last argument', so keeping a one-line alias is also reasonable.
  - Copy that stays: stdlib/core/list.kai:587
  - Defence: Same behaviour as core list.last (list.kai:587), already used in the compiler. Keep the name and comment as a one-line `= last(args_)`, since fiber_cross.kai:72 also calls it.
- **Second judge** (remove, net 6, risk low): The body is list last: same None/Some results and tail recursion. Keep the pub(pkg) name spawn_thunk_arg, which names the concept, and reduce its body to last(args_).

### 341-360  net 15, risk low, duplicate-logic
- **Claim** (P208-14, X1-duplicate, 341-360): clauses_all_extern and rest_all_extern are two copies of the same per-clause step, and clause_is_extern_clause (435-438) already provides the predicate for a plain `all`.
  - Evidence: Lines 344-347 and 354-357 have identical HC arms. The result is equivalent to: a non-empty list and all(cs, clause_is_extern_clause).
  - Copy that stays: stage2/compiler/spawn_row.kai:435
  - Defence: Both functions have identical HC arms and differ only on the empty list (false at the top, true in the tail). `not list_is_empty(cs) and all(cs, c => clause_is_extern_clause(c))` preserves that. The only external reference is line 336. The non-empty guard must be kept.
- **Second judge** (remove, net 15, risk low): not list_is_empty(cs) and all(cs, clause_is_extern_clause) gives the same result, including false for empty and short-circuiting. rest_all_extern has no other caller.

## `stage2/compiler/surface_lower.kai`

### 415-416  net 2, risk low, duplicate-logic
- **Claim** (P208-17, X1-duplicate, 415-416): sfl_spread is identical to sfl_opt.
  - Evidence: Line 299 `o | (x => sfl_expr(x))` and line 415 `o | (b => sfl_expr(b))` have the same signature and body.
  - Copy that stays: stage2/compiler/surface_lower.kai:299
  - Defence: Same signature, effect row and body as sfl_opt at line 299; only the lambda parameter name differs. Used only at lines 243 and 245.
- **Second judge** (remove, net 2, risk low): sfl_spread has the same signature and body as sfl_opt in the same file; only two call sites to rename.

## `stage2/compiler/symid_dump.kai`

### 70-74  net 5, risk low, duplicate-logic
- **Claim** (P208-21, X1-duplicate, 70-74): sd_has re-implements util.list_has.
  - Evidence: util.kai:112-117 is the same [String] membership test, and symid_dump already imports compiler.util.
  - Copy that stays: stage2/compiler/util.kai:112
  - Defence: Same [String] membership behaviour as util.list_has, and symid_dump already imports compiler.util. The only use is line 67.
- **Second judge** (remove, net 5, risk low): sd_has is identical to util.list_has, and util is already imported.

### 110-114  net 5, risk low, duplicate-logic
- **Claim** (P208-22, X1-duplicate, 110-114): sd_head is identical to rt_ref_name.
  - Evidence: Both match DrSym(s) -> rt_name(tab, s) and DrWritten(_, n) -> written_text(n). rt_ref_name is pub(pkg) at spec_names.kai:42-45, and spec_names is already imported.
  - Copy that stays: stage2/compiler/spec_names.kai:42
  - Defence: Identical to spec_names.rt_ref_name, which is pub(pkg) and already imported. Removal must also delete tools/baselines/symid-written-readers/symid_dump.kai__sd_head, because that ratchet fails on an entry with no finding.
- **Second judge** (remove, net 5, risk low): sd_head has the same body as the pub(pkg) rt_ref_name in the already imported spec_names.

## `stage2/compiler/symtab_test.kai`

### 111-115  net 5, risk low, duplicate-logic
- **Claim** (P211-7, X1-duplicate, 111-115): `stt_is_none` re-implements the stdlib `is_none`.
  - Evidence: stdlib/core/option.kai:18 defines `pub fn is_none`. The only use is at line 107.
  - Copy that stays: stdlib/core/option.kai:18
  - Defence: is_none is in stdlib core and is already used by compiler modules (infer_decl_check, infer_env_exhaust). The symid-allow ledger keys on function, operator and literal, so editing line 107 does not disturb it.
- **Second judge** (remove, net 5, risk low): stt_is_none is the stdlib is_none, already used bare elsewhere in the compiler. The test assertion is unchanged.

## `stage2/compiler/tailgraph.kai`

### 485-488  net 4, risk low, duplicate-logic
- **Claim** (P214-10, X1-duplicate, 485-488): tf_int_has re-implements the stdlib list `contains` for Int.
  - Evidence: contains is `if h == x { true } else { contains(t, x) }`, the same result as `h == x or tf_int_has(rest, x)`. The single use is in tf_free_slot.
  - Copy that stays: stdlib/core/list.kai:188
  - Defence: core list.contains has the same short-circuit semantics, and the compiler already uses it on an Int list (kir_lower_reuse.kai:224). The private string 'contains' in package_id does not leak into other modules. Single caller at line 478.
- **Claim** (X-identical-kai-91, X1-duplicate, 485-488): tf_int_has is list_has_int
  - Evidence: Same Int membership; host in util.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:311
  - Defence: Same Int membership; host in util.
- **Second judge** (remove, net 5, risk low): tf_int_has is Int membership; contains(used, i) at the single use behaves the same without importing kir_lin_model.

## `stage2/compiler/trmc_exit_drops.kai`

### 56-59  net 4, risk low, duplicate-logic
- **Claim** (P216-2, X1-duplicate, 56-59): txd_named is is_some for Option[LocalId].
  - Evidence: The body is Some(_) -> true, None -> false. The only call is at line 54.
  - Copy that stays: stdlib/core/option.kai:10
  - Defence: Identical to core is_some, which the compiler already uses widely (69 call sites). One caller at line 54.
- **Second judge** (remove, net 5, risk low): txd_named is exactly is_some on an Option, with one use in txd_only_drops.

### 70-175  net 21, risk low, duplicate-logic
- **Claim** (X-dups-compiler-2-34, X1-duplicate, 70-175): Three field-by-field Expr rebuilds. Use the record spread.
  - Evidence: Sites 70-77, 149-156, 168-175.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: All three literals copy all five fields from e, se or f; record spread is equivalent. TRMC drop insertion.
- **Claim** (X-dups-compiler-1-85, X1-duplicate, 70-77): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Only kind changes; mechanical edit in the TRMC drop pass.
- **Claim** (P216-3, W1-passthrough, 106-107): txd_walk_opt is a one-line map over txd_walk.
  - Evidence: The body is `map(opt_e, e => txd_walk(ns, e, drops, steps))`, called once from the EIf arm of txd_kind (line 81).
  - Defence: Private one-line Option map with a single caller at line 81. Inlining may make that line wrap.
- **Second judge** (remove, net 21, risk low): The three field-by-field rebuilds (lines 70-77, 145-152, 164-171) copy line, col, ty, mode and site unchanged, so `Expr { ...x, kind: k }` is equivalent and already used in stage2 (cover.kai, cell_promote.kai). Keep txd_walk_opt: inlining it into the EIf arm would reflow that line and save nothing.

### 228-231  net 4, risk low, duplicate-logic
- **Claim** (P216-4, X1-duplicate, 228-231): txd_nth re-implements list nth.
  - Evidence: The bodies are identical apart from names: `if i == 0 { Some(a) } else { recurse(rest, i - 1) }`.
  - Copy that stays: stdlib/core/list.kai:15
  - Defence: Same body as core list.nth, including None for negative or out-of-range indices. The compiler already calls nth (tail_report, reuse_kept) and defines no nth of its own.
- **Second judge** (remove, net 5, risk low): txd_nth is line for line the same as core list nth, including None past the end. It has one caller, txd_step_args.

## `stage2/compiler/tycon_pat.kai`

### 94-97  net 4, risk low, duplicate-logic
- **Claim** (P216-7, X1-duplicate, 94-97): tp_each is a hand-written map of tp_pat over a list.
  - Evidence: `[tp_pat(p, ty, hs, pays), ...tp_each(rest, ...)]` equals map(ps, p => tp_pat(p, ty, hs, pays)). The only outside call is at line 87.
  - Defence: A plain map of tp_pat with the same order. Private, with one outside call at line 87.
- **Second judge** (remove, net 5, risk low): tp_each is a plain map of tp_pat in the same order, with one caller (the PList arm). map(ps, p => tp_pat(p, ...)) fits on that line.

### 179-182  net 4, risk low, duplicate-logic
- **Claim** (P216-8, X1-duplicate, 179-182): tp_head re-implements list head.
  - Evidence: `[] -> None, [x, ..._] -> Some(x)`. Used only at lines 177 and 193.
  - Copy that stays: stdlib/core/list.kai:127
  - Defence: Identical to core list.head, which the compiler already calls (infer_env.kai:31). Two callers.
- **Second judge** (remove, net 5, risk low): tp_head behaves exactly like core list head. Its only two callers are tp_find_ctor and tp_find_rec.

### 266-284  net 18, risk low, duplicate-logic
- **Claim** (P216-9, X1-duplicate, 266-284): th_decl is a hand-rolled declaration walker that duplicates symtab.decl_map_bodies.
  - Evidence: dmb_leaf applies f to the bodies of DFn, DTest, DBench, DCheck, DConst and DImpl methods, rebuilds the same seven wrappers and returns everything else unchanged. th_decl covers exactly that set. The call becomes decl_map_bodies(d, e => th_expr(e, hs)), and tycon_pat already imports compiler.symtab.
  - Copy that stays: stage2/compiler/symtab.kai (decl_map_bodies, dmb_leaf)
  - Defence: decl_map_bodies covers the same set: DFn, DTest, DBench, DCheck, DConst, DImpl methods and all seven wrappers, with everything else unchanged. symtab is already imported. tools/baselines/walker-catchall/tycon_pat.kai__th_decl must be deleted too, or the audit fails on a stale entry. It is used by tag_tycon_modules on the codegen path.
- **Second judge** (remove, net 19, risk low): symtab.decl_map_bodies covers the same set: fn, test, bench, check, const, impl methods and every wrapper including DDoc and DAttr; all other decls are unchanged. tycon_pat already imports symtab, and th_decl is called only from tag_tycon_modules and itself.

## `stage2/compiler/type_home.kai`

### 62-71  net 10, risk low, duplicate-logic
- **Claim** (P216-10, X1-duplicate, 62-71): same_home duplicates home_dup.home_eq.
  - Evidence: The match bodies on two Option[String] are identical. type_home already imports compiler.home_dup and home_eq is pub(pkg).
  - Copy that stays: stage2/compiler/home_dup.kai:58
  - Defence: Body identical to home_dup.home_eq, which is pub(pkg) and in a module type_home already imports. One caller at line 108.
- **Second judge** (remove, net 11, risk low): same_home is identical to home_dup.home_eq, which is pub(pkg), and type_home already imports home_dup. There is one call site.

### 372-381  net 10, risk low, duplicate-logic
- **Claim** (P216-13, X1-duplicate, 372-381): tsh_same is a second copy of the Option[String] home equality (also same_home in this file and home_eq).
  - Evidence: Identical match bodies. The only call is tsh_find at line 369.
  - Copy that stays: stage2/compiler/home_dup.kai:58
  - Defence: Body identical to home_dup.home_eq, which is already imported. Only caller is tsh_find at line 369.
- **Claim** (X-identical-kai-3, X1-duplicate, 372-381): tsh_same is same_home
  - Evidence: Same file, both private, identical bodies.
  - Copy that stays: stage2/compiler/type_home.kai:62
  - Defence: Same file, private, identical. No outside references.
- **Second judge** (remove, net 11, risk low): tsh_same is identical to same_home and home_eq. It has one caller (tsh_find), which can call home_eq.

## `stage2/compiler/type_scope.kai`

### 97-101  net 4, risk low, duplicate-logic
- **Claim** (P217-2, X1-duplicate, 97-101): ts_imports_of is a copy of imports_of_owner (and of kind_resolve's mod_imports_of).
  - Evidence: modules_segments.kai:117-120 and kind_resolve.kai:512-515 have the same MImp lookup body. type_scope already imports compiler.modules_segments, so only imports_of_owner needs to become pub(pkg).
  - Copy that stays: stage2/compiler/modules_segments.kai:117
  - Defence: ts_imports_of, imports_of_owner and mod_imports_of have the same body. type_scope already imports modules_segments, which does not import it back, so there is no cycle. The survivor only needs pub(pkg), plus at most a doc line; 5 lines with the blank, net 4. Grep of the compiler found no other definition named imports_of_owner.
- **Claim** (X-identical-kai-113, X1-duplicate, 97-100): ts_imports_of is imports_of_owner
  - Evidence: type_scope already imports modules_segments.
  - Copy that stays: stage2/compiler/modules_segments.kai:116
  - Defence: Identical to imports_of_owner; direct import.
- **Second judge** (remove, net 4, risk low): ts_imports_of is identical to imports_of_owner, and type_scope already imports modules_segments. The survivor needs pub(pkg) plus the mandatory #[doc] line.

### 405-410  net 6, risk low, duplicate-logic
- **Claim** (P217-3, X1-duplicate, 405-410): ts_declares is ts_entry_of reduced to a Bool.
  - Evidence: Both walk [TSEntry] matching name and home (lines 396-403 and 405-410). The only caller, line 375, can use is_some(ts_entry_of(kept, n, h)).
  - Copy that stays: stage2/compiler/type_scope.kai:396
  - Defence: ts_declares walks the same list with the same name and home test as ts_entry_of, and its only caller is line 375. is_some is in stdlib core/option and is already used across the compiler, so the call can be is_some(ts_entry_of(kept, n, h)). The count includes the blank line.
- **Second judge** (remove, net 7, risk low): ts_declares walks the same list with the same test as ts_entry_of. Its one caller can use is_none(ts_entry_of(kept, n, h)) from core option.

## `stage2/compiler/type_scope_check.kai`

### 410-414  net 3, risk low, duplicate-logic
- **Claim** (P217-6, X1-duplicate, 410-414): tschk_lower re-implements the 'name starts lowercase' test.
  - Evidence: pub_access_decl.kai:692-695 pa_lower_start has the identical body (char_at(n,0) then ch_is_lower); infer_row_kinds.kai:743-748 is the same with an empty-string guard. One pub(pkg) copy, for example in chars or util, would serve them.
  - Copy that stays: stage2/compiler/pub_access_decl.kai:692
  - Defence: tschk_lower and pa_lower_start have identical bodies. chars exports only ch_is_lower, with no string-level helper. There is no cycle (only the two driver modules import type_scope_check), but reusing pa_lower_start costs pub(pkg) with a doc line and a new import, so the net is about 3. Moving one helper into chars would be cleaner.
- **Second judge** (remove, net 3, risk low): Identical to pa_lower_start. No cycle, since only pub_access imports pub_access_decl. Net counts the added import and #[doc] on the now pub(pkg) survivor. Small gain, and it couples two otherwise unrelated passes.

### 491-494  net 2, risk low, duplicate-logic
- **Claim** (X-identical-kai-64, X1-duplicate, 491-494): tid_in_root is mo_is_root
  - Evidence: Same body; host in util.
  - Copy that stays: stage2/compiler/resolve_use.kai:31
  - Defence: Identical to mo_is_root; host in util.
- **Second judge** (remove, net 3, risk low): Identical to resolve_use.mo_is_root. resolve_use is imported only by resolve and resolve_program, so there is no cycle. Net counts the added import and #[doc].

### 541-544  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-114, X1-duplicate, 541-544): tid_head is head_decl
  - Evidence: Ty head SymId; host beside Ty.
  - Copy that stays: stage2/compiler/mutation_carriers.kai:96
  - Defence: Identical to head_decl; no cycle.
- **Second judge** (remove, net 3, risk low): tid_head is identical to mutation_carriers.head_decl (TyCon symbol, else sym_none). No cycle. Net counts the added import and #[doc] on pub(pkg).

## `stage2/compiler/typed_cut.kai`

### 730-740  net 10, risk low, duplicate-logic
- **Claim** (P217-12, X1-duplicate, 730-740): tcx_same is a hand-written equality on Option[String], one of six copies in the compiler.
  - Evidence: Same operation: fnreg.kai:368 mo_eq (pub), home_dup.kai:58 home_eq, type_home.kai:62 same_home, type_home.kai:372 tsh_same, emit_native_core.kai:646 nmod_mo_eq. '==' already works on Option[String] (pub_access.kai:527 uses it; a small program with the installed kai 0.210.2 printed 'eq').
  - Copy that stays: stage2/compiler/fnreg.kai:368
  - Defence: Plain structural equality on Option[String]; pub_access.kai:527 already compares an optional home with ==, so stage2 builds it. Replace the calls with == rather than fnreg.mo_eq, which typed_cut does not import. The count includes the blank line.
- **Second judge** (remove, net 10, risk low): tcx_same is Option[String] equality identical to home_eq and fnreg.mo_eq. typed_cut can import home_dup, already pulled in through type_home, without a cycle. Three call sites change.

### 775-778  net 3, risk low, duplicate-logic
- **Claim** (X-identical-kai-33, X1-duplicate, 775-778): tcg_decl_sym is dm_sym_of
  - Evidence: typed_cut already imports core_cut.
  - Copy that stays: stage2/compiler/core_cut.kai:130
  - Defence: Identical; direct import of core_cut exists.
- **Second judge** (remove, net 4, risk low): tcg_decl_sym is identical to core_cut.dm_sym_of, and typed_cut already imports core_cut. The survivor needs pub(pkg) and #[doc], and the call sites are renamed.

### 1117-1169  net 14, risk low, duplicate-logic
- **Claim** (P217-13, X1-duplicate, 1117-1169): tcut_module writes the whole tcut_mod_consts(tcut_compute(...13 args)) call twice, once for the cut-off path and once for the cache-miss path.
  - Evidence: Lines 1118-1135 and 1142-1158 are argument-for-argument identical. Binding it once (a local closure or helper) removes one copy.
  - Copy that stays: stage2/compiler/typed_cut.kai:1142
  - Defence: The two 13-argument tcut_compute calls are identical. A plain let before the lookup would infer on cache hits and defeat the cut, so the fix needs a lazy form: make the hit an Option that is None when the cut is off, so there is one miss branch, and publish only when the cut is on. That restructure eats a few of the duplicated lines.
- **Second judge** (remove, net 16, risk low): Both branches call tcut_mod_consts(tcut_compute(...)) with identical arguments. A local zero-argument closure inside tcut_module (a form already used in stage2) writes it once and keeps evaluation order, without a many-parameter helper.

## `stage2/compiler/unbox_pass.kai`

### 121-240  net 55, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-11, X1-duplicate, 121-240): The plain arms of unbox_kind_aware only recurse with the same env. Keep EIntrinsic, EMatch, ELambda, EBlock and EHandle (and any field or elem arm that differs) and fall through to prc_map_expr_kind.
  - Evidence: Leaves, ESurface, ECall, EField, EIndex, EBinop, EUnop, EIf, ERange, EPipe, EDispatchPipe, ELitUnit, EBang and ERegionBlk call unbox_expr_aware(x, env, fns, cis) on each child.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: The plain arms, plus unbox_field_aware and unbox_elem_aware, only recurse with the same env, fns and cis. EIntrinsic, EMatch, ELambda, EBlock and EHandle really differ and stay (five arms, under the audit limit). Codegen pass, hence high risk.
- **Second judge** (remove, net 75, risk medium): Apart from EIntrinsic, EMatch, ELambda (empty env), EBlock and EHandle, every arm only recurses with the same env, exactly as prc_map_expr_kind does, including guards, order and ESurface. unbox_field_aware and unbox_elem_aware become unused; unbox_opt_aware stays. Needs an ast_map import (no cycle). The shared fold is itself exhaustive.

## `stage2/compiler/unique_binders.kai`

### 63-76  net 12, risk low, duplicate-logic
- **Claim** (P220-13, X1-duplicate, 63-76): ub_repeated_ids is the same algorithm as unw_dups, and ub_has_id is the same as locals_have.
  - Evidence: unwind_clauses.kai:845-853 has the same seen/acc recursion. emit_shared_fv.kai:488 is locals_have(ls, l) = any(ls, x => local_eq(x, l)). Reuse means adding an import; a shared low-level home for the two helpers avoids pulling in unwind_clauses.
  - Copy that stays: stage2/compiler/unwind_clauses.kai:845
  - Defence: ub_repeated_ids returns the same accumulator as unw_dups (seen is only tested for membership), and ub_has_id equals locals_have. unique_binders is imported only by default_sites and driver_mono, and I saw no path from the unwind or emit_shared_fv modules back to it, so no cycle. The cost is one or two imports, one of them of the heavy unwind_clauses module unless the helper moves lower.
- **Second judge** (remove, net 13, risk low): unw_dups yields the same accumulator as ub_repeated_ids; the only difference is an extra duplicate entry in `seen`, which does not change membership. ub_has_id matches unw_has, including its other caller at line 196. Importing unwind_clauses into unique_binders creates no cycle.

## `stage2/compiler/unit_walk.kai`

### 114-146  net 18, risk low, duplicate-logic
- **Claim** (P220-15, X1-duplicate, 114-146): map_units_fdecls, map_units_variants and map_units_typeexprs are hand-written list maps.
  - Evidence: Each recurses [h, ...rest] and rebuilds h. The same file already uses map(ps, ...) and map(methods, ...).
  - Defence: The three private functions are plain order-preserving maps with a pure f. Their only callers are map_units_typebody and each other, and map is already used in the file.
- **Second judge** (remove, net 18, risk low): The three functions are order-preserving list maps. typeexprs becomes an inline map, and fdecls and variants become map over a small per-element function.

### 216-342  net 89, risk medium, duplicate-logic
- **Claim** (X-dups-compiler-2-7, X1-duplicate, 216-342): map_units_exprkind restates every structural arm. Keep the arms that touch types, params or units (ELambda, EBlock, EHandle, ELitUnit, EVariantsOf) and end with `_ -> prc_map_expr_kind(k, x => map_units_expr(x, f))`. The field, arm and list-elem helpers then go.
  - Evidence: Leaf arms and ECall through EUnop, EIf, ERange, EPipe, EDispatchPipe, EBang, ERegionBlk, EIntrinsic and ESurface only apply map_units_expr to each child. map_units_arm, map_units_field_inits and map_units_listelem only map expressions.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: The arms outside ELambda, EBlock, EHandle, ELitUnit and EVariantsOf only apply map_units_expr to each child, including match guards, record fields and list elements. The three helpers have no other users. Five kept arms stay under the walker-catchall audit limit of eight. ast_map does not reach unit_walk.
- **Claim** (P220-16, X1-duplicate, 315-325): map_units_field_inits is a hand-written map.
  - Evidence: Lines 316-323 rebuild each FI and recurse, which is map(fis, ...).
  - Defence: A plain map over FI, with one caller (the ERecordLit arm at line 263).
- **Second judge** (remove, net 90, risk medium): Only ELambda, EBlock, EHandle, ELitUnit and EVariantsOf touch params, types or units. The other arms, including guards and surface forms (surface_rebuild over surface_children matches surface_map), equal prc_map_expr_kind. field_inits, arm and listelem helpers each have one caller and go; ast_map imports only ast and ast_build.
- **Second judge** (remove, net 89, risk low): Only ELambda, EBlock, EHandle, ELitUnit and EVariantsOf differ from prc_map_expr_kind (ast_map.kai). The other arms, including ESurface and EIntrinsic, rewrite the same children for a pure f. The `_ -> prc_map_expr_kind` idiom is already used in several passes, and ast_map stays exhaustive, so a new constructor still breaks the build. No import cycle. Five explicit arms stay under the walker-catchall audit's threshold of 8. map_units_stmt, hclause, hreturn and param must stay because they rewrite types.
- **Second judge** (remove, net 92, risk low): prc_map_expr_kind (ast_map.kai:35) is the exhaustive shared fold and matches every structural arm, including arm, field and list-element mapping and SurfaceForm (surface_rebuild over surface_children). f is pure, and ast_map imports only ast and ast_build, so there is no cycle. Keep ELambda, EBlock, EHandle, ELitUnit and EVariantsOf, then use `_ -> prc_map_expr_kind(k, x => map_units_expr(x, f))`. That is about 30 lines plus one import, replacing lines 216-342 (127). map_units_arm, listelem and field_inits have no other users. Five arms is under the walker-catchall-audit threshold of 8. Not compiled here.

### 460-471  net 11, risk low, duplicate-logic
- **Claim** (P220-17, X1-duplicate, 460-471): expand_unit_aliases_in_units is a hand-written map with one caller (the UDims arm).
  - Evidence: Lines 465-470 are map(us, u => expand_unit_aliases_in_unit(u, aliases, seen)). The only caller is line 456.
  - Defence: A private map with one caller, the UDims arm at line 456. The #[doc] is not required on a private fn.
- **Second judge** (remove, net 13, risk low): A plain list map with a single caller, the UDims arm, where map(us, u => expand_unit_aliases_in_unit(u, aliases, seen)) fits on one line.

## `stage2/compiler/unwind_clauses.kai`

### 492-495  net 4, risk low, duplicate-logic
- **Claim** (P220-22, X1-duplicate, 492-495): list_has_int is identical to unw_int_in in the same file.
  - Evidence: Lines 38-41 and 492-495 have the same signature and body. Other copies exist, including pub(pkg) kir_lin_model.kai:311.
  - Copy that stays: stage2/compiler/unwind_clauses.kai:38
  - Defence: Private and identical to unw_int_in in the same file.
- **Claim** (X-identical-kai-95, X1-duplicate, 492-495): list_has_int re-implemented
  - Evidence: Same Int membership; infer_apply:611 and derive_reach:149 hold more copies.
  - Copy that stays: stage2/compiler/kir_lin_model.kai:311
  - Defence: Same Int membership.
- **Second judge** (remove, net 5, risk low): list_has_int in unwind_clauses is identical to unw_int_in in the same file and has one external use (line 483). The other list_has_int copies belong to other modules and are unaffected.

### 694-698  net 4, risk low, duplicate-logic
- **Claim** (P220-23, X1-duplicate, 694-698): unw_has re-implements locals_have from emit_shared_fv, which this module already imports.
  - Evidence: emit_shared_fv.kai:488 has the same semantics. unw_has callers are in this file and unwind_pend.kai.
  - Copy that stays: stage2/compiler/emit_shared_fv.kai:488
  - Defence: Same local_eq membership test as locals_have, and emit_shared_fv is already imported here. unwind_pend.kai callers must be renamed and may need the import.
- **Second judge** (remove, net 4, risk low): unw_has gives the same result as locals_have (any over local_eq). Both unwind_clauses and unwind_pend, its only users, already import emit_shared_fv. The cost is renaming many call sites with some possible reflow.

### 705-708  net 3, risk low, duplicate-logic
- **Claim** (P220-24, X1-duplicate, 705-708): ub_ids is a hand-written map(bs, .id), and unw_rc_binders only forwards to it.
  - Evidence: Line 703 is unw_rc_binders(bs) = ub_ids(bs). unique_binders.kai:42 already writes map(ps, .binder).
  - Defence: An order-preserving map(bs, .id). Its callers are all in this file (lines 703, 831, 891). unw_rc_binders itself stays because unwind_pend uses it.
- **Second judge** (remove, net 3, risk low): ub_ids is map(bs, .id). Keep unw_rc_binders, which names the reference-holding concept, with map as its body; the other two ub_ids uses take map directly, with possible reflow at line 831.

### 758-775  net 10, risk low, duplicate-logic
- **Claim** (P220-25, X1-duplicate, 758-775): unw_is_loop duplicates loop_lower.is_loop_intrinsic, and the lambda-body unwrap in uw_arm_binders_loop duplicates loop_lower.loop_arg_body.
  - Evidence: loop_lower.kai:15-26 has identical bodies. loop_lower imports only ast, ast_ids, symtab and similar low-level modules. unw_is_loop is also used at unwind_pend.kai:698.
  - Copy that stays: stage2/compiler/loop_lower.kai:15
  - Defence: unw_is_loop and the lambda unwrap are identical to loop_lower.is_loop_intrinsic and loop_arg_body. loop_lower imports only low-level modules, so there is no cycle. unwind_pend.kai:698 must be updated too.
- **Second judge** (remove, net 10, risk low): unw_is_loop is identical to loop_lower.is_loop_intrinsic, and the match in uw_arm_binders_loop is exactly loop_arg_body. loop_lower imports only ast, ast_ids and symtab, so no cycle. Net counts the two added imports (unwind_clauses, unwind_pend).

### 808-824  net 9, risk low, duplicate-logic
- **Claim** (P220-26, X1-duplicate, 808-824): uw_binders_stmts builds a fake EBlock([s]) Expr just to get one statement's positions.
  - Evidence: expr_positions.kai:158 provides xp_stmt_positions(s), which unbox.kai:1051 already uses.
  - Copy that stays: stage2/compiler/expr_positions.kai:158
  - Defence: xp_positions of EBlock([s], None) reduces to xp_stmt(s, []), which is exactly xp_stmt_positions(s). expr_positions is already imported.
- **Second judge** (remove, net 9, risk low): xp_positions of EBlock([s], None) is xp_stmts([s], []), which equals the already-exported xp_stmt_positions(s). expr_positions is already imported.

### 904-914  net 10, risk low, duplicate-logic
- **Claim** (X-identical-kai-26, X1-duplicate, 904-914): capture_same is fv_cap_same
  - Evidence: unwind_clauses already imports emit_shared_fv; export fv_cap_same.
  - Copy that stays: stage2/compiler/emit_shared_fv.kai:153
  - Defence: Identical to fv_cap_same; direct import exists.
- **Second judge** (remove, net 11, risk low): Body is identical to fv_cap_same. unwind_clauses already imports emit_shared_fv. The survivor must become pub(pkg) with a #[doc] line; three call sites are renamed.

## `stage2/compiler/unwind_operands.kai`

### 19-20  net 2, risk low, duplicate-logic
- **Claim** (P223-1, X1-duplicate, 19-20): compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 17-18 already import both.
  - Copy that stays: stage2/compiler/unwind_operands.kai:17
  - Defence: Read the file: lines 19-20 repeat 17-18 exactly.
- **Second judge** (remove, net 2, risk low): Lines 19-20 repeat the imports on lines 17-18.

### 179-182  net 4, risk low, duplicate-logic
- **Claim** (P223-5, X1-duplicate, 179-182): uo_nth is list indexing with a default, which stdlib core `nth(xs, i) ?? dflt` already does.
  - Evidence: stdlib/core/list.kai:15 defines `pub fn nth(xs, i) : Option[a]`. Callers are lines 102 and 177.
  - Copy that stays: stdlib/core/list.kai:15
  - Defence: `nth(xs, i) ?? dflt` behaves the same for the non-negative indices used (0 and 1). The compiler already calls core list helpers such as uniq and any, and no other nth clashes. Not built.
- **Second judge** (remove, net 4, risk low): core nth(xs, i) ?? dflt behaves the same, including negative and out-of-range indexes. The default is an already bound variable, and nth is already used in the compiler.

## `stage2/compiler/unwind_pend.kai`

### 24-25  net 2, risk low, duplicate-logic
- **Claim** (P223-6, X1-duplicate, 24-25): compiler.ast_build and compiler.ast_ids are imported a second time.
  - Evidence: Lines 22-23 already import both.
  - Copy that stays: stage2/compiler/unwind_pend.kai:22
  - Defence: Lines 24-25 repeat 22-23.
- **Second judge** (remove, net 2, risk low): Lines 24-25 repeat the imports on lines 22-23.

### 85-112  net 20, risk low, duplicate-logic
- **Claim** (P223-9, X1-duplicate, 85-112): unw_with_traps and unw_with_pad copy all ten UnwFrame fields by hand to change one. Record spread does it in one line each.
  - Evidence: unwind_operands.kai:70 already uses `UoCx { ...cx, exits_only: false }`, and kir_lower.kai:414 uses `LowerSt { ...st, ... }`.
  - Defence: Record spread is already used in the compiler (kir_lower.kai:414, unwind_operands.kai:70). docs/build-system.md says stage1 no longer compiles stage2. Both functions have external callers and must stay; only their bodies shrink.
- **Second judge** (remove, net 22, risk low): Both functions copy all ten fields to change one. Record spread, already used on sibling records, does each in one line.

### 162-173  net 11, risk low, duplicate-logic
- **Claim** (P223-10, X1-duplicate, 162-173): up_exits_only rebuilds the whole UnwFrame field by field to replace `sites`.
  - Evidence: Equivalent to `UnwFrame { ...f, sites: filter(f.sites, s => unw_is_exit(s)) }`.
  - Defence: Field-by-field copy replacing only sites; a spread update is equivalent.
- **Second judge** (remove, net 11, risk low): The literal copies every field of f except sites; UnwFrame { ...f, sites: ... } is equivalent.

### 225-253  net 20, risk low, duplicate-logic
- **Claim** (P223-11, X1-duplicate, 225-253): unw_owning and unw_with_fib copy every UnwFrame field to change one.
  - Evidence: Lines 225-236 and 241-252 differ from a spread update only in `own` and `fib`.
  - Defence: Each changes one field (own, fib). Spread is equivalent; both functions remain.
- **Second judge** (remove, net 22, risk low): unw_owning and unw_with_fib each change one field and are replaceable by record spread. The function names stay.

### 274-308  net 20, risk low, duplicate-logic
- **Claim** (P223-13, X1-duplicate, 274-308): unw_mpush and unw_mpop copy every UnwFrame field to change mstack.
  - Evidence: Lines 275-285 and 292-302 are spread updates written by hand.
  - Defence: Both copy every field to change mstack. Spread is equivalent; the functions stay.
- **Second judge** (remove, net 21, risk low): unw_mpush and unw_mpop change only mstack; record spread keeps the behaviour, including the early return of u in mpop.

### 387-395  net 5, risk low, duplicate-logic
- **Claim** (P223-16, X1-duplicate, 387-395): unw_match_at walks the site list again for what unw_names_of(sites, 1, site) already answers.
  - Evidence: us_kind(UnwMatch) is 1 and unw_names_of (462-469) finds by kind and site; unw_match_at is that result being Some.
  - Copy that stays: stage2/compiler/unwind_pend.kai:462
  - Defence: UnwMatch is kind 1 and us_site returns its id, so unw_names_of(sites, 1, site) is Some exactly when unw_match_at is true. Keep the name with a one-line body, since kir_lower_arms.kai:371 and line 1061 call it.
- **Second judge** (remove, net 5, risk low): UnwMatch is kind 1 and us_names returns [] for it, so is_some(unw_names_of(sites, 1, site)) gives the same answer.

## `stage2/compiler/util.kai`

### 127-146  net 20, risk low, duplicate-logic
- **Claim** (P223-28, X1-duplicate, 127-146): list_uniq with its member and loop helpers re-implements stdlib core uniq.
  - Evidence: stdlib/core/list.kai:233-250 is the same first-occurrence dedup, with a [t: Eq] bound. Only driver_emit.kai and modules_segments.kai call list_uniq; whether the bound is usable in the compiler build was not checked.
  - Copy that stays: stdlib/core/list.kai:250
  - Defence: The compiler already calls core `uniq` bare (desugar_record_lit.kai:399). Both list_uniq callers pass [String], which satisfies Eq, and the first-occurrence order is the same. Not built.
- **Second judge** (remove, net 20, risk low): core uniq has the same order-preserving algorithm and is already called in desugar_record_lit. Both list_uniq callers work on strings, and nothing else in the tree references it.

### 223-239  net 14, risk low, duplicate-logic
- **Claim** (P223-31, X1-duplicate, 223-239): json_hex_digit is a 17-line if-chain that another copy in the compiler repeats (esc_hex_digit plus esc_hex_letter); it can be one string_slice over "0123456789ABCDEF".
  - Evidence: escapes.kai:41-58 is the same uppercase chain; kir_c_core.kai:66 already uses the string_slice form for lowercase.
  - Copy that stays: stage2/compiler/util.kai:223
  - Defence: Callers (util.kai:253, real_lit.kai:61) pass only 0..15, where string_slice over the uppercase digits gives the same result. The function itself stays because real_lit uses it.
- **Second judge** (remove, net 14, risk low): string_slice("0123456789ABCDEF", d, 1) (from, len) covers every caller, all of which pass 0..15. Count is for the util.kai rewrite only; the esc_hex_digit/esc_hex_letter copy in escapes.kai is not included.

## `stage2/compiler/vec_raw.kai`

### 18-18  net 1, risk low, duplicate-logic
- **Claim** (P223-32, X1-duplicate, 18-18): compiler.ast_decl is imported twice.
  - Evidence: Line 17 already imports it.
  - Copy that stays: stage2/compiler/vec_raw.kai:17
  - Defence: Exact repeat of line 17.
- **Second judge** (remove, net 1, risk low): compiler.ast_decl is imported on both line 17 and line 18.

## `stage2/compiler/vec_surface.kai`

### 324-328  net 5, risk low, duplicate-logic
- **Claim** (P226-4, X1-duplicate, 324-328): fvm_block is identical to vm_block.
  - Evidence: Lines 259-263 and 324-327 have the same body: [] -> body, otherwise mk_expr(EBlock(binds, Some(body)), p.line, p.col).
  - Copy that stays: stage2/compiler/vec_surface.kai:259
  - Defence: Body and signature are identical to vm_block in the same file.
- **Claim** (X-identical-kai-86, X1-duplicate, 324-327): fvm_block is vm_block
  - Evidence: Same file.
  - Copy that stays: stage2/compiler/vec_surface.kai:259
  - Defence: Same file, identical to vm_block.
- **Second judge** (remove, net 6, risk low): fvm_block is identical to vm_block in the same file; its call sites are just renamed.

### 387-398  net 10, risk low, duplicate-logic
- **Claim** (P226-5, X1-duplicate, 387-398): fvm_scalar_name re-spells the scalar names that scalar_ty.scalar_ty_name already owns, with a silent '_ -> "Int"' default.
  - Evidence: stage2/compiler/scalar_ty.kai:41 scalar_ty_name maps Ty to the name, and that module's doc says whatever writes a resolved scalar back as a name takes the spelling from there. The eight arms match kinds.ty_is_flat_scalar.
  - Copy that stays: stage2/compiler/scalar_ty.kai:41
  - Defence: scalar_ty_name agrees on all eight flat scalars. The call becomes scalar_ty_name(elem) ?? "Int" plus one import. No cycle: scalar_ty imports only util, ast, ast_ids and written, and core_types (already imported by vec_surface) imports it. The ?? operator is already used in effect_instance.kai, so bootstrap handles it.
- **Second judge** (remove, net 10, risk low): The element is gated to the eight flat scalars, for which scalar_ty_name returns the same spellings. Use scalar_ty_name(elem) ?? "Int" and add the import; no cycle.
