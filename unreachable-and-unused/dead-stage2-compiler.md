# dead: stage2-compiler

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/compiler/arm_release.kai`

### 20-21  net 2, risk low, dead-code
- **Claim** (P16-13, G1-dead, 20-21): Duplicated import lines.
  - Evidence: Lines 18-19 and 20-21 are both 'import compiler.ast_build' / 'import compiler.ast_ids'.
  - Defence: Lines 20-21 repeat lines 18-19 exactly. Other modules carry the same kind of duplicate, and it has no effect.
- **Second judge** (remove, net 2, risk low): Lines 20-21 repeat the ast_build and ast_ids imports of lines 18-19.

## `stage2/compiler/ast_build.kai`

### 4-5  net 2, risk low, dead-code
- **Claim** (P19-5, G1-dead, 4-5): Unused imports compiler.real_lit and compiler.escapes in ast_build (same pair in ast_decl.kai:4-5 and ast_ids.kai:4-5).
  - Evidence: Grepped every declared fn/type/const name of both modules against the three files: no hit. real_lit.kai also holds `impl BinSerialize for RealLit`, so confirm that impl stays visible to the derives before removing.
  - Defence: For ast_build only: it has no derives, a grep for names of both modules finds no use, and ast.kai (imported here) imports both, so the BinSerialize impls still enter the unit. ast_decl and ast_ids do have derives and are not covered by this verdict. Not verified by a build; test-selfhost-warnings would be the check.
- **Second judge** (remove, net 2, risk low): A name search found no real_lit or escapes symbol used in ast_build, and ast.kai imports both modules so they stay in the graph. Not compiled here. ast_decl and ast_ids have the same pair, not counted in these lines.

## `stage2/compiler/ast_ids.kai`

### 385-389  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-63, G1-dead, 385-389): drops_empty is orphaned by the dead tcrec_is_dropping_jump.
  - Evidence: Its only caller is inside the dead block of emit_c_tcrec_scan.kai.
  - Defence: Only caller is the dead tcrec_is_dropping_jump.

## `stage2/compiler/ast_map.kai`

### 14-14  net 1, risk low, dead-code
- **Claim** (P19-19, G1-dead, 14-14): Duplicate import of compiler.ast_build.
  - Evidence: Lines 13 and 14 are identical.
  - Defence: Line 14 is identical to line 13.
- **Claim** (X-dups-compiler-2-36, G1-dead, 14-14): `import compiler.ast_build` appears twice.
  - Evidence: Lines 13 and 14 are identical.
  - Defence: Lines 13 and 14 are the same import compiler.ast_build.
- **Second judge** (remove, net 1, risk low): ast_map imports compiler.ast_build twice in a row.

## `stage2/compiler/bang_hoist.kai`

### 17-19  net 3, risk low, dead-code
- **Claim** (P19-20, G1-dead, 17-19): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Lines 14-16 already import the same three modules.
  - Defence: Exact repeats of lines 14-16.
- **Claim** (X-dups-compiler-1-7, G1-dead, 17-19): Repeated import lines
  - Evidence: The same modules are already imported above. The pattern totals 310 repeated import lines in 149 stage2/compiler/*.kai files; only the 42 files in the listed groups are reported individually. Reproduce by flagging a second identical '^import X' line per file.
  - Copy that stays: stage2/compiler/bang_hoist.kai:14
  - Defence: Whole-line exact repeats of earlier imports, confirmed by an awk scan of every compiler file. No tool depends on them.
- **Second judge** (remove, net 3, risk low): bang_hoist repeats the ast_build, ast_decl and ast_ids imports.

## `stage2/compiler/brand_transp.kai`

### 17-18  net 2, risk low, dead-code
- **Claim** (P19-34, G1-dead, 17-18): Duplicate imports of ast_decl and ast_ids.
  - Evidence: Lines 15-16 already import them.
  - Defence: Exact repeats of lines 15-16.
- **Second judge** (remove, net 2, risk low): brand_transp.kai imports ast_decl and ast_ids twice; the repeats add nothing.

## `stage2/compiler/build_target.kai`

### 14-20  net 7, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-37, G1-dead, 14-20): target_of_name is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/builtins.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P22-1, X1-duplicate, 6-7): ast_decl and ast_ids are imported twice
  - Evidence: Lines 4-5 already import compiler.ast_decl and compiler.ast_ids; lines 6-7 repeat them.
  - Copy that stays: stage2/compiler/builtins.kai:4
  - Defence: Read the file: lines 6-7 repeat the imports of ast_decl and ast_ids from lines 4-5. No reason found.
- **Second judge** (remove, net 2, risk low): Lines 6-7 of builtins.kai repeat the ast_decl and ast_ids imports exactly; the first copies keep the load order.

### 137-142  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P22-3, G1-dead, 137-142): Type helpers opt and res are never called
  - Evidence: The registry tables in builtins.kai use neither; grep for opt(/res( in every module importing compiler.builtins finds only the definitions (cont_crossing.kai's res( is an unrelated local name). They are compiler-internal, not stdlib.
  - Defence: Grepped stage2/compiler for unqualified opt( and res( calls: none outside unrelated locals. The importers of compiler.builtins are all under stage2/compiler. These are compiler internals, not stdlib.

### 166-181  net 1, risk low, dead-code
- **Claim** (P22-2, A1-speculative, 166-181): BEntry variant BRuntimeAs(String) is never constructed; its arm in builtin_cname and its mention in the doc are dead
  - Evidence: grep -rn BRuntimeAs over the whole repo finds only the type declaration (167) and the match arm (178).
  - Defence: A whole-tree grep finds BRuntimeAs only in the type and its match arm. It was used for core_program_name when added (85ae8e99a) and has no constructor now. The type is pub(pkg), so it is not public API. The type line and the doc are edited in place.
- **Second judge** (remove, net 1, risk low): A whole-tree search finds BRuntimeAs only in the type declaration and its builtin_cname arm; it is never constructed. The doc string needs the matching phrase removed.

## `stage2/compiler/builtins_test.kai`

### 15-15  net 1, risk low, dead-code
- **Claim** (P22-5, X1-duplicate, 15-15): compiler.ast_ids imported twice
  - Evidence: Line 14 is the same import.
  - Copy that stays: stage2/compiler/builtins_test.kai:14
  - Defence: Read the file: compiler.ast_ids is imported on two consecutive lines.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported twice on consecutive lines in builtins_test.kai.

## `stage2/compiler/cache_delta.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P22-9, X1-duplicate, 6-7): ast_decl and ast_ids imported twice
  - Evidence: Same imports at lines 4-5.
  - Copy that stays: stage2/compiler/cache_delta.kai:4
  - Defence: Exact repeat of the imports at lines 4-5.
- **Second judge** (remove, net 2, risk low): cache_delta.kai repeats the ast_decl and ast_ids imports exactly.

## `stage2/compiler/cache_delta_test.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P23-1, X1-duplicate, 7-9): ast_build, ast_decl and ast_ids imported twice
  - Evidence: Lines 4-6 are the same three imports.
  - Copy that stays: stage2/compiler/cache_delta_test.kai:4
  - Defence: Read the imports: lines 7-9 repeat lines 4-6.
- **Claim** (X-dups-compiler-1-8, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/cache_delta_test.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): cache_delta_test.kai lines 7-9 repeat the ast_build, ast_decl and ast_ids imports exactly.

## `stage2/compiler/cell_promote.kai`

### 51-58  net 8, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-38, G1-dead, 51-58): cell_ref_local is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/chars.kai`

### 48-51  net 4, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P24-8, G1-dead, 48-51): ch_is_hex_digit has no production caller
  - Evidence: grep over stage2, stdlib and tools finds only the definition, the header comment and stage2/tests/test_chars.kai:57-66, which tests only this function and would go with it.
  - Defence: Grepped stage0, stage1, stage2, stdlib and tools: only the definition, the header and test_chars.kai refer to it. lex.kai has b_is_hex_digit. The unit test and property check in test_chars.kai (built by test-compiler-units) must go in the same change.

## `stage2/compiler/cont_crossing.kai`

### 14-15  net 2, risk low, dead-code
- **Claim** (P25-24, G1-dead, 14-15): Duplicate imports of compiler.ast_build and compiler.ast_ids.
  - Evidence: Lines 12-13 and 14-15 are identical.
  - Defence: Lines 14-15 repeat the imports at 12-13 exactly.
- **Second judge** (remove, net 2, risk low): cont_crossing.kai imports ast_build and ast_ids twice.

## `stage2/compiler/core_builtins.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P28-1, G1-dead, 7-9): compiler.ast_build, ast_decl and ast_ids are imported a second time.
  - Evidence: Lines 4-6 import the same three modules that lines 7-9 repeat.
  - Defence: Read the file header. Lines 7-9 repeat lines 4-6 exactly. Importing again adds no symbol and no new dependency.
- **Claim** (X-dups-compiler-1-11, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/core_builtins.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): core_builtins.kai imports ast_build, ast_decl and ast_ids twice.

### 444-446  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P28-2, G1-dead, 444-446): bound_builtin_syms has no caller.
  - Evidence: grep -rnw over stage2, tests and tools finds only the definition at line 445. It is pub(pkg), so there is no external consumer.
  - Defence: Whole-tree grep -w finds only the definition. git log -S shows b6cba959b removed its last caller ('let cores = bound_builtin_syms()'). It is pub(pkg), so there is no external API.
- **Claim** (X-named-once-39, G1-dead, 444-445): bound_builtin_syms is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

### 467-471  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-40, G1-dead, 467-471): core_ix_raw is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/core_cut.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P28-7, G1-dead, 7-9): compiler.ast_build, ast_decl and ast_ids are imported a second time.
  - Evidence: Lines 4-6 import the same modules.
  - Defence: Read the header. The three lines are exact repeats of lines 4-6.
- **Claim** (X-dups-compiler-1-12, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/core_cut.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): core_cut.kai imports ast_build, ast_decl and ast_ids twice.

### 555-591  net 1, risk low, dead-code
- **Claim** (P28-11, G1-dead, 555-591): PreCut.tab is stored but never read.
  - Evidence: Every function taking a PreCut (precut_imported, precut_droppable, precut_emptied, precut_decls, pc_stub_impl, core_gone) reads only live or keep_unw. core_gone receives its symbol table as a separate argument, and there is no `pc.tab` anywhere in stage2/compiler.
  - Defence: Grepped PreCut, pcut, core_precut and .tab in core_cut, core_reach, driver_load and driver_policy. No read of the field exists. The tab parameter of core_precut is still used.
- **Second judge** (remove, net 1, risk low): PreCut is built only in core_precut, and no .tab read or destructure of a PreCut was found. The tab parameter itself is still used.

## `stage2/compiler/core_refs.kai`

### 5-5  net 1, risk low, dead-code
- **Claim** (P28-25, G1-dead, 5-5): compiler.ast_ids is imported twice.
  - Evidence: Lines 4 and 5 are identical imports.
  - Defence: Line 5 repeats line 4 exactly.
- **Second judge** (remove, net 1, risk low): core_refs.kai imports compiler.ast_ids twice.

### 35-36  net 2, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P28-26, G1-dead, 35-36): The private type CoreTrigger is never used.
  - Evidence: grep for CoreTrigger, TrDispatchPipe, TrRangeApply and TrSteppedApply over stage2, tests and tools finds only line 35.
  - Defence: Whole-tree grep finds only the definition. It is a leftover from core_fn_fires_on, which was removed.

### 299-304  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P28-30, G1-dead, 299-304): home_is has no caller, and module_is exists only to serve it.
  - Evidence: grep -rnw for home_is and module_is over stage2 finds only core_refs.kai lines 299 and 303.
  - Defence: Whole-tree grep finds only these definitions. git log shows d378fe52e removed the last home_is caller. It is pub(pkg).
- **Claim** (X-named-once-41, G1-dead, 299-303): home_is and its only callee module_is are dead.
  - Evidence: home_is occurs once in the tree. module_is has no other code caller.
  - Defence: home_is has no caller and is the only user of module_is.

## `stage2/compiler/core_types.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P31-1, G1-dead, 6-7): `import compiler.ast_build` and `import compiler.ast_ids` are written twice.
  - Evidence: Lines 4-5 already import both modules; lines 6-7 repeat them verbatim.
  - Defence: Read core_types.kai: lines 6-7 repeat the imports on lines 4-5 verbatim. A repeated import adds no names, and I found no reason for it.
- **Second judge** (remove, net 2, risk low): Exact duplicate import lines. A copy with all the import removals of this batch, the derive_builtin_ref, find_var and cores removals and the record spread passes installed kaic2 0.210.2 --check on main.kai (exit 0); a negative control removing a needed import failed. Note for the orchestrator: I also ran one `kai check main.kai` on the unmodified copy, which compiled and linked in my own temp folder, against the no-build limit.

### 428-436  net 9, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P31-3, G1-dead, 428-436): `default_install_order` has no caller. The live ordering is `kir_order_of` in kir_lower_sig.kai:587-588.
  - Evidence: grep over stage2 and tools finds the name only at its definition. kir_lower_sig.kai builds the order itself from `default_install_first()` plus `kir_later_effects`. `effect_among` and `default_install_first` stay, since they have other callers.
  - Defence: git grep -w over the whole tree finds only the definition. kir_order_of in kir_lower_sig.kai builds the same order itself. It is pub(pkg), not public API, and there is no string-built use. effect_among and default_install_first stay.
- **Claim** (X-named-once-42, G1-dead, 428-435): default_install_order is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: No caller. Default install order arrives already ordered on KProgram.defaults.

## `stage2/compiler/ctor_ix.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P31-2, G1-dead, 7-9): `import compiler.ast_build`, `ast_decl` and `ast_ids` are written twice.
  - Evidence: Lines 4-6 already import the three modules; lines 7-9 repeat them.
  - Defence: Read ctor_ix.kai: lines 7-9 repeat lines 4-6 exactly. I found no reason for it.
- **Claim** (X-dups-compiler-1-13, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/ctor_ix.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 7-9 repeat lines 4-6 exactly. The edited copy type-checks.

### 67-72  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P31-4, G1-dead, 67-72): `ctor_ix_names` has no caller.
  - Evidence: grep -w over stage2, tools and stage1 finds only the definition. `ctor_ix_site`, which it wraps, is used by perceus_reuse.kai.
  - Defence: git grep -w over the whole tree finds only the definition of ctor_ix_names. It is pub(pkg), so no external API depends on it.
- **Claim** (X-named-once-43, G1-dead, 67-71): ctor_ix_names is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/derive_reach.kai`

### 16-16  net 1, risk low, dead-code
- **Claim** (P31-6, G1-dead, 16-16): `import compiler.core_builtins` becomes unused once `derive_builtin_ref` (P31-5) is removed.
  - Evidence: The only name from core_builtins that derive_reach.kai references is `builtin_sym`, inside `derive_builtin_ref` (line 453).
  - Defence: Checked core_builtins fn, type, const and constructor names against derive_reach.kai: the only one used is builtin_sym, at line 453. Valid only together with P31-5. Not compiled.
- **Second judge** (remove, net 1, risk low): The only core_builtins name used in derive_reach is builtin_sym, inside derive_builtin_ref, which has no caller anywhere. The import must go together with that function (P31-5). The copy with both removed type-checks.

### 451-454  net 4, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P31-5, G1-dead, 451-454): `derive_builtin_ref` has no caller.
  - Evidence: grep -w over stage2 and tools finds only the definition; no external hits.
  - Defence: git grep -w over the whole tree finds only the definition of derive_builtin_ref. It is pub(pkg).
- **Claim** (X-named-once-44, G1-dead, 451-453): derive_builtin_ref is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/desugar_cell_access.kai`

### 8-9  net 2, risk low, dead-code
- **Claim** (P34-26, G1-dead, 8-9): ast_build and ast_ids are imported twice.
  - Evidence: Lines 6-7 are identical to lines 8-9.
  - Defence: Lines 8-9 repeat the imports on lines 6-7.
- **Second judge** (remove, net 2, risk low): Duplicate imports of ast_build and ast_ids. The edited copy type-checks.

## `stage2/compiler/desugar_mangle.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P34-7, G1-dead, 7-9): ast_build, ast_decl and ast_ids are imported twice.
  - Evidence: Lines 4-6 are identical to lines 7-9.
  - Defence: Lines 7-9 repeat the imports on lines 4-6.
- **Claim** (X-dups-compiler-1-14, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/desugar_mangle.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 7-9 repeat lines 4-6. The edited copy type-checks.

### 865-923  net 59, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P34-1, G1-dead, 865-923): desugar_op_calls_decls and its helpers (_decl, _expr, _callee, _kind) form a cluster that nothing calls.
  - Evidence: A grep for desugar_op_calls over stage2 and tools finds only these definitions. The one other hit is a mention in docs/stage2-design.md:1222.
  - Defence: A whole-tree grep for desugar_op_calls finds only these definitions and a historical mention in docs/stage2-design.md:1222. The functions are pub(pkg) or private, with no registry, baseline or string-built use. git log -S lists b904d4687 (AST-to-C lowering deleted) among the commits touching the name.
- **Claim** (X-named-once-8, G1-dead, 865-923): desugar_op_calls_decls and its private walker (decl, expr, callee, kind) are dead. The emit_shared_alias import may become unused.
  - Evidence: desugar_op_calls_decls occurs only at its definition. The other four fns call only each other.
  - Defence: No caller; the AST C backend that used it was deleted in b904d4687. The emit_shared_alias import stays because mangle_expr at line 488 uses map_expr_kind.
- **Claim** (X-dups-compiler-1-58, X1-duplicate, 883-890): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.

## `stage2/compiler/desugar_pos_records.kai`

### 22-31  net 10, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P37-8, G1-dead, 22-31): desugar_pos_records_decls has no caller. Its doc claims it is 'the entry point the driver invokes', but the drivers call desugar_pos_records_with. The doc of the latter refers to the dead name and needs rewording.
  - Evidence: grep -rnw over the tree finds only the definition in code (other hits are docs). core_front.kai:155 and driver_kinds.kai:370 call desugar_pos_records_with.
  - Defence: Searched the whole tree without -w. The only hits are the definition, the doc string of desugar_pos_records_with, a comment at parse_atoms.kai:584 and docs. It is pub(pkg), so not public API. Reword those two references.

## `stage2/compiler/desugar_refine_pred.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P37-14, X1-duplicate, 9-11): ast_build, ast_decl and ast_ids are each imported twice.
  - Evidence: Lines 6-8 and 9-11 are identical import lines.
  - Copy that stays: stage2/compiler/desugar_refine_pred.kai:6
  - Defence: Exact duplicates of the import lines 6-8.
- **Claim** (X-dups-compiler-1-15, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/desugar_refine_pred.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 repeat the imports on lines 6-8 exactly.

## `stage2/compiler/diag.kai`

### 159-161  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P37-19, G1-dead, 159-161): diag_help has no caller. The header comment and docs are its only other mentions.
  - Evidence: grep -rnw diag_help finds only the definition and header comment in diag.kai and docs/ files. stage2/tests/test_diag.kai does not use it. It is a compiler-internal pub, not stdlib.
  - Defence: Searched the whole tree without -w. The only hits are the definition, the header comment, a comment in stage2/tests/test_diag.kai and docs. It is a compiler-internal pub, not stdlib. Update the test_diag comment.

## `stage2/compiler/diag_type_text.kai`

### 10-10  net 1, risk low, dead-code
- **Claim** (P40-15, G1-dead, 10-10): Import of compiler.written is unused.
  - Evidence: A symbol-use script found no top-level name of written.kai in this file. written.kai does define impl Show and derived BinSerialize for Written, so confirm with a compile.
  - Defence: Tried it: on a scratch copy with all the imports from P40-15, 16, 33-36 and 39 removed, installed kai 0.210.2 'check stage2/main.kai' succeeded with no kaikai warnings. A control confirmed unused-import warnings do print. The kaic1 boot path was not tried.
- **Second judge** (remove, net 1, risk low): No name exported by compiler.written appears in diag_type_text, and the copy without the import type-checks. The module is still loaded by other importers.

### 17-17  net 1, risk low, dead-code
- **Claim** (P40-16, G1-dead, 17-17): Import of compiler.resolve_names is unused.
  - Evidence: The only apparent hit is 'at', which is a parameter name in lazy_impure (492), not resolve_names.at (ExprKind, Expr). resolve_names has no impl or extern.
  - Defence: Included in the same scratch compile of the whole compiler; it succeeded with no kaikai warnings.
- **Second judge** (remove, net 1, risk low): The only textual hit for a resolve_names export is `at`, a local parameter name. The copy without the import type-checks.

### 903-921  net 19, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P40-1, G1-dead, 903-921): take_op_eff_arities has no caller; its comment says typecheck_module uses it.
  - Evidence: grep -rnw over stage2/compiler and main.kai finds only the definition (908) and its self-recursion (918). typecheck_module in infer_program.kai uses take_entries, not this.
  - Defence: grep over stage2/compiler and main.kai finds only the definition and its self-recursion; infer_program uses take_entries. It is a pub(pkg) compiler helper, not stdlib API. git log -S shows it dates from the per-module typer fold.

## `stage2/compiler/driver.kai`

### 18-20  net 3, risk low, dead-code
- **Claim** (P40-33, G1-dead, 18-20): Imports compiler.ast, real_lit and written are unused.
  - Evidence: A symbol-use script found no top-level name from these modules in driver.kai. real_lit and written define impls, so confirm with a compile.
  - Defence: Removed in a scratch copy; the whole compiler checked with no kaikai warnings.
- **Second judge** (remove, net 3, risk low): No name from ast, real_lit or written is used in driver.kai. The copy without them type-checks.

### 34-36  net 3, risk low, dead-code
- **Claim** (P40-34, G1-dead, 34-36): Imports infer_glue, infer_state and diag_type_text are unused.
  - Evidence: No top-level name from any of the three appears in driver.kai; none defines impls or externs.
  - Defence: Removed in a scratch copy; the whole compiler checked with no kaikai warnings.
- **Second judge** (remove, net 3, risk low): No name from infer_glue, infer_state or diag_type_text is used in driver.kai. The copy type-checks.

## `stage2/compiler/driver_args.kai`

### 4-8  net 5, risk low, dead-code
- **Claim** (P40-35, G1-dead, 4-8): Imports ast, real_lit, written, symtab and user_cache are unused.
  - Evidence: No top-level name from these appears in the file; the only 'written' hit is the string --check-written-eq. Confirm with a compile.
  - Defence: Removed in a scratch copy; the whole compiler checked with no kaikai warnings.
- **Second judge** (remove, net 5, risk low): No name from ast, real_lit, written, symtab or user_cache is used in driver_args (user_cache appears only as a record field). The copy type-checks.

### 13-15  net 3, risk low, dead-code
- **Claim** (P40-36, G1-dead, 13-15): Imports infer_glue, infer_state and diag_type_text are unused.
  - Evidence: No top-level name from any of the three appears in driver_args.kai.
  - Defence: Removed in a scratch copy; the whole compiler checked with no kaikai warnings.
- **Second judge** (remove, net 3, risk low): No name from infer_glue, infer_state or diag_type_text is used. The copy type-checks, while the negative control removing core_cut failed.

## `stage2/compiler/driver_ast_dump.kai`

### 16-16  net 1, risk low, dead-code
- **Claim** (P40-39, G1-dead, 16-16): Import of compiler.infer_state is unused.
  - Evidence: No top-level name from infer_state appears in this file. infer_glue (line 15) is also unused unless P40-38 is applied.
  - Defence: Removed in a scratch copy; the whole compiler checked with no kaikai warnings.
- **Second judge** (remove, net 1, risk low): No infer_state name is used in driver_ast_dump. The copy type-checks.

## `stage2/compiler/driver_def.kai`

### 11-13  net 3, risk low, dead-code
- **Claim** (P43-13, G1-dead, 11-13): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Lines 8-10 import the same three modules.
  - Copy that stays: stage2/compiler/driver_def.kai:8
  - Defence: Lines 11-13 repeat the imports on lines 8-10 exactly.
- **Claim** (X-dups-compiler-1-16, G1-dead, 11-13): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/driver_def.kai:8
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 11-13 repeat lines 8-10. The edited copy type-checks.

### 208-227  net 12, risk low, dead-code
- **Claim** (P43-14, G1-dead, 208-227): find_var_at_decls (208-213) and the DImpl/DDerive/DUnstable/DProtoLaws/DImplAxiom/DConstructor arms of find_var_at_decl (222-227) are unreachable.
  - Evidence: find_var_at_decl is private and its only outside caller is def_read_decl's `_` arm (line 68), after def_read_decl has matched all six wrapper forms (62-67). find_var_at_decls is called only from the DImpl arm at line 222.
  - Copy that stays: stage2/compiler/driver_def.kai:61
  - Defence: find_var_at_decl is private. Its only outside caller is def_read_decl's `_` arm, reached after all six wrapper forms have been matched. find_var_at_decls is used only by the DImpl arm inside it.
- **Second judge** (remove, net 13, risk low): find_var_at_decl is entered only from def_read_decl's `_` arm, after DImpl and every wrapper constructor have been matched, and from find_var_at_decls, which only its own DImpl arm reaches. So those six arms and the list function are unreachable. The copy type-checks. The count includes one blank line.

## `stage2/compiler/driver_emit.kai`

### 33-33  net 1, risk low, dead-code
- **Claim** (P43-20, G1-dead, 33-33): Unused local `let dropped = cx.inferrun.dropped` in stage_emit.
  - Evidence: grep for \bdropped\b in driver_emit.kai matches only line 33.
  - Defence: `dropped` occurs only on line 33 of driver_emit.kai. It is a pure field read.
- **Second judge** (remove, net 1, risk low): `dropped` occurs only on its own let at driver_emit.kai:33; it is a pure field read.

## `stage2/compiler/driver_enclosing.kai`

### 9-10  net 2, risk low, dead-code
- **Claim** (P43-17, G1-dead, 9-10): Duplicate imports of ast_build and ast_decl.
  - Evidence: Lines 7-8 import the same modules.
  - Copy that stays: stage2/compiler/driver_enclosing.kai:7
  - Defence: Lines 9-10 repeat the imports on lines 7-8.
- **Second judge** (remove, net 2, risk low): Lines 9-10 repeat the imports on lines 7-8 verbatim.

## `stage2/compiler/driver_front.kai`

### 723-725  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P46-9, G1-dead, 723-725): stamped_view has no caller.
  - Evidence: grep -rnw stamped_view over the whole repo returns only its definition; driver_solve.kai:162 calls stamped_registry directly.
  - Defence: Whole-repo grep -w excluding .git finds only the definition. Compiler-internal module, not stdlib API.
- **Claim** (X-named-once-45, G1-dead, 723-725): stamped_view is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/driver_kinds.kai`

### 244-244  net 1, risk low, dead-code
- **Claim** (P46-18, G1-dead, 244-244): Unused local `path` in stage_alias.
  - Evidence: No other occurrence of `path` in stage_alias (236-425).
  - Defence: grep -nw over the whole stage_alias body: the only other `path` text is the field access req.path.
- **Second judge** (remove, net 1, risk low): `path` in stage_alias is bound and never read.

## `stage2/compiler/driver_load.kai`

### 57-58  net 2, risk low, dead-code
- **Claim** (P46-23, G1-dead, 57-58): OpenedOut.lexed and OpenedOut.lex_errs are stored and never read; on the path that builds the record both are empty or zero.
  - Evidence: No `.lexed` or `.lex_errs` access anywhere in stage2/compiler. A non-zero lex_errs halts at 151-152 before construction.
  - Defence: Whole-repo grep: no field access or record pattern reads OpenedOut.lexed or lex_errs. The locals of the same name at 134-152 are used and must stay.
- **Second judge** (remove, net 2, risk low): Nothing reads OpenedOut.lexed or lex_errs anywhere in the tree. Land together with K716; the locals in stage_open stay because the error path uses them.

### 157-158  net 2, risk low, dead-code
- **Claim** (P46-27, G1-dead, 157-158): Unused local `entry` in stage_open, with a comment claiming every pass below is handed this id.
  - Evidence: `entry` is not referenced again in stage_open and is not in OpenedOut; stage_tables (491) and stage_ready recompute it.
  - Defence: `entry` is not used again in stage_open and is not in OpenedOut. entry_id is pure (symtab.kai:940).
- **Second judge** (remove, net 2, risk low): `entry` in stage_open is never read, entry_id is pure, and the comment above it is false. Later stages compute their own id.

### 177-178  net 2, risk low, dead-code
- **Claim** (P46-24, G1-dead, 177-178): Initialisation of the unread lexed and lex_errs fields.
  - Evidence: Goes with P46-23.
  - Defence: Initialisers of the unread fields; goes with P46-23.
- **Second judge** (remove, net 2, risk low): Initialisers of the two unread fields; same edit as K714, counted separately for these two lines.

### 214-214  net 1, risk low, dead-code
- **Claim** (P46-28, G1-dead, 214-214): Unused local `edition` in run_early_mode.
  - Evidence: No other occurrence of `edition` in run_early_mode.
  - Defence: grep -nw edition in driver_load.kai: only 214 in run_early_mode; 407 is another function.
- **Second judge** (remove, net 1, risk low): `edition` in run_early_mode is bound and never read.

### 418-418  net 1, risk low, dead-code
- **Claim** (P46-25, G1-dead, 418-418): core_segs_whole alias feeds a CutRunOut field (lines 88 and 475) that nothing reads; all three lines can go.
  - Evidence: No `cutrun.core_segs_whole` access in the tree; core_decls_whole and surface_decls_whole are read, this one is not.
  - Defence: Whole-repo grep: core_segs_whole appears only at lines 87, 418 and 474. Lines 87 and 474 go too (outside the cited range).
- **Second judge** (remove, net 3, risk low): core_segs_whole is declared (line 87), bound (418) and stored (474), and never read. The claim cites 475 by mistake: that is surface_decls_whole, which is live.

### 664-666  net 3, risk low, dead-code
- **Claim** (P46-26, G1-dead, 664-666): TablesRunOut.cycles (declared at 117) is never read; stage_ready extracts the cycles from `expanded` again.
  - Evidence: No `tablesrun.cycles` access; driver_lower.kai:420-422 matches EP_Mod for cycles.
  - Defence: No tablesrun.cycles read. typed_cut's tin.cycles and f.cycles belong to TyperIn and TyperFront; driver_lower.kai:420 re-matches `expanded`. The field at line 117 goes too.
- **Second judge** (remove, net 4, risk low): Nothing reads TablesRunOut.cycles; the other `.cycles` hits are on different types. Remove the field at line 117 and the three-line initialiser at 664-666.

## `stage2/compiler/driver_lower.kai`

### 125-125  net 1, risk low, dead-code
- **Claim** (P46-33, G1-dead, 125-125): Unused local `backend` in stage_lower.
  - Evidence: No other occurrence in stage_lower (122-342).
  - Defence: grep -nw backend in driver_lower.kai finds only the two bindings (125, 346).
- **Second judge** (remove, net 1, risk low): `backend` in stage_lower is bound and never read.

### 346-346  net 1, risk low, dead-code
- **Claim** (P46-34, G1-dead, 346-346): Unused local `backend` in stage_ready.
  - Evidence: No other occurrence in stage_ready (344-434).
  - Defence: Same grep; unused in stage_ready.
- **Second judge** (remove, net 1, risk low): `backend` in stage_ready is bound and never read.

## `stage2/compiler/driver_policy.kai`

### 273-277  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-46, G1-dead, 273-277): early_cut_note is unused.
  - Evidence: The name occurs once. The core-early-cut gate greps only 'core-precut: emptied', printed by driver_load.kai:441.
  - Defence: No caller. core-early-cut-gate.sh greps 'core-precut: emptied' as the required line; its generic 'core-precut' grep only prints diagnostics on failure.

## `stage2/compiler/driver_solve.kai`

### 199-199  net 1, risk low, dead-code
- **Claim** (P49-16, G1-dead, 199-199): `let pcut = cx.cutrun.pcut` in stage_solve is never read; line 204 rebinds pcut without using it.
  - Evidence: The right-hand side at lines 204-215 is core_pool(...) or pool_none(all_decls), neither mentions pcut.
  - Defence: The binding is shadowed at line 204 by an expression that does not read it.
- **Second judge** (remove, net 1, risk low): The `pcut` at line 199 is shadowed at 204 without being read by the new right-hand side.

### 241-245  net 2, risk low, dead-code
- **Claim** (P49-17, G1-dead, 241-245): In stage_infer, `let emptied` (line 245) is never read, and `let all_decls` (line 241) only feeds the dead whole_decls binding at line 270.
  - Evidence: grep -w over lines 240-368: emptied appears only at 245 and inside an error string; all_decls from 241 is used only at 270 before line 271 rebinds it.
  - Defence: Only lines 241 and 245 go; 242-244 are live. emptied is never read in stage_infer. Line 241 feeds only line 270, so it goes together with P49-18.
- **Second judge** (remove, net 2, risk low): `emptied` at line 245 is never read in stage_infer. `all_decls` at 241 feeds only the dead whole_decls at 270, so it must go together with K479.

### 270-270  net 1, risk low, dead-code
- **Claim** (P49-18, G1-dead, 270-270): `let whole_decls = all_decls` is overwritten by `let whole_decls = pcut.stream` at line 284 before any read.
  - Evidence: Lines 271-283 never reference whole_decls.
  - Defence: Rebound at line 284 from pcut.stream with no read in between.
- **Second judge** (remove, net 1, risk low): whole_decls at line 270 is rebound to pcut.stream at 284 before any read.

## `stage2/compiler/effect_alias.kai`

### 17-19  net 3, risk low, dead-code
- **Claim** (P49-25, G1-dead, 17-19): compiler.ast_build, compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 17-19 repeat lines 14-16 verbatim.
  - Copy that stays: stage2/compiler/effect_alias.kai:14
  - Defence: Verbatim repeat of the three imports immediately above.
- **Claim** (X-dups-compiler-1-17, G1-dead, 17-19): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/effect_alias.kai:14
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 17-19 repeat the imports at lines 14-16 verbatim.

## `stage2/compiler/effect_instance.kai`

### 50-54  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-13, G1-dead, 50-54): inst_key_of_callee is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence; pub(pkg), so not public API.

### 510-511  net 2, risk low, dead-code
- **Claim** (X-named-once-12, G1-dead, 510-511): The FrameShadow type goes with the shadow machinery. Also drop the EvFrames.shadows field (lines 513-518) and its doc wording.
  - Evidence: FrameShadow is used only by the shadows field, frame_shadow and is_shadowed.
  - Defence: FrameShadow serves only the dead shadow machinery. The field at 514 and the constructor at 518 must be edited in the same change.
- **Second judge** (remove, net 2, risk low): FSh is built only by frame_shadow, which has no callers anywhere, so shadows is always []. Removing the type and field only compiles if frame_shadow and is_shadowed (outside this range) go too.

### 532-537  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-11, G1-dead, 532-537): frame_slot_index is orphaned by frame_slot_here.
  - Evidence: Its only caller is frame_slot_here at line 571.
  - Defence: Only caller is the dead frame_slot_here. frame_slots_of and frame_lookup stay.

### 562-578  net 17, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-10, G1-dead, 562-578): frame_shadow, frame_slot_here and is_shadowed are dead. EvFrames.shadows is therefore always empty. Lexical handles are now resolved by the KIR via (KvLexical).
  - Evidence: frame_shadow and frame_slot_here occur only at their definitions. is_shadowed is called only by frame_slot_here.
  - Defence: frame_shadow and frame_slot_here have no callers, so shadows is only ever []. git log ties their last use to the deleted AST emitter (b904d4687).

## `stage2/compiler/effect_scope.kai`

### 13-14  net 2, risk low, dead-code
- **Claim** (P52-5, G1-dead, 13-14): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 11-12 already import both.
  - Defence: Exact repeat of the imports on lines 11-12. No build script or registry was found that depends on repeated import lines.
- **Second judge** (remove, net 2, risk low): compiler.ast_decl and compiler.ast_ids are imported twice in a row.

## `stage2/compiler/emit_c_shims.kai`

### 27-28  net 2, risk low, dead-code
- **Claim** (P52-4, G1-dead, 27-28): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 25-26 already import both.
  - Defence: Exact repeat of the imports on lines 25-26. The same artifact appears in many compiler modules and imports deduplicate, so nothing depends on the second pair.
- **Second judge** (remove, net 2, risk low): compiler.ast_decl and compiler.ast_ids are imported twice in a row.

### 53-55  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P52-2, G1-dead, 53-55): pub fn ffi_header_name has no caller.
  - Evidence: grep -rnw ffi_header_name over the tree (docs excluded) returns only its definition at line 54. This is compiler-internal, not stdlib API.
  - Defence: No reference to ffi_header_name anywhere in the tracked tree besides its definition. The CLI hardcodes the name itself (tools/kai/cli_ffi_header.kai NAME). It is compiler-internal, not stdlib API.
- **Claim** (X-named-once-2, G1-dead, 53-54): ffi_header_name is unused.
  - Evidence: The name occurs only at its definition. The "kai_ffi.h" literal is spelled where it is used (tools/kai/cli_ffi_header.kai).
  - Defence: ffi_header_name occurs only at its definition. It is compiler-internal, not stdlib API.

### 117-952  net 836, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P52-1, G1-dead, 117-952): The whole C-direct shim synthesiser (v1 and v2 FFI shims, core forwarder body, protocol-dispatch shim, stdlib_proto_id_c and all their helpers) has no live caller. Only the typedef and header half of the file (lines 39-116 minus ffi_header_name) is used.
  - Evidence: A per-function grep over every .kai outside stage0/1 finds no external reference to any fn defined in 117-952. The only importers are driver_mono.kai (write_ffi_header) and ffi_layout_check.kai (emit_ffi_struct_typedefs). emit_c.kai no longer exists and the C path lives in kir_c_*.kai. Orphaned in other files after removal: ffi_ret_kind_of, ffi_ret_kind_of_reg, fixed_val_box_field, fixed_val_box_ctor, c_temp. Most imports of this file also become unused.
  - Defence: I ran a reachability closure inside the file from the four externally used entry points (emit_ffi_struct_typedefs, has_ffi_struct, ffi_header_text, write_ffi_header). Only those and the two struct-typedef helpers are live, all above line 117. git ls-files (docs excluded) shows no outside caller of any function in 117-952. The only importers are driver_mono.kai and ffi_layout_check.kai. Hits elsewhere (runtime_llvm.c, kir_lower_fns.kai, emit_shared_proto.kai) are comments. git log points to b904d4687, which deleted the AST-to-C lowering in favour of KIR. Not build-verified.
- **Claim** (X-named-once-1, G1-dead, 117-952): The whole AST-level FFI v1/v2 and protocol-dispatch shim emitter, including emit_kai_forwarder_body (named_once), is dead. The KIR backend prints these now (kir_c_prog_ffi.kai). Imports that become unused and the module doc also go. ffi_header_name is a separate finding.
  - Evidence: Reachability over stage2/compiler plus tests and tools: nothing outside this block calls any fn in it. Importers driver_mono.kai and ffi_layout_check.kai use only write_ffi_header and emit_ffi_struct_typedefs, both above line 117. The entry points emit_ffi_shim_body, emit_ffi_v2_shim_body, emit_proto_dispatch_shim_c and emit_kai_forwarder_body have no caller.
  - Defence: Defence failed. All 38 definitions in the range have no code reference outside it (git-tracked tree minus docs, including tools, stage2/tests, scripts). The only mentions are comments or doc strings (module doc line 6, kir_lower_fns, stage0/runtime_llvm.c). The two importers use only symbols above line 117. The C backend now prints from KIR (b904d4687). The module doc and imports need trimming. Not compile-checked.

## `stage2/compiler/emit_c_tcrec_scan.kai`

### 248-332  net 85, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P52-12, G1-dead, 248-332): tcrec_body_has_sentinel, tcrec_body_has_loop, tcrec_body_has_dropping_jump and the whole tcrec_scan_* cluster only call each other.
  - Evidence: grep over stage2, tools and tests finds no reference outside this file. The comment names emit_fn_body, which no longer exists. mark_is_jump in marks.kai becomes orphaned with it.
  - Defence: git grep over the whole tree shows no stage2 caller of tcrec_body_has_sentinel, _loop or _dropping_jump outside this file. The hits in stage1/compiler.kai are stage1's own separate definition. emit_fn_body now survives only in comments.
- **Claim** (X-named-once-9, G1-dead, 248-332): tcrec_body_has_sentinel, tcrec_body_has_loop, tcrec_body_has_dropping_jump and the whole tcrec_scan_* walker are dead. The comment claims emit_fn_body uses it.
  - Evidence: In stage2 none of the three entry points has a caller. stage1/compiler.kai has its own separate tcrec_body_has_sentinel.
  - Defence: No stage2 caller of the three entry points; stage1 has its own copy. The comment naming emit_fn_body is stale. tail_rewrite imports only the definitions above line 248. The perceus position audit does not scan this file.

## `stage2/compiler/emit_native_fn.kai`

### 68-68  net 1, risk low, dead-code
- **Claim** (P58-1, G1-dead, 68-68): `import compiler.ast_ids` is written twice.
  - Evidence: Lines 67 and 68 are identical.
  - Defence: Lines 67-68 are both `import compiler.ast_ids`. No tool depends on the repeat.
- **Second judge** (remove, net 1, risk low): `import compiler.ast_ids` appears twice in a row.

## `stage2/compiler/emit_native_term.kai`

### 775-778  net 4, risk low, dead-code
- **Claim** (P64-15, G1-dead, 775-778): The KProjBorrow arm is redundant: the following '_' arm reaches nemit_op through nemit_op_fx for this op.
  - Evidence: nemit_op_fx (692-712) sends every op other than KPerform, KResumeOp, KResume2Op and KCall to nemit_op(ctx, op, fx).
  - Defence: The following wildcard arm goes to nemit_op_fx, whose own wildcard calls nemit_op(ctx, op, fx) for KProjBorrow. The behaviour is identical. The comment only explains the redundant arm.
- **Second judge** (remove, net 4, risk low): For KProjBorrow the `_` arm calls nemit_op_fx, whose own `_` arm calls nemit_op(ctx, op, fx), the same call as the explicit arm.

## `stage2/compiler/emit_reuse.kai`

### 52-65  net 11, risk low, dead-code
- **Claim** (P64-3, G1-dead, 52-65): ast_decl and ast_ids are imported twice. ctor_ix, emit_shared_fv, emit_shared_proto, emit_shared_syms, local_names, perceus_reuse, unwind_clauses, util and written serve only the dead code.
  - Evidence: Lines 53-56 repeat the two imports. The surviving code (396-525) uses only Expr, Stmt, Arm, Decl, FnId and fnid_eq.
  - Defence: Checked definitions for the surviving code: Expr, Stmt, Arm and Pattern are in ast, Decl in ast_decl, FnId, fnid_eq and MkReuse* in ast_ids, and list_length is stdlib core. Keeping those three imports once, the other 11 lines are duplicates or serve only dead code.
- **Second judge** (remove, net 11, risk low): Two imports are exact duplicates. Outside emit_reuse only rd_scan_capable and rd_is_capable are used (kir_lower_fns), and they need none of the other nine modules. Those nine lines can only go together with the unreferenced C-text functions in the same file.

### 67-395  net 329, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P64-1, G1-dead, 67-395): All C-text reuse fragment helpers (cons_direct_binders, reuse_slot_decl, cons_*, rv_*, rd_donor_param, rd_donor_tmp) are leftovers of the removed AST-level C emitter. No module outside this file names them.
  - Evidence: The only importer is kir_lower_fns.kai, which uses just rd_scan_capable (line 104) and rd_is_capable (line 294). grep -rwn over all .kai, .sh, .py, .txt and Makefiles finds no other non-comment use; the rv_bind hits in refine_coerce.kai are a local of that file. Orphan candidates afterwards: c_raw_local (emit_shared_syms.kai); also check find_substring, reuse_is_cell and reuse_ctor_kinds.
  - Defence: Looped each of the file's 56 fn names through grep -rwn over the whole tree (excluding .md and comment lines). Outside this range and the donation block, only rd_scan_capable and rd_is_capable are used (kir_lower_fns.kai:104,294). The rv_bind hits are a local of refine_coerce.kai. These are compiler-module pub symbols, not stdlib API. rd_donor_param and rd_donor_tmp are used by 527-705, so remove together with P64-2. c_raw_local (emit_shared_syms) becomes an orphan.
- **Claim** (X-named-once-3, G1-dead, 67-299): AST C-emitter reuse fragments are dead: cons_direct_binders, cons_rest_bind, cons_untaken_drops, rv_untaken_slot_drops, cons_taken_clears, rv_fresh_from_temps, rv_slot_settles, rv_slot_leaf_dups and their helper chain (rv_taken_*, rv_temp_*, rv_cell_binds*, reuse_slot_decl).
  - Evidence: Each named_once row occurs only at its definition. Call-graph closure shows every other fn in the range is referenced only from within the dead set.
  - Defence: No reference to any definition in the range from outside the claimed dead ranges. rv_bind at 302 is outside the range and stays. The module doc needs rewording.
- **Claim** (X-named-once-4, G1-dead, 313-394): rv_cell_settle, rv_unique_kids, rv_slot_decref, rv_cell_leaf_dups, rv_cell_ptr, rv_cell_slot, rd_donor_param and rd_donor_tmp are orphaned by the dead fragments above and below.
  - Evidence: Their only callers are rv_slot_settles, rv_slot_leaf_dups, rd_donate and rd_tmp_decl, which are all dead.
  - Defence: All callers are inside the dead ranges. rd_donor_param and rd_donor_tmp are used only by the dead fragments in X-3 and X-5.

### 527-705  net 179, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P64-2, G1-dead, 527-705): The donation C-fragment generators (rd_param_suffix, rd_null_arg, rd_join_null_donor, rd_splice_param, rd_donate, rd_tmp_decl, rd_replace_first, rd_free_leftover, rd_wrap_body, rd_wrap_call, rd_splice_donor_arg, rd_last_rparen) have no caller outside this dead cluster.
  - Evidence: grep -rwn for each pub name finds only emit_reuse.kai; the KIR path carries donation as f.donor and RkDonorVariant instead.
  - Defence: The same per-name whole-tree grep finds no caller of any rd_* generator outside this file. The KIR path lowers donation through the donor flag and RkDonorVariant. kir.kai:553 still names emit_reuse_donate in a comment, which is already stale.
- **Claim** (X-named-once-5, G1-dead, 527-705): The AST-level reuse donation C fragments (rd_join_null_donor, rd_splice_param, rd_donate, rd_wrap_body, rd_wrap_call and helpers, rd_tmp_decl, rd_null_arg) have no caller.
  - Evidence: A repo grep finds these names only in this file and in docs/lane-experience notes.
  - Defence: No code callers, only docs/lane-experience mentions. Start moved to 527 so the 'C fragment generation' section header is not orphaned (the range runs to end of file). rd_is_capable above it stays.

## `stage2/compiler/emit_shared_alias.kai`

### 3-12  net 7, risk low, dead-code
- **Claim** (P64-8, G1-dead, 3-12): ast_build, ast_decl and ast_ids are imported twice; ast_build, core_types, desugar_rename and written serve only the dead rewriter. The line 1 header also needs to change to describe the ExprKind functor.
  - Evidence: Lines 7-9 repeat 4-6. map_expr_kind and the map_* helpers use only AST types.
  - Defence: Partly wrong claim: ast_build is still needed, because map_expr_kind calls surface_map, defined at ast_build.kai:183. Remove only the duplicate block (lines 7-9) and core_types, desugar_rename and written (10-12). Line 1 header needs rewriting.
- **Claim** (X-dups-compiler-1-18, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/emit_shared_alias.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 7, risk low): Three imports are exact duplicates. rewrite_alias_* and AliasMap have no references outside the file, and the live map_*_exprs functor uses nothing from ast_build, core_types, desugar_rename or written. The last four lines go together with the dead rewriter, and the header comment needs rewriting.

### 14-125  net 112, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P64-6, G1-dead, 14-125): AliasMap, the alias_map_* operations and rewrite_alias_decls/decl/expr/clauses/clause/opt_return/return have no user outside this file. rewrite_alias_decls, the entry point, has no caller at all.
  - Evidence: grep -rwn over every .kai finds these names only in emit_shared_alias.kai. The eight importers use map_expr_kind and the map_*_exprs functors. It was the pre-KIR emitter path.
  - Defence: grep over all .kai for AliasMap, alias_map_empty, push, lookup, disable_tag, may_tag, alias_find and rewrite_alias_* finds them only in this file. Importers use the map_* functor. git log points to the deleted AST-to-C lowering (b904d4687).
- **Claim** (X-named-once-6, G1-dead, 14-125): The alias-rewrite walker rooted at rewrite_alias_decls is dead, including the AliasMap type and its operations. Only the map_*_exprs helpers of this file are live. The module header needs rewording, and docs/effects-impl.md still names rewrite_alias_decls.
  - Evidence: rewrite_alias_decls has no caller. AliasMap and AM appear in no other module. Importers use map_expr_kind and its siblings.
  - Defence: The alias_map_* and rewrite_alias_* names have no code use outside this file's dead walker. All eight importers can only be using the map_* helpers. Header and some imports need trimming; docs/effects-impl.md is stale.
- **Claim** (X-dups-compiler-1-60, X1-duplicate, 94-101): Field-by-field Expr copy replacing only kind
  - Evidence: Use Expr { ...e, kind: X }.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: Read the range: only kind changes; spread is equivalent.

### 305-358  net 54, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P64-7, G1-dead, 305-358): rewrite_alias_kind is reachable only from the dead rewrite_alias_expr.
  - Evidence: grep -rwn rewrite_alias_kind finds only its definition and the call in rewrite_alias_expr (line 95).
  - Defence: rewrite_alias_kind is called only by the dead rewrite_alias_expr (grep over all .kai).
- **Claim** (X-named-once-7, G1-dead, 305-358): rewrite_alias_kind is the other half of the dead walker.
  - Evidence: It is called only by rewrite_alias_expr, which is called only from within the dead walker.
  - Defence: Reached only from rewrite_alias_expr in the dead walker.

## `stage2/compiler/emit_shared_fv.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P67-1, G1-dead, 6-7): Duplicate imports of compiler.ast_build and compiler.ast_ids.
  - Evidence: Lines 4-5 already import both.
  - Defence: Lines 4-5 already import ast_build and ast_ids; the repeats add nothing.
- **Second judge** (remove, net 2, risk low): emit_shared_fv.kai lines 6-7 repeat lines 4-5 exactly (ast_build, ast_ids).

### 45-49  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P67-3, G1-dead, 45-49): lam_symbol has no caller.
  - Evidence: A grep of the tree finds only the definition; callers use lam_symbol_at or lam_unit.
  - Defence: Searched stage2, tools, bin, stdlib and Makefiles: only the definition and prose comments (kir_lower_fns/walk/scalar, lams:221, worth updating). Range corrected: line 50 is the #[doc] of lam_locals and must stay.

## `stage2/compiler/emit_shared_lams.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P67-7, G1-dead, 7-9): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Lines 4-6 already import the three.
  - Defence: Lines 4-6 already import the three modules.
- **Claim** (X-dups-compiler-1-19, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/emit_shared_lams.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): emit_shared_lams.kai lines 7-9 repeat lines 4-6 exactly.

### 74-135  net 62, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P67-9, G1-dead, 74-135): Dead match fast-path cluster: arms_all_literal_or_wild, its _loop, arms_pbind_safe_for_fast_path and pat_is_unboxable_lit_or_wild, with their comments.
  - Evidence: arms_all_literal_or_wild and arms_pbind_safe_for_fast_path have no caller beyond their own recursion. The other two are reached only from arms_all_literal_or_wild. A repo grep outside these files finds no code use. uses_have_in_lam stays live through unbox.kai.
  - Defence: Searched the tree for all four names: only the definitions and their own recursion, with no string-built or test use. uses_have_in_lam lives elsewhere and stays.
- **Claim** (X-named-once-15, G1-dead, 74-135): The M5 switch fast-path predicates are dead: arms_all_literal_or_wild, its loop, arms_pbind_safe_for_fast_path and pat_is_unboxable_lit_or_wild.
  - Evidence: arms_all_literal_or_wild occurs only at its definition. The others are referenced only within this cluster or nowhere.
  - Defence: The four predicates reference only each other; no other code or script use. The switch fast path they guarded went with the AST emitter.

### 573-581  net 9, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P67-12, G1-dead, 573-581): op_args_only is only called by itself.
  - Evidence: A grep finds the definition and its recursive call; other hits are in docs/lane-experience files.
  - Defence: Only the definition and self-recursion; other hits are in docs/lane-experience files.

## `stage2/compiler/emit_shared_proto.kai`

### 155-162  net 8, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P68-2, G1-dead, 155-162): ffi_ret_kind_of is reachable only from emit_c_shims.emit_ffi_shim_body, which itself has no caller.
  - Evidence: The only call is emit_c_shims.kai:564, inside emit_ffi_shim_body (556). That name appears elsewhere only in the module doc at line 6.
  - Defence: The only caller is emit_c_shims.emit_ffi_shim_body, which has no caller (only its definition, the module doc and lane docs). Must be removed together with that dead function.

### 272-277  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P68-5, G1-dead, 272-277): pimpl_target_text has no caller.
  - Evidence: Only the definition; the hit in tools/baselines is a baseline entry, which would need removal with it.
  - Defence: No caller. tools/baselines/symid-written-readers/emit_shared_proto.kai__pimpl_target_text must be deleted in the same change: tools/symid-census/gate.py fails on stale rows.

### 350-390  net 41, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P68-7, G1-dead, 350-390): substring_eq, substring_eq_loop and find_substring are reachable only from dead code, and their comments are duplicated. The stdlib string_find already used by the compiler does this job.
  - Evidence: The only external call is rd_replace_first (emit_reuse.kai:615), whose only caller is rd_donate (emit_reuse.kai:583-604). A grep of stage2 and tools finds no caller of rd_donate.
  - Defence: substring_eq, its loop and find_substring are reached only from rd_replace_first, whose only caller rd_donate has none. The emit_reuse chain must go with them. Range starts at 350 to take the first copy of the duplicated comment.
- **Claim** (X-named-once-23, G1-dead, 350-389): find_substring, substring_eq and substring_eq_loop are orphaned by the dead rd_replace_first.
  - Evidence: The only external caller of find_substring is emit_reuse.kai rd_replace_first. The substring_eq pair serves only find_substring.
  - Defence: Only external caller is the dead rd_replace_first; no test uses them. Start moved to 350 to take the duplicated comment above substring_eq.

## `stage2/compiler/emit_shared_rows.kai`

### 12-12  net 1, risk low, dead-code
- **Claim** (P69-1, G1-dead, 12-12): Import of compiler.infer_state appears unused.
  - Evidence: A regex check found no fn, type or constructor of infer_state.kai used in this file. Not compile-checked.
  - Defence: A textual check of every identifier in the file against infer_state definitions and constructors found none. Not compile-checked.
- **Second judge** (remove, net 1, risk low): No fn, type, const or variant declared in infer_state is used in emit_shared_rows. Its transitive imports give no extra name that only this line would reach, and infer_state is still loaded via other modules. Not compiled to confirm.

### 17-17  net 1, risk low, dead-code
- **Claim** (P69-2, G1-dead, 17-17): Import of compiler.written appears unused.
  - Evidence: No written or written_text call in the file; the only 'written' is in a comment. An instance-only use was not compile-checked.
  - Defence: No written or written_text use and no interpolation; the only 'written' is in a comment. The Show impl is not evidently used. Not compile-checked.
- **Second judge** (remove, net 1, risk low): emit_shared_rows uses none of Written, written or written_text (the only 'written' is comment prose) and has no interpolation.

### 182-196  net 15, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P68-13, G1-dead, 182-196): find_effect_default_block and default_block_owner_mo have no caller.
  - Evidence: In code there are only the definitions. The one other mention in stage2 is prose in the emit_native_def.kai module doc (line 51), which needs updating.
  - Defence: Both pub functions have no caller in stage2, tools or tests. emit_native_def.kai:51 names find_effect_default_block in prose and needs updating.
- **Claim** (X-named-once-24, G1-dead, 182-196): default_block_owner_mo and find_effect_default_block are unused.
  - Evidence: default_block_owner_mo appears only here and in docs/lane-experience-issue-883.md. find_effect_default_block has no code caller.
  - Defence: No code caller. The emit_native_def.kai module doc (line 51) still says kir_lower resolves through find_effect_default_block, which is stale text to fix.

## `stage2/compiler/emit_shared_syms.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P69-3, G1-dead, 6-7): Duplicate imports of ast_decl and ast_ids.
  - Evidence: Lines 4-5 already import both.
  - Defence: Lines 4-5 already import both.
- **Second judge** (remove, net 2, risk low): emit_shared_syms.kai lines 6-7 repeat lines 4-5.

### 67-73  net 7, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P69-5, G1-dead, 67-73): c_user_entry_label has no caller.
  - Evidence: A grep of the tree finds only the definition.
  - Defence: No caller; kir_lower_calls.kai:627 and 708 build the _kai_..._entry label inline. Range starts at 67 to take the whole comment. Its label-namespace safety note could move to those sites.
- **Claim** (X-named-once-25, G1-dead, 67-72): c_user_entry_label is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence; no script checks this symbol.

### 114-115  net 2, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P69-6, G1-dead, 114-115): c_raw_local is used only inside a dead chain in emit_reuse.kai.
  - Evidence: The only use is emit_reuse.rv_bind (304), reached from rv_cell_binds_loop and rv_cell_binds; rv_cell_binds has no caller other than the loop's own recursion.
  - Defence: Used only by emit_reuse.rv_bind, reached from rv_cell_binds, which has no outside caller. Must go with that dead chain.

### 117-125  net 9, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-26, G1-dead, 117-125): c_alias_id, c_eff_label and c_temp are dead. c_temp is used only by the dead emit_c_shims block.
  - Evidence: The first two occur once in the tree. c_temp callers are all inside the dead dispatch-shim code.
  - Defence: c_alias_id and c_eff_label are unused. c_temp's only caller is at emit_c_shims.kai:754, inside the dead block, so it must go with or after X-1.
- **Claim** (P69-7, G1-dead, 117-123): c_alias_id and c_eff_label have no caller.
  - Evidence: A grep of the tree finds only the definitions.
  - Defence: Neither function is called; the C emitters build KAI_EFF text through their own kfx_label.

### 196-201  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P69-8, G1-dead, 196-201): variant_has_primitive_slot is only called by itself.
  - Evidence: A grep finds the definition and its recursive call; other hits are in docs/lane-experience files.
  - Defence: Only self-recursive; other hits are lane docs.

### 476-480  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P69-11, G1-dead, 476-480): evar_kinds has no caller.
  - Evidence: A grep of the tree finds only the definition.
  - Defence: No caller in stage2, tools or tests.
- **Claim** (X-named-once-27, G1-dead, 476-479): evar_kinds is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/emit_tcrec_live.kai`

### 29-29  net 1, risk low, dead-code
- **Claim** (P69-12, G1-dead, 29-29): Duplicate import of compiler.ast_ids.
  - Evidence: Line 28 already imports it.
  - Defence: Duplicate of line 28.
- **Second judge** (remove, net 1, risk low): emit_tcrec_live.kai line 29 repeats line 28.

### 35-35  net 1, risk low, dead-code
- **Claim** (P69-13, G1-dead, 35-35): Import of compiler.written appears unused.
  - Evidence: No written or written_text reference in the file. Not compile-checked.
  - Defence: No written or written_text reference and no interpolation in the file. Not compile-checked.
- **Second judge** (remove, net 1, risk low): No use of Written, written or written_text in emit_tcrec_live, and no interpolation. written.kai declares only those plus a Show impl.

### 43-48  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P69-14, G1-dead, 43-48): tcl_is_scr is used only by the dead tcl_scr_count_loop.
  - Evidence: The one use is line 110.
  - Defence: Used only by tcl_scr_count_loop, which is dead (P69-16); remove together.
- **Claim** (X-named-once-19, G1-dead, 43-47): tcl_is_scr is orphaned by tcl_scr_count_loop.
  - Evidence: Its only caller is the dead loop.
  - Defence: Only caller is the dead tcl_scr_count_loop.

### 99-112  net 14, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-18, G1-dead, 99-111): tcl_scr_count, its loop and tcl_cname are dead.
  - Evidence: tcl_scr_count occurs only at its definition. tcl_cname is called only by the dead tcl_goto_release.
  - Defence: tcl_scr_count has no caller; tcl_cname is used only by the dead tcl_goto_release.
- **Claim** (P69-15, G1-dead, 99-104): tcl_cname is used only by the dead C release printer tcl_goto_release.
  - Evidence: The one use is line 218; kir_lower uses tcl_reg and tcl_unw_reg directly.
  - Defence: Used only by tcl_goto_release, which serves only the dead tcl_goto_drops and tcl_exit_drops. Remove with P69-17 and P69-19.
- **Claim** (P69-16, G1-dead, 105-112): tcl_scr_count and its loop have no caller.
  - Evidence: A grep finds only the definition and the loop it calls.
  - Defence: No caller outside its own loop.

### 211-220  net 10, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P69-17, G1-dead, 211-220): tcl_goto_drops, a C-string release printer, has no caller, and tcl_goto_release serves only it and the equally dead tcl_exit_drops.
  - Evidence: A grep finds no use of tcl_goto_drops; tcl_goto_entries stays live through kir_lower_arms.kai.
  - Defence: tcl_goto_drops has no caller; tcl_goto_release is otherwise used only by tcl_exit_drops, so P69-19 must go too. tools/perceus-position-audit.sh scans this file only for EDispatchPipe walkers, which is unaffected.
- **Claim** (X-named-once-20, G1-dead, 211-219): tcl_goto_drops and tcl_goto_release are dead.
  - Evidence: tcl_goto_drops occurs only at its definition. tcl_goto_release is called only by it and by tcl_exit_drops, also dead.
  - Defence: The KIR lowering calls tcl_goto_entries and tcl_exit_entries directly, never the C-text releasers.

### 275-277  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P69-18, G1-dead, 275-277): tcl_has_bang has no caller.
  - Evidence: A grep of the tree finds only the definition.
  - Defence: No caller in the tree.
- **Claim** (X-named-once-21, G1-dead, 275-276): tcl_has_bang is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence in the tree.

### 281-285  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P69-19, G1-dead, 281-285): tcl_exit_drops has no caller.
  - Evidence: A grep finds only the definition; tcl_exit_entries stays live through kir_lower_exits.kai.
  - Defence: No caller; tcl_exit_entries stays live through kir_lower_exits.kai.
- **Claim** (X-named-once-22, G1-dead, 281-284): tcl_exit_drops is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence; kir_lower_exits uses tcl_exit_entries instead.

## `stage2/compiler/enc_unit.kai`

### 40-44  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-14, G1-dead, 40-44): enc_fn_id is orphaned by frame_slot_here.
  - Evidence: Its only caller is effect_instance.kai:571.
  - Defence: Only caller is the dead frame_slot_here.

## `stage2/compiler/evidence_scan.kai`

### 23-25  net 3, risk low, dead-code
- **Claim** (P70-15, G1-dead, 23-25): Duplicate imports of compiler.ast_build, ast_decl and ast_ids.
  - Evidence: The same three are imported at lines 17, 18 and 20.
  - Defence: Exact duplicates of the imports at lines 17, 18 and 20.
- **Second judge** (remove, net 3, risk low): evidence_scan.kai lines 23-25 repeat the imports of ast_build, ast_decl and ast_ids.

## `stage2/compiler/exhaust.kai`

### 13-13  net 1, risk low, dead-code
- **Claim** (P70-17, G1-dead, 13-13): Duplicate `import compiler.ast_ids`.
  - Evidence: Line 12 is identical.
  - Defence: Line 12 is the same import (checked with grep).
- **Second judge** (remove, net 1, risk low): exhaust.kai imports ast_ids on lines 12 and 13.

## `stage2/compiler/expr_positions.kai`

### 43-43  net 1, risk low, dead-code
- **Claim** (P70-23, G1-dead, 43-43): Duplicate `import compiler.ast_build`.
  - Evidence: Line 42 is identical.
  - Defence: Line 42 is the same import (checked with grep).
- **Claim** (X-dups-compiler-2-37, G1-dead, 43-43): `import compiler.ast_build` appears twice.
  - Evidence: Lines 42 and 43 are identical.
  - Defence: Lines 42 and 43 are the same import compiler.ast_build.
- **Second judge** (remove, net 1, risk low): expr_positions.kai imports ast_build on lines 42 and 43.

## `stage2/compiler/ffi_shape.kai`

### 20-20  net 1, risk low, dead-code
- **Claim** (P73-3, G1-dead, 20-20): `import compiler.written` is unused.
  - Evidence: written.kai declares only Written, written and written_text; none of them occurs in ffi_shape.kai. Not verified by compiling.
  - Defence: The only Written-related hit is the DrWritten constructor, which needs no import: core_types, json_shape and parse_fns use it without importing written. There is no string interpolation in the file. On a scratch copy with this import deleted, kai check of a probe importing ffi_shape and fiber_cross finished with no errors.
- **Second judge** (remove, net 1, risk low): ffi_shape uses no name from compiler.written ('written' appears only in prose).

### 153-155  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-47, G1-dead, 153-155): ffi_struct_desc is unused. struct_desc stays.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/fiber_cross.kai`

### 16-16  net 1, risk low, dead-code
- **Claim** (P73-4, G1-dead, 16-16): `import compiler.written` is unused.
  - Evidence: written.kai declares only Written, written and written_text; none of them occurs in fiber_cross.kai. Not verified by compiling.
  - Defence: No use of Written, written or written_text, and no interpolation in fiber_cross.kai. Same scratch kai check with the import deleted finished with no errors.
- **Second judge** (remove, net 1, risk low): fiber_cross uses no name from compiler.written and has no interpolation.

## `stage2/compiler/fmt.kai`

### 19-20  net 2, risk low, dead-code
- **Claim** (P73-1, G1-dead, 19-20): `import compiler.ast_decl` and `import compiler.ast_ids` repeat lines 17-18.
  - Evidence: Lines 17-20 read ast_decl, ast_ids, ast_decl, ast_ids.
  - Defence: Read lines 17-20: ast_decl and ast_ids are imported twice. A repeated import adds no name and no ordering constraint.
- **Second judge** (remove, net 2, risk low): fmt.kai lines 19-20 repeat lines 17-18.

### 651-652  net 1, risk low, dead-code
- **Claim** (P73-15, G1-dead, 651-652): `let s4 = s3b` is a pure rename.
  - Evidence: s3b is used only to initialise s4.
  - Defence: s4 = s3b is a pure rename; s3b has no other use.
- **Second judge** (remove, net 1, risk low): let s4 = s3b is a pure rename, and s3b has no other use. Bind s4 directly.

## `stage2/compiler/fmt_expr.kai`

### 11-12  net 2, risk low, dead-code
- **Claim** (P73-2, G1-dead, 11-12): `import compiler.ast_build` and `import compiler.ast_ids` repeat lines 9-10.
  - Evidence: Lines 9-12 read ast_build, ast_ids, ast_build, ast_ids.
  - Defence: Lines 11-12 repeat lines 9-10 exactly. No defence found.
- **Second judge** (remove, net 2, risk low): Lines 11-12 are exact repeats of the imports on lines 9-10 of fmt_expr.kai.

## `stage2/compiler/fmt_form.kai`

### 7-7  net 1, risk low, dead-code
- **Claim** (P76-1, G1-dead, 7-7): `import compiler.ast_ids` is written twice.
  - Evidence: Lines 6 and 7 are identical.
  - Defence: Lines 6 and 7 are the same `import compiler.ast_ids`. No registry or generator was seen to depend on the repeat.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported twice on consecutive lines.

## `stage2/compiler/fn_index.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P76-24, G1-dead, 6-7): `import compiler.ast_decl` and `import compiler.ast_ids` are repeated.
  - Evidence: Lines 6-7 duplicate lines 4-5.
  - Defence: Lines 6-7 repeat the imports on lines 4-5.
- **Second judge** (remove, net 2, risk low): Exact repeated imports of ast_decl and ast_ids.

## `stage2/compiler/front_chain.kai`

### 52-84  net 2, risk low, dead-code
- **Claim** (P79-20, G1-dead, 52-84): The ScopeRun.qt field is written (line 81) and declared (line 56) but never read.
  - Evidence: grep for ScopeRun and `.qt` across stage2/compiler finds only the declaration and construction. driver_scope reads eff, scoped, ts_coll, post and qualified, and core_front reads qualified.
  - Defence: No `.qt` field read anywhere in the compiler. The only consumers of scope_segments are core_front (.qualified) and driver_scope. The `qt` seen there is a callback parameter. ScopeRun is pub(pkg).
- **Second judge** (remove, net 2, risk low): No reader of ScopeRun.qt: driver_scope reads the other fields and core_front reads .qualified. Drop the field declaration and initializer only; the local qt is still used.

## `stage2/compiler/fwd_inline.kai`

### 25-26  net 2, risk low, dead-code
- **Claim** (P79-21, G1-dead, 25-26): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 23-24 already import both.
  - Defence: Read the import block: ast_decl and ast_ids are each imported twice in a row.
- **Second judge** (remove, net 2, risk low): Exact repeated imports of ast_decl and ast_ids.

## `stage2/compiler/handler_alias.kai`

### 8-10  net 3, risk low, dead-code
- **Claim** (P79-22, G1-dead, 8-10): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Lines 5-7 already import all three.
  - Defence: ast_build, ast_decl and ast_ids are already imported on the three lines above.
- **Claim** (X-dups-compiler-1-20, G1-dead, 8-10): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/handler_alias.kai:5
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 8-10 repeat the ast_build, ast_decl and ast_ids imports on lines 5-7.

## `stage2/compiler/hole_scope.kai`

### 16-16  net 1, risk low, dead-code
- **Claim** (P79-27, G1-dead, 16-16): The import of compiler.diag_type_text appears unused.
  - Evidence: None of the pub functions or types declared in diag_type_text.kai appears in hole_scope.kai. Not confirmed by a build.
  - Defence: Resolved every external name in hole_scope to its defining module (infer_env, infer_env_exhaust, handler_alias, ast_ids, symtab). None is in diag_type_text, which declares no impls, and other modules still import it. Not confirmed by a build.
- **Second judge** (remove, net 1, risk low): hole_scope uses no name defined in diag_type_text. The names it uses come from ast_ids, symtab, infer_env and infer_env_exhaust, which it imports directly, and diag_type_text declares no impls of its own.

## `stage2/compiler/home_dup.kai`

### 24-25  net 2, risk low, dead-code
- **Claim** (P79-29, G1-dead, 24-25): Duplicate imports of ast_decl and ast_ids.
  - Evidence: Lines 22-23 already import both.
  - Defence: Lines 22-23 already import ast_decl and ast_ids.
- **Second judge** (remove, net 2, risk low): Exact repeated imports of ast_decl and ast_ids.

## `stage2/compiler/impl_identity.kai`

### 25-26  net 2, risk low, dead-code
- **Claim** (P79-32, G1-dead, 25-26): Duplicate imports of ast_decl and ast_ids.
  - Evidence: Lines 23-24 already import both.
  - Defence: ast_decl and ast_ids are already imported on lines 23-24.
- **Second judge** (remove, net 2, risk low): Exact repeated imports of ast_decl and ast_ids.

## `stage2/compiler/index_coll.kai`

### 14-15  net 2, risk low, dead-code
- **Claim** (P82-3, G1-dead, 14-15): Duplicate imports of compiler.ast_build and compiler.ast_ids.
  - Evidence: Lines 12-13 already import both; lines 14-15 repeat them.
  - Defence: Lines 14-15 repeat the imports on lines 12-13 (ast_build, ast_ids). I read the header and found nothing that depends on the repetition.
- **Second judge** (remove, net 2, risk low): Exact repeated imports of ast_build and ast_ids.

## `stage2/compiler/infer_apply.kai`

### 7-8  net 2, risk low, dead-code
- **Claim** (P82-4, G1-dead, 7-8): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 5-6 already import both; lines 7-8 repeat them.
  - Defence: Lines 7-8 repeat the imports on lines 5-6 (ast_decl, ast_ids).
- **Second judge** (remove, net 2, risk low): Exact repeated imports of ast_decl and ast_ids.

## `stage2/compiler/infer_call_labels.kai`

### 14-14  net 1, risk low, dead-code
- **Claim** (P85-5, G1-dead, 14-14): Unused import `compiler.unit_walk`.
  - Evidence: None of unit_walk.kai's public names occurs in the file. Not verified by compiling.
  - Defence: No pub name of unit_walk occurs in infer_call_labels. Not compiled.
- **Second judge** (remove, net 1, risk low): infer_call_labels mentions none of unit_walk's pub(pkg) names. Imports merge into one unit (import_unit.kai header), and many other files import unit_walk, so the module still loads.

## `stage2/compiler/infer_calls.kai`

### 11-11  net 1, risk low, dead-code
- **Claim** (P85-6, G1-dead, 11-11): Unused import `compiler.unit_walk`.
  - Evidence: None of unit_walk.kai's public names occurs in the file. Not verified by compiling.
  - Defence: No pub name of unit_walk occurs in infer_calls. Not compiled.
- **Second judge** (remove, net 1, risk low): infer_calls uses no unit_walk pub(pkg) name. The module still enters the unit through many other importers.

### 18-18  net 1, risk low, dead-code
- **Claim** (P85-7, G1-dead, 18-18): Unused import `compiler.diag_type_text`.
  - Evidence: No public fn or type of diag_type_text.kai occurs in the file body. Not verified by compiling.
  - Defence: No pub name or constructor of diag_type_text occurs in infer_calls, and the module has no impls. Not compiled.
- **Second judge** (remove, net 1, risk low): A word-level scan of all diag_type_text pub/pub(pkg) names finds no use in infer_calls. Dozens of other files import the module.

## `stage2/compiler/infer_clause_holes.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P85-2, G1-dead, 9-11): `compiler.ast_build`, `compiler.ast_decl` and `compiler.ast_ids` are imported a second time.
  - Evidence: Lines 6-8 already import the same three modules.
  - Defence: Lines 9-11 repeat lines 6-8 exactly.
- **Claim** (X-dups-compiler-1-21, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/infer_clause_holes.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 repeat lines 6-8 exactly (ast_build, ast_decl, ast_ids).

### 20-20  net 1, risk low, dead-code
- **Claim** (P85-3, G1-dead, 20-20): Unused import `compiler.unit_walk`.
  - Evidence: No public fn or type of unit_walk.kai (map_units_*, UAliasEntry/UAE, collect_unit_alias_table, expand_unit_aliases_decls) occurs in the file. `unit_canon` comes from infer_unit_tables. Checked by name search, not by compiling.
  - Defence: Script over every pub fn, type and constructor of unit_walk found none in the file body, and the module has no impls. Not compiled. Other modules still pull unit_walk in.
- **Second judge** (remove, net 1, risk low): No unit_walk name is used in infer_clause_holes, and the module has many other importers.

### 24-24  net 1, risk low, dead-code
- **Claim** (P85-4, G1-dead, 24-24): Unused import `compiler.infer_glue`.
  - Evidence: A name search of infer_glue.kai's public functions and types against the file body matches nothing. Not verified by compiling.
  - Defence: None of the pub names or constructors of infer_glue occurs in the body, and the module has no impls. Not compiled.
- **Second judge** (remove, net 1, risk low): A scan of infer_glue's pub/pub(pkg) types, constructors and fns finds no use in infer_clause_holes. infer_glue is imported by many other files.

### 766-798  net 33, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P85-1, G1-dead, 766-798): `real_c_lit` and its private helper `real_lit_is_float_typed` have no caller. The doc claims it is a 'typer entry point invoked by the driver'.
  - Evidence: grep -rnw real_c_lit over the repo finds only the definition and historical notes under docs/lane-experience-*. The helper is called only by real_c_lit and itself.
  - Defence: grep -rnw over the whole tree finds only the definition and docs/lane-experience history. It is pub in a compiler module, not stdlib; no tool or test imports it for this symbol. The 'invoked by the driver' doc is false.

## `stage2/compiler/infer_coalesce.kai`

### 11-11  net 1, risk low, dead-code
- **Claim** (P85-8, G1-dead, 11-11): Unused import `compiler.diag_type_text`.
  - Evidence: No public fn or type of diag_type_text.kai occurs in the file. `st_ty_text` comes from infer_handle_walk. Not verified by compiling.
  - Defence: No pub name of diag_type_text occurs in infer_coalesce. Not compiled.
- **Second judge** (remove, net 1, risk low): infer_coalesce uses no diag_type_text pub/pub(pkg) name, and the module has many other importers.

## `stage2/compiler/infer_dump.kai`

### 11-12  net 2, risk low, dead-code
- **Claim** (P88-10, G1-dead, 11-12): compiler.ast_decl and compiler.ast_ids are imported twice.
  - Evidence: Lines 9-10 import the same modules.
  - Defence: Exact repeat of the imports on lines 9-10.
- **Second judge** (remove, net 2, risk low): infer_dump lines 11-12 repeat lines 9-10 exactly (ast_decl, ast_ids).

## `stage2/compiler/infer_env.kai`

### 17-17  net 1, risk low, dead-code
- **Claim** (P88-19, G1-dead, 17-17): Unused import compiler.unit_walk.
  - Evidence: No map_units_*, unit alias or UAE symbol (the module's exports) appears in infer_env.kai.
  - Defence: infer_env.kai uses none of unit_walk's exports (map_units_*, UAE, collect_unit_alias_table, expand_unit_aliases_decls). Every other module that uses them imports unit_walk itself. unit_named is defined locally.
- **Second judge** (remove, net 1, risk low): infer_env uses no unit_walk name, and the module has many other importers.

## `stage2/compiler/infer_fuse_arith.kai`

### 19-19  net 1, risk low, dead-code
- **Claim** (P94-1, G1-dead, 19-19): Unused `import compiler.unit_walk`.
  - Evidence: unit_walk.kai exports only map_units_*, UAliasEntry, collect_unit_alias_table and expand_unit_aliases_decls. None of them appears in this file.
  - Defence: Checked every unit_walk export (map_units_*, UAE/UAliasEntry, collect_unit_alias_table, expand_unit_aliases_decls) against the file: no use. unit_canon and unit_is_one come from infer_unit_tables. unit_walk's own imports are reachable through other imports here, and about 30 infer_* files carry the same split leftover.
- **Second judge** (remove, net 1, risk low): infer_fuse_arith uses no unit_walk name, and the module has many other importers.

## `stage2/compiler/infer_glue.kai`

### 13-13  net 1, risk low, dead-code
- **Claim** (P94-9, G1-dead, 13-13): Unused `import compiler.unit_walk`.
  - Evidence: No unit_walk export (map_units_*, unit alias functions) is referenced in the file.
  - Defence: No unit_walk export is referenced in infer_glue.kai. The same split leftover as P94-1.
- **Second judge** (remove, net 1, risk low): infer_glue uses no unit_walk name, and many other files import unit_walk.

### 66-142  net 67, risk low, dead-code
- **Claim** (P94-11, A1-speculative, 66-142): A full 64-line type mangler exists only to turn 12 primitive constructors into their names. All composite arms are dead. A literal string list serves primitive_type_names.
  - Evidence: The only non-recursive call of inf_mangle_ty is line 142, `map(inf_primitive_tys(), ...)`. Real mangling lives in desugar_mangle.mangle_ty_in and monomorph_mangle.mono_mangle_ty. A comment at infer_unit_tables.kai:143 names inf_mangle_ty and would need an update.
  - Defence: The only non-recursive call maps the 12 primitives, so the composite arms never run. primitive_type_names has one consumer (infer_name_collisions.kai:534), and a literal string list keeps the single-source comment. Removal also requires deleting tools/baselines/symid-written-readers/infer_glue.kai__inf_mangle_ty (symid-census gate) and updating the comment at infer_unit_tables.kai:143.
- **Second judge** (remove, net 67, risk low): inf_mangle_ty is private and its only external entry is primitive_type_names, which feeds it the 12 nullary primitives, so all composite arms are unreachable. A literal list of the same names in the same order replaces lines 66-143. The comment at infer_unit_tables.kai:143 that names inf_mangle_ty needs updating.
- **Second judge** (remove, net 68, risk low): inf_mangle_ty is used only by primitive_type_names, over 12 nullary constructors, so a literal string list gives identical output. The exhaustive-match value is already covered by mangle_ty_in in desugar_mangle.kai, which still breaks on a new Ty constructor. Also delete the tools/baselines/symid-written-readers/infer_glue.kai__inf_mangle_ty entry (stale otherwise) and fix the mention in infer_unit_tables.kai:143.
- **Second judge** (remove, net 67, risk low): inf_mangle_ty has one external caller, primitive_type_names, which passes only the 12 primitive constructors, so the composite arms never run. A literal list in the same order yields identical strings; the replacement is about 10 lines for 77. The exhaustive match protects no live behaviour, since mono_mangle_ty still matches Ty exhaustively. Keep the 'extend this list' comment and reword the mention of inf_mangle_ty in infer_unit_tables.kai:143.

## `stage2/compiler/infer_handle_walk.kai`

### 15-15  net 1, risk low, dead-code
- **Claim** (P94-14, G1-dead, 15-15): Unused `import compiler.unit_walk`.
  - Evidence: No unit_walk export is referenced in the file.
  - Defence: No unit_walk export is referenced in infer_handle_walk.kai.
- **Second judge** (remove, net 1, risk low): infer_handle_walk uses no unit_walk name, and the module has many other importers.

## `stage2/compiler/infer_head_dispatch.kai`

### 10-12  net 3, risk low, dead-code
- **Claim** (P97-1, G1-dead, 10-12): ast_build, ast_decl and ast_ids are imported twice.
  - Evidence: Lines 7-9 already import the same three modules.
  - Defence: Read the header: lines 10-12 repeat the ast_build, ast_decl and ast_ids imports of 7-9. A repeated import adds nothing, and the script and baseline search found nothing that depends on it.
- **Claim** (X-dups-compiler-1-22, G1-dead, 10-12): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/infer_head_dispatch.kai:7
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 10-12 repeat the imports on lines 7-9 exactly.

### 642-654  net 13, risk low, dead-code
- **Claim** (P97-4, D1-impossible, 642-654): join_modules_for_diag and join_modules_acc serve only the unreachable HLAmbiguous diagnostic. The comment also promises an Oxford comma ('`a`, `b`, and `c`') that the code does not emit.
  - Evidence: Only caller is infer_ops.kai:382 inside pipe_ambiguous_msg, reached only from the HLAmbiguous arm (see P97-3). Removing it needs that caller removed as well.
  - Defence: The only caller is pipe_ambiguous_msg (infer_ops.kai:382), reached only from the unreachable HLAmbiguous arm. The other hits are docs/lane-experience history. tools/baselines has no entry for either function. Remove together with P97-3.
- **Second judge** (remove, net 13, risk low): The only caller is `pipe_ambiguous_msg`, reached only through the unreachable HLAmbiguous arm. Remove together with K1271; the count excludes that function.

## `stage2/compiler/infer_holes_json.kai`

### 14-15  net 2, risk low, dead-code
- **Claim** (P97-2, G1-dead, 14-15): ast_decl and ast_ids are imported twice.
  - Evidence: Lines 12-13 already import both.
  - Defence: Read the header: ast_decl and ast_ids are imported at 12-13 and again at 14-15. No reason for the repeat was found.
- **Second judge** (remove, net 2, risk low): The `ast_decl` and `ast_ids` imports are repeated verbatim.

## `stage2/compiler/infer_ops.kai`

### 9-10  net 2, risk low, dead-code
- **Claim** (P103-2, G1-dead, 9-10): Duplicate imports of compiler.ast_build and compiler.ast_ids.
  - Evidence: Lines 7-8 already import both modules; lines 9-10 repeat them verbatim.
  - Defence: Lines 9-10 repeat 'import compiler.ast_build' and 'import compiler.ast_ids' from lines 7-8 verbatim. I read the import block and found no ordering or re-export effect that would need the repeat. Not compile-checked.
- **Second judge** (remove, net 2, risk low): The `ast_build` and `ast_ids` imports are repeated.

## `stage2/compiler/infer_state.kai`

### 828-834  net 7, risk low, dead-code
- **Claim** (X-named-once-33, G1-dead, 828-834): The Walker.check_elems field is read only by the dead w_check_elems.
  - Evidence: grep for check_elems shows the field, the dead accessor, the stub and the installer only.
  - Defence: The field is read only by the dead accessor. The record literals at 888 and infer_synth.kai:1420 must be edited too.
- **Second judge** (remove, net 11, risk low): w_check_elems has no callers and is the field's only reader. Remove the field, the walker_unset stub and the installer line in infer_synth together with w_check_elems, whose own lines are not counted here. check_list_elems_against stays, as it is called directly.

### 869-877  net 9, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-passthrough-1, G1-dead, 869-877): w_check_elems has no caller. With it, the Walker field check_elems (828-834), its panic stub (888-890) and the installer line stage2/compiler/infer_synth.kai:1420 are dead too.
  - Evidence: grep -w w_check_elems over stage2 and tools finds only the definition. The only read of .check_elems is line 877. check_list_elems_against is called directly at infer_synth.kai:96.
  - Defence: grep -w over the whole tree finds only the definition of w_check_elems. The check_elems field is read only there; synth calls check_list_elems_against directly. The field, stub and installer line can go too.
- **Claim** (X-named-once-32, G1-dead, 869-877): w_check_elems is unused, so the Walker.check_elems field, its walker_unset stub and the walker() entry in infer_synth.kai:1420 are dead too.
  - Evidence: w_check_elems occurs once. st.walk.check_elems is read only there; infer_synth.kai:96 calls check_list_elems_against directly.
  - Defence: w_check_elems has no caller. It goes together with the field, the stub at 888-890 and the installer line in infer_synth.kai.

### 999-1003  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-34, G1-dead, 999-1003): st_refine_diag is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/infer_tparam_escape.kai`

### 18-18  net 1, risk low, dead-code
- **Claim** (P112-9, G1-dead, 18-18): Unused import compiler.unit_walk.
  - Evidence: No pub name of unit_walk appears in the file outside comments and imports. It survives the warning gate because unit_walk carries #[derive(BinSerialize)], and import_uses.kai never reports a module that declares impls. Not build-verified.
  - Defence: No pub name of unit_walk appears in the file. I removed all the cited imports in a scratch copy of stage2 and ran `kai check main.kai` (kai 0.210.2): clean. The kaic1 bootstrap was not run.
- **Second judge** (remove, net 1, risk low): No name declared by compiler.unit_walk is used in the file; UnitExprT comes from ast_ids.

## `stage2/compiler/infer_unify_rows.kai`

### 3-3  net 1, risk low, dead-code
- **Claim** (P112-10, G1-dead, 3-3): Unused import compiler.diag.
  - Evidence: No pub name of diag appears in the file. diag has derive impls, so import_uses.kai treats it as silent and never warns. Not build-verified.
  - Defence: No pub name of diag is used in the file. import_uses.kai stays silent for modules with impls. A scratch copy without the import passes `kai check main.kai`.
- **Second judge** (remove, net 1, risk low): No name declared by compiler.diag is used in infer_unify_rows.

### 8-8  net 1, risk low, dead-code
- **Claim** (P112-11, G1-dead, 8-8): Unused import compiler.symtab.
  - Evidence: No pub name of symtab appears in the file. symtab has derive impls, so the unused-import warning is suppressed. Not build-verified.
  - Defence: No pub name of symtab is used in the file. A scratch copy without the import passes `kai check main.kai`.
- **Second judge** (remove, net 1, risk low): No name declared by compiler.symtab is used in infer_unify_rows; SymId comes from ast_ids.

## `stage2/compiler/infer_union_dispatch.kai`

### 10-10  net 1, risk low, dead-code
- **Claim** (P112-25, G1-dead, 10-10): Unused import compiler.symtab.
  - Evidence: No pub name of symtab appears in the file. symtab has derive impls, so import_uses.kai does not warn. Not build-verified.
  - Defence: No pub name of symtab is used in the file. A scratch copy without the import passes `kai check main.kai`.
- **Second judge** (remove, net 1, risk low): No name declared by compiler.symtab is used in infer_union_dispatch.

## `stage2/compiler/infer_unit_habitant.kai`

### 11-11  net 1, risk low, dead-code
- **Claim** (P112-26, G1-dead, 11-11): compiler.ast_ids is imported twice.
  - Evidence: Lines 10 and 11 are identical.
  - Copy that stays: stage2/compiler/infer_unit_habitant.kai:10
  - Defence: Exact duplicate of line 10. A scratch copy with one removed type-checks.
- **Second judge** (remove, net 1, risk low): Identical import line on lines 10 and 11.

### 15-16  net 2, risk low, dead-code
- **Claim** (P112-27, G1-dead, 15-16): Unused imports compiler.infer_glue and compiler.infer_env.
  - Evidence: No pub name of either appears in the file outside comments, doc strings and imports. Both carry derive impls, which silences the unused-import warning. Not build-verified.
  - Defence: No pub name of infer_glue or infer_env is used (the only textual hit, `tab`, is not a reference to them). A scratch copy without them passes `kai check main.kai`.
- **Second judge** (remove, net 2, risk low): No name or field declared by infer_glue or infer_env is used in infer_unit_habitant; the overlapping type names are declared elsewhere.

### 18-20  net 3, risk low, dead-code
- **Claim** (P112-28, G1-dead, 18-20): Unused imports compiler.infer_state, compiler.infer_env_exhaust and compiler.diag_type_text.
  - Evidence: No pub name of any of the three appears in the file. All carry derive impls, which silences the warning. Not build-verified.
  - Defence: No real reference to infer_state, infer_env_exhaust or diag_type_text. A scratch copy without them passes `kai check main.kai`.
- **Second judge** (remove, net 3, risk low): No name or field declared by infer_state, infer_env_exhaust or diag_type_text is used in the file.

## `stage2/compiler/infer_unit_tables.kai`

### 7-7  net 1, risk low, dead-code
- **Claim** (P115-1, G1-dead, 7-7): Duplicate `import compiler.ast_ids`.
  - Evidence: Lines 6 and 7 are identical.
  - Defence: Read the header: lines 6 and 7 are the same import. Nothing in the tree depends on a repeated import.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported on two consecutive lines.

### 642-645  net 4, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P115-2, G1-dead, 642-645): `opt_ty_or` and `opt_row_or` are pub(pkg) wrappers over `??` with no caller.
  - Evidence: grep -rn over stage2 (excluding build) finds only the two definitions.
  - Defence: Whole-tree grep -w for opt_ty_or and opt_row_or finds only the definitions. They are compiler-internal pub(pkg), not stdlib API.
- **Claim** (X-named-once-35, G1-dead, 642-644): opt_ty_or and opt_row_or are unused wrappers over ??.
  - Evidence: Each name occurs once in the tree.
  - Defence: Unused wrappers over ??.

### 810-811  net 2, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P115-3, G1-dead, 810-811): `opt_labels_or` is a pub(pkg) wrapper over `??` with no caller.
  - Evidence: grep over stage2 finds only the definition at line 810.
  - Defence: Whole-tree grep finds only the definition of opt_labels_or.
- **Claim** (X-named-once-36, G1-dead, 810-810): opt_labels_or is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Unused wrapper over ??.

## `stage2/compiler/infer_unit_validate.kai`

### 12-14  net 3, risk low, dead-code
- **Claim** (P115-10, G1-dead, 12-14): Three duplicate imports (ast_build, ast_decl, ast_ids).
  - Evidence: Lines 12-14 repeat lines 9-11.
  - Defence: Lines 12-14 repeat lines 9-11.
- **Claim** (X-dups-compiler-1-23, G1-dead, 12-14): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/infer_unit_validate.kai:9
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 12-14 repeat lines 9-11 exactly.

## `stage2/compiler/interp_check.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P115-12, G1-dead, 9-11): Three duplicate imports (ast_build, ast_decl, ast_ids).
  - Evidence: Lines 9-11 repeat lines 6-8.
  - Defence: Lines 9-11 repeat lines 6-8.
- **Claim** (X-dups-compiler-1-24, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/interp_check.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 repeat lines 6-8 exactly.

## `stage2/compiler/intervals.kai`

### 56-57  net 2, risk low, dead-code
- **Claim** (P115-13, G1-dead, 56-57): Duplicate imports of ast_decl and ast_ids.
  - Evidence: Lines 56-57 repeat lines 53-54.
  - Defence: Lines 56-57 repeat lines 53-54.
- **Second judge** (remove, net 2, risk low): Lines 56-57 repeat the ast_decl and ast_ids imports on lines 53-54.

### 91-96  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P115-21, G1-dead, 91-96): ival_top, ival_bot and ival_const only rename constructors and are used only by tests.
  - Evidence: grep over stage2/compiler finds no caller. The users are in stage2/tests/test_intervals.kai, which could use ITop, IBot and Ival directly.
  - Defence: Only test_intervals.kai calls them; no compiler module does. They are bare constructor aliases, so the tests need editing at the same time.

### 126-139  net 13, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P115-20, G1-dead, 126-139): ival_intersect is used only by its own unit tests. It was added for a narrowing walker that was never written.
  - Evidence: grep over stage2/compiler finds no caller outside the definition. Its only users are tests in stage2/tests/test_intervals.kai, which would be removed with it.
  - Defence: Only test_intervals.kai calls it (two tests and one check, run from stage2/Makefile:7560), and refine_pred does not use it. The narrowing walker it was written for does not exist. The tests must go with it.

### 425-436  net 7, risk low, dead-code
- **Claim** (P115-17, G1-dead, 425-436): match_is_total is a stub that always returns true, and both branches of its only use return `acc`. Its comment describes dropping an IBot fallback that does not exist.
  - Evidence: Line 425: `if match_is_total(acc) { acc } else { acc }`; line 436: `= true`.
  - Defence: match_is_total is private, always true, and both branches return acc. Its only other mention is a lane-experience doc.
- **Second judge** (remove, net 7, risk low): match_is_total always returns true and both branches return acc. Return acc, delete the stub and its comment, and edit the file header that names it.

### 481-487  net 7, risk low, dead-code
- **Claim** (P115-19, D1-impossible, 481-487): ival_seed_params binds every parameter to ITop, which is already what ie_lookup returns for a missing binder.
  - Evidence: ie_lookup_loop: `[] -> ITop` (line 324). ival_of_decl is the only caller and can pass ie_empty().
  - Defence: The env starts empty and ie_lookup returns ITop for a missing binder, so seeding parameters with ITop changes nothing. ival_of_decl is the only caller.
- **Second judge** (remove, net 7, risk low): The environment starts empty and ie_lookup returns ITop for a missing binder, so seeding every parameter with ITop changes nothing. Pass ie_empty() and edit the file header that names the function.

## `stage2/compiler/json_derive.kai`

### 31-33  net 3, risk low, dead-code
- **Claim** (P115-22, G1-dead, 31-33): Three duplicate imports (ast_build, ast_decl, ast_ids).
  - Evidence: Lines 31-33 repeat lines 28-30.
  - Defence: Lines 31-33 repeat lines 28-30.
- **Claim** (X-dups-compiler-1-25, G1-dead, 31-33): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/json_derive.kai:28
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 31-33 repeat the imports of ast_build, ast_decl and ast_ids from lines 28-30. The first occurrence stays, so import order does not change.

## `stage2/compiler/json_shape.kai`

### 17-18  net 2, risk low, dead-code
- **Claim** (P115-32, G1-dead, 17-18): Duplicate imports of ast_decl and ast_ids.
  - Evidence: Lines 17-18 repeat lines 15-16.
  - Defence: Lines 17-18 repeat lines 15-16.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are each imported twice in a row.

## `stage2/compiler/kind_resolve.kai`

### 572-588  net 11, risk low, dead-code
- **Claim** (P118-3, G1-dead, 572-588): resolve_kinds_decls has no caller. The driver calls resolve_kinds_ctx and resolve_kinds_decls_in directly. The docs of those two (lines 589 and 598) name it and need rewording.
  - Evidence: grep -rnw over stage2, stdlib, tools and tests finds only the definition. driver_kinds.kai:159-160 and 344-346 use the split pair. It is a compiler-internal pub, not stdlib API.
  - Defence: Whole-repo grep -rnw finds the definition, two doc strings and one mention in docs/lane-experience-issue-1174.md, with no caller or test import. It is compiler-internal. Its doc holds the contract (sites, target, ordering) that must move to resolve_kinds_decls_in, and line 598 needs rewording, so the net is below 16.
- **Second judge** (remove, net 11, risk low): Nothing calls resolve_kinds_decls; the driver uses _ctx and _decls_in. The only other hits are doc strings and a historical lane note. The useful rewrite doc has to move to resolve_kinds_decls_in, and the _ctx doc needs rewording, which is counted in the net.

### 606-615  net 10, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P118-4, G1-dead, 606-615): resolve_kinds_with_ctx has no caller, and its doc describes a re-resolve of re-parsed #{...} literals that nothing performs through it.
  - Evidence: grep -rn resolve_kinds_with_ctx over stage2 and tests finds only the definition at line 613.
  - Defence: Whole-repo grep finds only the definition. git log -S shows it served interpolation re-parsing (#1709), and 9150aab61 made interpolation bodies ordinary expressions from surface lowering on, which removed the need.
- **Claim** (X-named-once-48, G1-dead, 606-614): resolve_kinds_with_ctx is unused. Its doc describes a re-resolution of re-parsed interpolation literals that no caller performs through it.
  - Evidence: The name occurs once in the tree.
  - Defence: No caller. git log shows interpolation bodies became ordinary expressions (9150aab61), so the re-resolution is no longer needed.

## `stage2/compiler/kinds.kai`

### 27-28  net 2, risk low, dead-code
- **Claim** (P119-1, G1-dead, 27-28): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 25-26 already import both.
  - Defence: Read lines 25-28: the two imports are textually identical repeats, with no alias or selective form.
- **Second judge** (remove, net 2, risk low): Lines 27-28 duplicate the ast_decl and ast_ids imports.

## `stage2/compiler/kir.kai`

### 35-35  net 1, risk low, dead-code
- **Claim** (P120-1, G1-dead, 35-35): Duplicate import compiler.ast_ids.
  - Evidence: Line 34 is the same import.
  - Defence: Lines 34 and 35 are identical imports of compiler.ast_ids.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported twice.

## `stage2/compiler/kir_c_fx.kai`

### 39-43  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P121-3, G1-dead, 39-43): kc_clause_proto and kc_fn_armru are never called.
  - Evidence: Whole-repo grep finds only the definitions. Clause prototypes already go through kc_fn_proto, then kc_sig, then kc_clause_sig.
  - Defence: No caller anywhere in the tree. Prototypes go through kc_fn_proto, kc_sig and kc_clause_sig.
- **Claim** (X-named-once-29, G1-dead, 39-43): kc_clause_proto and kc_fn_armru are unused.
  - Evidence: Each name occurs once in the tree.
  - Defence: Each occurs once.
- **Claim** (X-passthrough-3, G1-dead, 42-43): kc_fn_armru is an uncalled alias of kc_fn_has_armru.
  - Evidence: grep -w over stage2, tools, tests and stdlib finds only the definition. Users call kc_fn_has_armru (kir_c_fx_locals.kai:136).
  - Defence: kc_fn_armru has no reference anywhere in the tree besides its definition.

## `stage2/compiler/kir_c_ops.kai`

### 214-228  net 15, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P121-1, G1-dead, 214-228): kc_evf_arg_with, kc_has_donor, kc_has_armru, kc_donor_reg and kc_armru_reg have no caller.
  - Evidence: Whole-repo grep -w for the five names finds only their definitions and doc strings in this file. They are compiler-internal, not stdlib API.
  - Defence: A whole-tree grep for the five names finds only their definitions and docs. They are compiler-internal, with no string-built or emitted use. The helpers they wrap (kc_fn_has_donor, kc_fn_has_armru) stay, since the donate and donor token functions use them.
- **Claim** (X-named-once-28, G1-dead, 214-228): kc_evf_arg_with, kc_has_donor and kc_has_armru are unused pass-through accessors. kc_donor_reg and kc_armru_reg next to them are also uncalled.
  - Evidence: The first three names occur once in the tree. Reachability finds no caller for the two reg fns.
  - Defence: All five accessors have no callers; kc_donor_reg and kc_armru_reg are named only in the doc strings of the two dead neighbours.
- **Claim** (X-passthrough-4, G1-dead, 214-222): kc_evf_arg_with, kc_has_donor and kc_has_armru are exported forwarders with no caller.
  - Evidence: grep -w over stage2, tools and tests finds only the definitions. The targets kc_evf_expr_with, kc_fn_has_donor and kc_fn_has_armru are called directly.
  - Defence: kc_evf_arg_with, kc_has_donor and kc_has_armru have no references anywhere besides their definitions.

## `stage2/compiler/kir_inline_beta.kai`

### 446-446  net 1, risk low, dead-code
- **Claim** (P127-7, G1-dead, 446-446): The arm `KUnreachable(p) -> KUnreachable(p)` only rebuilds its input, which the following `_ -> t` arm already returns.
  - Evidence: Lines 446-447 are adjacent arms of kin_sub_term.
  - Defence: The arm rebuilds the same value and the next arm is `_ -> t`. No fixture or gate can observe the difference in output.
- **Second judge** (remove, net 1, risk low): The arm rebuilds the same KUnreachable(p) that the following `_ -> t` returns. The match already has a wildcard, so no exhaustiveness check is lost.

## `stage2/compiler/kir_lin.kai`

### 315-325  net 11, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P127-9, G1-dead, 315-325): klf_uses_reuse and its helper klin_stmt_reuse have no caller. Their doc also says the check does not model the reuse protocol, but klin_arm_top and klo_reuse_donor do model reuse ops.
  - Evidence: grep -rnw klf_uses_reuse over the whole repo finds only the definition at line 316. klin_stmt_reuse is referenced only from it.
  - Defence: No caller anywhere in the tree (tests, Makefiles, tools). Commit c7442cda0, which modelled reuse ops in the check, removed the single call `if klf_uses_reuse(f.blocks)` and left the function, so its doc is now false.
- **Claim** (X-named-once-30, G1-dead, 315-324): klf_uses_reuse and klin_stmt_reuse are dead.
  - Evidence: klf_uses_reuse occurs once in the tree and is the only caller of klin_stmt_reuse.
  - Defence: klf_uses_reuse has no caller and is the only user of klin_stmt_reuse.

## `stage2/compiler/kir_lin_model.kai`

### 8-8  net 1, risk low, dead-code
- **Claim** (P127-11, G1-dead, 8-8): compiler.ast_ids is imported twice.
  - Evidence: Lines 7 and 8 are both `import compiler.ast_ids`.
  - Defence: Lines 7 and 8 are the same `import compiler.ast_ids`; removing one leaves the module imported.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported twice.

### 593-601  net 9, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P127-10, G1-dead, 593-601): klo_is_reuse is reachable only from the uncalled klf_uses_reuse, so it becomes orphaned with it.
  - Evidence: grep -rnw klo_is_reuse: the definition plus kir_lin.kai:319-320 inside klin_stmt_reuse.
  - Defence: klo_is_reuse is referenced only by klin_stmt_reuse, which is itself dead. The runtime symbol strings in it are not used to emit anything; it is a predicate only.
- **Claim** (X-named-once-31, G1-dead, 593-600): klo_is_reuse is orphaned by klin_stmt_reuse.
  - Evidence: Its only callers are kir_lin.kai:319-320.
  - Defence: Only callers are in the dead klin_stmt_reuse.

## `stage2/compiler/kir_lower.kai`

### 7-8  net 2, risk low, dead-code
- **Claim** (P130-1, G1-dead, 7-8): compiler.ast_decl and compiler.ast_ids are imported twice.
  - Evidence: Lines 5-6 already import both.
  - Defence: Lines 7-8 repeat lines 5-6 exactly. A repeated import loads nothing new. No tool or gate in tools/, Makefiles or CI that I grepped depends on it.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are each imported twice.

### 80-270  net 10, risk low, dead-code
- **Claim** (P130-6, G1-dead, 80-270): LowerSt fields `vs` and `root_mod` are written by ls_new and never read. Drop the fields, the two ls_new params (227, 237), the inits (251, 270) and the root_mod comment (172-173, which also cites the nonexistent emit_c.kai).
  - Evidence: grep for `.vs` and `.root_mod` across stage2/*.kai finds no read. LowerSt is only built or spread inside kir_lower*.kai. `variants` and `target_origin` keep their other uses in lower_to_kir (ctor_ix_build, lower_runner_decls).
  - Defence: No .vs or .root_mod read and no LowerSt destructure in kir_lower*; emit_native_fn and emit_shared_syms mention LowerSt only in comments. All other constructions are spreads. The only ls_new caller is kir_lower_fns.kai:78, which must also drop its two arguments (lines 81 and 91); variants and target_origin keep other uses. LowerSt is pub(pkg).
- **Claim** (P130-17, C4-false-comment, 86-91): The regs comment says registers are name-keyed and a binder whose name is taken binds a fresh one in ls_bind.
  - Evidence: ls_bind (435-438) always takes kir_local_reg of the binder id; it has no taken-name check. Keep: regs is the set of live register names, seeded at fn entry and restored at block exit.
  - Defence: ls_bind (435-438) always uses kir_local_reg(binder id) and has no taken-name check, so that sentence is false. Keep that registers are name-keyed allocas and the seed, extend and restore rule.
- **Claim** (P130-18, C4-false-comment, 152-153): Says the C oracle reads the same predicate via EmitCtx.in_region.
  - Evidence: There is no emit_c.kai and no EmitCtx definition; the only other mention is a comment in tail_rewrite.kai:348.
  - Defence: EmitCtx has no definition and emit_c.kai is gone. Only the last sentence goes; line 154 is the live in_region field.
- **Second judge** (remove, net 10, risk low): LowerSt.vs and root_mod are only initialised: no st.vs or .root_mod read and no record-pattern use; ls_new has one caller. The comments are also false: ls_bind names the register by binder id rather than minting a fresh one, and EmitCtx and emit_c.kai do not exist.

## `stage2/compiler/kir_lower_arms.kai`

### 5-5  net 1, risk low, dead-code
- **Claim** (P130-2, G1-dead, 5-5): Duplicate import of compiler.ast_ids.
  - Evidence: Line 4 is the same import.
  - Defence: Line 5 is identical to line 4 (import compiler.ast_ids).
- **Second judge** (remove, net 1, risk low): Lines 4 and 5 are the same import of compiler.ast_ids.

### 6-13  net 6, risk low, dead-code
- **Claim** (P130-4, G1-dead, 6-13): Imports real_lit, written, symtab (lines 6-8) and infer_glue, infer_env, infer_state (lines 11-13) appear unused. marks and util (9-10) are used.
  - Evidence: A search of the exported names of those six modules against the non-comment body of the file found no use. Not compile-checked; an import could still matter for protocol impls.
  - Defence: A scan of every top-level name, constructor and effect op of real_lit, written, symtab, infer_glue, infer_env and infer_state against the comment-stripped body found no use, nor any use of the module names. The warnings gate stays silent because import_uses.kai never reports modules declaring an impl or derive. All six are imported by many other files, so none leaves the unit. Not compile-checked.
- **Second judge** (remove, net 6, risk low): Token search of each module's pub names finds no function or constructor from real_lit, written, symtab, infer_glue, infer_env or infer_state used in arms; the hits are shared type and field names. Static check only, nothing compiled.

## `stage2/compiler/kir_lower_bind.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P130-3, G1-dead, 6-7): compiler.ast_build and compiler.ast_ids are imported twice.
  - Evidence: Lines 4-5 are the same imports.
  - Defence: Lines 6-7 repeat lines 4-5. See P130-7: if bind_body_none goes, mk_expr disappears from this file, so the remaining ast_build import needs a re-check.
- **Second judge** (remove, net 2, risk low): ast_build and ast_ids are each imported twice (lines 4-7).

### 15-15  net 1, risk low, dead-code
- **Claim** (P130-5, G1-dead, 15-15): Import of compiler.written appears unused.
  - Evidence: No exported name of written.kai occurs in the non-comment body of kir_lower_bind.kai. Not compile-checked.
  - Defence: No export of written.kai, nor the word 'written', appears in the code of kir_lower_bind.kai. written declares an impl, so the unused-import check never flags it, and it stays loaded via kir_lower and others. Not compile-checked.
- **Second judge** (remove, net 1, risk low): None of Written, written or written_text appears in kir_lower_bind.

## `stage2/compiler/kir_lower_calls.kai`

### 8-8  net 1, risk low, dead-code
- **Claim** (P133-1, G1-dead, 8-8): `import compiler.ast_ids` appears twice in a row.
  - Evidence: Lines 7-8 of the page (file lines 8-9 region) are the identical line `import compiler.ast_ids`; the same doubling occurs across most kir_lower*.kai files.
  - Defence: Lines 7 and 8 are the identical `import compiler.ast_ids`. The claim's line 9 is a different import. grep of Makefiles, tools and scripts found nothing that depends on the repeat.
- **Second judge** (remove, net 1, risk low): ast_ids is imported on lines 7 and 8.

## `stage2/compiler/kir_lower_ctors.kai`

### 5-5  net 1, risk low, dead-code
- **Claim** (P133-9, G1-dead, 5-5): `import compiler.ast_ids` is duplicated.
  - Evidence: Two identical consecutive import lines.
  - Defence: Identical consecutive import lines.
- **Second judge** (remove, net 1, risk low): Duplicate import of ast_ids.

### 15-15  net 1, risk low, dead-code
- **Claim** (P133-10, G1-dead, 15-15): `import compiler.kir_lower_calls` is unused by this module.
  - Evidence: A word search of the file (comments and strings stripped) for every pub/pub(pkg) symbol of kir_lower_calls finds none. Not compile-checked.
  - Defence: None of the 8 pub or pub(pkg) functions of kir_lower_calls appears in ctors, and calls declares no pub types or impls. The SCC stays connected: ctors imports walk, walk imports calls, and calls imports ctors. Not compile-checked.
- **Second judge** (remove, net 1, risk low): None of the pub names of kir_lower_calls appears in kir_lower_ctors. Static check only.

## `stage2/compiler/kir_lower_exits.kai`

### 5-5  net 1, risk low, dead-code
- **Claim** (P133-16, G1-dead, 5-5): `import compiler.ast_ids` is duplicated.
  - Evidence: Two identical consecutive import lines.
  - Defence: Identical consecutive import lines.
- **Second judge** (remove, net 1, risk low): Duplicate import of ast_ids.

## `stage2/compiler/kir_lower_forms.kai`

### 5-5  net 1, risk low, dead-code
- **Claim** (P136-14, G1-dead, 5-5): Duplicate import of compiler.ast_ids.
  - Evidence: Lines 4 and 5 are identical.
  - Defence: Lines 4 and 5 are the same import. One copy is used (SymId, Intrinsic, MkFixedVec*).
- **Second judge** (remove, net 1, risk low): Duplicate import of ast_ids.

### 8-8  net 1, risk low, dead-code
- **Claim** (P136-15, G1-dead, 8-8): Unused import compiler.symtab.
  - Evidence: No pub fn, type or effect name of symtab.kai appears in the file outside comments and imports.
  - Defence: A script matched every pub and pub(pkg) name of symtab, including variant constructors, against the file without comments and imports: no hit, and the module has no impls. Not compile-verified.
- **Second judge** (remove, net 1, risk low): No pub function or constructor of symtab is used in kir_lower_forms; only shared type names match. Static check only.

### 10-12  net 3, risk low, dead-code
- **Claim** (P136-16, G1-dead, 10-12): Unused imports infer_glue, infer_env and infer_state.
  - Evidence: No pub name from any of the three modules appears in the file outside comments and imports. Not verified by compiling.
  - Defence: The same search found no name from infer_glue, infer_env or infer_state used, and no impls in them. Not compile-verified.
- **Second judge** (remove, net 3, risk low): No function or constructor of infer_glue, infer_env or infer_state is used in forms; the token hits are field or local names. Static check only.

## `stage2/compiler/kir_lower_match.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P136-23, G1-dead, 6-7): Duplicate imports of ast_build and ast_ids.
  - Evidence: Lines 6-7 repeat lines 4-5.
  - Defence: Lines 6-7 repeat lines 4-5 (ast_build, ast_ids).
- **Second judge** (remove, net 2, risk low): ast_build and ast_ids are each imported twice.

## `stage2/compiler/kir_lower_raw.kai`

### 60-60  net 1, risk low, dead-code
- **Claim** (P139-1, G1-dead, 60-60): `import compiler.ast_ids` is written twice in a row.
  - Evidence: grep -n '^import' shows lines 59 and 60 identical.
  - Defence: Lines 59 and 60 are the same `import compiler.ast_ids`. It looks like a leftover of the ast.kai split (7c2c6a29f). Nothing depends on a second copy.
- **Second judge** (remove, net 1, risk low): ast_ids is imported on lines 59 and 60.

## `stage2/compiler/kir_lower_reuse.kai`

### 6-6  net 1, risk low, dead-code
- **Claim** (P139-11, G1-dead, 6-6): Duplicate `import compiler.ast_ids`.
  - Evidence: Lines 5 and 6 are identical.
  - Defence: Lines 5 and 6 are identical imports.
- **Second judge** (remove, net 1, risk low): Line 6 repeats line 5. A scratch copy without it passes `kai typecheck main.kai`; a control that removed a needed import failed.

### 13-15  net 3, risk low, dead-code
- **Claim** (P139-12, G1-dead, 13-15): Imports infer_env, infer_glue and infer_state are unused.
  - Evidence: A script matching each module's pub names against the non-comment body finds none for infer_glue and infer_state; the only infer_env hit is `KOp`, which here is the kir.kai type. Not compile-verified.
  - Defence: Matched every pub and pub(pkg) top-level name and constructor of the three modules against the comment-stripped body: only false hits (KOp is the kir type here, and Int). No top-level impls in them and no qualified references. Not compile-verified.
- **Second judge** (remove, net 3, risk low): No exported name of infer_env, infer_glue or infer_state is used here; the only KOp hit is kir's own type. A scratch copy without the imports typechecks.

### 21-21  net 1, risk low, dead-code
- **Claim** (P139-13, G1-dead, 21-21): Import compiler.real_lit is unused.
  - Evidence: Neither RealLit nor real_exact_text appears in the file. Not compile-verified.
  - Defence: No RealLit or real_exact_text in the file. The module's BinSerialize impl is loaded anyway, since ast, ast_ids and others import real_lit. Not compile-verified.
- **Second judge** (remove, net 1, risk low): No RealLit use in the file, and the scratch copy without the import typechecks.

## `stage2/compiler/kir_lower_scalar.kai`

### 5-5  net 1, risk low, dead-code
- **Claim** (P139-20, G1-dead, 5-5): Duplicate `import compiler.ast_ids`.
  - Evidence: Lines 4 and 5 are identical.
  - Defence: Lines 4 and 5 are identical imports.
- **Second judge** (remove, net 1, risk low): Exact duplicate import of ast_ids; the scratch copy typechecks.

### 8-10  net 3, risk low, dead-code
- **Claim** (P139-21, G1-dead, 8-10): Imports infer_env, infer_glue and infer_state are unused.
  - Evidence: The only name hits are `KOp` (the kir type here) and `Console` (an effect name that only appears in infer_state comments). Not compile-verified.
  - Defence: Same export-versus-body match as P139-12: only the kir KOp type and Int false hits, with no impls or qualified references. Not compile-verified.
- **Second judge** (remove, net 3, risk low): No name of infer_env, infer_glue or infer_state is used here (KOp is kir's). The scratch copy without them typechecks.

### 17-17  net 1, risk low, dead-code
- **Claim** (P139-22, G1-dead, 17-17): Import compiler.real_lit is unused.
  - Evidence: Neither RealLit nor real_exact_text appears in the file. Not compile-verified.
  - Defence: No RealLit or real_exact_text in the file, and real_lit is imported by many other modules. Not compile-verified.
- **Second judge** (remove, net 1, risk low): real_lit is unused here; the scratch copy typechecks.

## `stage2/compiler/kir_lower_sig.kai`

### 7-8  net 2, risk low, dead-code
- **Claim** (P139-30, G1-dead, 7-8): compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 5-8 read ast_decl, ast_ids, ast_decl, ast_ids.
  - Defence: ast_decl and ast_ids are already imported on lines 5 and 6.
- **Second judge** (remove, net 2, risk low): Lines 7-8 repeat lines 5-6; the scratch copy typechecks.

## `stage2/compiler/kir_lower_stmts.kai`

### 6-6  net 1, risk low, dead-code
- **Claim** (P142-1, G1-dead, 6-6): `import compiler.ast_ids` appears twice.
  - Evidence: Lines 5 and 6 are identical.
  - Defence: Lines 5 and 6 of kir_lower_stmts.kai are the same import. Only the second copy goes. I found no reason for the repeat.
- **Second judge** (remove, net 1, risk low): Duplicate import of ast_ids; the scratch copy typechecks.

## `stage2/compiler/kir_lower_walk.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P142-2, G1-dead, 6-7): `compiler.ast_decl` and `compiler.ast_ids` are each imported twice.
  - Evidence: Lines 4-7 read ast_decl, ast_ids, ast_decl, ast_ids.
  - Defence: Lines 6-7 repeat the ast_decl and ast_ids imports of lines 4-5. Only the second pair goes.
- **Second judge** (remove, net 2, risk low): Lines 6-7 repeat lines 4-5; the scratch copy typechecks.

## `stage2/compiler/kir_tail_report.kai`

### 11-11  net 1, risk low, dead-code
- **Claim** (P145-14, G1-dead, 11-11): import compiler.written appears unused.
  - Evidence: written.kai exports Written, written and written_text; none is named in the file. The Written value from sym_name is passed straight to tailreport_declared. Not compile-checked.
  - Defence: No written, written_text or Written name appears in the file. A small three-module program on installed kai 0.210.2 showed that a value of a type from a non-imported module can be passed and used without the import. The compiler itself was not rebuilt.
- **Second judge** (remove, net 1, risk low): The only occurrence of `written` in the file is the import line. The scratch copy without it typechecks.

## `stage2/compiler/law_checks.kai`

### 27-28  net 2, risk low, dead-code
- **Claim** (P145-17, G1-dead, 27-28): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 25-26 already import both.
  - Defence: These are literal repeats of the imports on lines 25-26.
- **Second judge** (remove, net 2, risk low): Lines 27-28 repeat lines 25-26; the scratch copy typechecks.

## `stage2/compiler/lazy_seq.kai`

### 31-32  net 2, risk low, dead-code
- **Claim** (P145-29, G1-dead, 31-32): Duplicate imports of compiler.ast_build and compiler.ast_ids.
  - Evidence: Lines 29-30 already import both.
  - Defence: These are literal repeats of the imports on lines 29-30.
- **Second judge** (remove, net 2, risk low): Lines 31-32 repeat lines 29-30; the scratch copy typechecks.

## `stage2/compiler/lint.kai`

### 7-8  net 2, risk low, dead-code
- **Claim** (P148-9, G1-dead, 7-8): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 5-6 import the same modules.
  - Defence: Exact duplicates of the imports on lines 5-6.
- **Second judge** (remove, net 2, risk low): lint.kai lines 7-8 repeat the ast_decl and ast_ids imports exactly.

## `stage2/compiler/lint_idiom.kai`

### 225-260  net 35, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P148-13, G1-dead, 225-260): any_mentions, mentions, op_reads and any_position_mentions form a cluster that only calls itself.
  - Evidence: grep -w over stage2/compiler finds no reference outside lines 225-259. The comment's 'only callers pass method-argument expressions' names callers that no longer exist.
  - Defence: Private cluster. A whole-tree grep -w finds calls only among the four functions; other hits for 'mentions' are prose.

## `stage2/compiler/lint_redundant.kai`

### 5-5  net 1, risk low, dead-code
- **Claim** (P148-10, G1-dead, 5-5): Duplicate import of compiler.ast_ids.
  - Evidence: Line 4 is identical.
  - Defence: Exact duplicate of line 4.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported twice in lint_redundant.kai.

## `stage2/compiler/lit_mint.kai`

### 24-25  net 2, risk low, dead-code
- **Claim** (P148-11, G1-dead, 24-25): Duplicate imports of compiler.ast_build and compiler.ast_ids.
  - Evidence: Lines 22-23 are identical.
  - Defence: Exact duplicates of lines 22-23.
- **Second judge** (remove, net 2, risk low): lit_mint.kai lines 24-25 repeat the ast_build and ast_ids imports.

## `stage2/compiler/live_fns.kai`

### 13-14  net 2, risk low, dead-code
- **Claim** (P148-12, G1-dead, 13-14): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 11-12 are identical.
  - Defence: Exact duplicates of lines 11-12.
- **Second judge** (remove, net 2, risk low): live_fns.kai lines 13-14 repeat lines 11-12.

## `stage2/compiler/local_names.kai`

### 18-19  net 2, risk low, dead-code
- **Claim** (P151-1, G1-dead, 18-19): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: grep -n '^import': lines 16-17 already import both; 18-19 repeat them.
  - Defence: Lines 16-17 already import ast_decl and ast_ids; 18-19 repeat them verbatim. No reason found.
- **Second judge** (remove, net 2, risk low): local_names.kai lines 18-19 repeat lines 16-17.

### 43-48  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P151-2, G1-dead, 43-48): ln_is_empty has no caller.
  - Evidence: Whole-repo grep -rnw (excluding .git and stage2/build) finds only the definition at line 44.
  - Defence: Whole-tree grep -w (code, tools, baselines) finds only the definition. It is a compiler module, not stdlib public API.
- **Claim** (X-named-once-49, G1-dead, 43-47): ln_is_empty is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

### 86-88  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P151-3, G1-dead, 86-88): ln_implicit has no caller. ln_implicit_text stays (used by ln_with_binder).
  - Evidence: Whole-repo grep -rnw finds only the definition at line 87.
  - Defence: No caller or string-built use found by whole-tree grep. ln_implicit_text is still used by ln_with_binder.
- **Claim** (X-named-once-50, G1-dead, 86-87): ln_implicit is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/loop_lower.kai`

### 7-7  net 1, risk low, dead-code
- **Claim** (P151-4, G1-dead, 7-7): import compiler.symtab appears unused.
  - Evidence: A script comparing every pub fn, type and constructor name of symtab.kai with the identifiers in loop_lower.kai finds no overlap; sym_same is defined in ast_ids.kai:376. Not compiled to confirm.
  - Defence: Checked in a scratch copy with kai 0.210.2: kai check of a program importing loop_lower passes without the symtab import. Negative control (dropping ast_ids) fails. sym_same and SymId come from ast_ids.
- **Second judge** (remove, net 1, risk low): loop_lower.kai uses nothing that symtab declares: SymId and sym_same come from ast_ids, and the node types from ast. Not compiled here; a missed use would fail the build.

## `stage2/compiler/marks.kai`

### 26-26  net 1, risk low, dead-code
- **Claim** (P151-6, G1-dead, 26-26): Duplicate import of compiler.ast_ids.
  - Evidence: Lines 25 and 26 are identical.
  - Defence: Identical consecutive import lines.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported twice in marks.kai.

### 227-231  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-64, G1-dead, 227-231): mark_is_jump is reached only from the dead tcrec scan.
  - Evidence: Call-graph closure: no caller outside the dead set.
  - Defence: Only caller is the dead tcrec_scan_kind.

## `stage2/compiler/migrate.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P151-8, G1-dead, 9-11): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Lines 6-8 already import the three.
  - Defence: Lines 6-8 already import the same three modules.
- **Claim** (X-dups-compiler-1-26, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/migrate.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): migrate.kai lines 9-11 repeat lines 6-8.

## `stage2/compiler/migrate_sites.kai`

### 16-16  net 1, risk low, dead-code
- **Claim** (P151-20, G1-dead, 16-16): Duplicate import of compiler.resolve_names.
  - Evidence: Line 13 already imports it.
  - Defence: compiler.resolve_names is already imported at line 13.
- **Second judge** (remove, net 1, risk low): compiler.resolve_names is imported at both line 13 and line 16 of migrate_sites.kai.

## `stage2/compiler/missing_export.kai`

### 14-14  net 1, risk low, dead-code
- **Claim** (P151-22, G1-dead, 14-14): Duplicate import of compiler.ast_decl.
  - Evidence: Lines 13 and 14 are identical.
  - Defence: Identical to line 13.
- **Second judge** (remove, net 1, risk low): compiler.ast_decl is imported twice in missing_export.kai.

## `stage2/compiler/module_table.kai`

### 59-63  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P151-25, G1-dead, 59-63): me_pkg has no caller.
  - Evidence: Whole-repo grep -rnw finds only the definition at line 60.
  - Defence: pub(pkg) with no caller anywhere in the tree, and nothing in tools or baselines names it.
- **Claim** (X-named-once-51, G1-dead, 59-62): me_pkg is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/modules.kai`

### 13-15  net 3, risk low, dead-code
- **Claim** (P154-1, G1-dead, 13-15): Imports ast_build, ast_decl and ast_ids are written twice.
  - Evidence: Lines 13-15 repeat lines 10-12 exactly.
  - Defence: Lines 13-15 repeat the imports at 10-12 exactly. No registry, Makefile or script depends on the second copy.
- **Claim** (X-dups-compiler-1-27, G1-dead, 13-15): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/modules.kai:10
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): modules.kai lines 13-15 repeat lines 10-12.

## `stage2/compiler/modules_homes.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P154-2, G1-dead, 7-9): Imports ast_build, ast_decl and ast_ids are written twice.
  - Evidence: Lines 7-9 repeat lines 4-6.
  - Defence: Lines 7-9 repeat lines 4-6 exactly.
- **Claim** (X-dups-compiler-1-28, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/modules_homes.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): modules_homes.kai lines 7-9 repeat lines 4-6.

## `stage2/compiler/modules_qualtype.kai`

### 10-11  net 2, risk low, dead-code
- **Claim** (P154-3, G1-dead, 10-11): Imports ast_build and ast_ids are written twice.
  - Evidence: Lines 10-11 repeat lines 8-9.
  - Defence: Lines 10-11 repeat lines 8-9 exactly.
- **Second judge** (remove, net 2, risk low): ast_build and ast_ids are imported twice in the same file; the second pair adds nothing.

## `stage2/compiler/modules_segments.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P154-4, G1-dead, 6-7): Imports ast_decl and ast_ids are written twice.
  - Evidence: Lines 6-7 repeat lines 4-5.
  - Defence: Lines 6-7 repeat lines 4-5 exactly.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are imported twice.

## `stage2/compiler/monomorph.kai`

### 11-18  net 5, risk low, dead-code
- **Claim** (P157-1, G1-dead, 11-18): Lines 11-12 import compiler.ast_decl and compiler.ast_ids a second time. infer_glue (14), infer_state (16) and diag_type_text (18) have no name referenced in the file.
  - Evidence: grep shows identical imports at 9/10 and 11/12. For the other three, a name search of each module's pub symbols against the file (comments and strings stripped) found nothing; not verified by compiling.
  - Defence: Lines 11-12 repeat 9-10. In a scratch copy I removed lines 11,12,14,16,18 together with all the other claimed imports, and installed kaic2 --check of the whole compiler returned rc=0 with no output. Controls removing monomorph_subst, type_text, protos_derive_check or infer_env_exhaust from this file failed with 'not imported', so the check is strict. Not tried under kaic1, which also reads this package.
- **Second judge** (remove, net 5, risk low): Lines 11-12 are duplicate imports. infer_glue, infer_state and diag_type_text supply no name used in code (TypedProgram appears only in a comment). Imports are per file and direct (docs/info/packages.md), so nothing depends on them transitively.

## `stage2/compiler/monomorph_discover.kai`

### 9-17  net 3, risk low, dead-code
- **Claim** (P157-14, G1-dead, 9-17): Imports infer_env (9), infer_state (11) and diag_type_text (17) have no referenced name.
  - Evidence: Name search of each module's pub symbols against the file found nothing. Not verified by compiling.
  - Defence: infer_env, infer_state and diag_type_text imports removed in the scratch copy; whole-compiler check passed, with working negative controls. Not tried under kaic1.
- **Second judge** (remove, net 3, risk low): infer_env, infer_state and diag_type_text supply no name used in code; the only hits are builtin type names or comment text. Import visibility is per file and direct.

## `stage2/compiler/monomorph_growth.kai`

### 4-4  net 1, risk low, dead-code
- **Claim** (P157-12, G1-dead, 4-4): import compiler.diag_type_text is unused.
  - Evidence: Name search of that module's pub symbols against the file found nothing; inf_ty_to_string comes from infer_handle_walk. Not verified by compiling.
  - Defence: Removed in a scratch copy with the other claimed imports; whole-compiler kaic2 --check passed, and removal controls on used imports failed. Not tried under kaic1.
- **Second judge** (remove, net 1, risk low): No diag_type_text name is used in the file.

## `stage2/compiler/monomorph_instances.kai`

### 13-13  net 1, risk low, dead-code
- **Claim** (P157-13, G1-dead, 13-13): import compiler.infer_env_exhaust is unused.
  - Evidence: Name search of that module's pub symbols against the file found nothing. Not verified by compiling.
  - Defence: Same experiment: whole-compiler check passed without it, with working negative controls. Not tried under kaic1.
- **Second judge** (remove, net 1, risk low): No infer_env_exhaust name is used in the file.

## `stage2/compiler/monomorph_mangle.kai`

### 12-17  net 4, risk low, dead-code
- **Claim** (P157-15, G1-dead, 12-17): Imports infer_env (12), infer_state (14), infer_env_exhaust (15) and diag_type_text (17) have no referenced name.
  - Evidence: Name search of each module's pub symbols against the file found nothing. Not verified by compiling.
  - Defence: All four removed in the scratch copy; whole-compiler check passed, with working negative controls. Not tried under kaic1.
- **Second judge** (remove, net 4, risk low): infer_env, infer_state, infer_env_exhaust and diag_type_text supply no name used here. Import visibility is per file and direct.

## `stage2/compiler/monomorph_pass.kai`

### 9-10  net 2, risk low, dead-code
- **Claim** (P157-23, G1-dead, 9-10): Duplicate imports of compiler.ast_decl and compiler.ast_ids.
  - Evidence: Lines 7-8 already import both.
  - Defence: Exact duplicates of lines 7-8; whole-compiler check passed without them.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are imported twice.

### 20-20  net 1, risk low, dead-code
- **Claim** (P157-24, G1-dead, 20-20): import compiler.infer_glue is unused.
  - Evidence: Name search of that module's pub symbols against the file found nothing. Not verified by compiling.
  - Defence: Whole-compiler check passed without it, with working negative controls. Not tried under kaic1.
- **Second judge** (remove, net 1, risk low): No infer_glue name is used in monomorph_pass.

## `stage2/compiler/monomorph_polys.kai`

### 100-104  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P157-31, G1-dead, 100-104): poly_ix_fns has no caller. It is the only reader of PIx's [PolyFn] field, so that field and the PolyFn type are dead weight: collect_poly_fns_loop could build the NameIndex directly.
  - Evidence: grep -rw poly_ix_fns stage2 finds only the definition. Every other PIx pattern ignores the first field (lines 107, 188, 196).
  - Defence: Whole-tree grep finds only the definition; pub(pkg), not public API. Dropping the PIx list field and PolyFn type is possible but beyond these lines; the list order feeds poly_decl_index, so keep that order if refactored.
- **Claim** (X-named-once-52, G1-dead, 100-103): poly_ix_fns is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/monomorph_subst.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P160-4, G1-dead, 7-9): ast_build, ast_decl and ast_ids are imported a second time.
  - Evidence: Lines 4-6 already import the same three modules. The same pattern appears across many compiler files.
  - Defence: Lines 7-9 repeat lines 4-6 exactly. Many compiler files have the same repetition, consistent with the ast.kai module split. No tool was found that depends on the second import.
- **Claim** (X-dups-compiler-1-29, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/monomorph_subst.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): ast_build, ast_decl and ast_ids are imported twice.

## `stage2/compiler/multi_match.kai`

### 14-15  net 2, risk low, dead-code
- **Claim** (P160-9, G1-dead, 14-15): ast_build and ast_ids are imported a second time.
  - Evidence: Lines 12-13 already import both.
  - Defence: ast_build and ast_ids are already imported on lines 12-13.
- **Second judge** (remove, net 2, risk low): ast_build and ast_ids are imported twice.

## `stage2/compiler/mutate.kai`

### 23-25  net 3, risk low, dead-code
- **Claim** (P160-11, G1-dead, 23-25): ast_build, ast_decl and ast_ids are imported a second time.
  - Evidence: Lines 20-22 already import the same three modules.
  - Defence: Exact repetition of lines 20-22.
- **Claim** (X-dups-compiler-1-30, G1-dead, 23-25): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/mutate.kai:20
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): ast_build, ast_decl and ast_ids are imported twice.

## `stage2/compiler/mutation_carriers.kai`

### 21-23  net 3, risk low, dead-code
- **Claim** (P160-21, G1-dead, 21-23): ast_build, ast_decl and ast_ids are imported a second time.
  - Evidence: Lines 18-20 already import the same three modules.
  - Defence: Exact repetition of lines 18-20.
- **Claim** (X-dups-compiler-1-31, G1-dead, 21-23): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/mutation_carriers.kai:18
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): mutation_carriers.kai lines 21-23 repeat lines 18-20 exactly.

### 162-171  net 10, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P160-19, G1-dead, 162-171): ty_carries_mutation has no callers.
  - Evidence: A repo-wide `grep -rnw ty_carries_mutation` finds only the definition (163) and a doc mention at line 111. The doc at 108-114 ('Wider than ty_carries_mutation') needs rewording.
  - Defence: git grep -w over the whole tree finds only the definition and the doc mention at line 111. It is pub(pkg), so no external API. Reword the doc on ty_may_carry_mutation.

### 200-204  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P160-20, G1-dead, 200-204): ty_is_mutable_ref becomes orphaned: its only caller is the dead ty_carries_mutation.
  - Evidence: grep shows the single call at line 164.
  - Defence: Its only caller is ty_carries_mutation; the other hits are a historical lane document under docs/. Remove it together with P160-19.

## `stage2/compiler/name_uses.kai`

### 16-17  net 2, risk low, dead-code
- **Claim** (P163-1, G1-dead, 16-17): compiler.ast_decl and compiler.ast_ids are imported twice.
  - Evidence: Lines 14-15 already import both; lines 16-17 repeat them verbatim.
  - Defence: Lines 16-17 repeat the imports on 14-15 verbatim. No reason to keep them was found.
- **Second judge** (remove, net 2, risk low): name_uses.kai lines 16-17 repeat the ast_decl and ast_ids imports of lines 14-15.

## `stage2/compiler/native_prims.kai`

### 118-123  net 6, risk low, dead-code
- **Claim** (P163-16, G1-dead, 118-123): Prim row native_ctx_frame_slot_eff has no kaikai call site.
  - Evidence: No `native_ctx_frame_slot_eff(` in any stage2 .kai outside this table. Only the C forwarder (llvm_ctx.h:212), the stub and the shim wrapper exist, and would go with it.
  - Defence: A tree-wide git grep -w for both name and kai_ name finds only the row, the C forwarder, the stub, the shim wrapper and frozen stage1's own table. No call exists, and no parity gate over the table was found in Makefiles, tools or CI.
- **Claim** (X-c-named-once-14, G1-dead, 118-123): rcore_table row for the never-called native_ctx_frame_slot_eff.
  - Evidence: No call site. Part of the chain in finding 13.
  - Defence: No .kai call site. The table is consumed by name. The stage1 row does not depend on the stage2 row or the C symbol.
- **Second judge** (remove, net 6, risk low): No kaikai code in stage2 calls native_ctx_frame_slot_eff. Other hits are stage1's own table and the C definition, stub and shim forwarder, which compile without this row. The forwarder becomes dead as a follow-up.

### 144-147  net 4, risk low, dead-code
- **Claim** (P163-17, G1-dead, 144-147): Prim rows llvm_int64_type, llvm_int32_type, llvm_ptr_type and llvm_void_type are never called.
  - Evidence: No call in any stage2 .kai (the native_ctx_i64t/i32t/ptrt/voidt cached accessors are used instead). C side: only the forwarders and stubs.
  - Defence: The tree-wide search finds only rows, C forwarders, stubs and stage1's own table. There is no caller and no shim wrapper.
- **Second judge** (remove, net 4, risk low): A tree-wide word search finds no kaikai call to llvm_int64_type, int32_type, ptr_type or void_type; the backend uses the native_ctx_*t prims. stage1 keeps its own table.

### 153-153  net 1, risk low, dead-code
- **Claim** (P163-18, G1-dead, 153-153): Prim row llvm_fn_type_1 is never called.
  - Evidence: No `llvm_fn_type_1(` in any stage2 .kai; only llvm_ctx.h:381 and the stub.
  - Defence: Only llvm_ctx.h, the stub and stage1's table mention it. The comment at 148-151 naming fn_type_1 needs trimming.
- **Second judge** (remove, net 1, risk low): llvm_fn_type_1 has no kaikai call site. The function-types comment above the rows must drop its fn_type_1 mention.

### 163-163  net 1, risk low, dead-code
- **Claim** (P163-19, G1-dead, 163-163): Prim row llvm_builder_new is never called.
  - Evidence: No `llvm_builder_new(` call in any stage2 .kai; only the C forwarder and stub.
  - Defence: No caller anywhere. Only the forwarder, stub and stage1's table mention it.
- **Second judge** (remove, net 1, risk low): llvm_builder_new has no kaikai call site; the only other hits are stage1's table and the C definitions.

### 165-166  net 2, risk low, dead-code
- **Claim** (P163-20, G1-dead, 165-166): Prim row llvm_position_at_start is never called.
  - Evidence: No `llvm_position_at_start(` in any stage2 .kai; entry allocas go through llvm_build_alloca_entry, which restores the position itself.
  - Defence: No caller in kaikai or C. Only the definition, stub and stage1's table mention it.
- **Second judge** (remove, net 2, risk low): llvm_position_at_start has no kaikai call site. Its row and one-line comment can go.

### 250-256  net 7, risk low, dead-code
- **Claim** (P163-21, G1-dead, 250-256): Prim rows llvm_build_call_0 and llvm_build_call_1 are never called.
  - Evidence: No call site in any stage2 .kai; calls are built with llvm_build_call_n or native_build_call. The comment at 247-249 would need trimming.
  - Defence: call_0 and call_1 have no caller and no shim wrapper, only forwarders, stubs and stage1's table. The comment at 247-249 needs trimming.
- **Second judge** (remove, net 7, risk low): llvm_build_call_0 and call_1 have no kaikai call site, while call_n is used. The comment above must be trimmed to describe call_n only.

### 263-270  net 6, risk low, dead-code
- **Claim** (P163-22, G1-dead, 263-270): Prim row llvm_build_invoke_n is never called from kaikai.
  - Evidence: No `llvm_build_invoke_n(` in any stage2 .kai; invokes come from native_build_call in C. The C function stays if the C side uses it; only the row and the shim wrapper (runtime_llvm_native_shim.c:47) are surplus.
  - Defence: No kaikai caller, and native_build_call invokes LLVMBuildInvoke2 directly rather than this forwarder. The row is 265-270. The comment at 263-264 also documents landingpad_cleanup and resume, so reword it instead of deleting it.
- **Claim** (X-c-named-once-6, G1-dead, 265-270): rcore_table row for the never-called llvm_build_invoke_n. The comment above (263-264) also documents the landingpad and resume contract, so trim only its invoke_n part.
  - Evidence: No call site in any .kai source. Part of the chain in finding 5.
  - Defence: The row has no call site and no stage1 counterpart. rcore_table is consumed by name, not by position. The name is pre-bound for the typer, but it is an undocumented compiler-internal prim needing LLVM handles. Trim the comment at 263-264, keeping any landingpad/resume wording still wanted for the neighbouring rows.
- **Second judge** (remove, net 6, risk low): llvm_build_invoke_n is never called from kaikai; only the C definitions and the shim forwarder mention it. The landingpad and resume contract in the comment should stay, reworded.

### 323-323  net 1, risk low, dead-code
- **Claim** (P163-23, G1-dead, 323-323): Prim row llvm_build_inttoptr is never called.
  - Evidence: No `llvm_build_inttoptr(` in any stage2 .kai (ptrtoint is used); the comment at 321 claims a read-back path with no caller.
  - Defence: Only the row, forwarder, stub, shim wrapper and stage1's table mention it. The comment at 321 needs rewording, because ptrtoint stays.
- **Claim** (X-c-named-once-10, G1-dead, 323-323): rcore_table row for the never-called llvm_build_inttoptr.
  - Evidence: No call site. Part of the chain in finding 9.
  - Defence: The row has no call site. Nothing requires the stage1 and stage2 tables to match: invoke_n already exists only in stage2. Reword the ptrtoint/inttoptr comment at line 321.
- **Second judge** (remove, net 1, risk low): llvm_build_inttoptr has no kaikai call site. The shared ptrtoint/inttoptr comment should be trimmed to match.

### 325-339  net 15, risk low, dead-code
- **Claim** (P163-24, G1-dead, 325-339): Prim rows llvm_get_undef, llvm_build_insertvalue and llvm_build_extractvalue, and their comment on SSA struct values, are dead.
  - Evidence: No call in any stage2 .kai. Struct passing uses the byval/sret path with llvm_build_struct_gep (rows below).
  - Defence: get_undef, insertvalue and extractvalue have no caller anywhere. Only forwarders, stubs and stage1's own table mention them.
- **Second judge** (remove, net 15, risk low): llvm_get_undef, insertvalue and extractvalue have no kaikai call site; only stage1's table and the C definitions remain. Lines 325-339 go with their comment.

## `stage2/compiler/operators.kai`

### 17-17  net 1, risk low, dead-code
- **Claim** (P163-28, G1-dead, 17-17): compiler.ast_ids is imported twice.
  - Evidence: Lines 16 and 17 are identical imports.
  - Defence: Exact duplicate of the import on line 16.
- **Second judge** (remove, net 1, risk low): operators.kai imports compiler.ast_ids on both line 16 and line 17.

## `stage2/compiler/parse_atoms.kai`

### 8-9  net 2, risk low, dead-code
- **Claim** (P163-29, G1-dead, 8-9): compiler.ast_build and compiler.ast_ids are imported twice.
  - Evidence: Lines 6-7 already import both; lines 8-9 repeat them.
  - Defence: Exact duplicates of the imports on lines 6-7.
- **Second judge** (remove, net 2, risk low): parse_atoms.kai lines 8-9 repeat the imports on lines 6-7.

## `stage2/compiler/parse_control.kai`

### 7-8  net 2, risk low, dead-code
- **Claim** (P166-1, G1-dead, 7-8): `import compiler.ast_build` and `import compiler.ast_ids` are each written twice.
  - Evidence: Lines 5-6 import ast_build and ast_ids; lines 7-8 repeat them verbatim.
  - Defence: Lines 7-8 repeat lines 5-6 exactly and I found nothing that depends on the repetition. The same doubled imports appear in parse_state.kai and scalar_ty.kai, which looks like an artifact of an earlier module split.
- **Second judge** (remove, net 2, risk low): parse_control.kai lines 7-8 repeat the imports on lines 5-6.

## `stage2/compiler/parse_lexical.kai`

### 13-15  net 3, risk low, dead-code
- **Claim** (P169-1, G1-dead, 13-15): compiler.ast_build, compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 10-12 already import the same three modules; lines 13-15 repeat them verbatim.
  - Defence: Verbatim repeat of lines 10-12. No defence found. In a scratch copy with these lines deleted, `kai typecheck main.kai` (0.210.2, same as VERSION) exits 0 with no output.
- **Claim** (X-dups-compiler-1-32, G1-dead, 13-15): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/parse_lexical.kai:10
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): parse_lexical.kai lines 13-15 repeat the imports on lines 10-12.

## `stage2/compiler/parse_state.kai`

### 10-12  net 3, risk low, dead-code
- **Claim** (P169-2, G1-dead, 10-12): compiler.ast_build, compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 7-9 already import the same three modules.
  - Defence: Verbatim repeat of lines 7-9. Deleted in the same scratch typecheck, which was clean.
- **Claim** (X-dups-compiler-1-33, G1-dead, 10-12): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/parse_state.kai:7
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): parse_state.kai lines 10-12 repeat the imports on lines 7-9.

### 594-599  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P169-3, G1-dead, 594-599): p_count_newlines has no caller.
  - Evidence: A repo-wide grep for p_count_newlines finds only its definition (595) and its own recursive call (596).
  - Defence: A whole-tree grep finds only the definition and its self-recursive call. It is pub(pkg), so it is not public API.

## `stage2/compiler/parse_stmt.kai`

### 10-13  net 2, risk low, dead-code
- **Claim** (P169-4, G1-dead, 10-13): parse_stmt imports compiler.symtab (line 11) and compiler.written (line 13) but names nothing from either.
  - Evidence: No st_*, sym_*, NCls, Written, written( or written_text occurs in the file. binder_written and ref_written come from ast_ids.kai:225 and 273. Not compile-checked (audit is read-only).
  - Defence: parse_stmt names no pub symbol or constructor of symtab, and none of written (the only 'written' hit is the import line). I deleted both imports in a scratch copy and `kai typecheck main.kai` was clean. Both modules are still loaded by others. A full selfhost and the stage1 bootstrap were not run. I did not establish why the unused-import warning does not already flag them.
- **Second judge** (remove, net 2, risk low): Checked the top-level names of symtab (96) and written against parse_stmt.kai; none appear. written's only impl (Show) stays linked through other importers. Not compiled.

## `stage2/compiler/perceus.kai`

### 8-9  net 2, risk low, dead-code
- **Claim** (P174-1, G1-dead, 8-9): compiler.ast_build and compiler.ast_ids are imported twice.
  - Evidence: Lines 6-7 already import both modules.
  - Defence: Exact repeats of the imports at lines 6-7.
- **Second judge** (remove, net 2, risk low): The ast_build and ast_ids import lines are literally repeated in perceus.kai.

## `stage2/compiler/perceus_borrow.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P175-14, G1-dead, 9-11): Three duplicate imports: ast_build, ast_decl and ast_ids.
  - Evidence: Lines 7-9 already import compiler.ast_build, ast_decl and ast_ids, and lines 9-11 import them again (ast_build at 7 and 9, ast_decl at 8 and 10, ast_ids at 9 and 11).
  - Defence: Lines 9-11 repeat the imports on lines 6-8 (ast_build, ast_decl, ast_ids) with no qualifier or selective list.
- **Claim** (X-dups-compiler-1-34, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/perceus_borrow.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): ast_build, ast_decl and ast_ids are imported twice.

## `stage2/compiler/perceus_exit_drops.kai`

### 13-15  net 3, risk low, dead-code
- **Claim** (P178-1, G1-dead, 13-15): Imports of infer_glue, infer_env and infer_state are unused.
  - Evidence: No fn, type, effect, const or constructor declared in those three modules occurs in this file's code, and none of the three has an impl block. Not compile-verified.
  - Defence: Comment-stripped name scan found no fn, type or constructor of infer_glue, infer_env or infer_state used here, and none has an impl block. perceus_payer, also imported, imports all three, so the import closure should not change. By reading, not compile-verified.
- **Second judge** (remove, net 3, risk low): No top-level name of infer_glue, infer_env or infer_state occurs in perceus_exit_drops.kai. Not compiled.

## `stage2/compiler/perceus_lend.kai`

### 11-13  net 3, risk low, dead-code
- **Claim** (P178-2, G1-dead, 11-13): Imports of infer_glue, infer_env and infer_state are unused.
  - Evidence: Same name scan: no declaration of those modules is referenced, and they have no impl blocks. Not compile-verified.
  - Defence: Same scan and result for perceus_lend; perceus_payer keeps the three modules in the closure. Not compile-verified.
- **Second judge** (remove, net 3, risk low): No top-level name of the three infer modules occurs in perceus_lend.kai; list_has_int comes from its own infer_apply import. Not compiled.

## `stage2/compiler/perceus_payer.kai`

### 8-12  net 5, risk low, dead-code
- **Claim** (P181-1, G1-dead, 8-12): Duplicate imports of ast_build and ast_ids (8-9) and three imports with no used symbol: infer_glue, infer_env, infer_state (10-12).
  - Evidence: Lines 6-7 already import the first two. A script collecting the fn, type and constructor names each imported module declares found none of infer_glue/env/state used in this file; those modules declare no impls. Not verified by compiling.
  - Defence: 8-9 repeat 6-7. A declared-name script over infer_glue, infer_env and infer_state matched only builtin or type-name false positives, none of them impls. A second check found no name used here that lives only in a module not directly imported. Other perceus modules still import all three. Not compiled.
- **Second judge** (remove, net 5, risk low): Two repeated imports, plus three infer modules with no name used in perceus_payer.kai. Not compiled.

## `stage2/compiler/perceus_read_walk.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P181-2, G1-dead, 9-11): Imports infer_glue, infer_env and infer_state with no used symbol.
  - Evidence: Same symbol-set check: nothing these modules declare appears in the file (infer_apply is used for list_has_int and stays). Not verified by compiling.
  - Defence: Same two symbol checks as P181-1: nothing from the three modules is used, and no missing direct import appears. list_has_int comes from infer_apply, which stays. Not compiled.
- **Second judge** (remove, net 3, risk low): No top-level name of infer_glue, infer_env or infer_state occurs in perceus_read_walk.kai. Not compiled.

## `stage2/compiler/perceus_reuse.kai`

### 8-9  net 2, risk low, dead-code
- **Claim** (P181-3, G1-dead, 8-9): ast_decl and ast_ids are imported twice.
  - Evidence: Lines 6-7 are identical to 8-9.
  - Defence: Read the header: lines 8-9 repeat 6-7 verbatim.
- **Second judge** (remove, net 2, risk low): Lines 8-9 of perceus_reuse.kai repeat lines 6-7 exactly.

### 441-442  net 2, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-54, G1-dead, 441-442): reuse_slot_cells is orphaned by the dead rv_slot_settles and rv_slot_leaf_dups.
  - Evidence: Its only callers are in the dead range of emit_reuse.kai.
  - Defence: Only callers are the dead rv_slot_settles and rv_slot_leaf_dups.

### 513-526  net 14, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P181-5, G1-dead, 513-526): reuse_ctor_id (513-522) and reuse_same_ctor (524-525) have no caller.
  - Evidence: grep -rnw over the whole repo finds only the two definitions. Both are pub(pkg), so they are not stdlib API.
  - Defence: grep over stage0/1/2, tools, scripts and docs finds only the definitions. git show b904d4687 shows their callers were in the AST-to-C lowering deleted there. Both are pub(pkg).
- **Claim** (X-named-once-53, G1-dead, 513-525): reuse_ctor_id and reuse_same_ctor are unused.
  - Evidence: Each name occurs once in the tree.
  - Defence: Neither function has a caller.

## `stage2/compiler/pipe_fusion.kai`

### 4-5  net 2, risk low, dead-code
- **Claim** (P181-4, G1-dead, 4-5): ast_build and ast_ids are imported twice.
  - Evidence: Lines 2-3 are identical to 4-5.
  - Defence: Lines 4-5 repeat 2-3 verbatim.
- **Second judge** (remove, net 2, risk low): Lines 4-5 of pipe_fusion.kai repeat lines 2-3 exactly.

## `stage2/compiler/proto_ids.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P184-5, G1-dead, 9-11): compiler.ast_build, compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 6-8 import the same three modules.
  - Defence: Exact repeats of the imports at lines 6-8.
- **Claim** (X-dups-compiler-1-35, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/proto_ids.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 of proto_ids.kai repeat lines 6-8. Both claims cover the same lines.

## `stage2/compiler/proto_resolve.kai`

### 8-9  net 2, risk low, dead-code
- **Claim** (P184-6, G1-dead, 8-9): compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 6-7 import the same two modules.
  - Defence: Exact repeats of the imports at lines 6-7.
- **Second judge** (remove, net 2, risk low): Lines 8-9 of proto_resolve.kai repeat lines 6-7.

## `stage2/compiler/protos.kai`

### 35-81  net 3, risk low, dead-code
- **Claim** (P184-8, A1-speculative, 35-81): validate_impls and validate_impls_loop thread a reg: ProtocolReg parameter that nothing reads.
  - Evidence: reg appears only in the signatures and in the forwarding calls at lines 49, 74 and 76. validate_impl (line 95) does not take it. validate_impls has a single caller, at line 600.
  - Defence: reg is only forwarded between validate_impls and its loop, and validate_impl does not take it. There is one caller. The net saving is two signature lines and one argument line; the other forwards are inline. validate_impl_methods is a separate function that does use reg.
- **Second judge** (remove, net 3, risk low): reg is only passed to the recursive call, and validate_impl never receives it. Drop the two parameter lines and the argument lines, including at the call near protos.kai:600.

## `stage2/compiler/protos_calls.kai`

### 10-12  net 3, risk low, dead-code
- **Claim** (P184-3, G1-dead, 10-12): compiler.ast_build, compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 6-8 import the same three modules.
  - Defence: Exact repeats of the imports at lines 6-8. No tool or Makefile depends on the repetition.
- **Second judge** (remove, net 3, risk low): Lines 10-12 of protos_calls.kai repeat lines 6-8.

### 18-19  net 2, risk low, dead-code
- **Claim** (P184-4, G1-dead, 18-19): Imports compiler.infer_env and compiler.infer_state are unused.
  - Evidence: A script matching every pub/pub(pkg) fn, type, const and constructor of each imported module against the file body (comments, docs and strings stripped) found no name from infer_env or infer_state. infer_glue (line 17) also has no use today, but P184-1 would use it. Not compile-verified.
  - Defence: My own name scan of pub and pub(pkg) declarations and constructors in infer_env and infer_state found no use in protos_calls.kai, and neither has an impl or a re-export. Both modules are imported elsewhere. Not compile-verified. infer_glue is also unused today but P184-1 would use it.
- **Second judge** (remove, net 2, risk low): No pub function, type or constructor of infer_env or infer_state is used in protos_calls.kai, and neither declares impls. A static check found the names it uses covered by its other imports ('opt' was the one unrelated hit). Not compiled.

## `stage2/compiler/protos_check.kai`

### 8-9  net 2, risk low, dead-code
- **Claim** (P187-1, G1-dead, 8-9): `import compiler.ast_decl` and `import compiler.ast_ids` are each written twice.
  - Evidence: Lines 6-7 already import both; lines 8-9 repeat them verbatim. `uniq -d` on the import lines shows the same pattern in many other compiler modules.
  - Defence: Read the import block: lines 8-9 repeat lines 6-7 exactly. A repeated import adds nothing, and no registry or script was found that depends on it.
- **Second judge** (remove, net 2, risk low): Lines 8-9 of protos_check.kai repeat lines 6-7.

## `stage2/compiler/protos_derive.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P187-2, G1-dead, 9-11): `ast_build`, `ast_decl` and `ast_ids` are imported twice.
  - Evidence: Lines 6-8 import the same three modules.
  - Defence: Lines 9-11 repeat the imports of ast_build, ast_decl and ast_ids on lines 6-8.
- **Claim** (X-dups-compiler-1-36, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/protos_derive.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 of protos_derive.kai repeat lines 6-8.

## `stage2/compiler/protos_derive_binser.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P187-3, G1-dead, 9-11): `ast_build`, `ast_decl` and `ast_ids` are imported twice.
  - Evidence: Lines 6-8 import the same three modules.
  - Defence: Same repeated import triple as lines 6-8, verified in the file header.
- **Claim** (X-dups-compiler-1-37, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/protos_derive_binser.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 of protos_derive_binser.kai repeat lines 6-8.

## `stage2/compiler/protos_derive_binser_decode.kai`

### 8-8  net 1, risk low, dead-code
- **Claim** (P187-4, G1-dead, 8-8): `import compiler.symtab` appears unused.
  - Evidence: A token scan of the file body found no pub fn, type or constructor of symtab.kai. Not confirmed by compiling.
  - Defence: Word-grepped every pub fn and type of symtab.kai, plus its constructors, in the file: no hits (SymId lives in ast_ids.kai). A scratch copy of stage2/compiler with this import and the written import removed passed 'kai check' on the module with exit 0 (kai 0.210.2).
- **Second judge** (remove, net 1, risk low): No symtab definition is used in protos_derive_binser_decode.kai (SymId comes from ast_ids). Checked statically, not compiled.

### 13-13  net 1, risk low, dead-code
- **Claim** (P187-5, G1-dead, 13-13): `import compiler.written` appears unused.
  - Evidence: A token scan of the file body found no pub symbol of written.kai (no written_text or binder helper from it). Not confirmed by compiling.
  - Defence: The only hits for 'written' are binder_written (defined in ast_ids.kai:273) and prose; no Written or written_text use. 'kai check' on a scratch copy without the import exited 0.
- **Second judge** (remove, net 1, risk low): Nothing from compiler.written (Written, written, written_text) is used in the file; binder_written is defined elsewhere. No string interpolation there needs Show for Written. Checked statically, not compiled.

## `stage2/compiler/pub_access_decl.kai`

### 956-974  net 4, risk low, dead-code
- **Claim** (P193-20, A1-speculative, 956-974): pa_proto_pub_loop carries both `verdict` and `seen`, but verdict is only false once seen is true.
  - Evidence: Initial (true, false); a pub match returns true; a non-pub match sets (false, true). The result equals `not seen` at the end of the list, so verdict is redundant.
  - Defence: Traced the states: only (true,false) and (false,true) are reachable, so the final result equals `not seen`. The function is private with one caller. The exact line saving depends on how fmt wraps the shorter signature.
- **Second judge** (remove, net 4, risk low): seen is set only together with verdict=false, and an exporting match returns at once. So the result at [] equals verdict, and seen can be dropped.

## `stage2/compiler/purity_traps.kai`

### 21-22  net 2, risk low, dead-code
- **Claim** (P196-12, G1-dead, 21-22): compiler.ast_decl and compiler.ast_ids are imported twice.
  - Evidence: Lines 19-20 already import both.
  - Defence: Lines 21-22 repeat the imports at 19-20 exactly, as confirmed by grepping the import lines.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are imported twice (lines 19-22); the second pair is redundant.

## `stage2/compiler/qual_head.kai`

### 24-25  net 2, risk low, dead-code
- **Claim** (P196-13, G1-dead, 24-25): compiler.ast_decl and compiler.ast_ids are imported twice.
  - Evidence: Lines 22-23 already import both.
  - Defence: Lines 24-25 repeat the imports at 22-23.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are imported twice (lines 22-25).

## `stage2/compiler/raw_border.kai`

### 13-13  net 1, risk low, dead-code
- **Claim** (P196-16, G1-dead, 13-13): Duplicate import of compiler.ast_ids.
  - Evidence: Line 12 is the same import.
  - Defence: Exact repeat of the import on line 12.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported on both line 12 and line 13.

## `stage2/compiler/rec_stamp.kai`

### 22-23  net 2, risk low, dead-code
- **Claim** (P196-17, G1-dead, 22-23): compiler.ast_decl and compiler.ast_ids are imported twice.
  - Evidence: Lines 20-21 already import both.
  - Defence: Lines 22-23 repeat the imports at 20-21.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are imported twice (lines 20-23).

### 223-249  net 27, risk low, dead-code, proven: deleted and typechecked
- **Claim** (X-named-once-16, G1-dead, 223-249): dense_head_table and its ht_* helpers are dead.
  - Evidence: dense_head_table occurs only at its definition. ht_pairs, ht_fill, ht_pad and ht_replace are reached only from it.
  - Defence: dense_head_table has no caller and the ht_* helpers are used only by it.

## `stage2/compiler/refine_coerce.kai`

### 10-12  net 3, risk low, dead-code
- **Claim** (P196-19, G1-dead, 10-12): ast_build, ast_decl and ast_ids are imported twice.
  - Evidence: Lines 7-9 already import all three.
  - Defence: Lines 10-12 repeat the imports at 7-9.
- **Claim** (X-dups-compiler-1-39, G1-dead, 10-12): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/refine_coerce.kai:7
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 10-12 repeat the ast_build, ast_decl and ast_ids imports of lines 7-9.

## `stage2/compiler/refine_entail.kai`

### 7-7  net 1, risk low, dead-code
- **Claim** (P196-22, G1-dead, 7-7): Import of compiler.real_lit is unused.
  - Evidence: No RealLit or real_exact_text reference in the file beyond the import line (grep).
  - Defence: real_lit.kai exports RealLit, its BinSerialize impl and real_exact_text. refine_entail.kai references none of them and derives or serializes nothing.
- **Second judge** (remove, net 1, risk low): No RealLit or real_* name is used in refine_entail. refine_pred, which it imports, imports real_lit itself.

## `stage2/compiler/refine_types.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P199-1, G1-dead, 9-11): ast_build, ast_decl and ast_ids are imported a second time.
  - Evidence: Lines 9-11 repeat lines 6-8 verbatim.
  - Defence: Read the file: lines 9-11 repeat the imports on lines 6-8 word for word. The first copy already brings the modules in. I found no reason for the repeat.
- **Claim** (X-dups-compiler-1-40, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/refine_types.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 repeat the ast_build, ast_decl and ast_ids imports of lines 6-8.

## `stage2/compiler/refinements.kai`

### 318-321  net 2, risk low, dead-code
- **Claim** (P199-12, G1-dead, 318-321): The third CtrId field (the literal node) is constructed but never read. A stray '^binder ^ident ^literal' marker follows the type.
  - Evidence: grep CtrId shows only the construction at line 356 and the pattern CtrId(ident, idnode, _) at kir_lower_stmts.kai:227.
  - Defence: grep CtrId over the compiler finds only the construction at line 356 and the pattern CtrId(ident, idnode, _). The third field is never read, and the caret marker line documents nothing needed.
- **Second judge** (remove, net 5, risk low): The only consumer of CtrId (kir_lower_stmts.kai:227) discards the third field. Drop it with its 'literal node' comment and the stray marker line.

## `stage2/compiler/region.kai`

### 21-22  net 2, risk low, dead-code
- **Claim** (P199-17, G1-dead, 21-22): ast_decl and ast_ids are imported twice.
  - Evidence: Lines 21-22 repeat lines 19-20.
  - Defence: Lines 21-22 repeat lines 19-20 exactly.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are imported twice (lines 19-22).

### 68-92  net 5, risk low, dead-code
- **Claim** (P199-18, G1-dead, 68-92): RegionMarker.name, the region binder name, is filled in but never read. The record can collapse to Option[Expr] holding the block.
  - Evidence: rw_expr (lines 49-57) reads only rm.block. RegionMarker does not appear outside region.kai.
  - Defence: RegionMarker is used only in region.kai and rw_expr reads only .block, so name is never read. The single-param check on the lambda must remain, so the net saving is about 5 lines (record, its comment, possibly the written import), not 8.
- **Second judge** (remove, net 5, risk low): RegionMarker is private and only .block is read, so it can be Option[Expr]. This also frees the compiler.written import, used only for that field.

## `stage2/compiler/region_yield.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P199-20, G1-dead, 6-7): ast_decl and ast_ids are imported twice.
  - Evidence: Lines 6-7 repeat lines 4-5.
  - Defence: Lines 6-7 repeat lines 4-5 exactly.
- **Second judge** (remove, net 2, risk low): ast_decl and ast_ids are imported twice (lines 4-7).

## `stage2/compiler/resolve_program.kai`

### 55-65  net 11, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P202-1, G1-dead, 55-65): `resolve_decls_views` has no caller; every consumer uses `resolve_decls_looped`, `resolve_decls_stamped` or `resolve_program_views`.
  - Evidence: grep -w resolve_decls_views over stage2, tools, .github and Makefile finds only the definition and two doc strings (lines 66, 93). It is pub(pkg), so it is not public API.
  - Defence: grep -w over the whole tree finds only the definition and two #[doc] strings (lines 66, 93). It is pub(pkg), so not public API. git log -S shows no other use to defend. The doc at line 66, and at 93 if it survives, must be reworded.

## `stage2/compiler/resume_scan.kai`

### 9-14  net 4, risk low, dead-code
- **Claim** (P202-22, G1-dead, 9-14): `compiler.ast_build` and `compiler.ast_ids` are imported twice (lines 9-10), and `compiler.infer_glue` and `compiler.infer_state` (lines 13-14) supply no name used in this file.
  - Evidence: Lines 7-8 and 9-10 are identical. A script matching each import's pub fn, type, const and constructor names against the file body found none from infer_glue or infer_state. Not compile-verified for the unused pair.
  - Defence: Lines 9-10 repeat lines 7-8. I checked the whole file (356 lines) against the pub names of infer_glue and infer_state and found no use, and neither declares impls or protocols. lint.kai and others import both modules anyway. Not compile-verified.
- **Second judge** (remove, net 4, risk low): Lines 9-10 repeat 7-8. No name from infer_glue or infer_state appears in resume_scan.kai, and no impl or re-export was seen in them.

## `stage2/compiler/resume_segment.kai`

### 10-12  net 3, risk low, dead-code
- **Claim** (P205-1, G1-dead, 10-12): ast_build, ast_decl and ast_ids are imported a second time.
  - Evidence: Lines 10-12 repeat lines 7-9 verbatim.
  - Defence: Verbatim repeat of lines 7-9, so the first copy stays. A grep for a duplicate-import gate or rule found none.
- **Claim** (X-dups-compiler-1-41, G1-dead, 10-12): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/resume_segment.kai:7
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Exact duplicates of the import lines 7-9.

### 16-18  net 3, risk low, dead-code
- **Claim** (P205-2, G1-dead, 16-18): Imports of infer_env, infer_glue and infer_state with no referenced symbol.
  - Evidence: Matched the file body (comments and strings removed) against the top-level fn, type and constructor names of the three modules: no hit for infer_glue or infer_state, and only a spurious 'Binder' word for infer_env. Not verified by compiling.
  - Defence: No fn, type, const or constructor name of infer_env, infer_glue or infer_state occurs in the file, and no extern declarations or impls turned up there. Files load into one unit and these modules enter it through many other importers. No compiler-lint pin exists for this file. Not verified by compiling the compiler.
- **Second judge** (remove, net 3, risk low): No name defined by infer_env, infer_glue or infer_state appears in resume_segment.kai (symbol search, not compiled).

## `stage2/compiler/resume_split.kai`

### 13-14  net 2, risk low, dead-code
- **Claim** (P205-6, G1-dead, 13-14): ast_build and ast_ids are imported twice.
  - Evidence: Lines 13-14 repeat lines 11-12.
  - Defence: Verbatim repeat of lines 11-12.
- **Second judge** (remove, net 2, risk low): Exact duplicate import lines of ast_build and ast_ids.

## `stage2/compiler/ret_slots.kai`

### 17-17  net 1, risk low, dead-code
- **Claim** (P205-8, G1-dead, 17-17): ast_ids is imported twice.
  - Evidence: Line 17 repeats line 16.
  - Defence: Line 17 repeats line 16.
- **Second judge** (remove, net 1, risk low): ast_ids is imported on two consecutive lines.

## `stage2/compiler/rows.kai`

### 29-31  net 3, risk low, dead-code
- **Claim** (P205-12, G1-dead, 29-31): ast_ids is imported twice and ast_build twice, and no ast_ids symbol is referenced.
  - Evidence: Lines 30-31 repeat 28-29. No ast_ids top-level name or constructor appears in the body. Removing the last ast_ids import is not verified by compiling.
  - Defence: Lines 30-31 repeat 28-29. No ast_ids name or constructor occurs in rows.kai, and ast_ids is loaded by many other modules, so line 29 can go too. Line 29 was not verified by compiling.
- **Second judge** (remove, net 3, risk low): The second ast_build and both ast_ids imports go; no ast_ids name is referenced in rows.kai.

### 34-34  net 1, risk low, dead-code
- **Claim** (P205-13, G1-dead, 34-34): compiler.written is imported but unused.
  - Evidence: Neither `written` nor `written_text` occurs in the body. written.kai also has an `impl Show for Written`, which nothing here appears to call. Not verified by compiling.
  - Defence: Neither written nor written_text occurs, and rows.kai has no string interpolation that would use Show for Written. The module stays in the unit through other importers (impl-only imports are not reported as unused, but no impl use exists here). Not verified by compiling.
- **Second judge** (remove, net 1, risk low): No name from compiler.written appears in rows.kai. The file has no string interpolation, so its Show impl is not used implicitly.

## `stage2/compiler/scalar_ty.kai`

### 14-14  net 1, risk low, dead-code
- **Claim** (P205-16, G1-dead, 14-14): ast_ids is imported twice.
  - Evidence: Line 14 repeats line 13.
  - Defence: Line 14 repeats line 13.
- **Second judge** (remove, net 1, risk low): ast_ids is imported twice.

## `stage2/compiler/scope_view.kai`

### 8-10  net 3, risk low, dead-code
- **Claim** (P205-19, G1-dead, 8-10): ast_build, ast_decl and ast_ids are imported twice.
  - Evidence: Lines 8-10 repeat lines 5-7.
  - Defence: Verbatim repeat of lines 5-7.
- **Claim** (X-dups-compiler-1-42, G1-dead, 8-10): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/scope_view.kai:5
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 8-10 repeat lines 5-7 exactly.

### 792-801  net 10, risk low, dead-code
- **Claim** (P205-27, X1-duplicate, 792-801): sw_exprs becomes unused once the ECall and EIntrinsic arms fall through to prc_map_expr_kind.
  - Evidence: Its only non-recursive uses are lines 697 and 760.
  - Copy that stays: stage2/compiler/ast_map.kai:35
  - Defence: Only used by the ECall and EIntrinsic arms. Removable only together with P205-26.
- **Second judge** (remove, net 10, risk low): sw_exprs is called only by the ECall and EIntrinsic arms and by itself. It is dead once K2017 is applied, and must be removed together with it.

## `stage2/compiler/spawn_capture.kai`

### 23-24  net 2, risk low, dead-code
- **Claim** (P208-9, G1-dead, 23-24): compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 20-21 already import both modules.
  - Defence: Exact repeat of the imports at lines 20-21. I found nothing that depends on the repetition.
- **Second judge** (remove, net 2, risk low): Duplicate imports of ast_decl and ast_ids.

## `stage2/compiler/spawn_cross.kai`

### 136-140  net 5, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P208-12, G1-dead, 136-140): pub fn decl_module_origin has no callers.
  - Evidence: grep -rnw decl_module_origin over stage2 returns only the definition (spawn_cross.kai:137); the other substring hits are tag_decl_module_origin. Removing it may orphan the ast_decl import.
  - Defence: A whole-tree word grep for decl_module_origin finds only the definition; the other hits are tag_decl_module_origin, a different function. It is a compiler-internal pub, not stdlib API.
- **Claim** (X-named-once-55, G1-dead, 136-140): decl_module_origin is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/spawn_row.kai`

### 23-24  net 2, risk low, dead-code
- **Claim** (P208-13, G1-dead, 23-24): compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 21-22 already import both modules.
  - Defence: Exact repeat of the imports at lines 21-22.
- **Second judge** (remove, net 2, risk low): Duplicate imports of ast_decl and ast_ids.

## `stage2/compiler/symid_dump.kai`

### 22-23  net 2, risk low, dead-code
- **Claim** (P208-20, G1-dead, 22-23): compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 20-21 already import both modules.
  - Defence: Exact repeat of the imports at lines 20-21.
- **Second judge** (remove, net 2, risk low): Duplicate imports of ast_decl and ast_ids.

## `stage2/compiler/symtab.kai`

### 6-7  net 2, risk low, dead-code
- **Claim** (P211-1, G1-dead, 6-7): `import compiler.ast_decl` and `import compiler.ast_ids` are each imported twice.
  - Evidence: Lines 4-5 already import both; lines 6-7 repeat them.
  - Defence: Read the file header: lines 6-7 repeat the imports on lines 4-5. Found nothing that depends on a repeated import.
- **Second judge** (remove, net 2, risk low): Duplicate imports of ast_decl and ast_ids.

## `stage2/compiler/symtab_test.kai`

### 32-34  net 3, risk low, dead-code
- **Claim** (P211-2, G1-dead, 32-34): `ast_build`, `ast_decl` and `ast_ids` are imported a second time.
  - Evidence: Lines 29-31 import the same three modules; lines 32-34 repeat them.
  - Defence: Lines 32-34 repeat lines 29-31 (ast_build, ast_decl, ast_ids). symtab_test is imported by driver.kai and the duplicates add nothing.
- **Claim** (X-dups-compiler-1-43, G1-dead, 32-34): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/symtab_test.kai:29
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 32-34 repeat lines 29-31 exactly (ast_build, ast_decl, ast_ids).

## `stage2/compiler/tail_report.kai`

### 24-26  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P211-3, G1-dead, 24-26): `tailreport_fn` has no caller.
  - Evidence: grep -rnw tailreport_fn over stage2, stage0, stage1 and tools finds only its own definition at line 25. It is pub(pkg), not stdlib API.
  - Defence: A whole-tree grep finds only the definition. It is pub(pkg). Its callers went away with the AST-to-C lowering (git log -S shows f9b588eae and b904d4687).
- **Claim** (X-named-once-56, G1-dead, 24-25): tailreport_fn is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/tparam_bind.kai`

### 252-253  net 2, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P215-1, G1-dead, 252-253): tparam_bind_expr has no caller.
  - Evidence: grep -rnw tparam_bind_expr over the repo, excluding stage0 and stage1, finds only its definition at line 253. It is a compiler-internal module, not stdlib API. The doc describes an expression 'parsed after the pass ran' that no caller does.
  - Defence: git grep over the whole tree (excluding stage0 and stage1) finds only the definition. It is a compiler module, not stdlib. git log -S shows that 9150aab61 made interpolation bodies ordinary expressions, which removed the need.
- **Claim** (X-named-once-57, G1-dead, 252-253): tparam_bind_expr is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/tree_children.kai`

### 113-120  net 8, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P215-2, G1-dead, 113-120): ty_exists and tys_exist form a cluster that only calls itself.
  - Evidence: A repo-wide grep -rnw (excluding stage0 and stage1) shows only lines 114, 117 and 119 of this file. No other module references either name.
  - Defence: ty_exists and tys_exist are referenced only by each other anywhere in the tree. ty_kids stays because infer_handle_walk uses it.

## `stage2/compiler/trmc_exit_drops.kai`

### 21-21  net 1, risk low, dead-code
- **Claim** (P216-1, G1-dead, 21-21): Duplicate `import compiler.ast_ids`.
  - Evidence: Lines 20 and 21 are identical.
  - Defence: Lines 20 and 21 are the identical import.
- **Second judge** (remove, net 1, risk low): Line 21 repeats line 20 (import compiler.ast_ids).

## `stage2/compiler/trmc_self_call.kai`

### 15-15  net 1, risk low, dead-code
- **Claim** (P216-5, G1-dead, 15-15): Duplicate `import compiler.ast_ids`.
  - Evidence: Lines 14 and 15 are identical.
  - Defence: Lines 14 and 15 are the identical import.
- **Second judge** (remove, net 1, risk low): Line 15 repeats line 14 (import compiler.ast_ids).

## `stage2/compiler/type_scope.kai`

### 17-18  net 2, risk low, dead-code
- **Claim** (P217-1, G1-dead, 17-18): compiler.ast_decl and compiler.ast_ids are imported a second time.
  - Evidence: Lines 15-16 already import both; lines 17-18 repeat them verbatim.
  - Defence: Read the header: lines 17-18 repeat the imports on lines 15-16 (ast_decl, ast_ids) verbatim. A second import adds nothing.
- **Second judge** (remove, net 2, risk low): Lines 17-18 repeat lines 15-16.

## `stage2/compiler/type_scope_check.kai`

### 20-25  net 4, risk low, dead-code
- **Claim** (P217-5, G1-dead, 20-25): Imports of compiler.infer_glue, infer_env, infer_state and diag_type_text (lines 20, 22, 23, 25) appear unused.
  - Evidence: A script comparing each module's top-level names and constructors with the identifiers in this file (comments and strings stripped) found no overlap for these four. Lines 21 and 24 are used (ty_eq_shape, inf_ty_to_string). Not compile-verified.
  - Defence: Only lines 20, 22, 23 and 25 go (infer_glue, infer_env, infer_state, diag_type_text). No fn, type or constructor defined in those four modules appears in type_scope_check, checked with two scans including multi-line type declarations. They hold no impls, and both drivers that import this module also import at least infer_glue and diag_type_text. Left over from a module-merge commit. Not compile-verified.
- **Second judge** (remove, net 4, risk low): No top-level name of infer_glue, infer_env, infer_state or diag_type_text appears in the code of type_scope_check.kai (text scan; hits were type names such as Int and String only). The neighbouring infer_unify_rows and infer_handle_walk are used and stay. The modules are imported elsewhere. Not compiled, so confirm with a build.

## `stage2/compiler/type_text.kai`

### 7-7  net 1, risk low, dead-code
- **Claim** (P217-7, G1-dead, 7-7): compiler.ast_ids is imported twice.
  - Evidence: Lines 6 and 7 are both 'import compiler.ast_ids'.
  - Defence: Lines 6 and 7 of type_text.kai are both 'import compiler.ast_ids'.
- **Second judge** (remove, net 1, risk low): compiler.ast_ids is imported on lines 5 and 6. Delete line 6; the cited line 7 is compiler.kinds and must stay.

## `stage2/compiler/typed_cut.kai`

### 354-356  net 3, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P217-11, G1-dead, 354-356): tcut_no_defer has no caller.
  - Evidence: grep -w over stage2 and tools .kai files, and over stage2 and docs for non-markdown references, finds only the definition at line 355.
  - Defence: Searched the whole tree (compiler, tools, tests, Makefile, docs): only the definition. The one TcDefer construction (driver_solve.kai:324) builds the record directly. Compiler-internal, not stdlib API. The count includes the blank line.
- **Claim** (X-named-once-58, G1-dead, 354-355): tcut_no_defer is unused.
  - Evidence: The name occurs once. driver_solve.kai:324 builds TcDefer directly.
  - Defence: Single occurrence.

### 1171-1183  net 13, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P217-14, G1-dead, 1171-1183): tcut_infer_program has no caller; every user goes through tcut_infer_demand.
  - Evidence: grep -w over stage2 and tools finds only the definition and the backticked mention in the doc at line 1184, which needs rewording.
  - Defence: No caller anywhere in the tree; every user calls tcut_infer_demand. The range must include the #[doc] on line 1171, or it would stack on the next function's doc. The doc on line 1184 refers to this name and needs rewording; the sentence that an empty cache directory disables the cut should move there.

## `stage2/compiler/unbox.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P220-1, G1-dead, 9-11): ast_build, ast_decl and ast_ids are each imported a second time.
  - Evidence: Lines 9-11 repeat lines 6-8 verbatim.
  - Defence: Lines 9-11 repeat 6-8 exactly. A repeated import adds nothing, and I found no gate or script that depends on it.
- **Claim** (X-dups-compiler-1-44, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/unbox.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 repeat lines 6-8.

### 25-27  net 3, risk low, dead-code
- **Claim** (P220-2, G1-dead, 25-27): Unused imports infer_env, infer_state and diag_type_text.
  - Evidence: Matched the functions, types and constructors declared by these modules against the unbox.kai body with comments stripped. The only hits were the operator words 'and'/'or' and type names that come from other modules. Not compile-verified.
  - Defence: I matched the top-level fns, types and constructors of infer_env, infer_state and diag_type_text against the identifiers in unbox.kai with comments and docs stripped: no hits. Not compile-verified.
- **Second judge** (remove, net 3, risk low): Lines 25-27 (infer_env, infer_state, diag_type_text) have no names used in unbox.kai by text scan. Line 24, infer_glue, supplies Use and U and must stay. Not compiled, so confirm with a build.

### 356-361  net 6, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P220-4, G1-dead, 356-361): pub(pkg) raw_op_str has no caller.
  - Evidence: grep -rnw raw_op_str over the tree finds only the definition and docs/lane-experience-issue-677-phase1n3.md.
  - Defence: A whole-tree grep finds only the definition and a lane-experience doc. It is pub(pkg), so it is not public API.
- **Claim** (X-named-once-59, G1-dead, 356-360): raw_op_str is unused.
  - Evidence: It appears only here and in a docs/lane-experience note.
  - Defence: No code or test use; only docs/lane-experience notes.

## `stage2/compiler/unbox_pass.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P220-10, G1-dead, 9-11): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Identical to lines 6-8.
  - Defence: Exact repeat of lines 6-8.
- **Claim** (X-dups-compiler-1-45, G1-dead, 9-11): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/unbox_pass.kai:6
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 9-11 repeat lines 6-8.

## `stage2/compiler/unique_binders.kai`

### 18-20  net 3, risk low, dead-code
- **Claim** (P220-12, G1-dead, 18-20): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Identical to lines 15-17.
  - Defence: Exact repeat of lines 15-17.
- **Claim** (X-dups-compiler-1-46, G1-dead, 18-20): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/unique_binders.kai:15
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 18-20 repeat lines 15-17.

## `stage2/compiler/unit_walk.kai`

### 7-9  net 3, risk low, dead-code
- **Claim** (P220-14, G1-dead, 7-9): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Identical to lines 4-6.
  - Defence: Exact repeat of lines 4-6.
- **Claim** (X-dups-compiler-1-47, G1-dead, 7-9): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/unit_walk.kai:4
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 7-9 repeat lines 4-6.

## `stage2/compiler/unused_diag.kai`

### 9-11  net 3, risk low, dead-code
- **Claim** (P220-18, G1-dead, 9-11): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Identical to lines 5-7.
  - Defence: ast_build, ast_decl and ast_ids are already imported at lines 5-7.
- **Second judge** (remove, net 3, risk low): The duplicates of lines 4-6 are on lines 8-10, not 9-11: line 11 is compiler.diag and stays.

## `stage2/compiler/unwind_clauses.kai`

### 13-15  net 3, risk low, dead-code
- **Claim** (P220-20, G1-dead, 13-15): Duplicate imports of ast_build, ast_decl and ast_ids.
  - Evidence: Identical to lines 10-12.
  - Defence: Exact repeat of lines 10-12.
- **Claim** (X-dups-compiler-1-48, G1-dead, 13-15): Repeated import lines
  - Evidence: Same modules imported above.
  - Copy that stays: stage2/compiler/unwind_clauses.kai:10
  - Defence: Exact repeated imports, confirmed by scan.
- **Second judge** (remove, net 3, risk low): Lines 13-15 repeat lines 10-12.

### 543-561  net 19, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P220-21, G1-dead, 543-561): unw_effects_of and its result type UnwEffects have no caller.
  - Evidence: grep -rnw 'unw_effects_of|UnwEffects' over the tree finds only lines 544-552. The helpers it calls all have other users.
  - Defence: git log -S shows its caller was removed in b904d4687 (deletion of the AST-to-C lowering). No reference remains, it is pub(pkg), and the helpers it calls still have other users.
- **Claim** (X-named-once-60, G1-dead, 546-561): unw_effects_of is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

## `stage2/compiler/unwind_pend.kai`

### 209-215  net 7, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P223-14, G1-dead, 209-215): unw_bracketed has no caller.
  - Evidence: A repo-wide word grep finds only its definition; the lowering uses unw_call_of and unw_held directly.
  - Defence: Grep of the whole tree finds only the definition. git log -S shows the history includes the deletion of the AST-to-C lowering.
- **Claim** (X-named-once-61, G1-dead, 209-214): unw_bracketed is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: Single occurrence.

### 257-271  net 15, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P223-12, G1-dead, 257-271): unw_with_scr has no caller, so UnwFrame.scr is always false. The field (line 55), its doc (lines 42-43), the test in up_blank (line 122) and every `scr:` copy are dead too.
  - Evidence: A repo-wide word grep finds unw_with_scr only at its definition. The only `scr:` initialisers are `false` (lines 77, 190) or copies of u.scr; no other file reads or sets the field.
  - Defence: Whole-tree word grep finds unw_with_scr only at its definition. scr is only ever false or copied, so the field and its up_blank test are dead. pub(pkg), not public API.
- **Claim** (X-named-once-62, G1-dead, 257-270): unw_with_scr is unused.
  - Evidence: The name occurs once in the tree.
  - Defence: No caller. It is the only writer that could set UnwFrame.scr to true, so that field is now always false and is further dead weight.

## `stage2/compiler/user_cache.kai`

### 37-37  net 1, risk low, dead-code
- **Claim** (P223-22, G1-dead, 37-37): Redundant selective import of cache_fnv_bytes; compiler.cache is already imported whole.
  - Evidence: Line 32 is `import compiler.cache`, and cache_fnv_bytes is pub(pkg) at cache.kai:86. Not verified by building.
  - Defence: cache_delta.kai calls cache_fnv_bytes with only the whole `import compiler.cache`, so the selective import is redundant.
- **Second judge** (remove, net 1, risk low): cache_fnv_bytes is pub(pkg) and compiler.cache is already imported whole. cache_delta.kai uses it with only the whole import, and it has a single definition. Not compiled here.

## `stage2/compiler/util.kai`

### 49-82  net 34, risk low, dead-code, proven: deleted and typechecked
- **Claim** (P223-24, G1-dead, 49-82): The deferred string builder (SB, sb_new, sb_append, sb_to_list, sb_build) has no user.
  - Evidence: A repo-wide word grep for sb_new, sb_append and sb_build finds only util.kai and docs/lane-experience-issue-901.md. The `SB(` in driver_def.kai is an unrelated constructor.
  - Defence: No sb_* or SB type use outside util.kai and a lane doc; driver_def's SB is an unrelated constructor. It is a compiler-internal pub, not stdlib.
- **Claim** (X-named-once-17, G1-dead, 49-81): The SB string builder (type, sb_new, sb_append, sb_to_list, sb_build) is unused.
  - Evidence: sb_new has no reference and sb_append only a docs note. The SB hits in driver_def.kai and infer_instantiate.kai are an unrelated constructor and a comment.
  - Defence: No use of sb_* or the SB type; the SB in driver_def is an unrelated constructor. Start moved to 49 to take the section comment (49-56) that describes only this builder.

## `stage2/compiler/vec_surface.kai`

### 4-5  net 2, risk low, dead-code
- **Claim** (P226-1, G1-dead, 4-5): compiler.ast_build and compiler.ast_ids are imported twice.
  - Evidence: Lines 2-3 and 4-5 are the same two import lines.
  - Defence: Opened the file: lines 4-5 repeat the imports on lines 2-3. A duplicate import adds nothing.
- **Second judge** (remove, net 2, risk low): Lines 4-5 repeat the imports of compiler.ast_build and compiler.ast_ids exactly.
