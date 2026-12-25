# sml: stage2-compiler

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/compiler/bang_hoist.kai`

### 101-123  net 1, risk low, unused-option
- **Claim** (P19-21, A1-speculative, 101-123): bh_split takes a start index that every caller passes as 0, only to forward to bh_split_loop.
  - Evidence: The three callers (lines 60, 66-70, 76) all pass 0; grep of bh_split is local to the file.
  - Defence: bh_split is local to the file and all three callers pass 0.
- **Second judge** (remove, net 1, risk low): All three bh_split call sites (bang_hoist.kai:60, 66, 76) pass 0, and nothing else names it. bh_split_loop can be given 0 directly. Only about one line is saved, from the multi-line call in bh_pair.

## `stage2/compiler/borrow_infer.kai`

### 721-736  net 3, risk low, unused-option
- **Claim** (P19-33, A1-speculative, 721-736): BMap carries an `own` row list that is always empty, and bm_lookup searches it first.
  - Evidence: The only constructor site in stage2 is line 728, BMap([], ...). Every other use builds BorrowMap through bm_of or bm_empty.
  - Defence: grep across stage2 finds one BMap constructor or pattern site pair, both in borrow_infer.kai, and it always builds with []. The own-row lookup is dead.
- **Second judge** (remove, net 3, risk low): The only constructor of BMap is bm_of, which passes [] for own, and the only reader is bm_lookup. bm_first([]) returns [], so the lookup always falls through to the buckets.

## `stage2/compiler/build_target.kai`

### 120-121  net 2, risk low, impossible-case
- **Claim** (P19-37, D1-impossible, 120-121): js_native_diag handles DDoc and DAttr wrappers that cannot reach it.
  - Evidence: Its only caller path is driver_solve.kai:488-489 over typed_prog.decls. doc_strip_collect / doc_strip_all dissolve both wrappers right after parse (driver_load.kai:271,300; driver_front.kai:573; driver_core_load.kai:112).
  - Defence: dsc_loop consumes every top-level DDoc and DAttr on the root, import and core load paths; the parser rejects stacked docs. The other parse call found (cache roundtrip) never reaches this diagnostic. Other wrappers are not recursed into by this function anyway.
- **Second judge** (remove, net 2, risk low): The only caller is driver_solve on typed decls. The doc_strip walk in doc_attr dissolves DDoc and DAttr right after parse on the root, import and core load paths, and attach rejects a duplicate doc. The catch-all arm keeps the match total.

## `stage2/compiler/cache.kai`

### 68-71  net 4, risk low, pointless-wrapper
- **Claim** (P22-6, W1-passthrough, 68-71): cache_bytes_text only forwards to bytes_get_string with the same arguments
  - Evidence: Body is bytes_get_string(buf, off, n). All callers are in cache.kai (lines 49, 55, 57, 87).
  - Defence: A pure forward to bytes_get_string. All callers are in cache.kai (grepped stage2 and tools, including tests). The function is pub(pkg).
- **Claim** (X-passthrough-47, W1-passthrough, 68-70): cache_bytes_text forwards to bytes_get_string with the same arguments.
  - Evidence: Four calls, all in cache.kai (49, 55, 57, 87).
  - Defence: Same arguments as bytes_get_string; all four calls are in cache.kai.
- **Second judge** (remove, net 4, risk low): cache_bytes_text passes the same arguments to bytes_get_string. Its only callers are four sites inside cache.kai, and its doc adds no concept beyond the builtin's name.

### 137-139  net 2, risk low, impossible-case
- **Claim** (P22-7, D1-impossible, 137-139): 'sha mismatch' branch of cache_roundtrip_check cannot be taken
  - Evidence: cache_deserialize_module returns Some only via cache_read_header(buf, sha), which builds CHdr(want_sha, ..) (line 60), so sha2 is the very argument sha.
  - Defence: cache_read_header returns CHdr(want_sha, ..), already compared with the header bytes, and cache_deserialize_module passes it through. sha2 != sha cannot happen.
- **Second judge** (remove, net 2, risk low): cache_read_header returns CHdr(want_sha, ...), and that value flows unchanged into sha2, which is compared with the same sha. The branch cannot be taken, and a search finds no expected output containing 'sha mismatch'.

## `stage2/compiler/cache_delta.kai`

### 174-213  net 10, risk medium, legacy
- **Claim** (P22-11, L1-legacy, 174-213): Identity list copies (map(x, a => a), row2) and their comments work around a stage1 compiler bug, but stage1 no longer compiles stage2
  - Evidence: Comments 174-179 and 204-206 blame the stage1 bootstrap compiler. docs/build-system.md:154 says stage0/stage1 do not compile stage 2; the default KAIC_BOOT is the previous release.
  - Defence: Added in ef04f8968 for a stage1 codegen fault, before the release boot (4f9a97c64). Stage1 no longer compiles stage2 (docs/build-system.md:154). --cache-typed-selftest covers these shapes and runs through the typedc_* cache fixtures. Not built to verify that a kaic2 boot is free of the fault, so run that gate after removing.
- **Second judge** (remove, net 12, risk medium): docs/build-system.md states stage1 does not compile stage2, and stage1 has no pub(pkg), so the identity maps, row2 and their comments guard against a compiler that never builds this file. The effect on the current compiler's memory handling was not built or run, so selfhost and tests must confirm it.

### 269-276  net 5, risk medium, legacy
- **Claim** (P22-12, L1-legacy, 269-276): canon_scheme copies three list slots for the same obsolete stage1 slot-corruption idiom
  - Evidence: let tvs2/rvs2/dvs2 = map(xs, i => i); comment 269-270 names the stage1 bootstrap. The appearance-order note in 270-273 should survive. See docs/build-system.md:154.
  - Defence: Same obsolete stage1 idiom. The note about appearance order must stay. The selftest gate covers canon_scheme.
- **Second judge** (remove, net 5, risk medium): Same obsolete stage1 idiom: drop the three identity maps and the two comment lines about them, and keep the comment on renumbering order.

### 401-404  net 3, risk medium, legacy
- **Claim** (P22-13, L1-legacy, 401-404): canon_unioninfo copies the variant list for the same obsolete stage1 workaround
  - Evidence: Comment 401-402 plus let tys2 = map(tys, ty => ty); stage1 does not compile stage2 (docs/build-system.md:154).
  - Defence: Same obsolete stage1 idiom for the union variant list. No other reason for the copy found in git log or the code.
- **Second judge** (remove, net 3, risk medium): Same obsolete stage1 idiom: the tys2 identity map and its two comment lines go, and tys is passed directly.

## `stage2/compiler/cache_key.kai`

### 9-9  net 1, risk low, impossible-case
- **Claim** (P23-10, D1-impossible, 9-9): ck_nibble clamps n to [0,15] although its only caller already guarantees that range
  - Evidence: ck_nibble is private; the sole call is ck_nibble((h % 16 + 16) % 16) at line 20.
  - Defence: ck_nibble is private with one caller passing (h % 16 + 16) % 16, always in [0,15]. Grepped stage2 for other callers.
- **Second judge** (remove, net 1, risk low): ck_nibble is private, and its only caller passes (h % 16 + 16) % 16, which is always in 0..15, so the clamp never acts.

## `stage2/compiler/closure_spec.kai`

### 63-86  net 2, risk low, unused-option
- **Claim** (P25-1, A1-speculative, 63-86): cspec_fixpoint takes an `orig` parameter that is only passed back to itself and never read.
  - Evidence: `orig` appears at line 63 (declaration) and line 85 (recursive call) only; the caller at line 44 passes `stamped` twice to fill it.
  - Defence: Read the whole file: `orig` is only declared and passed back to itself in the recursion. cspec_fixpoint is private with two call sites (entry and self). Nothing reaches it by string.
- **Second judge** (remove, net 2, risk low): orig appears only as a parameter and as its own pass-through in the recursive call. The single external call passes stamped twice.

## `stage2/compiler/closure_spec_emit.kai`

### 216-217  net 2, risk low, pointless-wrapper
- **Claim** (P25-16, W1-passthrough, 216-217): map_opt only forwards to `map` on an Option.
  - Evidence: Body is `map(o, f)`; grep finds no caller outside this file (uses at lines 680-703), and fresh_opt_binder already calls map directly (line 656).
  - Defence: The body is just `map(o, f)`. grep over stage2 finds no user outside closure_spec_emit.kai, and fresh_opt_binder already calls map on an Option directly.
- **Second judge** (remove, net 2, risk low): map_opt is a plain map on Option with three callers, all in the same file. No other module uses it, and it names nothing that map does not.

## `stage2/compiler/core_cut.kai`

### 259-269  net 4, risk low, impossible-case
- **Claim** (P28-10, D1-impossible, 259-269): dm_protos re-checks pid_is_disp and has an unreachable [] branch.
  - Evidence: dm_protos is called only from dm_dispatch (line 196), and dm_dispatch is called only from dm_ref line 176, inside the pid_is_disp(dm.ids, s) branch.
  - Defence: grep shows dm_protos is called only from dm_dispatch, which is called only from dm_ref inside the pid_is_disp branch. Both are private.
- **Second judge** (remove, net 4, risk low): dm_protos is called only from dm_dispatch, whose only caller is the pid_is_disp branch of dm_ref with the same dm and s, so the guard is always true.

## `stage2/compiler/core_front.kai`

### 186-229  net 2, risk low, unused-option
- **Claim** (P28-20, A1-speculative, 186-229): check_loop threads a `cx` parameter that is always fc.cx.
  - Evidence: The only external call (lines 186-203) passes cx and a FrontCtx built with `cx: cx`. The recursive calls pass both unchanged.
  - Defence: grep shows one external call, which builds FrontCtx with cx: cx, and the recursion passes both through unchanged. The parameter line and the argument line can go.
- **Second judge** (remove, net 2, risk low): check_loop is entered only from core_front_check with fc.cx equal to cx, and recurses with both unchanged. check_line can take fc.cx.

## `stage2/compiler/derive_reach.kai`

### 823-825  net 2, risk low, pointless-wrapper
- **Claim** (P31-12, W1-passthrough, 823-825): `dp_home_name(home, root)` only returns `home ?? root` and has one caller.
  - Evidence: The only use is `map(cands, c => dp_home_name(c, ps_root(ps)))` at line 810.
  - Defence: dp_home_name is only home ?? root, with one use at line 810. It can be written inline as c => c ?? ps_root(ps). No other references in the tree.
- **Second judge** (remove, net 2, risk low): A private one-line `home ?? root` with a single lambda caller. It can be inlined as `c => c ?? ps_root(ps)`. It adds no type or boundary.

## `stage2/compiler/desugar_brand.kai`

### 480-485  net 4, risk low, impossible-case
- **Claim** (P34-25, W1-passthrough, 480-485): split_last_arg checks for [] and then calls split_last_loop, which already returns NoLast for [].
  - Evidence: Line 489 is '[] -> NoLast' in split_last_loop, so the outer match adds nothing.
  - Defence: split_last_loop already returns NoLast for [] with an empty accumulator, so split_last_arg can be 'split_last_loop(args_, [])'. The function itself stays (called from desugar_nursery.kai:879).
- **Second judge** (remove, net 4, risk low): split_last_loop already returns NoLast for [], so the outer match is redundant. Keep split_last_arg as a one-line call with an empty accumulator; it has one external caller, in desugar_nursery.

## `stage2/compiler/diag_type_text.kai`

### 119-145  net 4, risk low, impossible-case
- **Claim** (P40-12, D1-impossible, 119-145): build_wrong_arity_diag handles a callee that is not TyFnT (np = 0 and an empty sig_notes arm), which cannot reach it.
  - Evidence: The sole caller, infer_instantiate.kai:786-796, is gated by arity_mismatch_of (687-695), which returns Some only for TyFnT after the same apply_ty.
  - Defence: The sole caller (infer_instantiate.kai:786-796) passes apply_ty(st.sub, callee_ty) after arity_mismatch_of returned Some on that same value, which only happens for TyFnT. Passing np in would drop both dead arms.
- **Second judge** (remove, net 4, risk low): The only caller is reached after arity_mismatch_of returned Some, which needs apply_ty(sub, callee_ty) to be TyFnT, and it passes that same resolved type. The inner match in sig_notes can go. Dropping the `np = 0` arm needs np passed in (the caller currently discards Some(np)), which is why the saving is smaller than claimed.

### 988-990  net 3, risk low, impossible-case
- **Claim** (P40-11, D1-impossible, 988-990): tbl_place checks rank < 0, which its only caller has already excluded; the function then only forwards to tbl_place_loop.
  - Evidence: The sole call is at 968, inside the else branch of 'if rank < 0' (963-969).
  - Defence: The only call to tbl_place is in the else branch of 'if rank < 0', so the guard cannot fire.
- **Second judge** (remove, net 3, risk low): tbl_place has one caller, in the else branch of `rank < 0`, so its guard is always false. Call tbl_place_loop directly.

## `stage2/compiler/driver.kai`

### 43-98  net 55, risk low, pointless-wrapper
- **Claim** (P40-32, W1-passthrough, 43-98): compile_source takes 26 positional parameters only to repack them into Req and call compile_req.
  - Evidence: Lines 71-98 are a field-for-field Req literal. The two callers (258, 427) can build Req with named fields, which also removes the run of positional "" arguments at 280-284. The module doc names compile_source and would need updating.
  - Defence: A field-for-field Req literal with two callers in the same file. No tools or gates refer to compile_source by name. Comments elsewhere and the module doc mention it and would need updating.
- **Second judge** (remove, net 55, risk low): compile_source only repacks 26 positional parameters into Req. It is private with two callers (driver.kai 258 and 427), which can build Req by field name in the same number of lines. The record literal still forces every field. Several comments name compile_source, so update them or give compile_req that name.

## `stage2/compiler/driver_args.kai`

### 213-213  net 1, risk low, unused-option
- **Claim** (P40-37, K1-unset-knob, 213-213): CliOptions.cores is only ever initialised to [] and never read; the parse_cli doc (207) and driver_cli.kai:287 still advertise cores.
  - Evidence: --core is retired (181-188). grep finds no read of the CliOptions field; the other .cores hits belong to other records. The field is declared at driver_cli.kai:292.
  - Defence: No read of CliOptions.cores anywhere; the other 'cores' hits belong to other records. The field declaration in driver_cli.kai:292 and the two doc strings go with it. Not compiled.
- **Claim** (X-knobs-4, A1-speculative, 213-213): Initialiser of the dead CliOptions.cores field. It goes together with X-knobs-3.
  - Evidence: `cores: []` is the only value the field ever takes, and nothing reads it.
  - Defence: This is the only value ever given to CliOptions.cores, and nothing reads it. Must go in the same change as X-knobs-3 or the record literal will not type-check. The parse_cli doc string also mentions cores.
- **Second judge** (remove, net 1, risk low): CliOptions.cores is only initialised to [] and never read. The copy without the field and initialiser type-checks. Remove it together with K244 and fix the doc strings that mention cores.

## `stage2/compiler/driver_cli.kai`

### 292-292  net 1, risk low, unused-option
- **Claim** (X-knobs-3, A1-speculative, 292-292): The CliOptions.cores field is always [] and never read. No flag sets it.
  - Evidence: The only constructor is driver_args.kai:209-228, which sets cores: []. Every other CliOptions {...} site is a spread update that does not touch cores. A grep for `.cores` and `cores:` in stage2/compiler shows no access on a CliOptions value. The #[doc] strings at driver_cli.kai:287 and driver_args.kai:207, and the 'and any cores' comments at driver_cli.kai:186, 214 and 218, also mention it.
  - Defence: The only constructor (driver_args.kai) sets cores: [] and the other CliOptions sites are spread updates. All .cores reads in stage2 are on other record types (registry, scope view, symtab, contexts), none in the driver files. CliOptions is referenced only by the four driver modules in stage2; stage1 has its own type. Must be removed together with X-knobs-4. The doc string and comments that mention cores need editing.
- **Second judge** (remove, net 1, risk low): The CliOptions.cores field has no reader and no flag sets it. The only `cores:` initialiser is in parse_cli (K430). The copy type-checks. The `cores` names elsewhere are unrelated.

## `stage2/compiler/driver_front.kai`

### 680-687  net 8, risk low, pointless-wrapper
- **Claim** (P46-10, W1-passthrough, 680-687): inject_builtin_effects returns its argument unchanged and only carries a doc saying there is nothing to inject.
  - Evidence: Body is `= decls`; sole caller is driver_kinds.kai:298.
  - Defence: Identity function with one caller (driver_kinds.kai:298). Other hits are historical lane docs, design docs and one example comment, none of them code.
- **Second judge** (remove, net 10, risk low): Identity function with one caller (driver_kinds.kai:298); the other hits are historical docs and one example comment. Delete the doc, function and blank line, pass `merged` straight to expand_aliases_in_decls, and drop the stale injection comment there.

## `stage2/compiler/driver_imports.kai`

### 241-242  net 2, risk low, unused-option
- **Claim** (P46-14, A1-speculative, 241-242): load_source takes line and col and never reads them.
  - Evidence: Neither name appears in the body (252-293), and the adopt_module call does not pass them. The only caller is load_fresh (215-230).
  - Defence: Private function with one caller (load_fresh). The body never mentions line or col. The call-site arguments go too.
- **Second judge** (remove, net 4, risk low): load_source never reads line or col. It has one call site; remove the two params and the two arguments. The caller still uses line and col in its own diagnostic.

## `stage2/compiler/driver_lib_query.kai`

### 528-529  net 2, risk low, impossible-case
- **Claim** (P46-21, D1-impossible, 528-529): The DAxiom arm of lib_decl_to_completion cannot match: completions walk the typed module, and axioms are lowered to DFn before typing.
  - Evidence: Input is tm.tm_decls from compile_to_module over the post-pipeline decls; stage_kinds calls lower_axioms (driver_kinds.kai:133).
  - Defence: lower_axioms runs on root and imports (driver_kinds.kai:133) and core (core_front.kai:140). It maps top level only, but a wrapped axiom cannot survive: #[unstable] and #[constructor] reject axioms (ran #[unstable]; read constructor_wraps_fn), derive needs a type, and doc wrappers are stripped. Ran --library-mode `complete`: the axiom still appears, through the DFn arm.
- **Second judge** (remove, net 2, risk low): The completions walk stamprun.all_decls after inference, and lower_axioms has already turned DAxiom into DFn. The only wrappers this function unwraps cannot enclose an axiom: the parser rejects unstable, derive and constructor on one, and the proto/impl law wrappers do not apply. The match already ends in `_ -> None`.

## `stage2/compiler/driver_lower.kai`

### 242-242  net 1, risk low, pointless-wrapper
- **Claim** (P46-38, W1-passthrough, 242-242): interp_decls_pre is a pure rename of interp_lifted.
  - Evidence: `let interp_decls_pre = interp_lifted`, used only at 247-248.
  - Defence: Pure rename, used only at 247-248.
- **Second judge** (remove, net 1, risk low): Plain local alias of interp_lifted; use interp_lifted at the two uses.

### 260-260  net 1, risk low, pointless-wrapper
- **Claim** (P46-39, W1-passthrough, 260-260): all_decls is a pure rename of interp_decls.
  - Evidence: `let all_decls = interp_decls`, used only to fill LoweredOut.all_decls.
  - Defence: Pure rename of interp_decls, used only to fill LoweredOut.all_decls.
- **Second judge** (remove, net 1, risk low): Plain local alias; bind the range-pattern desugar result directly as all_decls. The nursery comment above (253-259) describes no code here and should be checked in the same edit (not counted).

## `stage2/compiler/driver_modes.kai`

### 41-44  net 4, risk low, pointless-wrapper
- **Claim** (P49-1, W1-passthrough, 41-44): tok_line_str and tok_col_str are private one-line wrappers over int_to_string(t.line) and int_to_string(t.col).
  - Evidence: grep -rnw over stage2, tools and Makefile shows the only uses are in dump_token (lines 47, 48, 51). Interpolation could take int_to_string directly.
  - Defence: Both wrappers are private and used only in dump_token (searched stage0-2, tools, Makefile, .github). stage1/compiler.kai:634 has its own frozen copies; nothing ties stage2 to them. int_to_string or plain interpolation serves.
- **Second judge** (remove, net 4, risk low): Private one-line wrappers over int_to_string on a field, used only in dump_token. Inline them; the formatter may wrap one line, which would slightly reduce the saving.

### 126-131  net 5, risk low, pointless-wrapper
- **Claim** (P49-2, W1-passthrough, 126-131): core_cache_dir_for(opts) only returns the field opts.core_cache.dir.
  - Evidence: Callers are driver.kai:228 and driver.kai:419 only. No conversion, default or effect differs from reading the field.
  - Defence: Returns the field only. pub(pkg), two callers (driver.kai:228, 419), and driver.kai already reads opts.core_cache.stats directly on the same line.
- **Second judge** (remove, net 5, risk low): Returns a field already named core_cache.dir. It is not the single point of change, since driver_backend.kai:109 and 206 read the field directly. Two callers to inline.

## `stage2/compiler/driver_mono.kai`

### 383-385  net 1, risk medium, unused-option
- **Claim** (P49-10, A1-speculative, 383-385): cons_ok is a local constant true, passed with a literal true for allow_trmc. Both parameters of tcrec_rewrite_decls have a single value across the tree.
  - Evidence: grep 'tcrec_rewrite_decls(' finds one call, line 385, and the definition at tail_rewrite.kai:31. The same definition takes root and specs, which its body (lines 39-44 there) never reads.
  - Defence: One caller passes true, true; no env var or gate sets either. root and specs are unread in the body. Removing the parameters touches codegen (tail_rewrite, emit_c_tcrec_scan). The comments at tail_rewrite.kai:138 and 231 claiming allow_trmc is false on LLVM are stale and should go with it.
- **Second judge** (remove, net 33, risk medium): allow_trmc and cons_ok are always true: one entry call, and the scan helpers are called only from tail_rewrite.kai. About 32 parameter or argument-only lines plus the let can go. Medium risk because it threads through the TCO/TRMC pass; the 'false on the LLVM backend' comments are stale.

## `stage2/compiler/dump_decls.kai`

### 133-144  net 9, risk low, pointless-wrapper
- **Claim** (X-passthrough-28, W1-passthrough, 133-134): dump_types only calls dump_types_loop with the same arguments.
  - Evidence: dump_types_loop is private and used only by the wrapper and itself; it can take the pub name.
  - Defence: The private loop can take the pub name and keep the required doc. The only external caller is driver_dump:244.
- **Claim** (P49-23, W1-passthrough, 134-144): dump_types only forwards to dump_types_loop, which is a hand-written each over dump_decl_type.
  - Evidence: dump_types_loop has no other caller. dump_types can be `decls |> each(d => dump_decl_type(d, tab))`, the style dump_mono already uses.
  - Defence: dump_types_loop has no other caller and is a plain each; the same file already uses each in dump_mono. dump_types itself stays (called from driver_dump.kai:244).
- **Second judge** (remove, net 9, risk low): Keep the pub dump_types (called from driver_dump.kai:244) and give it an each over dump_decl_type, as dump_program does; dump_types_loop and the forwarding go.

## `stage2/compiler/effect_instance.kai`

### 358-360  net 3, risk low, pointless-wrapper
- **Claim** (P49-27, W1-passthrough, 358-360): canon_ref_sym is a private rename of ref_sym_or_core.
  - Evidence: Body is `ref_sym_or_core(r)` (ast_ids.kai:237). Its only callers are lines 345 and 347.
  - Defence: Private rename of ref_sym_or_core, whose #[doc] already states what the comment says. Only used at lines 345 and 347.
- **Claim** (X-passthrough-35, W1-passthrough, 358-359): Private canon_ref_sym is a rename of ast_ids.ref_sym_or_core.
  - Evidence: Two callers at lines 345 and 347; other modules call ref_sym_or_core directly.
  - Defence: Private rename of ref_sym_or_core. The comment describes the target's behavior.
- **Second judge** (remove, net 3, risk low): Private canon_ref_sym has the signature and body of ref_sym_or_core, with two callers (effect_instance.kai:345,347). The canonical name already says what its comment says.

## `stage2/compiler/effect_scope.kai`

### 211-236  net 1, risk low, unused-option
- **Claim** (P52-7, A1-speculative, 211-236): The pub Bool of ESEntry = ESE(name, home, pub) is carried but never read.
  - Evidence: es_keep_contested and es_other_home both match it as `_`. No other module constructs or destructures ESE; driver_scope.kai only passes es_coll on to eschk_segmented, which tests its length.
  - Defence: grep for ESE and ESEntry across stage2 shows one constructor and two matches, both with `_` in the third position. driver_scope.kai only passes the list through.
- **Second judge** (remove, net 1, risk low): ESE is built only at line 231 and matched only at 247 and 258, both with _ for the Bool. No other file names ESE or ESEntry.

## `stage2/compiler/emit_c_dropmask.kai`

### 103-275  net 32, risk low, unused-option
- **Claim** (P52-8, A1-speculative, 103-275): pnames and uses are threaded through tcrec_collect_dm_table, tcrec_collect_dm_kind and tcrec_collect_dm_arms and never read. tcrec_collect_dm_table is also a pure forwarder to tcrec_collect_dm_kind(body.kind, ...), the only caller of the latter.
  - Evidence: Every use of pnames and uses in 103-275 is a declaration or a pass-along; tcrec_site_drop_mask takes neither. External callers of collect_dm_table are tail_rewrite.kai:119 and :261.
  - Defence: pnames and uses are only declared and forwarded in this range. The forwarder's only extra role is being the name tail_rewrite.kai calls (lines 119 and 261), so the two functions can merge under that name. tail_rewrite's own uses of pnames/uses are separate and unaffected.
- **Second judge** (remove, net 35, risk low): pnames and uses are only passed along through table, kind and arms; tcrec_site_drop_mask never receives them. The forwarder has one target with one caller, so they merge. The two call sites are tail_rewrite.kai:119 and 261.

## `stage2/compiler/emit_c_tcrec_scan.kai`

### 97-192  net 13, risk low, unused-option
- **Claim** (P52-13, K1-unset-knob, 97-192): cons_ok is always true, so the parameter threaded through the recognisers, and the trmc_reuse_cons_tail helper that exists to apply it, are dead variation.
  - Evidence: driver_mono.kai:383 `let cons_ok = true` feeds the only tcrec_rewrite_decls call (line 385). tail_rewrite.kai only passes it down.
  - Defence: driver_mono.kai:383 sets cons_ok = true and is the only stage2 caller of tcrec_rewrite_decls. No env var, flag or test passes false. Removal also touches many lines in tail_rewrite.kai.
- **Claim** (P52-14, C4-false-comment, 138-144): The comment says cons_ok is false on the LLVM, KIR and native backends and that native has no cons TRMC.
  - Evidence: driver_mono.kai:373-383 sets cons_ok = true unconditionally and says the KIR/native path carries a KTrmcStep for the cons shapes.
  - Defence: driver_mono.kai:373-383 sets cons_ok true for every backend and states the KIR/native path carries a KTrmcStep for cons shapes. The claim that native has no cons TRMC is false.
- **Second judge** (remove, net 40, risk low): The only origin is `let cons_ok = true` (driver_mono.kai:383) and tcrec_rewrite_decls has no other caller. The comment saying it is false on native/KIR is wrong. Removal spans emit_c_tcrec_scan and about 30 mentions in tail_rewrite; the helper folds into is_some(trmc_reuse_cons_modcons(...)).

## `stage2/compiler/emit_native_core.kai`

### 732-745  net 10, risk low, unused-option
- **Claim** (P55-10, A1-speculative, 732-745): build_native_modular takes an Option cache_dir and an out_dir for the uncached case, but its only caller always passes Some. The None arms of nmod_obj_path and nmod_cached never run, and out_dir is threaded through nmod_emit_leaves and nmod_emit_one without effect. The doc statements about 'Without one' (lines 60, 732-734) describe the unused mode.
  - Evidence: grep -rnw build_native_modular finds one call, driver_backend.kai:265, which passes dir_of(path) and Some(obj_dir).
  - Defence: The only caller in the tree (driver_backend.kai:265) passes Some(obj_dir); an empty --native-obj-dir falls back to dir_of(path) before the call. These are compiler-internal modules, not stdlib API. Removing Option and out_dir also touches the signatures of build_native_modular, nmod_emit_leaves and nmod_emit_one.
- **Second judge** (remove, net 14, risk low): The only caller (driver_backend.kai:265) always passes Some(obj_dir), already falling back to dir_of(path). The None arms never run, and out_dir only feeds them.

## `stage2/compiler/emit_native_fn.kai`

### 485-489  net 5, risk low, pointless-wrapper
- **Claim** (P58-15, W1-passthrough, 485-489): ntrmc_armru_reg() and ndonor_reg() only return kir_armru_reg() and kir_donor_reg(). nfx_alias_reg (emit_native_fx.kai:308-310) does the same for kir_alias_id_reg.
  - Evidence: Single-expression bodies with no change of name meaning or type; callers in kir_c_* and emit_native_* could call the kir_* function directly.
  - Defence: Pure forwards to kir_armru_reg and kir_donor_reg, which have their own docs. These are compiler-internal, not stdlib, and the kir_c_* callers already import compiler.kir. The change touches about 35 call sites; nfx_alias_reg is the same case in the other file.
- **Claim** (X-passthrough-10, W1-passthrough, 485-489): ntrmc_armru_reg and ndonor_reg are second names for kir.kir_armru_reg and kir.kir_donor_reg.
  - Evidence: Zero-argument forwards. kir_inline_donor and kir_lin use the kir_ names, the native and C printers use the n-names for the same registers. About 35 call sites to rename.
  - Defence: Zero-argument forwards to kir_armru_reg and kir_donor_reg; the names are not used as strings. The fuller doc (KArmTokenFree frees a leftover) should be merged into the kir docs. About 35 call sites.
- **Second judge** (remove, net 6, risk low): ntrmc_armru_reg and ndonor_reg are pure second names for the documented pub kir.kir_armru_reg and kir.kir_donor_reg, adding no concept or type. All call sites in the native and KIR-C modules must be renamed and import kir.

### 1172-1172  net 1, risk low, impossible-case
- **Claim** (P58-12, D1-impossible, 1172-1172): The `Some(SInt32)` arm is the same as the `Some(slot)` arm below it.
  - Evidence: Line 1172 calls nemit_atom_raw(ctx, v, SInt32); line 1173 calls nemit_atom_raw(ctx, v, slot).
  - Defence: With slot bound to SInt32, the general Some(slot) arm makes the identical call.
- **Second judge** (remove, net 1, risk low): The Some(SInt32) arm calls nemit_atom_raw with SInt32, exactly what the following Some(slot) arm does. SBoxed is matched earlier.

## `stage2/compiler/emit_native_fx.kai`

### 308-310  net 3, risk low, pointless-wrapper
- **Claim** (X-passthrough-11, W1-passthrough, 308-310): nfx_alias_reg is a second name for kir.kir_alias_id_reg.
  - Evidence: Same argument and result. Used in emit_native_fx, kir_c_fx_locals:115 and kir_c_fx_stmt:22, while kir_c_fx_ops:93 already calls kir_alias_id_reg.
  - Defence: Forwards to kir_alias_id_reg, which already documents the same register and is called directly in kir_c_fx_ops.
- **Second judge** (remove, net 4, risk low): nfx_alias_reg is a pure alias of the documented pub kir_alias_id_reg. Rename its callers in emit_native_fx, kir_c_fx_stmt and kir_c_fx_locals.

## `stage2/compiler/emit_native_ops_calls.kai`

### 77-83  net 7, risk low, pointless-wrapper
- **Claim** (P61-3, W1-passthrough, 77-83): ncall_sym returns nprim_runtime_sym(callee) for kai_ names and callee otherwise, which is exactly what nprim_runtime_sym already does.
  - Evidence: nprim_runtime_sym (lines 68-75) returns nm verbatim for any non-kai_ name, and kai_op_field also starts with kai_. ncall_sym has one caller, line 311.
  - Defence: nprim_runtime_sym returns non-kai_ names verbatim, and the kai_op_field prefix also starts with kai_, so behaviour is identical. Tree-wide grep: one caller. The other mentions are comments or docs (tools/native-parity-baseline.txt, lane docs), and kir_c has its own kc_ncall_sym. It is not in the stage1 handle list.
- **Second judge** (remove, net 7, risk low): nprim_runtime_sym returns non-kai_ names unchanged (both of its rewrite branches require a kai_ prefix), so ncall_sym is identical to it. It has one caller at line 311; kc_ncall_sym differs and stays.

## `stage2/compiler/emit_native_ops_cons.kai`

### 837-866  net 6, risk low, unused-option
- **Claim** (P61-16, W1-passthrough, 837-866): nemit_record_call only forwards to nemit_record_call_sym with a fixed sym; the comment saying sym may be kaix_arena_record is false.
  - Evidence: grep shows nemit_record_call_sym's sole caller is nemit_record_call with "kaix_record". The arena path (line 78) uses kaix_arena_record_s in nemit_record.
  - Defence: nemit_record_call_sym has one caller, with kaix_record, and the arena path uses kaix_arena_record_s elsewhere. Merge the two and keep the name nemit_record_call, which the stage1 handle list and emit_native_struct rely on.
- **Second judge** (remove, net 9, risk low): nemit_record_call_sym is called only by nemit_record_call with "kaix_record"; the arena path uses kaix_arena_record_s elsewhere (line 78). Merge the two, keeping the name nemit_record_call that emit_native_struct uses.

## `stage2/compiler/emit_native_term.kai`

### 805-815  net 2, risk low, pointless-wrapper
- **Claim** (P64-14, W1-passthrough, 805-815): kval_is_raw_scalar only forwards to nval_is_raw_scalar with the same arguments. Its comment (why RC ops on raw registers are skipped) should move to nemit_rc.
  - Evidence: Line 816 is the whole body; the three callers are all in nemit_rc.
  - Defence: Line 815 is a pure forward to nval_is_raw_scalar, and grep shows callers only in nemit_rc. The comment at 805-814 carries a real RC invariant and must move to nemit_rc, not be deleted.
- **Claim** (X-passthrough-38, W1-passthrough, 815-815): Private kval_is_raw_scalar is a rename of emit_native_fn.nval_is_raw_scalar.
  - Evidence: Same (ctx, v); three calls at lines 821-833. The comment above stays on the caller.
  - Defence: Same arguments as nval_is_raw_scalar. The long phantom-box comment above is an invariant that must stay, and the line-819 reference needs rewording.
- **Second judge** (remove, net 2, risk low): Private kval_is_raw_scalar has the same signature and result as nval_is_raw_scalar, from the already imported emit_native_fn. The explanatory comment moves to nemit_rc, so only the function and a blank line are saved.

## `stage2/compiler/emit_shared_rows.kai`

### 249-251  net 3, risk low, pointless-wrapper
- **Claim** (P68-16, W1-passthrough, 249-251): body_is_proto_dispatch only forwards to proto_dispatch_marker_in.
  - Evidence: Single external caller (kir_lower_fns.kai:418); proto_dispatch_marker_in has no other user than this wrapper and itself.
  - Defence: Pure forward with one caller (kir_lower_fns.kai:418). Comments in fnreg.kai:163/437 and kir_lower_fns.kai:401 use the old name and need updating.
- **Claim** (X-passthrough-39, W1-passthrough, 249-250): body_is_proto_dispatch forwards to the pub proto_dispatch_marker_in.
  - Evidence: Single caller, kir_lower_fns.kai:418; same argument and result.
  - Defence: Single caller, kir_lower_fns:418. Comments in fnreg and kir_lower_fns mention the old name and need updating.
- **Second judge** (remove, net 3, risk low): proto_dispatch_marker_in has no caller besides the wrapper, and both have the same signature and meaning. Move the recursive match into body_is_proto_dispatch (called from kir_lower_fns) and drop the second name.

## `stage2/compiler/escapes.kai`

### 444-445  net 2, risk low, pointless-wrapper
- **Claim** (P70-27, W1-passthrough, 444-445): finish_iscan_rev only calls iscan_flush with i set to end.
  - Evidence: Its single caller is line 407.
  - Defence: Single caller in stage2; it only calls iscan_flush with i = end.
- **Second judge** (remove, net 2, risk low): One caller (the st.i >= end branch). The call can be iscan_flush(span, IScan { ...st, i: end }) in place, keeping the i reset.

## `stage2/compiler/evidence.kai`

### 537-568  net 32, risk medium, legacy
- **Claim** (P70-3, L1-legacy, 537-568): obl_render_pending_params and obl_param_cap_eff print 'PENDING-L6 (capability-as-parameter surface)' and claim such bodies do not survive inference. The surface is now built, so the placeholder is obsolete. The branch at 708-711 goes with it.
  - Evidence: examples/effects/two_instances_through_call.kai has a .out.expected, and dumping it with kaic2 0.210.2 lists real obligations for `add`. The only remaining trigger is a fn that takes a capability and performs nothing: `fn ignores(c: Cell) : Int = 1` printed '(param c)  -> PENDING-L6'.
  - Defence: Ran the built kaic2: the capability-parameter surface works (`add` lists three real obligations). The PENDING-L6 line now appears only for a fn that takes a capability and records nothing (`fn ignores(c: Cell) : Int = 1`), so it is false. No golden or gate expects the string; only old lane docs mention it. Also remove the match at 708-711 and tools/baselines/symid-written-readers/evidence.kai__obl_render_pending_params.
- **Second judge** (remove, net 35, risk medium): cap_op_call now builds ECall(EOp ViaRecv), which obl_walk records, so capability bodies do survive inference. The fallback only fires for effect-typed params with no obligations and prints a false PENDING-L6. Removing it changes --dump=evidence-obligations output for such functions. Collapse the match on obls to obl_render_list, and delete tools/baselines/symid-written-readers/evidence.kai__obl_render_pending_params. No test reads this output.

### 661-662  net 2, risk low, pointless-wrapper
- **Claim** (P70-6, W1-passthrough, 661-662): obl_join is join_with under another name.
  - Evidence: The body is `join_with(xs, sep)`. The only callers are evidence.kai:649 and evidence_inject.kai:103. join_with is itself string_join (util.kai:44).
  - Defence: Body is join_with(xs, sep). Grep finds only the two callers (evidence.kai and evidence_inject.kai:103). It is compiler-internal, not stdlib API.
- **Claim** (X-passthrough-17, W1-passthrough, 661-662): obl_join is an alias of util.join_with.
  - Evidence: Two callers: evidence.kai:649 and evidence_inject.kai:103.
  - Defence: Alias of util.join_with; both callers' modules can reach util (evidence_inject imports it).
- **Second judge** (remove, net 3, risk low): obl_join is exactly util.join_with. Its two callers (evidence.kai and evidence_inject.kai, which imports util) can call join_with directly.

## `stage2/compiler/evidence_inject.kai`

### 48-55  net 8, risk low, unused-option
- **Claim** (P70-8, A1-speculative, 48-55): FnEvidenceParam and FnEvidenceParams carry instance, op, supplier and FnId for a transport that never reads them.
  - Evidence: grep for FnEvidenceParam and FEPs finds only this file. evi_arity_counts (279-285) discards the FnId and uses only the list length. The real frame metadata is effect_instance.kai:425 (FnEvidenceFrame).
  - Defence: Tree-wide grep finds FnEvidenceParam(s)/FEP(s) only in this file, and the sole consumer takes list_length. Removal depends on the P70-9 rewrite.
- **Second judge** (remove, net 8, risk low): FEP and FEPs fields are write-only: the sole consumer, evi_arity_counts, takes list_length. Real transport uses FnEvidenceFrame in effect_instance.kai. Depends on doing K546; only the type lines are counted here.

### 162-207  net 17, risk low, unused-option
- **Claim** (P70-9, A1-speculative, 162-207): inject_evidence_params, inject_loop and obls_to_params build param records only so the arity dump can count distinct instances per function. A per-function distinct-frame count does the same.
  - Evidence: The single caller is line 228, `evi_arity_counts(inject_evidence_params(r.decls, entry))`.
  - Defence: The only caller of inject_evidence_params is line 228. A per-function count of distinct non-collision frames gives the same numbers. No Makefile, script or other module uses it.
- **Second judge** (remove, net 17, risk low): inject_evidence_params feeds only --dump=evidence-arity. Replace it and evi_arity_counts with a per-DFn loop counting distinct frames, still skipping SupCollision and using obl_frame_same. The net is an estimate after writing that replacement, excluding the type lines counted in K544.

## `stage2/compiler/fmt.kai`

### 975-983  net 9, risk low, pointless-wrapper
- **Claim** (P73-18, W1-passthrough, 975-983): fmt_protocol_decl only calls fmt_protocol_decl_thy with an empty theory and has one caller.
  - Evidence: The only use is fmt.kai:189, which can pass "" to fmt_protocol_decl_thy.
  - Defence: Private, one caller (line 189); the _thy version has one other caller (line 266). Line 189 can pass an empty theory.
- **Second judge** (remove, net 9, risk low): fmt_protocol_decl has one caller (fmt.kai:189) and only passes an empty theory. That caller can call fmt_protocol_decl_thy with "" as line 266 already does.

## `stage2/compiler/fmt_expr.kai`

### 485-516  net 11, risk low, unused-option
- **Claim** (P73-21, A1-speculative, 485-516): fmt_expr_seq only forwards `t => t` to fmt_expr_seq_then for a single caller, and the `fill` parameter is false at every call, so `fill and fmt_all_scalar(es)` is always false.
  - Evidence: fmt_expr_seq has one caller (line 372, fill=false). fmt_expr_seq_then has two (496 forwarding it, and 632 passing false).
  - Defence: git grep: fmt_expr_seq has one caller (372, fill=false) and fmt_expr_seq_then has two (496 forwarding, 632 passing false), so fill is never true. Dropping it also leaves fmt_all_scalar (fmt_shape.kai:229) with no outside caller, only its own recursion.
- **Second judge** (remove, net 13, risk low): fmt_expr_seq has one caller (line 372) and only forwards t => t. Both callers of fmt_expr_seq_then (lines 496, 632) pass fill=false, so the computed fill is always false. SeqStyle still needs fill: false. fmt_all_scalar in fmt_shape then has no other user and can go too; fmt_all_scalar_elems stays.

### 859-864  net 5, risk low, pointless-wrapper
- **Claim** (P73-22, W1-passthrough, 859-864): fmt_record_field only destructures FI and calls fmt_field_init, with one caller; the two comments also overlap.
  - Evidence: Only use is line 853, where the closure already sits inside a match arm on FI.
  - Defence: One caller (line 853), which already destructures FI and can call fmt_field_init directly. The comment on fmt_field_init covers the four spellings.
- **Second judge** (remove, net 5, risk low): The only caller already matches FI, so it can bind the name and call fmt_field_init directly. fmt_record_field names and fixes nothing extra; merge the two comments.

## `stage2/compiler/fmt_writer.kai`

### 121-133  net 11, risk low, pointless-wrapper
- **Claim** (P76-16, W1-passthrough, 121-133): fmt_with is a six-parameter wrapper over record spread; its callers (fmt_with_cmts, fmt_push, fmt_indent_in, fmt_indent_out) can spread only the fields they change.
  - Evidence: Body is `FmtSt { ...s, out: out, cmts: cmts, indent: indent, at_line_start: at_line_start, col: col }`; every caller passes most of them back unchanged. fmt_with is private.
  - Defence: Private, with four callers, all in this file (git grep). Each can write `FmtSt { ...s, field }` directly. The helper only re-passes unchanged fields.
- **Second judge** (remove, net 11, risk low): fmt_with only spreads five fields, and its four callers can spread just the fields they change. It is not the single point of update, since fmt_newline and fmt_with_width already spread directly.

## `stage2/compiler/fn_index.kai`

### 128-130  net 3, risk low, pointless-wrapper
- **Claim** (P76-25, W1-passthrough, 128-130): fnx_callee only forwards to fnx_of_sym.
  - Evidence: `fnx_callee(fx, s) = fnx_of_sym(fx, s)`; two callers (emit_shared_proto.kai, kir_lower_sig.kai).
  - Defence: Identical signature to fnx_of_sym and a pure forward. Callers are only emit_shared_proto.kai and kir_lower_sig.kai (git grep). Its doc note about identity is the only extra content. The claimed line numbers were off.
- **Claim** (X-passthrough-40, W1-passthrough, 128-129): fnx_callee is a synonym of fnx_of_sym.
  - Evidence: Identical signature; two callers (emit_shared_proto.kai:267, kir_lower_sig.kai:69). fnx_of_sym is pub(pkg) and called directly elsewhere.
  - Defence: Same signature as fnx_of_sym, two callers. The identity note in its doc is worth merging into the fnx_of_sym doc.
- **Second judge** (remove, net 3, risk low): fnx_callee has the same signature, visibility and result as fnx_of_sym in the same module. Its two callers (emit_shared_proto, kir_lower_sig) can use fnx_of_sym. pub(pkg), so not a published API.

### 140-142  net 3, risk low, pointless-wrapper
- **Claim** (P76-26, W1-passthrough, 140-142): fnx_decl_sig only forwards to fnx_ufn_sig_sym.
  - Evidence: `fnx_decl_sig(fx, fid) = fnx_ufn_sig_sym(fx, fid)`; callers are perceus_decl, perceus_lend and unbox_pass.
  - Defence: Pure alias of fnx_ufn_sig_sym with the same FnId parameter. Three callers (perceus_decl, perceus_lend, unbox_pass) only need a rename. The claimed line numbers were off.
- **Claim** (X-passthrough-41, W1-passthrough, 140-141): fnx_decl_sig is a synonym of fnx_ufn_sig_sym.
  - Evidence: Identical signature; symid_dump.kai:180 already calls fnx_ufn_sig_sym, three callers use the alias.
  - Defence: Forwards to fnx_ufn_sig_sym with identical parameters.
- **Second judge** (remove, net 3, risk low): fnx_decl_sig is a pure synonym of fnx_ufn_sig_sym with identical signature and visibility. Three call sites to rename.

## `stage2/compiler/fnreg.kai`

### 517-551  net 16, risk low, unused-option
- **Claim** (P79-16, A1-speculative, 517-551): row_of_expr_with_rbinds and rvbind_lookup support row-var bindings that no caller supplies.
  - Evidence: The only caller of row_of_expr_with_rbinds is row_of_expr, which passes []. So rvbind_lookup always returns None and an open tail is always Some(-1). The typer uses its own inf_rvbind_lookup. The comment saying 'Callers that bind row vars use row_of_expr_with_rbinds' has no such caller.
  - Defence: Tree-wide grep: the only code caller of row_of_expr_with_rbinds is row_of_expr, passing []; rvbind_lookup is only used inside it (other hits are lane docs). The typer uses inf_rvbind_lookup.
- **Second judge** (remove, net 16, risk low): row_of_expr_with_rbinds is only called by row_of_expr with [], so the open tail is always Some(-1). rvbind_lookup has no other user (the typer uses inf_rvbind_lookup), tail_id is pure, and tree-wide hits outside fnreg are docs only. Update the header comment at fnreg.kai:14.

## `stage2/compiler/handler_alias.kai`

### 50-64  net 9, risk low, unused-option
- **Claim** (P79-23, A1-speculative, 50-64): live_state_aliases takes a `stateful` flag that is always true, and scope_spells reimplements list_has.
  - Evidence: The only call is line 62, live_state_aliases(true, local_scope). util.list_has is imported and does the same membership test.
  - Defence: live_state_aliases is private with a single call passing true. scope_spells is the same membership test as util.list_has, and util is already imported.
- **Second judge** (remove, net 9, risk low): live_state_aliases is only called with stateful=true. scope_spells behaves the same as util.list_has, including short-circuiting, and util is already imported.

## `stage2/compiler/import_cycles.kai`

### 158-179  net 2, risk low, unused-option
- **Claim** (P79-38, A1-speculative, 158-179): release takes a `groups` parameter that it only passes to its own recursive calls.
  - Evidence: Lines 167-178 never read groups, only forward it. The callers at lines 134 and 143-150 pass it for nothing.
  - Defence: release is private; its body never reads groups and only forwards it to itself. Callers are all inside order_chunks or release.
- **Second judge** (remove, net 3, risk low): release only passes groups on to its own recursive calls; order_chunks keeps its own copy. Drop the parameter and the argument at every call.

## `stage2/compiler/infer_apply.kai`

### 528-536  net 5, risk low, pointless-wrapper
- **Claim** (P82-9, W1-passthrough, 528-536): partition_by_homes_loop only forwards to walk plus buckets_finish.
  - Evidence: Its only caller is partition_decls_by_home (line 526), which always passes acc = [].
  - Defence: partition_by_homes_loop has one caller, partition_decls_by_home, which passes acc=[]. A tree grep found no other reference; driver_lib_query only mentions the walk. Keep the bucket-order sentence near the public function.
- **Second judge** (remove, net 5, risk low): partition_by_homes_loop is not a loop; it composes the walk with buckets_finish for a single caller that passes []. Inline it and keep the bucket-order comment.

## `stage2/compiler/infer_arms_vec.kai`

### 153-176  net 9, risk low, impossible-case
- **Claim** (P82-11, D1-impossible, 153-176): synth_lit_mint_or_err has an unreachable 'no concrete type' arm and a redundant `kind` parameter.
  - Evidence: The only callers are infer_synth.kai:618-619, passing EIntLit(span) (equal to e.kind) and e.kind for EDecimalLit. The `_` arm at 164-174 can never run.
  - Defence: The only callers are infer_synth.kai:618-619, both passing e's own kind, so the wildcard arm cannot run and `kind` is redundant. The wildcard cannot simply be deleted because the match needs exhaustiveness. The function has to be restructured, for example by calling synth_mint_decimal directly and keeping only the int error path.
- **Second judge** (remove, net 10, risk low): Both callers are the EIntLit and EDecimalLit arms in infer_synth, and kind always equals e.kind, so the fallback diagnostic is unreachable. infer_synth already imports infer_local_mutation, so it can call synth_mint_decimal directly and this function reduces to the int-range error, without a catch-all match.

## `stage2/compiler/infer_call_labels.kai`

### 677-686  net 2, risk low, pointless-wrapper
- **Claim** (P85-18, W1-passthrough, 677-686): `fty_find` only forwards to `fty_find_loop` with the same arguments, and there is no accumulator.
  - Evidence: `fty_find(fs, target) = fty_find_loop(fs, target)`. The loop can simply be named fty_find.
  - Defence: fty_find only forwards to fty_find_loop. Rename the loop to fty_find as pub(pkg); external callers are unchanged.
- **Claim** (X-passthrough-27, W1-passthrough, 686-686): fty_find only calls fty_find_loop with the same arguments; rename the loop to fty_find.
  - Evidence: Lines 677-686: the loop takes exactly (fs, target) and has no other external caller.
  - Defence: The loop takes the same two arguments and has no other caller.
- **Second judge** (remove, net 2, risk low): fty_find (686) passes identical arguments to fty_find_loop, which has no other caller. Rename the loop to pub(pkg) fty_find and drop the wrapper line and its blank.

## `stage2/compiler/infer_clause_holes.kai`

### 138-196  net 4, risk low, unused-option
- **Claim** (P85-19, A1-speculative, 138-196): `check_clause_names` threads `line` and `col` through its recursion but never reads them.
  - Evidence: Its diagnostic uses `cline`/`ccol` from the clause. `line`/`col` appear only as arguments to the recursive calls.
  - Defence: line and col are only passed to the recursion; the diagnostic uses cline and ccol. The single external caller, infer_synth:782, needs its arguments trimmed.
- **Second judge** (remove, net 6, risk low): check_clause_names only passes line and col back to itself; diagnostics use cline and ccol. The one external caller is infer_synth.kai:782. Removal drops 2 signature lines, 2 in the multi-line recursive call and 2 at the caller, and shortens two other calls.

### 727-731  net 4, risk low, pointless-wrapper
- **Claim** (P85-17, W1-passthrough, 727-731): `lookup_op_eff_arity` only forwards to `eff_tparam_arity` with the same arguments.
  - Evidence: The body is `eff_tparam_arity(table, eff)`. Its only caller is infer_tparam_escape.kai:104.
  - Defence: Pure forward with one caller (infer_tparam_escape:104), which can call eff_tparam_arity from the same module. The comment's fact that every op of an effect records the same count should move to eff_tparam_arity, hence 3 net.
- **Claim** (X-passthrough-26, W1-passthrough, 727-730): lookup_op_eff_arity forwards to eff_tparam_arity in the same file.
  - Evidence: Single caller, infer_tparam_escape.kai:104; infer_op_calls and infer_synth call eff_tparam_arity directly.
  - Defence: Forwards to eff_tparam_arity with one caller. Its 'every op records the same count' note can move to the target comment.
- **Second judge** (remove, net 4, risk low): lookup_op_eff_arity is a second name for eff_tparam_arity on the same table and key, with one caller (infer_tparam_escape.kai:104), which already imports the module. Net allows one line to move the 'every op records the same count' note.

## `stage2/compiler/infer_dump.kai`

### 34-37  net 4, risk low, pointless-wrapper
- **Claim** (P88-11, W1-passthrough, 34-37): dump_infer only returns r.errs and ignores file and tab; its doc says it dumps inferred signatures.
  - Evidence: The only caller is driver_dump.kai:282. The printing happens in finalise_fn_decl under `verbose` (infer_decl_check.kai:864-875), so the caller can use tp.errs.
  - Defence: Only driver_dump.kai:282 calls it. It is compiler-internal and returns r.errs; the --infer flag and its Makefile smoke test (test-infer) do not depend on the function, since printing happens under verbose.
- **Second judge** (remove, net 5, risk low): dump_infer ignores file and tab and returns r.errs; the only caller is driver_dump.kai:282. `MInfer -> tp.errs` behaves the same and keeps the --infer flag. Its doc is false; the --infer help text is also stale.

## `stage2/compiler/infer_env.kai`

### 349-361  net 9, risk low, pointless-wrapper
- **Claim** (P88-25, W1-passthrough, 349-361): scheme_uvars is the Scheme constructor with the same arguments in the same order.
  - Evidence: Single caller, infer_env_schemes.kai:363. The ukinds note can live on TyScheme.
  - Defence: pub(pkg) constructor wrapper with one caller (infer_env_schemes.kai:363). Siblings mono/scheme/scheme_full are a family, but this one adds nothing. Keep the ukinds note on TyScheme.
- **Second judge** (remove, net 9, risk low): scheme_uvars is exactly Scheme(vars, rvars, uvars, ukinds, ty) with no defaults, unlike mono, scheme and scheme_full. It has one caller (infer_env_schemes.kai:363). Net allows moving the ukinds comment (about 3 lines) to the TyScheme type.

### 373-373  net 1, risk low, pointless-wrapper
- **Claim** (X-passthrough-22, X1-duplicate, 373-373): list_ty duplicates builtins.lst (TyListT(t)) and has one caller.
  - Evidence: Only use is infer_instantiate.kai:53, which can call lst or TyListT.
  - Copy that stays: stage2/compiler/builtins.kai:126
  - Defence: Single use at infer_instantiate:53, which can construct TyListT directly without any import.
- **Second judge** (remove, net 1, risk low): list_ty is a bare alias for TyListT with one caller (infer_instantiate:53). Inline TyListT there; using builtins.lst would need a new import and save nothing.

### 374-374  net 1, risk low, pointless-wrapper
- **Claim** (P88-26, W1-passthrough, 374-374): list_ty(t) only constructs TyListT(t).
  - Evidence: Single caller, infer_instantiate.kai:53.
  - Defence: One caller (infer_instantiate.kai:53), pub(pkg), no string or emitted use; it only constructs TyListT.
- **Second judge** (remove, net 2, risk low): list_ty is bare TyListT with one caller (infer_instantiate.kai:53). The constructor is already used directly throughout the compiler, so the helper fixes nothing.

## `stage2/compiler/infer_glue.kai`

### 30-32  net 3, risk low, pointless-wrapper
- **Claim** (P94-10, W1-passthrough, 30-32): inf_join_with is a pure alias of string_join.
  - Evidence: `= string_join(xs, sep)` with the same parameters. The doc calls it 'the typer-side alias'. It is internal to the compiler, with callers across the infer modules to rename.
  - Defence: Pure alias of string_join. All callers are in stage2/compiler (infer_* and diag_type_text, about 38 lines); none in tools, examples or stdlib. It is a compiler-internal pub, and each rename is same-line.
- **Claim** (X-passthrough-13, W1-passthrough, 31-32): inf_join_with is a typer-side alias of the string_join builtin.
  - Evidence: Same parameters and order. About 37 call sites can call string_join or util.join_with.
  - Defence: Self-described alias of the string_join builtin. Not stdlib, and no string-built references found. Mechanical rename of about 37 sites.
- **Second judge** (remove, net 3, risk low): inf_join_with forwards to string_join with the same argument order and adds nothing. Removing it saves the doc, fn and blank lines, with a mechanical rename of about 37 call sites in infer_* files.

## `stage2/compiler/infer_handle_walk.kai`

### 71-72  net 1, risk low, impossible-case
- **Claim** (P94-15, D1-impossible, 71-72): The `string_length(lbs) > 0` guard is always true.
  - Evidence: This code is in the else branch of `labels_empty(r.labels)`, so the joined label string is non-empty.
  - Defence: This is the branch where labels_empty is false. label_display renders the declared effect name of each label, so the joined string is non-empty. An empty result would need an effect with an empty name.
- **Second judge** (remove, net 1, risk low): `lbs` is built only when labels are non-empty, and `label_display` always renders a tycon name, so the length guard is always true.

### 93-97  net 3, risk low, unused-option
- **Claim** (P94-16, W1-passthrough, 93-97): inf_ty_to_string_ow has one caller, inf_ty_to_string, which always passes `[]`. Inline it.
  - Evidence: A grep over stage2, tools and stdlib finds only the definition and line 93.
  - Defence: Grep of the whole tree finds only inf_ty_to_string calling inf_ty_to_string_ow, always with []. It is compiler-internal, not a stdlib or CLI surface. The many users of inf_ty_to_string are unaffected.
- **Second judge** (remove, net 3, risk low): A tree-wide search of .kai files shows `inf_ty_to_string_ow` is called only by `inf_ty_to_string` with `[]`. Merge them into one function with its `#[doc]`.

### 622-633  net 12, risk low, pointless-wrapper
- **Claim** (P94-22, W1-passthrough, 622-633): ty_expr_find_handle only unwraps handle_walk's result. Its `visited` parameter is always `[]`.
  - Evidence: The single caller at line 304 passes `[]`. The body is `match handle_walk(...) { HW(b, _) -> b }`.
  - Defence: Private wrapper with one caller (line 304) that passes []. The caller can match HW(Some(breach), _) directly. Only docs and an example comment mention the name; examples/effects/m8x_7 refers to the visited set, which stays in handle_walk.
- **Second judge** (remove, net 12, risk low): One caller (line 304) passes `[]`. It can match `handle_walk` on `HW(Some/None, _)` directly. The only other mention is a comment in a fixture.

### 942-960  net 8, risk low, unused-option
- **Claim** (P94-26, A1-speculative, 942-960): `st` is threaded through only_non_absorbed_labels and test_non_absorbed_labels and never read. The recursive function is a plain filter.
  - Evidence: `st` appears only in the recursive calls and the forwarding call. The body equals `filter(row, h => not label_absorbed(h, decls))`. Callers are infer_decl_check.kai:1099 and 1433.
  - Defence: st is only passed to the recursive calls. Callers are infer_decl_check.kai:1099 and 1433 only; the function is a filter over label_absorbed. Documentation mentions the name, which would stay.
- **Second judge** (remove, net 8, risk low): `st` is only passed along the recursion. The body equals an order-preserving `filter` with the pure `label_absorbed`. Update the two callers in infer_decl_check.

## `stage2/compiler/infer_head_dispatch.kai`

### 328-342  net 4, risk low, impossible-case
- **Claim** (P97-3, D1-impossible, 328-342): The HLAmbiguous variant and the multi-element arm are unreachable: no producer builds a HeadOwnerEntry with two or more modules.
  - Evidence: grep for 'HOE(' in stage2/compiler shows three constructors (lines 364, 422, 464), each with a one-element list. typed_cut only serializes entries. The only consumer of HLAmbiguous is infer_ops.kai:336 (pipe_ambiguous_msg). docs/protocols.md:1180 still documents the diagnostic, and no fixture under examples or tests matched 'ambiguous head type'.
  - Defence: A whole-tree grep for 'HOE(' and HLAmbiguous finds only three constructors (lines 364, 422, 464), all one-element lists. typed_cut only serializes and infer_env only reads. No fixture matches 'ambiguous head'. SymIds are per declaration, so homonyms cannot merge into one entry. Removal also touches the infer_ops.kai:336 arm, the comment at infer_ops 248-253 and the table row at docs/protocols.md:1180.
- **Second judge** (remove, net 15, risk low): The only HOE constructors (lines 364, 422, 464) build single-element lists, and no fixture expects the ambiguous text. Removing the variant also removes its arm and `pipe_ambiguous_msg` in infer_ops. Update the comments and the docs/protocols.md row.

### 470-475  net 6, risk low, pointless-wrapper
- **Claim** (P97-14, W1-passthrough, 470-475): ty_env_with_head_owners is a one-field record update with one caller. Its comment says it runs once per compile from compile_source.
  - Evidence: The only caller is infer_program.kai:501, inside module_front, which works per module. compile_source is in driver.kai:43 and does not call it.
  - Defence: A one-field update with one caller, infer_program.kai:501, which already imports compiler.infer_env and can write it inline. The 'called once per compile from compile_source' claim is wrong: the call is in module_front.
- **Second judge** (remove, net 6, risk low): A one-field record update with one caller (infer_program:501). Its comment naming `compile_source` as the caller is stale.

### 512-523  net 9, risk low, pointless-wrapper
- **Claim** (P97-13, W1-passthrough, 512-523): pipe_op_has_impl is is_some(pipe_op_impl(...)) written as a match.
  - Evidence: Single caller, infer_ops.kai:591. infer_union_dispatch.kai:61 already writes is_some(pipe_op_impl(...)) directly.
  - Defence: It is is_some(pipe_op_impl(...)) with one caller (infer_ops.kai:591), and infer_union_dispatch.kai:61 already writes that form. The three-line routing comment (512-514) is worth moving to pipe_op_impl, hence 9 net.
- **Second judge** (remove, net 10, risk low): It is exactly `is_some(pipe_op_impl(..))`, the form infer_union_dispatch already uses. It has one caller, infer_ops:591.

### 681-682  net 2, risk low, pointless-wrapper
- **Claim** (P97-15, W1-passthrough, 681-682): ty_env_with_carriers only does TyEnv { ...env, carriers: cs }.
  - Evidence: Single caller, infer_program.kai:503.
  - Defence: A one-field update with one caller (infer_program.kai:503). No script, baseline or other module refers to it.
- **Second judge** (remove, net 2, risk low): A plain record update with one caller (infer_program:503).

## `stage2/compiler/infer_holes_json.kai`

### 431-436  net 6, risk medium, pointless-wrapper
- **Claim** (P97-24, W1-passthrough, 431-436): json_str is a pure alias of json_quote, kept after the escaper moved; the comment narrates that move (C2).
  - Evidence: 'pub fn json_str(s) = json_quote(s)'. Callers are in this file, driver_def.kai and driver_lib_query.kai; lint.kai, doc_attr.kai and driver_cli.kai call json_quote directly. util.kai:216-221 mentions the alias and needs updating too.
  - Defence: A pure alias of json_quote in compiler-internal code; tools/kai-lsp defines its own json_str. The claim's caller list is incomplete: verdicts.kai and driver_ast_dump.kai also call it, and both already import compiler.util. The util.kai:216-221 comment needs updating.
- **Claim** (X-passthrough-18, W1-passthrough, 431-435): json_str is an alias of util.json_quote kept after the escaper moved, with a history comment.
  - Evidence: Body is json_quote(s). The comment says it 'stays as the typer-side alias'. The drivers that call it only need to import util and use json_quote; about 66 mentions.
  - Defence: json_str is json_quote. The users (driver_def, driver_lib_query, driver_ast_dump, verdicts) can import util, and most already do. The comment is history; util.kai's comment mentioning the alias needs a touch-up.
- **Second judge** (remove, net 6, risk medium): A pure alias of `json_quote`, and every file that uses it already imports compiler.util. Requires renaming about 48 call sites in stage2 and fixing the util.kai comment. tools/kai-lsp has its own separate `json_str`.

## `stage2/compiler/infer_instantiate.kai`

### 687-696  net 3, risk low, unused-option
- **Claim** (P97-31, A1-speculative, 687-696): arity_mismatch_of returns the expected parameter count, which its only caller discards.
  - Evidence: The sole caller at line 786 matches Some(_np) and never reads it.
  - Defence: The private function has one caller, which matches Some(_np) and ignores the value; build_wrong_arity_diag gets the callee type and arguments itself. A Bool is enough.
- **Second judge** (remove, net 3, risk low): The single caller discards the value (`Some(_np)`), so a Bool predicate is enough.

### 1029-1040  net 10, risk low, pointless-wrapper
- **Claim** (P97-26, W1-passthrough, 1029-1040): rec_field_ty forwards to resolve_ty_with_binds with the same five arguments; its comment describes behaviour the function does not add.
  - Evidence: Body is the single call; the only caller is rec_field_tys at line 1023.
  - Defence: The body is one forwarding call with the same five arguments, and the only caller is rec_field_tys. The closed-row behaviour its comment mentions is documented on resolve_ty_with_binds ('With rk = []').
- **Claim** (X-passthrough-23, W1-passthrough, 1030-1039): rec_field_ty forwards its five arguments to resolve_ty_with_binds.
  - Evidence: Single caller at line 1022. resolve_ty_with_binds is in the same file with the same parameter order.
  - Defence: One caller and identical argument order. The two-line comment about closed field rows is an invariant and should move to the call site, so the net saving is about 8.
- **Second judge** (remove, net 10, risk low): Forwards the same five arguments to `resolve_ty_with_binds` and has one caller. The comment describes behaviour the wrapper does not add.

## `stage2/compiler/infer_ops.kai`

### 578-583  net 6, risk low, pointless-wrapper
- **Claim** (P103-11, W1-passthrough, 578-583): `fuse_source_is_protocol_seq` only forwards to `fuse_source_peek(st, ff.source)`.
  - Evidence: grep -w: single caller at infer_ops.kai:562; fuse_source_peek is already called directly from infer_synth.kai:407. Same effects and result type.
  - Defence: A whole-tree grep -w finds one call (infer_ops.kai:562), the definition and a historical lane doc. fuse_source_peek is in the same module with the same result type and effects, and the call site only needs `ff.source`.
- **Second judge** (remove, net 7, risk low): A pure forward to `fuse_source_peek` with one caller (infer_ops:562). Its name suggests a predicate that it is not.

## `stage2/compiler/infer_patterns.kai`

### 28-34  net 7, risk low, pointless-wrapper
- **Claim** (P103-12, W1-passthrough, 28-34): `check_pattern` only projects `.st` from `check_pattern_stamped`.
  - Evidence: grep -w across stage2: the only caller is infer_refine_coerce.kai:271; every other site uses check_pattern_stamped. It is pub(pkg), not public API.
  - Defence: A whole-tree grep -w finds one real caller (infer_refine_coerce.kai:271). The other hits are docs and a panic message string. It is pub(pkg), the caller already imports compiler.infer_patterns, and `check_pattern_stamped(st, pat, vty).st` fits on the same line. The range includes the trailing blank line.
- **Second judge** (remove, net 8, risk low): The only caller is infer_refine_coerce:271, which can use `check_pattern_stamped(..).st`.

## `stage2/compiler/infer_program.kai`

### 689-693  net 4, risk low, impossible-case
- **Claim** (P106-6, D1-impossible, 689-693): The fallback to data.decls_a when all_program_decls is empty cannot matter. The same test is repeated at lines 747-751, 759 and 666.
  - Evidence: Every caller passes flatten_module_decls(modules) (infer_program.kai:815, typed_cut.kai:384), which contains the module's decls. It is empty only if the module has none.
  - Defence: Checked every caller of module_bodies and typecheck_module (infer_program 551, 635, 889; typed_cut 704, 1074, 1092). Non-demand paths pass the flatten of the module list. In demand mode, tcut_infer_collect drops empty buckets and runs uncut when mods0 is [] (typed_cut.kai:1210-1233), so all_program_decls is non-empty even when batches come from `full`. The fallback is dead.
- **Second judge** (remove, net 4, risk low): Every caller of `module_bodies` passes the flattened decls of a module list that contains the module. If that list is empty, `data.decls_a` is empty too, so both branches give the same value.

### 747-751  net 4, risk low, impossible-case
- **Claim** (P106-7, D1-impossible, 747-751): The same impossible empty-program fallback rebuilds the effect default op map instead of using sh.effs.
  - Evidence: all_program_decls always includes the module's decls. See the callers at typed_cut.kai:704, 952, 1074, 1092.
  - Defence: Same search as P106-6: all_program_decls is empty only when the module's decls are empty too, where sh.effs and a rebuild agree. Use sh.effs directly. build_effect_default_op_map stays in use elsewhere.
- **Second judge** (remove, net 4, risk low): The else branch runs only with empty program decls, where `data.decls_a` is empty and no effects exist for the map. `sh.effs` serves every reachable case.

## `stage2/compiler/infer_root_defaults.kai`

### 140-142  net 3, risk low, pointless-wrapper
- **Claim** (P107-1, W1-passthrough, 140-142): declares_kaikai_default_of only forwards to effect_has_kaikai_default with the same arguments.
  - Evidence: Its single caller is line 133, and the body is one call.
  - Defence: Searched the whole tree: one caller (line 133). It forwards the same arguments to effect_has_kaikai_default, which this module already calls directly at line 219.
- **Claim** (X-passthrough-24, W1-passthrough, 140-141): declares_kaikai_default_of forwards to effect_has_kaikai_default.
  - Evidence: Single caller at line 133; same parameters.
  - Defence: Same parameters as effect_has_kaikai_default in the same file, one caller.
- **Second judge** (remove, net 3, risk low): A same-module alias of `effect_has_kaikai_default` with one caller.

## `stage2/compiler/infer_row_kinds.kai`

### 718-719  net 2, risk low, pointless-wrapper
- **Claim** (P108-4, W1-passthrough, 718-719): pat_binds_var_ann only renames pat_is_var_ann.
  - Evidence: Its only caller is infer_synth.kai:1374. pat_is_var_ann (handler_alias.kai:32) is already called directly in infer_local_mutation.kai:1115.
  - Defence: One caller (infer_synth.kai:1374). infer_synth already imports handler_alias (line 41) and pat_is_var_ann is pub(pkg). No other use in the tree.
- **Claim** (X-passthrough-25, W1-passthrough, 718-719): pat_binds_var_ann is a rename of handler_alias.pat_is_var_ann.
  - Evidence: Single caller, infer_synth.kai:1374, and infer_synth already imports compiler.handler_alias.
  - Defence: Rename of pat_is_var_ann; the only caller, infer_synth, already imports handler_alias.
- **Second judge** (remove, net 4, risk low): A rename of `pat_is_var_ann` with one caller. infer_synth already imports handler_alias.

### 776-777  net 1, risk low, unused-option
- **Claim** (P108-6, A1-speculative, 776-777): ctor_add takes l and c and never reads them. register_constructor takes them only to pass them on, from three call sites. Without them ctor_add is a plain record update.
  - Evidence: The body is TyEnv { ...env, constructors: [entry, ...env.constructors] }. Callers are infer_env_schemes.kai:414, 418 and 422.
  - Defence: l and c are unused in ctor_add. register_constructor only forwards them, and its three callers are all in infer_env_schemes.kai (414-422). No string-built or external use found.
- **Second judge** (remove, net 1, risk low): `l` and `c` are never read. Drop them from `ctor_add` and `register_constructor` and ignore `cl`/`cc` at the three call sites. The real line saving is near zero because the record update stays.

### 834-841  net 8, risk low, unused-option
- **Claim** (P91-24, A1-speculative, 834-841): mk_rvbinds_from has a `start` parameter whose only caller passes 0, making it identical to mk_rvbinds. Found from infer_env_schemes.kai:492.
  - Evidence: grep -rnw mk_rvbinds_from finds the definition, the call mk_rvbinds_from(op_rv_names, 0) and a comment. The comment at 835-839 says the parameter exists for symmetry.
  - Defence: Tree grep: one call (infer_env_schemes.kai:492, start 0), plus comments in that file and in an example fixture. mk_rvbinds is the same with 0. pub(pkg), not public API.
- **Claim** (P108-8, A1-speculative, 835-841): mk_rvbinds_from has a start offset that is always 0, justified by possible future effect-level row generics. mk_rvbinds does the same job.
  - Evidence: The only caller is infer_env_schemes.kai:492, mk_rvbinds_from(op_rv_names, 0). The comment itself says the offset is 0 today.
  - Defence: One caller passes 0 (infer_env_schemes.kai:492), and mk_rvbinds is exactly mk_rvbinds_loop(names, 0, []). git log shows it came with per-op row generics, not an external API. Also update the mentions at infer_env_schemes.kai:463 and docs/effects-impl.md:1194.
- **Second judge** (remove, net 8, risk low): The only caller passes `start` = 0, so `mk_rvbinds` does the same job. The stated reason is a hypothetical feature. Update the comment at infer_env_schemes:463.

## `stage2/compiler/infer_row_scc.kai`

### 193-222  net 1, risk low, unused-option
- **Claim** (P108-20, A1-speculative, 193-222): settle_rounds threads a `round` counter that is never read.
  - Evidence: It is passed 0 at line 193 and round + 1 at line 220, with no other use and no bound check.
  - Defence: `round` is only passed along (0, then round + 1) and never read or used as a bound. Termination rests on the fixed-point argument in the comment at 180-184.
- **Second judge** (remove, net 1, risk low): `round` is only passed to itself as round + 1 and never read. Drop the parameter and the 0 at the call site.

## `stage2/compiler/infer_state.kai`

### 71-72  net 2, risk low, pointless-wrapper
- **Claim** (P109-3, W1-passthrough, 71-72): st_mo only returns st.home.
  - Evidence: grep: the two uses are at lines 69 and 82 of this file.
  - Defence: Private accessor for st.home with two uses in this file (69, 82). Nothing else found in .kai, tools or docs; st_reader reads st.home directly.
- **Second judge** (remove, net 2, risk low): Private accessor for st.home with two callers in the same file. The name `mo` says less than the field name.

### 450-452  net 2, risk low, pointless-wrapper
- **Claim** (P109-15, W1-passthrough, 450-452): rec_pick forwards to rec_find with identical arguments and result.
  - Evidence: `rec_pick(rs, decl) = rec_find(rs, decl)`; rec_find is pub(pkg) at ast_decl.kai:333. Five callers would be renamed.
  - Defence: Pure forward to rec_find (pub(pkg), ast_decl:333). Callers are in infer_ops, arms_vec, patterns, env_schemes and tparam_escape; only infer_ops lacks `import compiler.ast_decl`, which is netted out. ast_decl imports no infer module.
- **Claim** (X-passthrough-12, W1-passthrough, 450-451): rec_pick is a rename of rec_find.
  - Evidence: Identical signature (rs, decl). Five callers; infer_env_exhaust and desugar_record_lit call rec_find directly.
  - Defence: Same signature as rec_find, which other modules call directly. The one-line comment adds nothing rec_find lacks.
- **Second judge** (remove, net 2, risk low): Same arguments and result as rec_find. Rename the call sites. infer_ops.kai does not import compiler.ast_decl, so it needs that import, which leaves 2 lines saved.

### 1075-1079  net 4, risk low, pointless-wrapper
- **Claim** (P109-25, W1-passthrough, 1075-1079): capability_labels_only is the identity function.
  - Evidence: `= labels`. Sole caller is infer_instantiate.kai:389. The comment records a filter that does not exist.
  - Defence: Identity function with one caller (infer_instantiate:389). Docs mention it only in lane retrospectives. Move a one-line 'no Ffi-only filter' note to the caller, which is netted out.
- **Second judge** (remove, net 5, risk low): Identity function with one caller. Its name suggests a filter that no longer exists. Only historical docs mention it, and one of them plans this retraction. Count includes its comment and blank line.

## `stage2/compiler/infer_synth.kai`

### 74-74  net 1, risk low, impossible-case
- **Claim** (P109-26, D1-impossible, 74-74): The ESym arm of check_expr_against behaves exactly like the catch-all.
  - Evidence: nullary_ctor_check_or_synth (lines 205-211) handles only EName and sends everything else to w_synth(st, e), the same as line 83.
  - Defence: nullary_ctor_check_or_synth handles only EName; ESym falls to w_synth, the same as the final catch-all, so the match stays exhaustive.
- **Second judge** (remove, net 1, risk low): nullary_ctor_check_or_synth handles only EName; an ESym falls to w_synth, the same result as the catch-all arm.

### 589-598  net 10, risk low, pointless-wrapper
- **Claim** (P109-28, W1-passthrough, 589-598): check_body_against_ret forwards all arguments to check_expr_against.
  - Evidence: Body is `check_expr_against(st, body, expected, what, line, col)`. Uses: infer_decl_check.kai:537 and walker() at line 1419. Comments in infer_match.kai:172 and 374 name it and would need updating.
  - Defence: Pure forward with uses at infer_decl_check:537 and walker() only. Comments in infer_match (172, 374) name it and need updating. Same change as P109-23 and P109-24.
- **Claim** (X-passthrough-2, X1-duplicate, 589-598): check_body_against_ret forwards unchanged to check_expr_against, so the walker slots check_against and check_body hold the same function. Drop the wrapper and also w_check_body (infer_state.kai:858-868), its field and its stub.
  - Evidence: Body is check_expr_against(st, body, expected, what, line, col). Installed at infer_synth.kai:1419; the only direct caller is infer_decl_check.kai:537. w_check_body callers are infer_coalesce.kai:97 and infer_match.kai:416, which can use w_check_against.
  - Defence: The body is exactly check_expr_against with the same effect row. Both walker slots behave the same. Callers: infer_decl_check:537, infer_coalesce:97, infer_match:416. Comments naming check_body_against_ret need updating.
- **Second judge** (remove, net 35, risk low): check_body_against_ret forwards unchanged, so the walker's check_body and check_against slots hold the same function. Remove the wrapper, w_check_body, the field, the stub and the installer line. Point infer_decl_check, infer_coalesce and infer_match at the check_against forms and reword the comments at infer_match.kai:172 and :374.

## `stage2/compiler/infer_tparam_escape.kai`

### 91-267  net 5, risk low, unused-option
- **Claim** (P112-2, A1-speculative, 91-267): state_ty is threaded through bind_clause_env_typed into bind_params_with_sig_typed and never read.
  - Evidence: bind_clause_env_typed only forwards it (line 129). bind_params_with_sig_typed (244-273) uses it only in its own recursive call (267); bind_resume_param_typed does not receive it. The only external caller is infer_synth.kai:1057-1066, which would drop one argument.
  - Defence: grep over stage2 finds one caller of bind_clause_env_typed (infer_synth.kai:1057). state_ty is only forwarded and then passed to itself in the recursion. The five sites are both parameters, the two forwarding arguments and the caller's argument. infer_synth still needs its own state_ty for clause_entry_state.
- **Second judge** (remove, net 5, risk low): state_ty is only passed through bind_clause_env_typed and the recursion of bind_params_with_sig_typed; bind_resume_param_typed does not take it. The one caller in infer_synth still uses its own state_ty elsewhere.

## `stage2/compiler/infer_unify_rows.kai`

### 1008-1008  net 1, risk low, impossible-case
- **Claim** (P112-23, D1-impossible, 1008-1008): TyRefineT arm on `b` in unify_dim_head cannot match.
  - Evidence: unify_heads is only called from unify_core (784-787) with both sides passed through unwrap_refines (771-772); the `_` arm keeps the match exhaustive.
  - Defence: unify_dim_head is called only from unify_heads, which is called only from unify_core with both sides through the recursive unwrap_refines, including the swapped TyShapeApp call. The `_ -> None` arm keeps the match exhaustive.
- **Second judge** (remove, net 2, risk low): unify_heads is called only from unify_core after unwrap_refines, which strips refinements recursively on both sides, so `b` is never TyRefineT. The arm is the only use of parameter `a`, so remove that parameter too.

## `stage2/compiler/infer_unit_habitant.kai`

### 197-210  net 1, risk low, unused-option
- **Claim** (P112-30, A1-speculative, 197-210): validate_slot_kinds takes an `idx` offset that is always 0.
  - Evidence: The only call (line 191) passes 0; the body uses idx + i.
  - Defence: Private fn with a single call (line 191) that passes 0.
- **Second judge** (remove, net 1, risk low): The only caller passes idx = 0, so idx + i is i.

## `stage2/compiler/intervals.kai`

### 419-422  net 2, risk low, unused-option
- **Claim** (P115-18, A1-speculative, 419-422): ival_of_match takes a scrutinee it discards (`let _ = scr`) for a future pass, and is pub with no external caller. The unused `c` argument of ival_of_if (line 408) is the same kind of parameter.
  - Evidence: grep finds ival_of_match only in intervals.kai. ival_of_if never reads `c`.
  - Defence: ival_of_match has no caller outside intervals.kai, including tests, and only discards scr. It is a compiler module, not public API. c in ival_of_if is never read.
- **Second judge** (remove, net 2, risk low): `scr` is discarded and `c` is never read. Only intervals.kai calls these functions, and tests do not call them directly. The saving comes from `let _ = scr` and collapsing the braces; dropping `c` saves no lines.

## `stage2/compiler/json_derive.kai`

### 39-39  net 1, risk low, pointless-wrapper
- **Claim** (P115-23, W1-passthrough, 39-39): jd_expr forwards unchanged to mk_expr.
  - Evidence: `fn jd_expr(k, line, col) : Expr = mk_expr(k, line, col)`. It is private, and the file already calls mk_* helpers directly.
  - Defence: A private one-to-one forward to mk_expr with no added behaviour. Call sites are a same-length rename.
- **Claim** (X-passthrough-19, W1-passthrough, 39-39): Private jd_expr is identical to ast_build.mk_expr.
  - Evidence: mk_expr is pub(pkg) with the same (k, line, col). About 30 uses in this file.
  - Defence: Private wrapper of mk_expr with identical arguments; the file already calls mk_expr.
- **Second judge** (remove, net 2, risk low): Private jd_expr is exactly ast_build.mk_expr (pub(pkg), already imported) and is used only in json_derive.kai. Both names have the same length, so renaming call sites causes no rewrap.

### 518-532  net 6, risk low, unused-option
- **Claim** (P115-27, A1-speculative, 518-532): jd_variants_of builds the list of every variant's shapes, but the only caller checks just Some([]), Some or None and discards the value.
  - Evidence: Lines 132-136 use `Some([])`, `Some(_)` and `None`. The emitters recompute shapes with jd_shape_of_all. An all-payloads-bindable predicate would be enough.
  - Defence: jd_variants_of and its loop have one user, which only tests Some([]), Some or None. A predicate must keep the empty-variants case yielding nothing.
- **Second judge** (remove, net 7, risk low): The only caller (line 132) tells apart empty, all bindable and unbindable, and discards the shape lists. A TBSum([]) arm plus a short-circuit all-variants predicate over jd_payload_shapes keeps the behaviour.

### 813-827  net 2, risk low, unused-option
- **Claim** (P115-26, A1-speculative, 813-827): jd_decode_elem takes a `shapes` parameter that is never read (passed at line 799).
  - Evidence: The body at lines 828-838 uses d, s, pname, rest, ctor, arity, i, bound, epath, slot, line and col, but not shapes.
  - Defence: jd_decode_elem never reads shapes; the parameter line and the argument line both go. The caller still matches on shapes itself.
- **Second judge** (remove, net 2, risk low): The body of jd_decode_elem never reads shapes. Only the parameter and the argument at line 799 go.

## `stage2/compiler/kind_resolve.kai`

### 336-338  net 3, risk low, pointless-wrapper
- **Claim** (P118-5, W1-passthrough, 336-338): resolve_sym only forwards to resolve_sym_from(c, sym, None) and has one caller, scope_resolve_sym.
  - Evidence: grep -rnw resolve_sym finds only line 146 and the definition.
  - Defence: One caller, scope_resolve_sym (line 146). It can call resolve_sym_from(ctx, sym, None). Whole-repo grep finds no other use, including the test-resolve-sym target by name.
- **Second judge** (remove, net 4, risk low): A search of the whole tree finds one caller, scope_resolve_sym. It can pass None to resolve_sym_from, whose doc already says what None means.

## `stage2/compiler/kinds.kai`

### 468-477  net 8, risk low, pointless-wrapper
- **Claim** (P119-3, W1-passthrough, 468-477): ck_kind and ck_atoms are pub accessors whose only use is one line of closed_atoms_lookup, which could pattern-match CK(k, a).
  - Evidence: grep -rnw finds uses only at kinds.kai:489.
  - Defence: Whole-repo grep -rnw finds uses only at kinds.kai:489. Compiler-internal, not stdlib API; closed_atoms_lookup can match CK(k, a) in the list pattern, as other code here does with MImp.
- **Second judge** (remove, net 10, risk low): ck_kind and ck_atoms are used only on one line of closed_atoms_lookup in the same file, which can match CK(k, a) directly. No other module or string refers to them.

## `stage2/compiler/kir_c_core.kai`

### 37-38  net 2, risk low, pointless-wrapper
- **Claim** (X-passthrough-8, W1-passthrough, 37-38): kc_fn_specs only forwards to emit_native_fn.collect_fn_specs.
  - Evidence: One caller, kir_c_fn.kai:394. collect_fn_specs is pub and emit_native_term calls it directly.
  - Defence: One caller, kir_c_fn:394, and kir_c_fn already imports emit_native_fn, where collect_fn_specs is pub. No layering is hidden.
- **Second judge** (remove, net 3, risk low): kc_fn_specs forwards to the pub collect_fn_specs. Its one caller, kir_c_fn.kai, already imports emit_native_fn, so no module boundary is involved.

## `stage2/compiler/kir_c_fn.kai`

### 86-93  net 7, risk low, impossible-case
- **Claim** (P121-6, D1-impossible, 86-93): kc_ret branches on f.ret == SBoxed to call kc_atom, but kc_atom_raw already does that for SBoxed.
  - Evidence: kir_c_core.kai:294 is `SBoxed -> kc_atom(cx, v)`, so `let e = kc_atom_raw(cx, v, f.ret)` is equivalent.
  - Defence: kc_atom_raw matches on the slot first, and its SBoxed arm is kc_atom for every atom. The eight-line branch collapses to one line with the same output.
- **Second judge** (remove, net 7, risk low): kc_atom_raw with SBoxed returns kc_atom(cx, v), so the branch in kc_ret is redundant and prints identical C.

## `stage2/compiler/kir_c_fx_ops.kai`

### 13-13  net 1, risk low, impossible-case
- **Claim** (P121-15, D1-impossible, 13-13): kfx_unsup wraps kc_unsupported in a `((KaiValue *) ...)` cast that can never be printed, because kc_unsupported panics. The `"    " ... ";\n"` wrappers around it elsewhere are equally unreachable text.
  - Evidence: kir_c_core.kai:213-214: kc_unsupported is `panic(...)`. Same pattern at kir_c_fn.kai:300 and 329, kir_c_fx_stmt.kai:116, 149 and 196, and kir_c_fx_trmc.kai:329 and 334.
  - Defence: kc_unsupported is a panic returning String, so the cast wrapper is never produced. kfx_unsup can be replaced by kc_unsupported at its call sites. No gate can observe the wrapper text.
- **Second judge** (remove, net 2, risk low): kc_unsupported panics, so the cast text built around it is never produced. Callers can call kc_unsupported directly with the same diagnostic.

## `stage2/compiler/kir_c_ops_calls.kai`

### 74-99  net 3, risk low, unused-option
- **Claim** (P121-22, A1-speculative, 74-99): The callee parameter of the evidence-frame chain is never read. Once the dead kc_evf_arg_with is removed, the defaults parameter only ever receives cx.defs, so kc_evf_expr_with and kc_evf_expr can merge.
  - Evidence: The body of kc_evf_expr_with uses cx, defaults and f, never callee. Its only callers are kc_evf_expr (cx.defs) and the uncalled kc_evf_arg_with.
  - Defence: callee is never read in the body. The only callers of kc_evf_expr_with are kc_evf_expr and the dead kc_evf_arg_with, so the merge is valid once P121-1 is applied. This is the evidence-frame path, hence medium risk.
- **Second judge** (remove, net 4, risk low): callee is never read in kc_evf_expr_with. The only other source of defaults is kc_evf_arg_with, which has no callers anywhere, so once it is deleted the two functions merge. Private compiler signatures, checked at compile time.

### 131-135  net 5, risk low, impossible-case
- **Claim** (P121-23, D1-impossible, 131-135): kc_arg_at special-cases SBoxed, which kc_atom_raw already handles, so it can be replaced by kc_atom_raw.
  - Evidence: kir_c_core.kai:294: `SBoxed -> kc_atom(cx, v)`. The only caller is kc_raw_args.
  - Defence: kc_atom_raw with SBoxed is kc_atom, so kc_arg_at is exactly kc_atom_raw. The only caller is kc_raw_args.
- **Second judge** (remove, net 5, risk low): kc_arg_at's SBoxed arm is what kc_atom_raw already does, so kc_raw_args can call kc_atom_raw(cx, a, p.slot).

## `stage2/compiler/kir_c_ops_cons.kai`

### 39-42  net 2, risk low, pointless-wrapper
- **Claim** (P121-27, W1-passthrough, 39-42): kc_word_arr and kc_name are one-line renames of kc_arr("KaiVarSlot", ...) and kc_cstr.
  - Evidence: kc_name(nm) is exactly kc_cstr(nm). Both are private to this file.
  - Defence: kc_name is a pure rename of kc_cstr and can go. kc_word_arr has some use: it keeps the KaiVarSlot C type name in one place across about six call sites, so inlining it would repeat the literal. Only the kc_name lines are counted.
- **Claim** (X-passthrough-9, W1-passthrough, 41-41): Private kc_name is a rename of kc_cstr.
  - Evidence: Five calls in this file; kir_c_ops and kir_c_prog call kc_cstr directly.
  - Defence: Private rename of kc_cstr, used only within the file, with no comment.
- **Second judge** (remove, net 2, risk low): Remove only kc_name, a private, pure rename of kc_cstr. kc_word_arr stays because it fixes the "KaiVarSlot" C type in one place.

## `stage2/compiler/kir_lin.kai`

### 760-761  net 2, risk low, pointless-wrapper
- **Claim** (P127-16, W1-passthrough, 760-761): concat_lists only forwards to the stdlib concat and has one caller.
  - Evidence: `fn concat_lists(xss: [[LinV]]) : [LinV] = concat(xss)`, used only at line 727.
  - Defence: One caller (line 727). The wrapper body already resolves list concat with one argument, so calling concat directly is the same.
- **Claim** (X-passthrough-44, W1-passthrough, 760-760): Private concat_lists forwards to concat.
  - Evidence: Single caller at line 727.
  - Defence: Private forward to concat with one caller.
- **Second judge** (remove, net 2, risk low): Private concat_lists is concat with a narrower type annotation and has one caller.

## `stage2/compiler/kir_lower_bind.kai`

### 278-747  net 30, risk low, unused-option
- **Claim** (P130-7, A1-speculative, 278-747): `body: Expr` is threaded through the whole bind_* family (bind_pattern_fields, bind_sub_binders, bind_slot_pattern, bind_nested_slot, bind_nested_as, bind_pattern_fields_any, bind_record_subfields, bind_field_pattern, bind_field_owned, bind_field_sub, bind_field_as) and no leaf reads it. The sentinel bind_body_none() (440-444) exists only to feed it, and its comment about raw_binders is moot. Callers in kir_lower_arms, _match and _stmts can drop the argument.
  - Evidence: Every occurrence of `body` in the file is a parameter declaration or a pass-through to another function in this list. bind_slot_kslot, the only raw_binders reader, does not take it. bind_body_none has callers only at kir_lower_match.kai:636-639, 1018, 1029 and bind.kai:684, 727.
  - Defence: Every body occurrence in the bind_* family is a declaration or a pass-through; no leaf reads it. External callers are in arms, match and stmts, and the change is compile-checked. It cascades into some callers' own body parameters. Removing bind_body_none also removes the only mk_expr use here, so the ast_build import must be re-checked.
- **Claim** (P130-32, C4-false-comment, 389-406): Says unresolvable ctors default to kind 0 (boxed pointer), names a parameter `cn`, and ends with a note on which test catches found the bug.
  - Evidence: slot_kind_of (407-411) returns -1 for KCR(None).
  - Defence: slot_kind_of returns -1 for KCR(None), not 0, and the parameter is c, not cn. Correct those and drop the test-catch narrative. The kind table and the runtime-minted mixed-writer rationale are needed.
- **Claim** (P130-33, C2-history, 413-428): Narrates the earlier body re-scan and the self-compile SIGSEGV, then repeats the Real/enum-stays-SBoxed sentence from 415-417.
  - Evidence: Lines 427-428 duplicate 415-417; 424-426 describe removed code. Keep: rawness is read from st.raw_binders by binder id, never re-derived, so RC plan and KSlot agree.
  - Defence: Lines 427-428 repeat 415-417 and part is history. Keep: only kind 1 goes raw; rawness is read from st.raw_binders by id and never re-derived, or the RC plan and KSlot desync.
- **Claim** (P130-34, C4-false-comment, 472-474): Says every non-kind-0 slot is read with the mask-consulting KProj.
  - Evidence: bind_slot_op (452-460) reads kinds 1, 2 and 3 with KProjKind; only the -1 sentinel uses KProj.
  - Defence: bind_slot_op reads kinds 1-3 with KProjKind and only -1 with KProj, so the comment is false. The correct statement is already at lines 446-451.
- **Claim** (P130-15, W1-passthrough, 491-494): nullary_slot_ctor is list_is_empty under another name, with one caller.
  - Evidence: util.list_is_empty (util.kai:120) has the same body and util is imported. The only caller is line 485.
  - Defence: Same body as util.list_is_empty, and util is imported. The one caller is line 485.
- **Second judge** (remove, net 30, risk low): body is only passed along the bind_* chain and no leaf reads it (list cells and record-taking never receive it); bind_body_none exists only to fill it. Callers in arms, match and stmts can drop the argument. The comments at 389-406 and 472-474 also disagree with slot_kind_of and bind_slot_op.

## `stage2/compiler/kir_lower_exits.kai`

### 209-215  net 3, risk low, impossible-case
- **Claim** (P133-18, D1-impossible, 209-215): The non-PBind arm of lower_let_bind_raw cannot be reached: the only caller passes a slot from raw_let_slot, which returns Some only for PBind.
  - Evidence: raw_let_slot ends with `_ -> None` (line 165). The sole caller is kir_lower_stmts.kai:182-184, inside `Some(slot)`. The stmts comment says a non-PBind raw binder cannot occur.
  - Defence: The only caller is kir_lower_stmts.kai:182-184, inside Some(slot). raw_let_slot returns Some only under PBind. The match must stay exhaustive, so a trivial `_ -> st` or a signature change is needed, and the former would silently drop a value if the invariant broke.
- **Second judge** (remove, net 3, risk low): The only caller (kir_lower_stmts 182-184) passes a slot from raw_let_slot, which returns None for every non-PBind pattern. The match still needs a short catch-all arm, so 3 lines are saved.

## `stage2/compiler/kir_lower_fns.kai`

### 139-159  net 9, risk low, unused-option
- **Claim** (P136-3, C4-false-comment, 139-159): The comment says runner symbols are `_kai_test_<i>` / `_kai_bench_<i>`, numbered per kind in source order. Lines 156-159 repeat this.
  - Evidence: runner_enc_fn builds "__" + word + "__" + c_sym(line_col, mo) (emit_shared_syms.kai:40-49). No index is involved.
  - Defence: runner_enc_fn (emit_shared_syms.kai:40-49) builds __<kind>__<line_col> through c_sym. No per-kind index and no emit_c exist in stage2, so lines 139-143 and 156-159 are false. The note that check params are borrowed must stay.
- **Claim** (P136-1, A1-speculative, 145-155): lower_runner_decls only forwards to lower_runner_loop, and its target_origin parameter is never read.
  - Evidence: The body is lower_runner_loop(decls, st0, freg, st0.fns, 0, 0, [], []). target_origin does not appear in it. The only caller is line 118.
  - Defence: Grep of stage2 finds one caller (line 118). target_origin is not read in the body, so the wrapper only forwards to lower_runner_loop. emit_native.kai:14 names lower_runner_decls in a doc comment that needs updating.
- **Second judge** (remove, net 9, risk low): lower_runner_decls only forwards to the loop and never reads target_origin. The comment is false: runner_enc_fn names symbols __test__/__bench__ plus line_col and module, not by a per-kind index.

### 163-172  net 2, risk low, unused-option
- **Claim** (P136-2, A1-speculative, 163-172): lower_runner_loop threads the per-kind counters ti and bi, which nothing reads.
  - Evidence: ti and bi are only incremented and passed to the recursive call. The symbol comes from runner_enc_fn(kind, mo, line, col), which builds it from line and column (emit_shared_syms.kai:40-49).
  - Defence: ti and bi are only incremented and passed to the recursive call. The symbol comes from runner_enc_fn (line and column). Overlaps with P136-4; do not count twice.
- **Second judge** (remove, net 2, risk low): ti and bi are only incremented and passed to the recursion; the symbol comes from enc.sym.

### 891-891  net 1, risk low, unused-option
- **Claim** (P136-13, A1-speculative, 891-891): KHandlerDecl.ret_thunk is never Some, so the consumers of the field handle a value that no code produces.
  - Evidence: The only constructions set ret_thunk: None (here and emit_native_def.kai:546). The readers are emit_native_def.kai:336/672 and kir_syms.kai:405-411; the field is declared at kir.kai:723.
  - Defence: Only two constructions of KHandlerDecl set the field, both None, and no Some exists in stage2. Readers are kir_syms, emit_native_def:336 and the module key text at emit_native_def:672, which appends an empty string. Removal touches the KIR type and those readers.
- **Second judge** (remove, net 10, risk low): Both KHandlerDecl constructions set ret_thunk: None and the other updates spread it, so the branches in emit_native_def and kir_syms never run. Removal spans the field and its consumers; keep the KIR printer's output spacing unchanged, and docs/kir-design.md mentions the field.

### 930-986  net 55, risk medium, impossible-case
- **Claim** (P136-11, D1-impossible, 930-986): check_resume_one_shot and its helpers look for Tcrec/Trmc back-edges inside handler clause bodies, which the tail rewrite does not produce. The call at line 705 goes with it.
  - Evidence: KTcrecGoto/KTrmcStep come only from MkTcrecStep/MkTrmcStep, which tail_rewrite.kai builds for self-tail calls of a DFn; it has no EHandle handling. The loops a clause can contain are lowered as KBr/KCondBr, which the check ignores. It also only eprints. emit_native_fx.kai:120 cites it as a safety guard.
  - Defence: KTcrecGoto and KTrmcStep are built only in kir_lower_calls from marks planted by tail_rewrite, which falls through '_ -> k' on handles, so a clause body never has one. The check only eprints; the real guard is the runtime one-shot abort. No test expects its message. Count includes the call at line 705; emit_native_fx.kai:117-120 cites it and must be reworded.
- **Claim** (P136-12, C4-false-comment, 976-977): The comment says tcrec/trmc gotos are the only loop-forming terminators and a plain KBr always targets a forward continuation.
  - Evidence: lower_loop_while, lower_loop_until and lower_loop_repeat emit backward KBr/KCondBr (kir_lower_forms.kai:281, 297, 328).
  - Defence: False: loop lowering in kir_lower_forms emits backward KBr/KCondBr (while, until, repeat). These lines sit inside the P136-11 range; do not count twice.
- **Second judge** (remove, net 55, risk medium): Back-edge terminators come only from tail_rewrite marks, and tcrec_rewrite_body descends only through EIf, EMatch and EBlock of declaration bodies, never into EHandle clauses. The check only eprints and has no test; the runtime one-shot abort remains. The emit_native_fx comment citing it must be updated.

## `stage2/compiler/kir_lower_match.kai`

### 52-54  net 3, risk low, pointless-wrapper
- **Claim** (P136-28, W1-passthrough, 52-54): pt_tag only forwards to kcr_tag.
  - Evidence: pt_tag(c) = kcr_tag(c). Its only uses are in this file (lines 63 and 106).
  - Defence: Grep of stage2 finds uses only at lines 63 and 105 of this file. It only forwards to kcr_tag.
- **Claim** (X-passthrough-43, W1-passthrough, 52-53): pt_tag is a rename of kcr_tag.
  - Evidence: Two callers in the same file (63, 105); kir_lower_arms calls kcr_tag directly.
  - Defence: Rename of kcr_tag from kir_lower_bind, which this module already imports.
- **Second judge** (remove, net 3, risk low): pt_tag is a pure alias of kcr_tag, used only inside kir_lower_match, and kir_lower_arms already calls kcr_tag directly.

### 82-87  net 6, risk low, pointless-wrapper
- **Claim** (P136-29, W1-passthrough, 82-87): pt_is_cons and pt_is_nil are functions returning the constants KpIsCons and KpIsNil.
  - Evidence: grep shows uses only inside this file.
  - Defence: Grep finds uses only in this file (lines 353, 356, 531, 610). Both return a constant constructor.
- **Second judge** (remove, net 6, risk low): pt_is_cons and pt_is_nil return the self-naming constructors KpIsCons and KpIsNil, and all uses are in kir_lower_match.

## `stage2/compiler/kir_lower_sig.kai`

### 433-435  net 3, risk low, unused-option
- **Claim** (P139-36, A1-speculative, 433-435): slot_of_ty ignores its argument and always returns SBoxed.
  - Evidence: `pub fn slot_of_ty(t: Option[TypeExpr]) : KSlot = SBoxed`; single caller kir_lower_fns.kai:389 can write SBoxed.
  - Defence: The argument is ignored and SBoxed is always returned. The single caller is kir_lower_fns.kai:389, and it is compiler-internal, not stdlib API. It is only a placeholder for future unbox classification.
- **Second judge** (remove, net 4, risk low): slot_of_ty ignores its argument and has one caller (kir_lower_fns ret:), which can write SBoxed. Drop the 2-line comment, the fn and a blank. The header comment at kir_lower_raw.kai:3 names slot_of_ty and must be reworded.

## `stage2/compiler/kir_lower_stmts.kai`

### 40-42  net 3, risk low, pointless-wrapper
- **Claim** (P142-3, W1-passthrough, 40-42): `lower_block` only calls `lower_plain_block`, which only calls `lower_plain_block_at(..., SBoxed, st)`. The middle hop adds nothing.
  - Evidence: grep -rnw lower_plain_block finds only the definition (line 40) and the call on line 38.
  - Defence: A tree-wide grep for lower_plain_block finds only its definition and the call on line 38. lower_block stays (walk.kai:132 calls it) and can call lower_plain_block_at with SBoxed directly. The range is the middle hop, not 37-42.
- **Second judge** (remove, net 3, risk low): Private lower_plain_block has one caller and only adds SBoxed. lower_block can call lower_plain_block_at directly; the scratch edit typechecks and passes fmt.

## `stage2/compiler/kir_lower_walk.kai`

### 195-201  net 7, risk medium, impossible-case
- **Claim** (P142-11, D1-impossible, 195-201): Explicit EPipe, EDispatchPipe and EIndex arms silently lower to unit for nodes the comment says never arrive. Without them the `_ -> lower_unhandled` arm traps them loudly. The comment's claim that they keep the match exhaustive is false.
  - Evidence: Line 206 is `_ -> lower_unhandled(x, st)`, so exhaustiveness does not depend on lines 199-201. The comment at 202-205 says a silent unit would mis-lower.
  - Defence: The _ arm already makes the match exhaustive, so the comment is false. The typer rewrites EPipe into a call (infer_head_dispatch.kai:316), and the two EIndex nodes it still builds in infer_ops.kai come with an error diagnostic, so they do not reach codegen. Without these arms an impossible node panics in lower_unhandled instead of silently becoming unit.
- **Second judge** (remove, net 7, risk medium): EPipe is consumed by synth_pipe. The EDispatchPipe and EIndex nodes infer rebuilds (infer_ops 317, 827, 870) are all on error paths, and the other constructions are structural maps. The `_` arm already makes the match non-exhaustive by design, so a leak would now trap instead of silently yielding unit. No runtime suite was run.

## `stage2/compiler/kir_syms.kai`

### 398-399  net 2, risk low, unused-option
- **Claim** (P145-6, A1-speculative, 398-399): kreach_refs_term ignores its KTerm argument and returns acc unchanged.
  - Evidence: Body is '= acc'. The only caller is line 374, which can pass kreach_refs_stmts(...) straight through.
  - Defence: The body is '= acc'. No KTerm variant carries a function symbol (targets are block labels), and the only caller is kreach_refs_blocks, which can pass the statement result through. Behaviour is unchanged.
- **Second judge** (remove, net 2, risk low): kreach_refs_term returns acc unchanged and has one caller. The scratch edit typechecks.

## `stage2/compiler/kir_tail.kai`

### 287-289  net 3, risk low, pointless-wrapper
- **Claim** (P145-7, W1-passthrough, 287-289): kt_parks only forwards to kb_returns_token.
  - Evidence: 'fn kt_parks(f) = kb_returns_token(f)'. Callers are only lines 206 and 208. kt_body_edge already calls kb_returns_token directly.
  - Defence: Grep over compiler/*.kai finds only the two callers at lines 206 and 208. It forwards to kb_returns_token unchanged.
- **Second judge** (remove, net 3, risk low): kt_parks is a pure alias of kb_returns_token, which the same file already calls directly at line 319 and whose doc states the same concept. The scratch edit typechecks and passes fmt.

## `stage2/compiler/law_checks.kai`

### 303-304  net 2, risk low, pointless-wrapper
- **Claim** (P145-19, W1-passthrough, 303-304): lc_len only calls list_length.
  - Evidence: 'fn lc_len(xs) = list_length(xs)'; used at lines 290 and 300.
  - Defence: lc_len only forwards to list_length and is private to this file.
- **Claim** (X-passthrough-45, W1-passthrough, 303-303): Private lc_len is list_length on [Int].
  - Evidence: Used only at lines 290 and 300.
  - Defence: Private list_length specialization used twice; no reason for the type pin found.
- **Second judge** (remove, net 2, risk low): lc_len is a bare rename of list_length; its [Int] annotation adds no concept. Three uses, the fn and a blank go; the scratch edit typechecks and passes fmt.

## `stage2/compiler/layout_derive.kai`

### 45-45  net 1, risk low, pointless-wrapper
- **Claim** (P145-23, W1-passthrough, 45-45): ld_expr is mk_expr under another name.
  - Evidence: 'fn ld_expr(k, line, col) = mk_expr(k, line, col)': same parameters in the same order. jd_expr in json_derive.kai:39 is the same wrapper.
  - Defence: Same signature and behaviour as mk_expr, which ast_build already provides to this file. The several ld_expr call sites just rename.
- **Claim** (X-passthrough-20, W1-passthrough, 45-45): Private ld_expr is identical to ast_build.mk_expr.
  - Evidence: Same parameters; 15 uses in this file.
  - Defence: Private wrapper of mk_expr with identical arguments.
- **Second judge** (remove, net 2, risk low): ld_expr has the same signature as mk_expr, already imported from ast_build. The names have equal length, so call sites do not rewrap. The fn and a blank go; the scratch edit typechecks.

## `stage2/compiler/lex.kai`

### 142-146  net 4, risk low, impossible-case
- **Claim** (P148-5, D1-impossible, 142-146): lex_punct handles b < 0 (EOF) although its only caller has already returned TkEof for b < 0.
  - Evidence: lex_punct is private; grep shows one call at line 321, after the `if b < 0` arm at 308-309.
  - Defence: lex_punct is private with one stage2 caller (line 321), after the b<0 arm at 307. The stage1 lex_punct is a separate frozen copy.
- **Second judge** (remove, net 4, risk low): lex_punct is private and its only caller, lex_next, has already returned TkEof when lex_peek(l0) < 0 on the same lexer value. The scratch edit typechecks and passes fmt.

### 1067-1069  net 3, risk low, pointless-wrapper
- **Claim** (P148-7, X1-duplicate, 1067-1069): lex_match_str is `word_at(l.src, l.pos, s)`, the same operation as lex_match_word_at(l, 0, s).
  - Evidence: Compare line 945 with line 1070. Keep one and drop the unused offset.
  - Copy that stays: stage2/compiler/lex.kai:944
  - Defence: Both are word_at at l.pos, in the same file. Move the alphanumeric-boundary note (so `42u32x` does not match) onto the survivor.
- **Second judge** (remove, net 3, risk low): lex_match_str equals lex_match_word_at at offset 0; both call word_at. Five local call sites change, and it neither fixes a type nor forms a boundary.

### 1206-1211  net 3, risk low, unused-option
- **Claim** (P148-8, A1-speculative, 1206-1211): lex_string_skip_to_close returns a StrResult whose Ok/Err distinction its only consumer throws away; returning the Int position would do.
  - Evidence: Both match arms at 1209-1210 give StrErr(j, msg); grep shows no other caller.
  - Defence: The sole external caller yields StrErr(j,msg) from both arms; the other calls are self-recursion. Returning Int is equivalent. Keep the recovery comment.
- **Second judge** (remove, net 3, risk low): lex_string_skip_to_close is called only by lex_string_err_at (and itself). Both arms build StrErr(j, msg), so the Ok/Err tag and the inner message are discarded. Returning Int keeps the positions and tail recursion.

## `stage2/compiler/lint_idiom.kai`

### 182-186  net 5, risk low, pointless-wrapper
- **Claim** (P148-28, W1-passthrough, 182-186): arm_body is a single-caller accessor.
  - Evidence: Only used at line 178, where the list pattern can bind `Arm(_, _, b)` directly.
  - Defence: One caller (line 178); the pattern `Arm(_, _, b)` in the list match does the same.
- **Second judge** (remove, net 5, risk low): arm_body has one caller, all_arms_some (lint_idiom.kai:178). The list pattern [Arm(_, _, b), ...rest] does the same destructuring.

### 414-430  net 11, risk low, unused-option
- **Claim** (P148-31, A1-speculative, 414-430): effect_findings takes a decl list and runs a scan loop, but is only ever given one decl.
  - Evidence: The sole caller is lint.kai:149, `effect_findings([d], ...)`; fx_decl could be the entry point.
  - Defence: Whole-tree grep finds only lint.kai:149, passing [d]. Making fx_decl the entry drops the loop. That also removes the list_reverse, which changes finding order and would fix the effect half of P148-B5.
- **Second judge** (remove, net 11, risk low): The only caller (lint.kai:149) passes [d]. effect_findings can take a Decl and return list_reverse(fx_decl(d, tab, root_mod, [])), which drops scan_overdeclared and keeps the order.

### 563-565  net 3, risk low, pointless-wrapper
- **Claim** (P148-30, W1-passthrough, 563-565): add_row_effects only forwards row.labels to add_label_effects.
  - Evidence: One caller, line 558.
  - Defence: One caller (line 558); it only forwards row.labels.
- **Second judge** (remove, net 3, risk low): add_row_effects only passes row.labels to add_label_effects and has one caller, add_callee_effects.

## `stage2/compiler/lint_redundant.kai`

### 196-237  net 32, risk low, pointless-wrapper
- **Claim** (P148-26, W1-passthrough, 196-237): two_arm_nudge, both_arms_nudge and the accessors mo_arm_unguarded/pat/body unpack what a single list pattern expresses.
  - Evidence: Each has one caller. `match arms { [Arm(p1, None, b1), Arm(p2, None, b2)] -> ordered_nudge(...) _ -> [] }` is equivalent; catchall_nudge (line 109) already matches this way.
  - Defence: Each helper has one caller. An exact two-element pattern with None guards is equivalent, and catchall_nudge already uses that form. Keep the comment at 192-195.
- **Claim** (X-identical-kai-82, X1-duplicate, 232-236): mo_arm_body is arm_body
  - Evidence: lint_redundant already imports lint_idiom.
  - Copy that stays: stage2/compiler/lint_idiom.kai:182
  - Defence: Identical to arm_body; direct import.
- **Second judge** (remove, net 33, risk low): two_arm_nudge, both_arms_nudge and the mo_arm_* accessors have no other callers. One arm [Arm(p1, None, b1), Arm(p2, None, b2)] -> ordered_nudge(...) with a wildcard fallback keeps the exact two-arm, unguarded condition.

## `stage2/compiler/lit_mint.kai`

### 500-500  net 1, risk low, pointless-wrapper
- **Claim** (P148-32, W1-passthrough, 500-500): int_to_dec_string is a rename of int_to_string.
  - Evidence: Three private callers (lines 112, 381, 384).
  - Defence: Private rename of int_to_string with three in-file callers and no added behaviour.
- **Claim** (X-passthrough-46, W1-passthrough, 500-500): Private int_to_dec_string is int_to_string.
  - Evidence: Three uses at lines 112, 381, 384.
  - Defence: Private rename of int_to_string.
- **Second judge** (remove, net 2, risk low): int_to_dec_string is exactly int_to_string. It is private, with three calls, all in lit_mint.kai (lines 112, 381, 384).

## `stage2/compiler/migrate.kai`

### 482-487  net 3, risk low, pointless-wrapper
- **Claim** (P151-16, W1-passthrough, 482-487): scan_callee only forwards to scan_expr, under a four-line comment.
  - Evidence: Single caller at line 514; the body is scan_expr(callee).
  - Defence: Private one-caller forward to scan_expr. The no-double-count remark follows from scan_expr yielding nothing for a bare name.
- **Claim** (X-passthrough-48, W1-passthrough, 482-486): scan_callee is scan_expr under another name.
  - Evidence: Single caller at line 514. The double-count note can stay there.
  - Defence: One caller. The no-double-count comment is a real invariant and must move to the call site, so the net saving is small.
- **Second judge** (remove, net 3, risk low): scan_callee is exactly scan_expr, with one call site in the ECall arm. The net count allows for moving a short note about not double-counting the head to that call site.

## `stage2/compiler/module_table.kai`

### 97-100  net 4, risk low, pointless-wrapper
- **Claim** (P151-26, W1-passthrough, 97-100): marks_hide is a private one-caller helper that forms the whole body of me_hides.
  - Evidence: Only reference is line 66, which passes the unpacked marks plus name and reader.
  - Defence: Private with a single caller, me_hides; inlining the one expression is equivalent. The #[doc] on a private fn carries no obligation.
- **Second judge** (remove, net 4, risk low): marks_hide is private, and its only caller is me_hides, whose whole body it is. Both docs describe the same predicate, so the expression can sit in me_hides' match arm.

## `stage2/compiler/modules.kai`

### 513-540  net 3, risk low, impossible-case
- **Claim** (P154-6, D1-impossible, 513-540): rqc_pat_qualifier returns Option[String] but every path returns Some, so the None arm in rqc_pat_ref (DrWritten(None, n)) cannot run.
  - Evidence: Lines 536-539: Some(me) gives Some(..) in both if branches and None gives Some(q). Its only caller is line 514.
  - Defence: All three paths return Some and the only caller is line 514, so the None arm cannot run. Returning String removes about 3 net lines. Keep the mt_lookup_member_at call, which takes the diagnostic position.
- **Second judge** (remove, net 4, risk low): Both arms of rqc_pat_qualifier return Some and it has one caller, so the DrWritten(None, n) arm cannot run. Returning String is equivalent.

## `stage2/compiler/modules_paths.kai`

### 11-17  net 7, risk low, pointless-wrapper
- **Claim** (P154-17, W1-passthrough, 11-17): mods_join_with only forwards to string_join. Its doc says it mirrors main.kai's join_with to avoid a duplicate symbol.
  - Evidence: The body is string_join(xs, sep). main.kai defines no join_with; util.kai:44 does, and this file already imports util. Callers are modules.kai:131 and modules_paths.kai:370.
  - Defence: Pure forward to string_join with two callers (modules.kai:131, modules_paths.kai:369). util.kai:44 already has join_with, so the duplicate-symbol excuse only explains the prefix, not the wrapper.
- **Claim** (X-passthrough-14, W1-passthrough, 16-16): mods_join_with is an alias of string_join.
  - Evidence: Two callers: modules.kai:131 and modules_paths.kai:369.
  - Defence: Alias of string_join with two callers.
- **Second judge** (remove, net 7, risk low): mods_join_with is exactly string_join, a stdlib core pub. It has two callers (modules.kai:131, modules_paths.kai:369), which only need the name changed, and no symbol clash applies to calling string_join directly.

## `stage2/compiler/modules_qualtype.kai`

### 317-320  net 3, risk low, pointless-wrapper
- **Claim** (P154-20, W1-passthrough, 317-320): qualtype_ty_list_opt only calls qualtype_te_list, and nothing about it is optional.
  - Evidence: Its single caller is line 209.
  - Defence: Forwards to qualtype_te_list and is used once, at line 209. No other references in the tree.
- **Claim** (X-passthrough-31, W1-passthrough, 317-318): qualtype_ty_list_opt forwards to qualtype_te_list; nothing is optional despite the name.
  - Evidence: Single caller at line 209; same parameters.
  - Defence: Identical parameters to qualtype_te_list, one caller, and the name is misleading.
- **Second judge** (remove, net 3, risk low): Private pure forwarder to qualtype_te_list, called once (line 209). Saves 2 lines plus a blank.

## `stage2/compiler/modules_segments.kai`

### 394-400  net 4, risk low, pointless-wrapper
- **Claim** (P154-22, W1-passthrough, 394-400): rqc_sub_decls is a single map over rqc_decl with one caller.
  - Evidence: Only line 356 calls it, and it can inline map(sub_decls, d => rqc_decl(d, mt, fx, file)).
  - Defence: A private single map with one caller, in the DImpl arm. No other references.
- **Second judge** (remove, net 4, risk low): Private one-map helper with one caller (line 355); line 318 already uses the same effectful lambda inline. Net allows for the inlined DImpl line needing a let binding to stay within width.

### 448-450  net 3, risk low, unused-option
- **Claim** (P154-25, A1-speculative, 448-450): ImportHoleHit's second field (the target name) is stored but never read, so the type can be a plain module path string.
  - Evidence: Both matches, IHH(mod_path, _) at lines 571 and 596, discard it. It is built only at line 468 and is always the searched target.
  - Defence: Both matches discard the second field and it always equals the searched target. The type is private and referenced only in this file, so [String] can replace it.
- **Second judge** (remove, net 6, risk low): IHH's second field is stored but both matches discard it with `_`. A plain module path String drops the type and collapses the match closure. IHH is used only in modules_segments.

## `stage2/compiler/monomorph_mangle.kai`

### 30-30  net 1, risk low, pointless-wrapper
- **Claim** (P157-16, W1-passthrough, 30-30): mono_join_with only forwards to string_join.
  - Evidence: `fn mono_join_with(xs, sep) = string_join(xs, sep)`; private, used only in this file.
  - Defence: Private pure forwarder to string_join, used only in this file; no name clash found that would require it.
- **Claim** (X-passthrough-15, W1-passthrough, 30-30): Private mono_join_with is an alias of string_join.
  - Evidence: Five calls in this file only.
  - Defence: Private alias of string_join used only in this file.
- **Second judge** (remove, net 2, risk low): Private alias of string_join with the same signature; five call sites in this file are edited in place. Saves the line and a blank.

### 50-54  net 4, risk low, impossible-case
- **Claim** (P157-17, D1-impossible, 50-54): The branch returning `name` when both parts are empty is equivalent to the concat in the else branch.
  - Evidence: concat_all([name, "", ""]) equals name.
  - Defence: concat_all of name and two empty strings equals name; the branch only saves one concatenation.
- **Second judge** (remove, net 4, risk low): Redundant branch: concat_all is string_concat_all, so [name, "", ""] yields name. Only an allocation shortcut is lost.

## `stage2/compiler/monomorph_polys.kai`

### 382-382  net 1, risk low, impossible-case
- **Claim** (P157-33, D1-impossible, 382-382): The RClosed([]) arm is covered by the next arm.
  - Evidence: map over an empty label list yields RClosed([]), identical to returning r.
  - Defence: RClosed(map([], f)) is RClosed([]), the same value as r.
- **Second judge** (remove, net 1, risk low): Redundant arm: RClosed(map([], ...)) rebuilds an equal RClosed([]). Only an allocation shortcut is lost.

## `stage2/compiler/monomorph_subst.kai`

### 376-379  net 4, risk low, pointless-wrapper
- **Claim** (P160-8, W1-passthrough, 376-379): subst_kind is a one-line wrapper over mono_map_expr_kind with a single caller.
  - Evidence: Its only call is in subst_expr at line 367.
  - Defence: Private one-line wrapper. git grep shows the only caller is subst_expr at line 367.
- **Second judge** (remove, net 4, risk low): Private forwarder to mono_map_expr_kind with one caller (subst_expr), which can pass the lambda directly.

### 396-408  net 1, risk low, unused-option
- **Claim** (P160-2, A1-speculative, 396-408): count_tyvar_in_expr takes an accumulator `acc` that every caller passes as 0.
  - Evidence: All calls, at lines 483-598 and monomorph.kai:81 (count_spec_leaks), pass 0. No caller passes any other value.
  - Defence: git grep shows every call passes 0 (monomorph.kai:81 and the internal ones). It is pub(pkg), not public API. Note: if P160-1 is applied with a fold, acc can serve as the fold accumulator, so decide the two together.
- **Second judge** (remove, net 1, risk low): Every caller passes acc = 0, including count_spec_leaks. The compiler flags any missed site; the doc string needs updating.

## `stage2/compiler/multi_match.kai`

### 54-57  net 3, risk low, pointless-wrapper
- **Claim** (P160-10, W1-passthrough, 54-57): mm_arms only calls mm_chain with an empty hit list. Its comment belongs on mm_chain.
  - Evidence: The only caller is desugar_multi_match at line 31. A grep finds no other reference.
  - Defence: mm_arms has one caller (line 31) and only passes an empty hit list. Its comment about dead arms is a real note and should move to mm_chain.
- **Second judge** (remove, net 3, risk low): Private forwarder with one caller that only seeds an empty hit list. The caller can pass [], and the comment moves to mm_chain.

## `stage2/compiler/mutate_splice.kai`

### 392-406  net 0, risk low, unused-option
- **Claim** (P160-18, A1-speculative, 392-406): The `file` parameter of mut_sites_text and mut_site_line is never read.
  - Evidence: mut_site_line's body uses only idx and site. mut_numbered passes "" at line 411. mut_sites_text ignores `file`, which its caller driver_load.kai:249 passes as `path`.
  - Defence: `file` is unused in both functions. The only external caller is driver_load.kai:249, a pub(pkg) use. The JSON path is a separate function.
- **Second judge** (remove, net 0, risk low): Neither mut_sites_text nor mut_site_line reads file, mut_numbered passes "", and the only external caller is driver_load.kai:249. Both are internal. Dropping the parameter saves no whole line.

## `stage2/compiler/name_uses.kai`

### 367-451  net 2, risk low, unused-option
- **Claim** (P163-4, K1-unset-knob, 367-451): CSCtx.free is always true. The `not cx.free` branch is unreachable and the doc's description of `free` off (the interp lift keying only qualified reads) is false.
  - Evidence: The only CSCtx constructor is nu_const_ctx at line 523, with free: true; grep for 'CSCtx {' and 'free:' finds no other. The field is read only at line 451.
  - Defence: git grep over the tree finds one CSCtx constructor (line 523, free: true) and one read (line 451). The git log -S'free: false' hits include 9150aab61, which changed interpolation lowering. The type is used only inside name_uses.kai. Only the field, the branch term and the doc sentence go.
- **Claim** (P163-5, W1-passthrough, 436-436): nu_scope_params only forwards to sw_params with the same arguments.
  - Evidence: Body is `sw_params(ps, acc)`; its two callers (lines 543, 555) both pass [] and can call sw_params directly.
  - Defence: The body only forwards to sw_params. git grep shows just the two local callers (543, 555), and the function is private.
- **Claim** (X-passthrough-49, W1-passthrough, 436-436): Private nu_scope_params forwards to scope_view.sw_params.
  - Evidence: Two callers (543, 555); type_scope calls sw_params directly.
  - Defence: Private forward to sw_params, which the file already uses directly.
- **Second judge** (remove, net 3, risk low): CSCtx is built only at name_uses.kai:523, with free: true, and no record update sets it, so the field and the `not cx.free` test are dead. nu_scope_params only forwards to the imported sw_params (callers at 543 and 555). The CSCtx doc sentence about `free` off must be cut.

### 643-644  net 2, risk low, pointless-wrapper
- **Claim** (P163-8, W1-passthrough, 643-644): nus_mo wraps the `??` operator.
  - Evidence: Body is `mo ?? target`; the only callers are lines 636 and 637.
  - Defence: The body is `mo ?? target`. It is private, with only the callers at 636 and 637.
- **Second judge** (remove, net 2, risk low): nus_mo is only `mo ?? target`, private, with two adjacent callers at lines 636-637. It fixes no type and forms no boundary.

## `stage2/compiler/parse_control.kai`

### 605-616  net 5, risk low, unused-option
- **Claim** (P166-7, A1-speculative, 605-616): `parse_handle_clauses` takes `acc`, `rret` and `prelude`, which every caller passes as `[]`, `None`, `[]`. The signature can be just the parser.
  - Evidence: grep -rnw over stage2 shows two callers, parse_control.kai:554 and parse_fns.kai:430, both passing `[], None, []`. The recursion goes through the private clauses_loop with ClauseAcc.
  - Defence: There are only two callers (parse_control.kai:554 and parse_fns.kai:430), both passing [], None, []. Recursion goes through the private clauses_loop. This is a compiler-package function, not published stdlib API, and the grep of .kai, Makefile, script and doc files found no other user.
- **Second judge** (remove, net 5, risk low): Both callers (parse_control.kai:554 and parse_fns.kai:430) pass [], None, []. The signature can collapse to the parser, with those literals moved into the ClauseAcc construction.

## `stage2/compiler/parse_lexical.kai`

### 24-26  net 3, risk low, pointless-wrapper
- **Claim** (P169-10, W1-passthrough, 24-26): char_before_end only forwards to char_at: every caller passes n = string_length(s), and char_at already returns None past the end.
  - Evidence: Callers are scan_digits, count_base_digits and significant_digits, whose n comes from string_length(span) (lines 81-83, 122-126, 136). decode_int relies on char_at returning None for an out-of-range index (line 80).
  - Defence: All three callers get n = string_length of the same string, and char_at returns None past the end, as decode_int already relies on. After inlining, the n parameter of count_base_digits and significant_digits is unused and should be dropped too.
- **Second judge** (remove, net 3, risk low): Every caller's n is string_length of the same span, and char_at already returns None past the byte length, so the guard is redundant. The n parameter of the three scanners then becomes unused and should be dropped too.

## `stage2/compiler/parse_type_decls.kai`

### 176-177  net 2, risk low, impossible-case
- **Claim** (P172-8, D1-impossible, 176-177): The first branch of type_body_head (qualified head with looks_like_sum) is subsumed by the third branch.
  - Evidence: at_qualified_member (parse_state.kai:609-613) requires `not is_upper_ident`, so with the first branch removed the uppercase branch is false and `TkIdent and looks_like_sum(p)` at line 180 calls the same sum_variants(p, [], [], h).
  - Defence: at_qualified_member (parse_state.kai:609-613) requires a non-uppercase head, so the second branch cannot take it and the third branch makes the identical sum_variants call. The branch was added by fefdcf8a1 together with the qualified-member fix. The comment at line 172 should move to the third branch.
- **Second judge** (remove, net 2, risk low): A qualified member has a lowercase head, so branch 2 cannot catch it, and branch 3 reaches the same sum_variants call. looks_like_sum is pure. The comment above stays true.

### 265-285  net 9, risk low, unused-option
- **Claim** (P172-3, A1-speculative, 265-285): parse_record_body is a pub wrapper over record_fields with parameters for variation that does not exist.
  - Evidence: grep over stage2 and tools finds one caller, line 679 in the same file. It always passes acc=[], is_pub=false, tparams=[], slots=[]. The wrapper only builds a TypeHead with extern_c=true, which the caller can build itself.
  - Defence: A tree-wide grep of stage2, tools and docs shows one caller (line 679). It is compiler-internal pub, not stdlib API. Inlining means building the TypeHead at the call site and binding p_skip_newlines(p1), because h.at is used by p_sym and p_ent (lines 101-111) and must stay that parser. That costs about 11 lines, so the net is about 10, not 12.
- **Second judge** (remove, net 9, risk low): Only caller is line 679, always with acc=[], is_pub=false, tparams=[] and slots=[] (stage1 has its own copy). Keep the named wrapper, which sets extern_c=true, but make it private with (p, name, t, id). Do not remove the function itself.

## `stage2/compiler/perceus_arm.kai`

### 572-575  net 3, risk low, pointless-wrapper
- **Claim** (P175-5, W1-passthrough, 572-575): pcs_cons_cascade_safe only forwards to pcs_ccs_all with the same arguments. Merge them under one name.
  - Evidence: pcs_ccs_all's only external caller is pcs_cons_cascade_safe (line 573). The wrapper is called at lines 739 and 841.
  - Defence: Pure forwarder with identical arguments. A tree-wide grep (docs excluded) found no user outside perceus_arm.kai. Keep the header comment on the surviving function.
- **Second judge** (remove, net 3, risk low): Same arguments, private, and two callers of the wrapper. Rename the recursive pcs_ccs_all to pcs_cons_cascade_safe under the existing comment.

### 777-868  net 4, risk low, unused-option
- **Claim** (P175-8, A1-speculative, 777-868): bmap is threaded through the whole pcs_sab_* family and never read.
  - Evidence: pcs_sab_arm (833-849) uses bmap only to pass it on to pcs_collect_safe_arm_binders. The safety test at 840-842 uses pb, body, self_name and uses only. The sole external caller is perceus_decl.kai:286.
  - Defence: bmap is only forwarded within pcs_sab_*. pcs_sab_arm uses pb, body, self_name and uses, and pcs_cons_cascade_safe takes no bmap. The only external caller is perceus_decl.kai:285. It has its own line in four signatures. It overlaps with P175-7.
- **Second judge** (remove, net 8, risk low): bmap is only passed down the pcs_sab_* recursion; the leaf checks (all_tails_self_call, cons_cascade_safe) do not take it. One external caller, perceus_decl.kai:285. Line saving depends on how signatures reflow.

## `stage2/compiler/perceus_borrow.kai`

### 41-41  net 1, risk low, pointless-wrapper
- **Claim** (P175-16, W1-passthrough, 41-41): pcs_borrow_lookup is a same-argument rename of bm_lookup.
  - Evidence: `= bm_lookup(bmap, key)`. bm_lookup is pub(pkg) at borrow_infer.kai:730 and is also called directly at perceus_borrow.kai:48. The alias's callers are in perceus_decl, perceus_borrow and emit_c_dropmask.
  - Defence: Same-argument alias of the pub(pkg) bm_lookup. All users are in stage2/compiler (perceus_decl, perceus_borrow, emit_c_dropmask), and perceus_decl and emit_c_dropmask already import borrow_infer. No outside user in the tree.
- **Claim** (X-passthrough-52, W1-passthrough, 41-41): pcs_borrow_lookup is a rename of borrow_infer.bm_lookup.
  - Evidence: Identical signature; line 48 of the same file calls bm_lookup directly. About seven callers to rename.
  - Defence: Same signature as bm_lookup; perceus_decl, emit_c_dropmask and perceus_borrow already import borrow_infer.
- **Second judge** (remove, net 2, risk low): Identical to bm_lookup, which this same file already calls directly. emit_c_dropmask, perceus_decl and perceus_borrow already import borrow_infer, so only call sites are renamed.

## `stage2/compiler/perceus_lend.kai`

### 390-390  net 1, risk low, pointless-wrapper
- **Claim** (P178-17, W1-passthrough, 390-390): plt_is_self only renames is_self_callee.
  - Evidence: `fn plt_is_self(f, self_name) = is_self_callee(f, self_name)`, used at 286 and 366.
  - Defence: Pure rename of is_self_callee with two local uses; no other reference in the tree.
- **Claim** (X-passthrough-55, W1-passthrough, 390-390): Private plt_is_self is a rename of trmc_self_call.is_self_callee.
  - Evidence: Two calls (286, 365); perceus_linear and perceus_read_walk call is_self_callee directly.
  - Defence: Private rename of is_self_callee with two calls.
- **Second judge** (remove, net 2, risk low): Same arguments in the same order as is_self_callee; private, with two uses in the file.

### 452-454  net 1, risk low, pointless-wrapper
- **Claim** (P178-23, W1-passthrough, 452-454): prs_callee_sig only forwards to fnx_callee_sig with the arguments swapped, for one caller.
  - Evidence: `prs_callee_sig(callee, fns) = fnx_callee_sig(fns, callee)`, called only by prs_raw_arg_positions (432).
  - Defence: The wrapper line is a pure argument swap with one caller. Lines 452-453 carry an invariant (must classify raw slots like the unbox pass) that has to stay at the call site.
- **Second judge** (remove, net 2, risk low): Private single-caller argument swap over fnx_callee_sig that adds no type or concept. Move its comment about agreeing with the unbox pass to prs_raw_arg_positions.

## `stage2/compiler/perceus_linear.kai`

### 333-333  net 1, risk low, unused-option
- **Claim** (P178-33, A1-speculative, 333-333): The `borrowed` parameter of pcs_owned_scope_move_params is never read.
  - Evidence: The body (336) uses pnames, body, skip, bmap, cmap and tab only. perceus_decl.kai:265 passes borrowed anyway.
  - Defence: borrowed (line 333, not 334, which is tab and is used) is never read. pub(pkg) only, with one caller at perceus_decl 265 to update.
- **Second judge** (remove, net 1, risk low): The body of pcs_owned_scope_move_params never reads borrowed. Single caller at perceus_decl.kai:265.

### 389-399  net 9, risk low, pointless-wrapper
- **Claim** (P178-36, W1-passthrough, 389-399): pcs_bmlp_loop is a single filter call with one caller.
  - Evidence: Only pcs_collect_borrow_move_last_params (582) calls it.
  - Defence: A single filter call with one caller; inline it.
- **Second judge** (remove, net 12, risk low): Private one-filter function with one caller; the filter call fits on the caller's line.

### 776-782  net 5, risk low, pointless-wrapper
- **Claim** (P178-40, W1-passthrough, 776-782): pcs_branchy_single_loop is one filter call with one caller.
  - Evidence: Only pcs_branchy_single_use_params (715) calls it.
  - Defence: One filter call with one caller.
- **Second judge** (remove, net 8, risk low): Private one-filter function with one caller and no comment. docs/formal/README.md mentions the name with a line number, so update that mention.

### 831-831  net 1, risk low, unused-option
- **Claim** (P178-34, A1-speculative, 831-831): The `borrowed` parameter of pcs_branch_aware_skip_locals_b is never read.
  - Evidence: The body (833) passes only body, bmap, cmap and tab to pcs_local_moves_raw. Callers at perceus_arm.kai:741 and 975 pass it anyway.
  - Defence: borrowed is not passed to pcs_local_moves_raw and not read. pub(pkg), with callers at perceus_arm 741 and 975 to update.
- **Second judge** (remove, net 2, risk low): pcs_branch_aware_skip_locals_b never reads borrowed. Two callers, perceus_arm.kai:741 and :975.

## `stage2/compiler/perceus_payer.kai`

### 585-588  net 3, risk low, impossible-case
- **Claim** (P181-11, D1-impossible, 585-588): The separate PBind arm in pbp_let_owners is redundant with the fallback.
  - Evidence: prc_pat_bindings(pat, []) on PBind(b) returns [b] (perceus_reads.kai:39), so the whole match equals the one call.
  - Defence: prc_pat_bindings on PBind(b) with an empty accumulator returns [b] (perceus_reads.kai:39), so the match is redundant.
- **Second judge** (remove, net 3, risk low): prc_pat_bindings(PBind(nm), []) returns [nm], so the separate arm equals the fallback and the inner match collapses to one call.

## `stage2/compiler/perceus_read_walk.kai`

### 278-324  net 3, risk low, pointless-wrapper
- **Claim** (P181-17, X1-duplicate, 278-324): PcsRR with pcs_rr_merge and pcs_read_roles* is a second classifier of reads into direct, short-circuit and deferred, the same triple as pbr_role_reads + pbr_roles_of.
  - Evidence: perceus_reads.kai:310-353 maps XSc/XMsg to RShort, XLam/XCl to RDeferred and keeps deferred sticky; pcs_read_roles does the same and returns (direct, short, blocked). Difference: pbr builds a name index per call, so callers would need to share the index.
  - Copy that stays: stage2/compiler/perceus_reads.kai:310
  - Defence: Read both walks: same xp_positions traversal, XSc/XMsg to short, XLam/XCl to sticky deferred, same (direct, short, blocked) result. The survivor is importable here. Callers at 397, 403, 522 and 533 would switch to tuples. pbr_role_reads allocates a 128-bucket index per call, a small cost to measure.
- **Claim** (P181-18, W1-passthrough, 303-304): pcs_read_roles_ps only calls pcs_read_roles_acc with a zero accumulator.
  - Evidence: Its single caller is pcs_read_roles (line 300).
  - Defence: Single caller; it only seeds the accumulator. It disappears anyway if P181-17 is applied.
- **Second judge** (remove, net 3, risk low): Remove only the pcs_read_roles_ps forwarder, which has one caller and only supplies a zero accumulator. Keep the PcsRR classifier: results would match pbr_role_reads plus pbr_roles_of, but that builds a whole NameIx bucket array of every local for each single-name query, so it is not a like-for-like replacement.

## `stage2/compiler/proto_resolve.kai`

### 53-54  net 2, risk low, pointless-wrapper
- **Claim** (P184-11, W1-passthrough, 53-54): pk_resolve is a private one-call forwarder with one caller (ps_resolve).
  - Evidence: Body is pk_res(t, pk_sv(t, v, name), root). The only call is at line 89.
  - Defence: Private, with one caller (ps_resolve), and the body is a single composition.
- **Second judge** (remove, net 3, risk low): pk_resolve is private and its only caller is ps_resolve, which already names the operation. The body pk_res(t, pk_sv(...), root) inlines there with the same evaluation.

### 216-259  net 8, risk low, unused-option
- **Claim** (P184-9, A1-speculative, 216-259): OrphanScope is a single-constructor wrapper around one PScope, unwrapped by match wherever it is used. PScope could be passed directly and orphan_tab replaced by ps_tab.
  - Evidence: 'type OrphanScope = OrphanScope(PScope)' at line 218 carries no other data. protos.kai:51 builds OrphanScope(ps) and passes it next to ps itself. grep shows no other constructor use.
  - Defence: A single-constructor wrapper around PScope. grep across the tree finds only proto_resolve.kai and the construction and signatures in protos.kai. No second variant or field exists.
- **Second judge** (remove, net 10, risk low): OrphanScope is used only in proto_resolve.kai and protos.kai. It is left over from when it also carried [TypeSpelling] (git log). Passing PScope drops the type, orphan_tab, the unwrapping match and the parallel os parameter in protos.kai, where ps is already threaded.

## `stage2/compiler/protos.kai`

### 942-943  net 1, risk low, impossible-case
- **Claim** (P184-15, D1-impossible, 942-943): find_impl_for_pair re-checks that the protocol is not a shape carrier, which its only caller already excluded.
  - Evidence: The single call (line 925) sits in the else branch of 'if proto_is_shape_carrier_at(reg.tparams, pkey)' at line 918, with the same reg and pkey.
  - Defence: find_impl_for_pair has one caller, in the else branch of the shape-carrier test with the same reg and pkey.
- **Second judge** (remove, net 1, risk low): The only caller of find_impl_for_pair is in the else branch of proto_is_shape_carrier_at(reg.tparams, pkey), so the negated re-check is always true.

## `stage2/compiler/protos_check.kai`

### 643-649  net 1, risk low, unused-option
- **Claim** (P187-8, A1-speculative, 643-649): collect_binser_types takes `impls` and `acc` although its only caller passes `false` and `[]`, so list_append onto acc does nothing.
  - Evidence: grep over stage2/compiler finds one call, protos_derive.kai:45 `collect_binser_types(dx.ps, ds, false, [])`. The impls=true path goes straight to binser_type_refs from validate_derive_binserialize.
  - Defence: Tree-wide grep finds one caller (protos_derive.kai:45), which passes false and []. The impls=true path uses binser_type_refs directly (protos_check.kai:302). It is pub(pkg), not public API. binser_type_refs keeps its impls parameter.
- **Second judge** (remove, net 3, risk low): The only caller of collect_binser_types (protos_derive.kai:45) passes false and []. Drop both parameters and the list_append and shorten the doc. binser_type_refs keeps impls, because protos_check.kai:302 passes true.

## `stage2/compiler/protos_derive.kai`

### 351-367  net 12, risk low, pointless-wrapper
- **Claim** (P187-16, W1-passthrough, 351-367): derive_ord_record_body plus derive_ord_record_chain only split off the head field to rebuild the list; ord_chain already handles the empty list.
  - Evidence: Each chain function has one caller. ord_chain(map(fields, ...), "c", 0, ...) returns mk_int_synth(0) for [] (line 379).
  - Defence: ord_chain returns mk_int_synth(0) for an empty list, matching the guard. Tree-wide grep shows one caller for each of the two private functions.
- **Second judge** (remove, net 14, risk low): ord_chain on an empty list returns mk_int_synth(0), the same as the guard. The record body can call ord_chain(map(fields, ...), "c", 0, ...) directly; the chain function has no other caller.

### 530-541  net 5, risk low, impossible-case
- **Claim** (P187-18, D1-impossible, 530-541): The `idx > outer_idx` else arm cannot be reached.
  - Evidence: The idx == outer_idx arm does not recurse, and idx starts at 0 counting up, so idx never exceeds outer_idx. The comment says so. `else if idx == outer_idx` can become `else`.
  - Defence: The initial call passes idx 0 (line 488), the idx == outer_idx arm does not recurse, and outer_idx is a non-negative variant position, so idx never exceeds it.
- **Second judge** (remove, net 5, risk low): The outer index starts at 0 from the single initial call. The inner recursion starts idx at 0, advances only while idx < outer_idx and stops at equality, so idx > outer_idx cannot happen.

### 849-862  net 10, risk low, pointless-wrapper
- **Claim** (P187-22, W1-passthrough, 849-862): derive_eq_record_body and derive_eq_record_chain only guard an empty list that and_chain already handles.
  - Evidence: and_chain returns EBool(true) for [] (line 866), the same value as the guard. Each chain function has one caller.
  - Defence: and_chain returns EBool(true) for an empty list, matching the guard. Each of the two private functions has one caller.
- **Second judge** (remove, net 12, risk low): and_chain already returns EBool(true) for an empty list, so derive_eq_record_body can call it directly on the mapped fields. derive_eq_record_chain has no other caller.

### 992-1014  net 9, risk low, pointless-wrapper
- **Claim** (P187-25, W1-passthrough, 992-1014): derive_hash_record_body and derive_hash_record_chain split the head off only to rebuild the list, leaving an unreachable `[]` arm in the chain.
  - Evidence: derive_hash_record_chain maps [head, ...rest], so list_reverse is never empty (line 1008). One caller.
  - Defence: One caller. Merging into a single function over map(fields, ...) keeps the same result: the existing [] arm then covers the empty record, which is what the guard returns.
- **Second judge** (remove, net 13, risk low): The [] arm of the chain function already yields the guard's mk_int_synth(0), and it has only one caller. Merging the two keeps the same node construction order.

## `stage2/compiler/protos_derive_binser_decode.kai`

### 15-23  net 9, risk low, pointless-wrapper
- **Claim** (P187-31, W1-passthrough, 15-23): derive_binser_decode_call only forwards to derive_binser_decode_call_at with depth 0.
  - Evidence: Single caller at line 159.
  - Defence: Private; tree-wide grep shows the single caller at line 159, which can pass depth 0.
- **Second judge** (remove, net 9, risk low): Private, one caller (line 159), and it only supplies depth 0. No hit elsewhere in the tree. Pass 0 to derive_binser_decode_call_at at that call.

## `stage2/compiler/protos_derive_check.kai`

### 986-1003  net 3, risk low, pointless-wrapper
- **Claim** (P190-1, W1-passthrough, 986-1003): pub eq_env_of forwards unchanged to private mk_env. Move mk_env's body into eq_env_of.
  - Evidence: Lines 986-992 are the single call mk_env(ps, has_eq, has_ord, ds). grep shows mk_env only at its definition (994) and that call (993).
  - Defence: Whole-tree grep finds mk_env only at its definition and the single call in eq_env_of. eq_env_of is pub(pkg) with callers in monomorph_pass and this file, and it stays. Merging loses nothing.
- **Second judge** (remove, net 3, risk low): mk_env has a single caller, eq_env_of, which forwards the same arguments. Merge the body into eq_env_of; its two external callers are unchanged.

## `stage2/compiler/protos_impls.kai`

### 38-98  net 3, risk low, unused-option
- **Claim** (P190-17, A1-speculative, 38-98): The tab: SymTab parameter of generate_dispatchers and its loop is threaded through and never read.
  - Evidence: tab appears only in the signatures (38, 54) and in pass-through arguments (44, 75, 88). The single external caller is protos.kai:577.
  - Defence: tab is only passed through the recursion and never read, and with_homed_twin does not take it. The single external caller is protos.kai:577, so the signature is package-internal.
- **Second judge** (remove, net 3, risk low): tab is only passed back into the recursion; make_dispatcher_fn and with_homed_twin never receive it. Update the one caller at protos.kai:577.

### 203-221  net 9, risk low, pointless-wrapper
- **Claim** (P190-16, W1-passthrough, 203-221): make_dispatcher_body only forwards to proto_mk_dispatch_body and takes a ret parameter it never reads. Inline it at line 148 and keep the runtime-lookup note with make_dispatcher_fn.
  - Evidence: Lines 214-221 are one call. ret is unused. The single caller is line 148. proto_mk_dispatch_body is at protos_registry.kai:304. The 'option C from docs/protocols.md' reference at line 210 has no 'option C' in that doc.
  - Defence: One call with an unused ret, one caller. Keep a short note on the runtime impl-table lookup at make_dispatcher_fn. The 'option C' in docs/protocols.md headings is about effect rows or multi-method dispatch, not this shim. Other mentions are historical lane docs.
- **Second judge** (remove, net 9, risk low): One caller (line 148); ret is never read and the body is one call to proto_mk_dispatch_body. Move the runtime-lookup comment to make_dispatcher_fn, so the saving is 9 rather than 10.

## `stage2/compiler/protos_registry.kai`

### 300-301  net 2, risk low, pointless-wrapper
- **Claim** (P193-5, W1-passthrough, 300-301): proto_join_with only forwards to string_join with the same arguments.
  - Evidence: grep -rnw proto_join_with over stage2: a single caller, in protos_impls.kai. pub(pkg), so not public API.
  - Defence: Forwards to string_join. It has one caller (protos_impls.kai:451), is pub(pkg), and protos_impls imports util, which already has join_with. grep over stage0/1/2, tools and scripts found no other use.
- **Claim** (X-passthrough-16, W1-passthrough, 300-301): proto_join_with is an alias of string_join.
  - Evidence: One caller, protos_impls.kai:451.
  - Defence: Alias of string_join with one caller, protos_impls:451.
- **Second judge** (remove, net 3, risk low): pub(pkg) alias of stdlib string_join with identical arguments and one caller (protos_impls.kai:451). No other reference.

## `stage2/compiler/pub_access_decl.kai`

### 84-874  net 71, risk medium, unused-option
- **Claim** (P193-15, A1-speculative, 84-874): The `tps: [TBinder]` parameter is threaded through the par_* and pa_* walkers and never read. par_eops and par_pops even build `local = list_append(tps, op_tps)` only to pass it on.
  - Evidence: grep over the file: the only reads of a tparam list are pa_bound_refs(tps, ...) in the DFn, DAxiom and DImpl arms of pa_decl_refs; no walker matches on or queries tps (pa_te_name ignores it). 45 lines consist of just the parameter or argument.
  - Defence: Grepped every use of tps: the only reads are pa_bound_refs in the DFn, DAxiom and DImpl arms. pa_te_name and pa_record_ref ignore it, and the lists built in par_eops and par_pops are only passed on. Exactly 45 lines are a lone parameter or argument.
- **Claim** (P193-16, X1-duplicate, 106-109): par_params_body is par_params with in_sig false instead of true.
  - Evidence: Lines 101-104 and 106-109 differ only in that Bool; one function with a parameter covers both.
  - Copy that stays: stage2/compiler/pub_access_decl.kai:101
  - Defence: Differs from par_params only in the Bool passed to par_opt_te. Both are private in the same file. The cost is a Bool argument at the call sites.
- **Claim** (P193-17, X1-duplicate, 512-519): par_opt_annot is exactly par_opt_te(tyo, tps, false, acc).
  - Evidence: par_opt_te(t, tps, false, acc) calls par_te(te, tps, false, false, acc), the same body as par_opt_annot.
  - Copy that stays: stage2/compiler/pub_access_decl.kai:91
  - Defence: par_opt_te with in_sig=false calls par_te(te, tps, false, false, acc), identical to this body. It is private and only used in par_stmt.
- **Claim** (P193-14, C4-false-comment, 552-558): Orphan header from a merged file: it says the declaration and expression walks 'build on these in pub_access_decl.kai', which is this file, and repeats the no-catch-all rule.
  - Evidence: The same rule is stated in the header at lines 7-10; the walks are above in the same file.
  - Defence: Leftover header from the dwarf-module merge. It refers to its own file as another file, and the no-catch-all rule is already stated in the header at lines 7-10.
- **Claim** (P193-19, X1-duplicate, 615-625): pa_dotted and pa_dotted_loop hand-roll a search for '.' in a string.
  - Evidence: util.kai:96 has pub fn string_index_of_char, and this file imports compiler.util: `string_index_of_char(n, '.') >= 0`.
  - Copy that stays: stage2/compiler/util.kai:96
  - Defence: util.string_index_of_char is pub and already imported, and '.' is ASCII, so `>= 0` behaves the same. tools/baselines/symid-allow/pub_access_decl.kai__pa_dotted_loop* must be removed or updated, or the symid-names gate reports a stale row.
- **Second judge** (remove, net 71, risk medium): tps in the par_*/pa_* walkers is only forwarded; pa_bound_refs reads its own binders and stays. A formatted line count gives about 47 lines for tps alone, not type-checked. par_params_body merges into par_params with an in_sig flag, and par_opt_annot equals par_opt_te(..., false, ...). The orphan header goes (keep its TyKind/RowExpr/UnitExprT names in the top header). pa_dotted can use string_index_of_char, but the row in tools/baselines/symid-allow keyed on pa_dotted_loop must be deleted too, or gate.py fails as stale.
- **Second judge** (remove, net 72, risk low): tps is only passed along: pa_te_name ignores it and nothing matches on it. The bounds come from the Decl's own binders through pa_bound_refs, which stays. par_opt_annot equals par_opt_te(..., false, ...). par_params_body can become an in_sig argument. pa_dotted can be a one-liner over util.string_index_of_char ('.' is ASCII, so the result is the same). The header at 552-558 is an orphan. About 46 lines are tps-only, the rest comes from the other four items.
- **Second judge** (remove, net 78, risk low): tps is only passed through the par_* and pa_* walkers; the one real reader, pa_bound_refs, takes the declaration's binders and stays. A trial rewrite in a temp copy went from 1136 to 1059 lines, including removing tps and the local list_append, par_opt_annot (identical to par_opt_te with false), the orphan header, and replacing pa_dotted with string_index_of_char(n, '.') >= 0 (util is already imported). Merging par_params_body needs a Bool parameter and is only a few of those lines. The rewrite was for counting and was not compiled.

## `stage2/compiler/purity.kai`

### 77-371  net 28, risk low, impossible-case
- **Claim** (P196-4, D1-impossible, 77-371): `_` arms after both list constructors are covered (lines 77, 97, 110, 133, 170, 328, 349, 372).
  - Evidence: Each match has [] and [h, ...rest] arms. The lists are compiler-built (decls, marks, candidates, [Bool], [FnId]), not post-perceus ECall argument lists, which is the only reason the header gives.
  - Defence: The arms at 77, 97, 110, 133, 170, 328, 349 and 371 follow [] and [h, ...rest] on compiler-built lists. tf_seed and tf_keep in purity_traps.kai walk the same kind of list without them. The last arm is at 371, not 372. The `_` arms at 384 and 390 are real tuple fallbacks and stay.
- **Claim** (P196-5, C4-false-comment, 101-104): Warns that matching a nullary variant inside a cons pattern is miscompiled natively, while pty_merge_loop in the same file does exactly that.
  - Evidence: Line 278 is `[LImpure, ..._] -> LImpure` followed by `[LConst(c), ...rest]`, in code the native self-hosted compiler builds. Either the warning is stale or line 278 is a live miscompile. No fixture was located for the shape.
  - Defence: The warning is stale. A program with the exact warned shape ([PM(_, _, PConst), ...] and [PM(_, _, PImpure), ...] over an all-nullary enum) printed the correct result on both native and C with installed kai 0.210.2. Line 278 is a different shape and is not the evidence.
- **Claim** (P196-8, W1-passthrough, 123-125): pty_collect_candidates only reverses the _rev helper and takes an acc that is always [].
  - Evidence: Single caller at line 61 passes []. The same wrapper shape repeats at 316-318 (caller line 63) and 342-344 (caller line 338).
  - Defence: Private, with a single caller at line 61 that passes []. The caller can write list_reverse(pty_collect_candidates_rev(...)) itself, and order is preserved.
- **Claim** (P196-7, D1-impossible, 192-196): The LImpure branch of the EBinop arm is unreachable because the predicate is constant false.
  - Evidence: pty_binop_reads_memory at 232 is `= false`, so the arm is always pty_merge2(scan a, scan b).
  - Defence: The predicate at line 231 is `= false` with no other definition or caller, so the LImpure branch cannot run.
- **Claim** (P196-6, A1-speculative, 225-231): pty_binop_reads_memory ignores its argument and always returns false.
  - Evidence: The body is `= false`. Its only caller is line 192. The trap-versus-memory note can be one line at the EBinop arm.
  - Defence: Grep shows one caller (line 192) and the body is constant false. Keep one line at the EBinop arm saying that checked division traps but does not touch memory.
- **Claim** (P196-9, W1-passthrough, 316-318): pty_seed_verdicts wrapper with an always-empty acc.
  - Evidence: Single caller at line 63 passes [].
  - Defence: Private, with a single caller at line 63 that passes []. The comments above and below describe the fixpoint and the _rev helper and stay.
- **Claim** (P196-10, W1-passthrough, 342-344): pty_refine_pass wrapper with an always-empty acc.
  - Evidence: Single caller at line 338 passes [].
  - Defence: Private, with a single caller at line 338 that passes [].
- **Second judge** (remove, net 28, risk low): The wildcard arms follow exhaustive list patterns, pty_binop_reads_memory is constant false, and the two reverse wrappers have one caller each with an empty acc. A native test of the nullary-inside-constructor-inside-cons shape gave the correct result (kai 0.210.2), so the miscompile comment is stale. Keep a short divide/trap note at the EBinop arm.

## `stage2/compiler/refine_pred.kai`

### 432-433  net 2, risk low, pointless-wrapper
- **Claim** (P196-34, W1-passthrough, 432-433): mk_int is a single-use private wrapper.
  - Evidence: The only call is line 439 (grep for mk_int shows no other user in this file, and it is not pub).
  - Defence: Private, with a single use in try_eval_num_lit. mk_expr(mk_int_synth(k), ...) can be written inline.
- **Second judge** (remove, net 2, risk low): Private, single use (line 439), only composes mk_expr with mk_int_synth. No other reference in code.

## `stage2/compiler/resolve_program.kai`

### 93-104  net 12, risk low, pointless-wrapper
- **Claim** (P202-2, W1-passthrough, 93-104): `resolve_decls_stamped` forwards all seven arguments unchanged to `resolve_decls_looped`. Its doc promises a stamping behaviour that does not distinguish it from the callee.
  - Evidence: The body at line 104 is `resolve_decls_looped(df, decls, views, tab, target, ops, loops)`, with identical signature and effect row. The single caller is driver_solve.kai:137.
  - Defence: Same signature, effect row and arguments as resolve_decls_looped, with no extra flag. The only caller in the tree is driver_solve.kai:137, which can call the callee directly. The doc's 'stamped' promise adds no behaviour.
- **Claim** (X-passthrough-32, W1-passthrough, 93-103): resolve_decls_stamped forwards all seven parameters to resolve_decls_looped, which is already pub(pkg).
  - Evidence: Single caller, driver_solve.kai:137. Signature, result and effect row (Console + File) are passed through.
  - Defence: All seven arguments pass through with the same effect row to a pub(pkg) function; one caller. The doc note about stamped core builtins can go on the target.
- **Second judge** (remove, net 12, risk low): resolve_decls_stamped forwards all seven args to resolve_decls_looped, same module and visibility. Its only caller is driver_solve.kai:137, which needs a rename. Its doc describes no distinct behaviour.

## `stage2/compiler/resolve_state.kai`

### 387-390  net 4, risk low, pointless-wrapper
- **Claim** (P202-15, W1-passthrough, 387-390): `ru_value` wraps `ru_value_in(t, sv_of_home(home), ...)` and only a selftest calls it.
  - Evidence: grep -w ru_value finds only symtab_test.kai:323-324 outside the definition.
  - Defence: pub(pkg) with no caller except symtab_test.kai:323-324. The test already imports scope_view and can call ru_value_in(t, sv_of_home(home), ...) (sv_of_home is pub(pkg)).
- **Second judge** (remove, net 4, risk low): ru_value is reached only by symtab_test.kai:323-324. Those calls can use ru_value_in(t, sv_of_home(..), ..); the test already imports scope_view, so the assertions survive.

## `stage2/compiler/resume_segment.kai`

### 47-50  net 3, risk low, impossible-case
- **Claim** (P205-3, D1-impossible, 47-50): list_head_bad returns a dummy RsBad for an empty list that its only caller has already excluded.
  - Evidence: Only call is line 42, inside the `bads ->` arm after `[] -> CnInPlace` (lines 37-39). Binding `[first, ..._]` there removes the helper.
  - Defence: The only caller is line 42, inside the non-empty arm; the dummy exists only to make the helper total. The arm must bind both the whole list (for any and CnBad) and its head, so the net is about 3.
- **Second judge** (remove, net 4, risk low): split_need already matched [] before calling list_head_bad, so the dummy RsBad arm is unreachable. Bind the reversed list with a let (for `any`) and match [first, ..._] for the head.

## `stage2/compiler/site_ids.kai`

### 338-345  net 8, risk low, pointless-wrapper
- **Claim** (P208-7, W1-passthrough, 338-345): kbd_walk only forwards to kbd_walk_acc adding an empty accumulator, and its `last` parameter is always None.
  - Evidence: The only caller of kbd_walk is kai_builtin_decl_diags (line 336), which passes None. It can call kbd_walk_acc(..., None, []) directly; the 'adjacent per file' comment moves to kbd_walk_acc.
  - Defence: kbd_walk has one caller (line 335) passing None, and nothing else in the tree names it. Keep the adjacency comment at line 337 and move it to kbd_walk_acc.
- **Second judge** (remove, net 8, risk low): kbd_walk has one caller, which always passes last = None, and only adds an empty accumulator. Call kbd_walk_acc directly and keep the comment above it.

## `stage2/compiler/sym_erase.kai`

### 1-24  net 22, risk medium, unused-option
- **Claim** (P208-1, A1-speculative, 1-24): The whole module is two identical pub functions (sym_erase_decls_in, sym_qualify_decls_in) that ignore their SymErase(SymTab, String) argument and only map site_renumber_decl over the decls.
  - Evidence: Lines 19, 22 and 24: `se` is never read and both forward to se_decls. The only users are driver_mono.kai:67/240 (building erase_ctx), :245 and :352. site_renumber_decl is pub(pkg) in site_ids. Removing the module also means editing those driver_mono lines and the import.
  - Defence: Searched the tree (excluding build output) for sym_erase, sym_qualify, SymErase, erase_ctx and se_decls: the only code users are driver_mono.kai (import, field at 67, 240, 245, 327, 345, 352), and `se` is never read. No Makefile, gate or registry names the module. Removal must keep both renumbering calls (before and after the ownership passes), carry that reason into a comment, and update the site_ids.kai line 4 doc that names sym_erase.
- **Claim** (P208-2, C2-history, 6-8): The module doc narrates what the module used to do ('nothing is respelled here. What is left of the boundary this module was is the site id').
  - Evidence: The sentence describes a removed role, not current behaviour. Only 'numbers the nodes for the unwinder' is durable. Overlaps P208-1 if the file is removed.
  - Defence: 'nothing is respelled here. What is left of the boundary this module was' narrates a removed role, which the repo CLAUDE.md bans. The rest of the paragraph must stay: the ownership passes run between the two entry points and rebuild bodies, which is why ids are assigned twice.
- **Second judge** (remove, net 26, risk medium): Two identical functions ignore SymErase, and only driver_mono uses them. Map site_renumber_decl at both sites, import site_ids instead, and drop the erase_ctx field, its construction and read-back, and the then-unused target_mod_name at line 232. Also reword the site_ids.kai header that names sym_erase. The net is an estimate allowing for formatter wrapping.

## `stage2/compiler/symtab_test.kai`

### 512-513  net 2, risk low, pointless-wrapper
- **Claim** (P211-8, W1-passthrough, 512-513): `stt_opt_text(o)` is only `o ?? ""` and has one caller.
  - Evidence: The single caller is line 489 inside stt_lending_forms_are_siblings.
  - Defence: Its only caller is line 489, where a parenthesised ?? "" does the same. No other reference in the tree.
- **Second judge** (remove, net 2, risk low): `o ?? ""` has one caller (symtab_test.kai:488). Inline it with parentheses on the right side of ==; the definition and blank line go. Test-local, names nothing beyond the operator.

## `stage2/compiler/tail_rewrite.kai`

### 31-971  net 65, risk medium, unused-option
- **Claim** (P211-13, A1-speculative, 31-866): `allow_trmc` and `cons_ok` are always true, yet are threaded through the whole TRMC walker (about 30 lines of parameter passing and dead `if` arms).
  - Evidence: The only caller, driver_mono.kai:384-385, passes `true` and `cons_ok = true`. `cons_ok` also flows only from here into tcrec_has_tail_self_call and trmc_body_has_modcons in emit_c_tcrec_scan.kai.
  - Defence: The only caller passes true for both, with no flag or env var behind them. cons_ok reaches only tcrec_has_tail_self_call and the trmc walkers. Comments saying the native backend passes false (also in emit_c_tcrec_scan) are stale. This is TCO codegen, hence medium.
- **Claim** (P211-12, A1-speculative, 31-45): Parameters `root: String` and `specs: SpecNames` of `tcrec_rewrite_decls` are never read.
  - Evidence: grep for `root\b|specs` in tail_rewrite.kai matches only the declarations at lines 35 and 37. The single caller is driver_mono.kai:385. The `compiler.spec_names` import at line 18 appears to exist only for this.
  - Defence: root and specs appear only in the signature. The only caller is driver_mono.kai, and compiler.spec_names is imported only for that type. The net is two parameter lines plus the import.
- **Claim** (P211-18, X1-duplicate, 91-315): The wrap and non-wrap branches repeat the same skip_set, base_mask, dm_table and TRMC-or-goto rewrite sequence on `body` versus `inner`. The wrap helper also takes 19 parameters destructured from `d`.
  - Evidence: Lines 92-176 and 242-312 match apart from the body expression and the final txd_plant_exit / tcrec_rebuild_pcs_ret_wrap step. One helper returning (skip_set, dm_table) or the new body would serve both.
  - Copy that stays: stage2/compiler/tail_rewrite.kai:91
  - Defence: The skip_set, base_mask, dm_table and rewrite sequences match apart from body/inner and the final exit-drop or rebuild step. No behavioural difference found. The helper needs many parameters, so the net is nearer 35 than 45.
- **Claim** (P211-14, C4-false-comment, 138-143): The comment says `allow_trmc` is false on the LLVM backend, which cannot lower the TRMC sentinel. No caller passes false.
  - Evidence: driver_mono.kai:363-376 says TRMC runs on both backends and passes `true` unconditionally. emit_llvm.kai no longer exists.
  - Defence: The only caller passes true, and driver_mono's own comment says both backends run TRMC. Lines 131-137 carry the real affine-row invariant and stay.
- **Claim** (P211-15, C4-false-comment, 231-233): The same false claim is repeated in the wrap branch (`allow_trmc` false on LLVM, falls back to recursion).
  - Evidence: driver_mono.kai:385 passes `true` for allow_trmc unconditionally.
  - Defence: Same false LLVM claim in the wrap branch. Lines 229-230 still describe eligibility and stay.
- **Claim** (P211-17, C4-false-comment, 334-348): Comments name functions and types that no longer exist: emit_trmc_step, tcrec_emit_goto, emit_expr, EmitCtx and cx.variants here, emit_call_expr at line 26, pcs_pass at lines 96 and 246. Line 322 says the lookup is keyed by (line, col) but it takes a site id.
  - Evidence: grep finds no `fn emit_trmc_step`, `tcrec_emit_goto`, `emit_expr`, `emit_call_expr` or `pcs_pass` in stage2/compiler; the lowering is now lower_trmc_step in kir_lower_calls.kai:651. tcrec_lookup_dm(table, site: Int) compares site ids.
  - Defence: emit_trmc_step, tcrec_emit_goto, emit_expr, emit_call_expr, pcs_pass and EmitCtx/cx.variants are not live definitions here; they survive only in comments. The lookup at 322 is by site id. The block also describes the TRMC step and apply shapes, so it needs rewriting rather than deletion.
- **Claim** (X-comments-history-12, C3-bloat, 350-356): Duplicated tcrec rewrite block
  - Evidence: identical to 357-362
  - Copy that stays: stage2/compiler/tail_rewrite.kai:357
  - Defence: Scripted comparison: identical to 357-362.
- **Claim** (P211-16, C3-bloat, 356-362): The `Tail-position rewrite. Mirrors the M1 walker...` comment block is pasted twice in a row. The surviving copy also carries the plan label `M1`.
  - Evidence: Lines 357-362 are identical to lines 350-355.
  - Copy that stays: stage2/compiler/tail_rewrite.kai:350
  - Defence: The block at 357-362 is a verbatim repeat of 350-355. The surviving copy's M1 label should also go, and its emit_expr mention is stale.
- **Claim** (X-dups-compiler-2-32, X1-duplicate, 374-971): Four field-by-field Expr rebuilds. Use the record spread.
  - Evidence: Sites 374-391, 417-439, 804-811, 964-971.
  - Copy that stays: stage2/compiler/anf_ops.kai:30
  - Defence: All four literals copy all five fields from body, leaf or f; record spread is equivalent. The two long kind calls save less. Tail-call codegen.
- **Claim** (P211-20, X1-duplicate, 706-733): `trmc_ctor_step` repeats the base_mask, site_mask and MkTrmcStep construction of `trmc_make_step_call`. The comment at lines 445-447 claims the user-ctor leaf shares that helper and keeps the discipline single-sourced, which is false.
  - Evidence: Lines 720-731 match lines 462-470. The only differences are spine TsCtor(csym) and the callee mark taking f.ty and f.mode instead of None and MBoxed.
  - Copy that stays: stage2/compiler/tail_rewrite.kai:448
  - Defence: Same mask and step construction as trmc_make_step_call. The shared helper must take the callee mark's ty and mode (f.ty/f.mode against None/MBoxed) to keep emitted KIR unchanged. The comment claiming the user-ctor leaf already shares it is false.
- **Claim** (P211-21, X1-duplicate, 797-801): `trmc_slot_none` re-implements `is_none`, and its only use negates it.
  - Evidence: Line 786 is `not trmc_slot_none(...)`, which is `is_some(...)` from stdlib/core/option.kai.
  - Copy that stays: stdlib/core/option.kai:18
  - Defence: The only use is the negation at line 785, which is is_some from stdlib core, already used in compiler modules.
- **Second judge** (remove, net 45, risk medium): The only caller (driver_mono.kai:385) passes true, true, so allow_trmc and cons_ok (including in emit_c_tcrec_scan) are dead, and root and specs are never read. Stale comments claim LLVM passes false. The estimate covers flags, parameters and comments only; merging the wrap and non-wrap branches is not counted and would need a wide helper.
- **Second judge** (remove, net 175, risk medium): The only caller, driver_mono, passes allow_trmc=true and cons_ok=true. root and specs are unread. Removing the options and dead parameters alone saves about 60 lines across tail_rewrite, emit_c_tcrec_scan and driver_mono. Merging the wrap and non-wrap paths into one helper (sharing one LocalNames value, with a single DFn rebuild) saves about 115 more. Formatted copies: tail_rewrite 1018 -> 861, emit_c_tcrec_scan 332 -> 320, driver_mono 440 -> 431. The false LLVM comments go with it, and the stale names still need a text fix. The perceus-read and symid-written-readers baselines must be updated. This is TRMC codegen and is not compiled, so it needs selfhost and the tco/trmc gates.
- **Second judge** (remove, net 65, risk medium): Accepted: allow_trmc and cons_ok are always true (sole caller is driver_mono.kai:385; no other stage2 caller of the two scan functions), so drop them from tail_rewrite, emit_c_tcrec_scan and driver_mono. root and specs are never read, which also frees the spec_names import; driver_mono still uses target_mod_name and specs elsewhere. Delete the false LLVM/native-backend comments. stage1 has its own separate functions. A future backend without TRMC would need a new switch. Rejected: merging the wrap and non-wrap branches, because their admission guards differ (has_direct alone vs has_direct or is_trmc) and so do their finalisers, and it was not prototyped. Stale names in comments are rewrites worth 0. Measured after fmt, not typechecked.

## `stage2/compiler/tailfuse.kai`

### 322-333  net 4, risk low, unused-option
- **Claim** (P214-3, A1-speculative, 322-333): tf_dispatch_arms takes `layout` and walks it in step with `members` without ever using its elements.
  - Evidence: The match arm is `[_, ...more]`, so the element is discarded. tfslots_layout yields one entry per DFn member (tf_slots_go), so the `[] -> []` layout arm never fires.
  - Defence: tf_slots_go yields one entry per DFn member and members are all DFn, so the lists are parallel. The element is discarded. tf_dispatch_body takes layout only to pass it here, so its signature changes too. layout itself remains in use at lines 373 and 508.
- **Second judge** (remove, net 5, risk low): tfslots_layout(aligned) yields one row per DFn member, so the lockstep walk never ends early and no element is read. Drop the parameter from tf_dispatch_arms, the nested match, and the now unused layout parameter and argument of tf_dispatch_body.

## `stage2/compiler/tailgraph.kai`

### 246-247  net 1, risk low, pointless-wrapper
- **Claim** (X-passthrough-51, W1-passthrough, 246-247): Private tg_text is a rename of written_text.
  - Evidence: Three uses (158, 252, 253). The over-approximation note is worth keeping.
  - Defence: Private rename of written_text. The over-approximation comment should stay, so only the fn line goes.
- **Second judge** (remove, net 2, risk low): Private pure rename of written_text with three uses in tailgraph.kai (158, 252, 253). Keep the comment above it, which describes the section; the function and a blank line go.

### 394-394  net 1, risk low, impossible-case
- **Claim** (P214-9, D1-impossible, 394-394): Unreachable `_ -> true` arm in tf_ty_all_known.
  - Evidence: The preceding arms `[]` and `[t, ...rest]` already cover every list.
  - Defence: The [] and [t, ...rest] arms are exhaustive. Sibling functions such as tf_labels_eq use exactly two list arms with no catch-all.
- **Second judge** (remove, net 1, risk low): The [] and [t, ...rest] arms already cover every list, so `_ -> true` in tf_ty_all_known cannot run.

## `stage2/compiler/unwind_clauses.kai`

### 703-703  net 1, risk low, pointless-wrapper
- **Claim** (X-passthrough-56, W1-passthrough, 703-703): unw_rc_binders only exports the private ub_ids under a second name.
  - Evidence: Both names are used in the file (733, 755 versus 831, 891) and unwind_pend.kai:1011 uses the pub one. Keep one function.
  - Defence: unw_rc_binders is exactly ub_ids. Keep one recursive function under the pub name with its doc and comment.
- **Second judge** (remove, net 2, risk low): unw_rc_binders only re-exports ub_ids. Rename ub_ids to unw_rc_binders as pub(pkg), move the doc and comment onto it, and update the recursive call and the callers at 831 and 891.

## `stage2/compiler/user_cache.kai`

### 42-57  net 5, risk low, unused-option
- **Claim** (P223-23, A1-speculative, 42-57): The composite (content, dep) key is threaded through uc_header_sha, uc_blob_name, uc_blob_path, UcMiss and uc_write, but dep is always the constant uc_no_dep().
  - Evidence: The only dep_hex producer is line 137 (`uc_no_dep()`); uc_blob_path has no caller outside this file; driver_front.kai:561-576 only passes the value back. Removing it changes cache filenames only.
  - Defence: dep_hex is only ever uc_no_dep() (driver_front passes it back). But examples/cache/userb_planted_kai_cache.sh:41 globs `*-0000000000000000.kab`, so changing the filename requires updating that test. The header text also describes the name.
- **Second judge** (remove, net 5, risk low): dep_hex is only ever uc_no_dep(), and driver_imports passes empty strings in the discarded miss. Keep the blob name and header bytes unchanged (test-kai-cli matches hex-hex.kab). driver_front and UcMiss must be edited too.

## `stage2/compiler/vec_surface.kai`

### 340-342  net 3, risk low, pointless-wrapper
- **Claim** (P226-2, W1-passthrough, 340-342): fvm_head_binds only forwards to fvm_head_binds_acc with an empty accumulator, and takes an arm_p parameter it never reads.
  - Evidence: The only caller is line 333 (grep over stage2/compiler); arm_p does not appear in the body.
  - Defence: grep over stage2 shows one caller (line 333). arm_p is not read. The function is private; line 333 can call fvm_head_binds_acc with [] directly.
- **Second judge** (remove, net 3, risk low): One caller at line 333. The wrapper only supplies [] and takes an arm_p it never reads. Call the accumulator function directly.
