# com: stage2-compiler

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/compiler/ast.kai`

### 8-8  net 1, risk low, history-comment
- **Claim** (P16-16, C2-history, 8-8): Leftover CI marker comment.
  - Evidence: '# temporary: CI qualifying run 7'.
  - Defence: git log shows it came from dd461e44b 'chore: temporary compiler touch for a CI qualifying run'. Nothing greps for it.
- **Second judge** (remove, net 1, risk low): Temporary CI marker that no tool or workflow reads.

### 9-16  net 1, risk low, false-comment
- **Claim** (P16-17, C4-false-comment, 9-16): The mode comment points to a design doc that does not exist, with a tier label.
  - Evidence: docs/unboxing-phase2-design.md is absent from the repo; 'Tier 2.5' is a plan label.
  - Defence: docs/unboxing-phase2-design.md is not in the tree and 'Tier 2.5' is a plan label. The rest of the comment about mode (who stamps it, who reads it) is useful and stays.
- **Second judge** (remove, net 1, risk low): docs/unboxing-phase2-design.md does not exist; drop the pointer and tier label, keep the mode description.

### 483-501  net 9, risk low, bloated-comment
- **Claim** (P16-22, C3-bloat, 483-501): TyHandle comment is an essay with a broken opening sentence and change-justification about selfhost staying byte-identical and arms being dead on the existing corpus. The plan label at line 471 ('Orongo 1.0, numeric lane A') is the same kind of residue.
  - Evidence: Durable facts: opaque raw LLVM handle, never reference-counted or int-tagged, unboxed, distinct from TyInt, appears only in compiler backend code.
  - Defence: The change-justification about selfhost and dead arms is narrative. Keep: opaque raw handle, never reference-counted or int-tagged, unboxed, distinct from TyInt, compiler backend only. The 'numeric lane A' label at 471 is the same residue.
- **Second judge** (remove, net 11, risk low): Keep: opaque LLVM handle, raw pointer-width, never RC'd or Int-tagged (tagging loses a pointer bit), unboxable, distinct from TyInt, compiler backend only.

## `stage2/compiler/ast_build.kai`

### 343-346  net 3, risk low, history-comment
- **Claim** (P19-3, C2-history, 343-346): with_ty comment narrates a plan ('emitter today ignores it; M3/M4 will consume').
  - Evidence: Plan labels and time-relative wording. The durable fact is that it returns e with its inferred type set.
  - Defence: Plan labels (M3/M4) and time-relative wording, which the repo CLAUDE.md bans. Keep one line saying it returns e with its type set.
- **Second judge** (remove, net 3, risk low): The M3/M4 plan is stale; one line saying it returns a copy of e with its inferred type is enough.

### 413-418  net 6, risk low, false-comment
- **Claim** (P19-4, C4-false-comment, 413-418): Orphaned banner about the record table at end of file, with nothing after it; it says ast.kai is its only home.
  - Evidence: RecInfo is declared at ast_decl.kai:330; ast_build.kai ends at line 418.
  - Defence: Banner sits after the last declaration of ast_build.kai and describes RecInfo, which is declared and documented in ast_decl.kai.
- **Second judge** (remove, net 6, risk low): Banner at end of ast_build.kai introduces no code, and RecInfo lives in ast_decl.kai.

## `stage2/compiler/ast_decl.kai`

### 9-13  net 3, risk low, history-comment
- **Claim** (P19-6, C2-history, 9-13): DefaultBlock comment narrates its introduction ('can later reuse', 'Stored as the new ... field').
  - Evidence: Keep only that it holds the default { } clauses of an effect, in the HClause/HReturn shapes EHandle uses.
  - Defence: 'can later reuse' and 'Stored as the new field' are introduction narrative. Keep the HClause/HReturn shape note.
- **Second judge** (remove, net 3, risk low): Keep the first two lines on what DefaultBlock holds; the reuse plan and 'new field' narration go.

### 52-53  net 2, risk low, false-comment
- **Claim** (P19-7, C4-false-comment, 52-53): Says SymId is last on these forms; it is second. The same false placement is repeated at 74-76 ('as on DEffect') and 94-96 ('after the module tag').
  - Evidence: DType(Bool, SymId, ...) at line 77 and DEffect(Bool, SymId, ...) at 97-99; the last slot of DEffect is Option[String]. 94-96 keeps a valid fact (a module tag cannot identify a root declaration) and needs rewording only.
  - Defence: DType and DEffect carry SymId second, not last, and DFn has FnId there. The same wording at 74-76 and 94-96 needs rewording; the 'module tag cannot identify a root declaration' fact should stay.
- **Second judge** (remove, net 2, risk low): SymId is second on DFn's sibling forms (DType, DEffect, DProtocol), not last. The reason for the id is restated at DEffect and DType. Also fix the 'as on' wording there.

### 57-66  net 6, risk low, history-comment
- **Claim** (P19-8, C2-history, 57-66): Lane and ticket tags ('Hanga Roa', 'kinds-1455') plus a second copy of the module-origin explanation already given at 40-51.
  - Evidence: Lines 40-51 state that every form ending in Option[String] carries the module-origin slot. Keep from 57-65 only the per-module type-name disambiguation, and drop the tag on line 66.
  - Defence: Lane and ticket tags, and the module-origin explanation repeats lines 40-51. Keep the per-module type-name disambiguation fact. Line 66 stays without its tag, since it opens the habitant-slot comment.
- **Second judge** (remove, net 8, risk low): Lines 57-65 repeat the module-origin slot explained above, with a lane tag. Keep at most one line on per-module type-name disambiguation, and keep the habitant-slot text from 66 without the ticket tag.

### 456-463  net 8, risk low, false-comment
- **Claim** (P19-10, C4-false-comment, 456-463): Orphaned comment about the SumInfo sum-type registry sits above collect_records_loop.
  - Evidence: SumInfo and collect_sums are in infer_state.kai:459-491; the function below collects records.
  - Defence: Describes SumInfo, which lives in infer_state.kai with its own short field comment; the function below collects records. The region-brand rationale could be moved there instead of dropped, which would lower the net saving.
- **Second judge** (remove, net 8, risk low): SumInfo registry comment is stranded above collect_records_loop, which builds RecInfo.

### 480-486  net 7, risk low, history-comment
- **Claim** (P19-11, C2-history, 480-486): Extraction-lane narrative about sinking types out of main.kai into ast.kai, claiming fns that populate them 'stay in main.kai for now'.
  - Evidence: stage2/main.kai is 15 lines and builds no registry, and this file is ast_decl.kai, not ast.kai.
  - Defence: Extraction narrative. stage2/main.kai is a 15-line stub, so 'stay in main.kai' is false. No invariant.
- **Claim** (X-comments-history-14, C4-false-comment, 480-486): Says protocol ops/impls are populated by fns that stay in main.kai 'for now'; plus extraction-lane history
  - Evidence: stage2/main.kai is 15 lines; ProtocolReg is built in compiler/protos*.kai
  - Defence: Extraction-lane narrative naming main.kai as the producer, which is stale; only a one-line 'protocol registry types' header is worth keeping.
- **Second judge** (remove, net 7, risk low): Extraction-lane narrative about main.kai. Only a short 'Protocol registry types' label is worth keeping.

### 491-493  net 2, risk low, restating-comment
- **Claim** (P19-12, C1-restates, 491-493): Column-header comment under ProtoOpReg repeats the field list of the #[doc] above.
  - Evidence: The #[doc] at line 488 lists the same fields in order.
  - Defence: The column header repeats the #[doc] field list in order. One blank line must remain, so net is 2.
- **Second judge** (remove, net 2, risk low): Column header repeats the #[doc] field list.

## `stage2/compiler/ast_ids.kai`

### 605-607  net 2, risk low, history-comment
- **Claim** (P19-17, C2-history, 605-607): Comment about keeping 'pre-existing unit code byte-identical' is migration narration and repeats the #[doc] below.
  - Evidence: Line 608 already says Measure is the kind `unit` introduces habitants into.
  - Defence: Migration wording. The default-kind elision it mentions is documented where it is implemented (kinds.kai:307 and 353).
- **Second judge** (remove, net 2, risk low): Drop the byte-identical migration narration and the doc repeat. Keep one line saying Measure output is elided.

### 629-631  net 1, risk low, false-comment
- **Claim** (P19-13, C4-false-comment, 629-631): Comment about the body of DExternType sits above the ExternAbi type.
  - Evidence: ETStruct and ETOpaque belong to ExternTypeBody in ast_decl.kai:260-263; what follows here is ExternAbi.
  - Defence: Misplaced above ExternAbi. ExternTypeBody (ast_decl.kai:259-263) has no comment of its own, so move a short note there (ETStruct fields use fixed-width boundary types, ETOpaque is generic over phantom parameters) rather than only deleting.
- **Second judge** (remove, net 1, risk low): The comment describes ExternTypeBody (ast_decl.kai:260) but sits above ExternAbi. Move a shortened form there, keeping the fixed-width field and phantom-parameter facts.

### 751-754  net 4, risk low, false-comment
- **Claim** (P19-14, C4-false-comment, 751-754): Orphaned note about the four record-literal field forms, followed by unrelated protocol registry types.
  - Evidence: No field declaration follows; the FieldInit helpers are in ast_build.kai:356-412. Line 747's 'maps a surface name (e)' is also stale: RVB(TLocalId, Int) holds no name.
  - Defence: No declaration follows it. The encoding is already documented by the #[doc] on mk_field_pos, mk_field_spread and mk_field_pun in ast_build.kai.
- **Second judge** (remove, net 5, risk low): Orphaned above unrelated protocol registry types. The docs on mk_field_pos, mk_field_spread and the punned-field constructor in ast_build.kai already state it.

### 773-795  net 5, risk medium, false-comment
- **Claim** (P19-15, C4-false-comment, 773-795): ProtoImplReg doc and comment describe fields PIR does not have (nine listed, seven exist). The PrOR (800) and PKey (808) docs also list a fourth 'protocol identity' field that does not exist.
  - Evidence: PIR(SymId, DeclRef, Written, SymId, [DeclRef], DeclRef, Option[String]) has 7 slots; PrOR and PKey have 3. Lines 777-786 explain `protocol` and `target` identity fields separate from `proto`, which are gone. Rewrite, keeping the ret_head promotion note (787-792).
  - Defence: PIR has 7 slots while the doc lists 9; PrOR and PKey have 3 while docs list 4. The 'protocol' paragraph is stale. Rewrite rather than delete: target (sym_none for builtins and until stamped), impl_home and ret_head promotion are real invariants.
- **Second judge** (remove, net 7, risk medium): The docs list fields that do not exist. Delete the stale 'protocol' paragraph and fix the field lists in the PIR, PrOR and PKey docs. Keep the facts on impl_home None, ret_head correction and empty proto_arg_names.

## `stage2/compiler/ast_map.kai`

### 9-10  net 2, risk low, false-comment
- **Claim** (P19-18, C4-false-comment, 9-10): Header says f is pure, but every function takes an effect-polymorphic f.
  - Evidence: Lines 16-119 all declare f: (Expr) -> Expr / e.
  - Defence: Every mapper takes f: (Expr) -> Expr / e, so 'f is pure' contradicts the signatures.
- **Second judge** (remove, net 3, risk low): f is effect-polymorphic in every signature, so the purity paragraph is false.

## `stage2/compiler/borrow_infer.kai`

### 44-45  net 2, risk low, false-comment
- **Claim** (P19-24, C4-false-comment, 44-45): Documents an `explicit` parameter that borrow_infer_params does not have.
  - Evidence: The signature (46-51) is tab, self_name, pnames, body; the union with explicit positions happens at the caller, perceus_arm.kai:1240.
  - Defence: There is no 'explicit' parameter; the union with explicit borrows happens in perceus_arm.kai.
- **Second judge** (remove, net 2, risk low): borrow_infer_params has no 'explicit' parameter.

### 174-181  net 8, risk low, false-comment
- **Claim** (P19-25, C4-false-comment, 174-181): Escape-analysis comment stranded above binf_call_ok, which it does not describe.
  - Evidence: Lines 182-186 describe binf_call_ok; the escape rules are restated where the code is (344-355 and 383-392).
  - Defence: Stranded above binf_call_ok, whose own comment starts at 182. The escape rules are stated at 344-355 and 383-392.
- **Second judge** (remove, net 8, risk low): Stranded escape definition above binf_call_ok. The full version is at the 'Escape analysis' block around line 340.

### 357-360  net 4, risk low, false-comment
- **Claim** (P19-26, C4-false-comment, 357-360): Claims the escape walk lives in its own lower module to avoid an import cycle; it is all one file.
  - Evidence: binf_match_ok (139) and binf_escapes (393) are both in borrow_infer.kai.
  - Defence: The walk and binf_absent are both in borrow_infer.kai, so the separate-module and cycle claim is false.
- **Second judge** (remove, net 5, risk low): There is no separate lower module; it is all in borrow_infer.kai.

### 583-584  net 1, risk low, false-comment
- **Claim** (P19-27, C4-false-comment, 583-584): Same stale 'lower module / import cycle' claim on binf_absent.
  - Evidence: Both readers are in this file. Line 582's description stays.
  - Defence: Stale 'lower module' claim. The description sentence starts on 582 and ends on 583 with `ELocal(nm)`, so reword and keep that part.
- **Second judge** (remove, net 1, risk low): Keep the description of binf_absent and drop the import-cycle and lower-module claim.

## `stage2/compiler/cache_delta_test.kai`

### 185-189  net 3, risk low, false-comment
- **Claim** (P23-4, L1-legacy, 185-189): Comment prescribes value-by-value testing because of a stage1 compiler corruption that no longer applies (stage1 does not compile this file)
  - Evidence: docs/build-system.md:154. The same file builds variants into lists freely (lines 133, 324-328).
  - Defence: The stage1 corruption rationale no longer applies because stage1 does not compile this file. The first sentence describing the fixture can stay.
- **Second judge** (remove, net 4, risk low): The comment prescribes value-by-value testing because of stage1 corruption, but stage1 does not compile this test. Shorten it to one line and leave the test body as it is.

### 253-258  net 1, risk low, history-comment
- **Claim** (P23-6, C2-history, 253-258): Comment narrates the past breakage ("the shape that broke the per-module cut")
  - Evidence: Lines 257-258 are history; the description of the scheme and the codec hazard in 253-257 can stay.
  - Defence: The closing clause about breaking the per-module cut is history, which repo CLAUDE.md bans. The codec hazard description is an invariant and stays.
- **Second judge** (remove, net 1, risk low): Keep the codec and hash-divergence trap; drop 'the shape that broke the per-module cut'.

## `stage2/compiler/cache_key.kai`

### 5-7  net 1, risk low, false-comment
- **Claim** (P23-9, C4-false-comment, 5-7): Comment says the compiler building this module has no bit operators
  - Evidence: The default boot is the previous release (stage2/Makefile: KAIC_BOOT ?= release) and stage1 does not compile stage2 (docs/build-system.md:154); builtins.kai:79-90 registers bit_and/bit_shr etc. The note on signed h is still valid.
  - Defence: bit_and, bit_shr and the rest are registered builtins, and the boot is the previous release, not stage1. The first sentence is stale; the note on signed h stays.
- **Second judge** (remove, net 2, risk low): The compiler now uses bit_and and bit_ushr (real_lit.kai). Keep one line saying h is signed, so the nibble is folded into [0,15].

## `stage2/compiler/call_site_check.kai`

### 40-42  net 3, risk low, false-comment
- **Claim** (P23-12, C4-false-comment, 40-42): Comment says tparam-rewritten fns (with_protocol_tparams) are skipped; no such symbol or skip exists
  - Evidence: grep -rn with_protocol_tparams finds only this comment. The only skip is list_is_empty(reqs) or sym_raw(fnid_sym(fid)) < 0 (line 53).
  - Defence: with_protocol_tparams exists only in this comment across the tree; the comment has been carried through refactors since 823e3f496. Protocol impls are not DFn, so they already fall to the _ arm. Keep line 39.
- **Second judge** (remove, net 3, risk low): with_protocol_tparams exists nowhere else in the repo. Keep the first sentence about non-empty contracts.

### 339-342  net 4, risk low, restating-comment
- **Claim** (P23-13, C1-restates, 339-342): Private comment repeats the doc of call_site_diags, with a paraphrased message that does not match the real one
  - Evidence: The doc at line 343 states the same rule; the actual text in refinements.kai is 'does not entail callee precondition', not "doesn't entail".
  - Defence: The #[doc] directly below states the same rule, and the quoted wording does not match the real diagnostic in refinements.kai.
- **Second judge** (remove, net 4, risk low): Repeats the #[doc] of call_site_diags.

## `stage2/compiler/cell_scan.kai`

### 19-21  net 1, risk low, history-comment
- **Claim** (P24-4, C2-history, 19-21): Parenthetical narrates a past bug in other scanners
  - Evidence: '(the trap the loop-lowering scanners hit)'; the reason for the exhaustive match stands without it.
  - Defence: Only the parenthetical is history; the reason for the exhaustive match stays.
- **Second judge** (remove, net 1, risk low): Keep the trap about an exhaustive match; drop the parenthetical about past scanners.

## `stage2/compiler/chars.kai`

### 16-21  net 4, risk low, history-comment
- **Claim** (P24-6, C2-history, 16-21): Header narrates compiler history with a milestone label (M6.1, stage 1 inheritance)
  - Evidence: 'Stage 1 predates kaikai's module resolver (M6.1); stage 2 inherited stage 1's source verbatim...' describes how the code came to be; stage1 no longer compiles stage2.
  - Defence: Narrative about stage1 inheritance with a milestone label. The claimed bootstrap dependency is moot: the compiler already uses core list functions and stage1 does not compile stage2. Renumber 'three reasons'.
- **Claim** (X-comments-history-20, C2-history, 16-21): M6.1 / 'first milestone' narrative
  - Evidence: keep only the no-bootstrap-dependency-on-stdlib reason
  - Defence: Milestone story; keep only the bootstrap-dependency reason.
- **Second judge** (remove, net 4, risk low): Reason 3 is stage and milestone history. Shrink it to a line or two on avoiding a stdlib bootstrap dependency.

### 23-28  net 5, risk low, false-comment
- **Claim** (P24-7, C4-false-comment, 23-28): Header claims all seven predicates are called by compiler/lex.kai
  - Evidence: stage2/compiler/lex.kai has zero ch_is* references, and ch_is_hex_digit has no caller in the compiler at all (lines 14-15 also claim the lexer's hex-escape path calls it).
  - Defence: lex.kai does import compiler.chars nowhere and uses its own b_* byte predicates, so the claim that it calls all seven is false. Line 15 is false for the same reason.
- **Second judge** (remove, net 6, risk low): lex.kai contains no ch_is_ call. The surface inventory is wrong and restates the pub keywords.

## `stage2/compiler/closure_spec.kai`

### 481-491  net 6, risk low, false-comment
- **Claim** (P25-4, C4-false-comment, 481-491): Says a callee with a type variable only in its result (including a collect's or flat_map's element type) is declined. The code declines only when the body also applies an arity-0 protocol op; the inner comment says collects specialise.
  - Evidence: Lines 502-505: `any_return_only(...) and body_has_arity0_proto_op(ids, body)`; lines 495-501 say 'A return-only tparam alone is fine' and 'A collect ... specialises'.
  - Defence: The header says a return-only type variable is declined, but the code declines only when the body also applies an arity-0 protocol op, and the inner comment says collects specialise. Keep the notes on lowercase type variables and the exempt effect row, so the rewrite saves less than claimed.
- **Second judge** (remove, net 8, risk low): The code declines only when a return-only tparam meets an arity-0 protocol op, and the inner comment explains that correctly. Shrink the header to a line or two.

## `stage2/compiler/closure_spec_emit.kai`

### 59-64  net 6, risk low, history-comment
- **Claim** (P25-11, C2-history, 59-64): Leftover header for a file closure_spec_ast.kai that does not exist, narrating why it was split.
  - Evidence: ls stage2/compiler/closure_spec_ast.kai: No such file or directory.
  - Defence: Header for closure_spec_ast.kai, which does not exist (git log shows the modules were merged by cohesion). It narrates the split and carries no invariant. The types and functions below have their own comments.
- **Second judge** (remove, net 6, risk low): Header for a nonexistent closure_spec_ast.kai; ClosureArg has its own comment.

### 319-323  net 5, risk low, false-comment
- **Claim** (P25-13, C4-false-comment, 319-323): Second orphaned file header, referring to shared helpers in the nonexistent closure_spec_ast. Keep the substitution note that follows.
  - Evidence: The helpers are in this same file (lines 65-315); no closure_spec_ast.kai exists.
  - Defence: The filename in the header is right, but the closure_spec_ast sentence is false and the rest repeats the comment on emit_cspec. Keep the substitution-by-binder-identity paragraph at 324-327.
- **Second judge** (remove, net 5, risk low): Orphaned file header referring to closure_spec_ast. The substitution-by-identity note below stays.

## `stage2/compiler/const_pattern.kai`

### 28-30  net 1, risk low, bloated-comment
- **Claim** (P25-18, C3-bloat, 28-30): Private comment repeats the #[doc] on the next line; only the 'read before name resolution' sentence adds a fact.
  - Evidence: Line 31 carries the first sentence verbatim.
  - Defence: The first sentence repeats the #[doc] verbatim. 'A pattern is read before name resolution, so the spelling is all it has to match' is not in the doc and must stay.
- **Second judge** (remove, net 1, risk low): Drop the sentence duplicated by the #[doc]; keep that patterns are read before name resolution.

### 471-473  net 3, risk low, bloated-comment
- **Claim** (P25-20, C3-bloat, 471-473): Section comment for range patterns written twice in a row, then restated again by the #[doc].
  - Evidence: Lines 471-472 say the same as lines 474-478.
  - Defence: The two-line banner is fully restated by the paragraph directly below and by the #[doc].
- **Second judge** (remove, net 3, risk low): The first section comment is repeated by the fuller block right below, which keeps the invariants.

## `stage2/compiler/desugar_alias.kai`

### 23-29  net 7, risk low, bloated-comment
- **Claim** (P34-12, C3-bloat, 23-29): The 'Alias expansion' comment is duplicated.
  - Evidence: Lines 23-28 and 30-35 are identical.
  - Defence: Lines 23-28 are repeated at 30-35. One copy stays.
- **Claim** (X-comments-history-2, C3-bloat, 23-29): Duplicated 'Alias expansion' block
  - Evidence: identical to lines 30-35
  - Copy that stays: stage2/compiler/desugar_alias.kai:30
  - Defence: Scripted comparison: identical to the copy at 30-35.
- **Second judge** (remove, net 7, risk low): Exact duplicate block; the second copy stays.

### 122-150  net 10, risk low, bloated-comment
- **Claim** (P34-13, C3-bloat, 122-150): Long essay on transparent aliases that opens with regression history ('The regression from sum/union unification...') and repeats the refinement-alias note found again at 207-210.
  - Evidence: Lines 123-129 are history. The durable facts are the single-component rule, the effect-alias exclusion, the refinement expansion and the fuel cap.
  - Defence: Lines 125-128 are regression history, and the 'iterative passes until fixpoint' paragraph does not match the code, which recurses with fuel in expand_ta_te. Keep the single-component rule, the effect-alias exclusion, the refinement expansion, the fuel cap and the pointer to docs/kaikai-minimal.md.
- **Second judge** (remove, net 12, risk low): Drop the regression history and the refinement detail repeated inside transparent_alias_of_decl. Keep the expansion rule, effect-alias exclusion and fuel cap.

### 269-272  net 4, risk low, bloated-comment
- **Claim** (P34-14, C3-bloat, 269-272): The build_tp_subst comment is duplicated.
  - Evidence: Lines 269-271 and 273-275 are identical.
  - Defence: Lines 269-271 are repeated at 273-275.
- **Claim** (X-comments-history-3, C3-bloat, 269-272): Duplicated 'Substitute tparams' block
  - Evidence: identical to 273-275
  - Copy that stays: stage2/compiler/desugar_alias.kai:273
  - Defence: Scripted comparison: identical to 273-275.
- **Second judge** (remove, net 4, risk low): Exact duplicate block; one copy stays.

### 424-452  net 21, risk low, bloated-comment
- **Claim** (P34-15, C3-bloat, 424-452): The apply_tp_subst_row essay appears twice, and each copy ends with bug history ('where before the substitution skipped the row... paniced').
  - Evidence: Lines 424-437 and 439-452 are identical. Only the first paragraph describes current behaviour.
  - Defence: The block is written twice, and the second paragraph of each copy is bug history. Keeping one 8-line paragraph removes 21 of the 29 lines.
- **Claim** (X-comments-history-4, C3-bloat, 424-438): Duplicated apply_tp_subst_row block
  - Evidence: identical to 439-452
  - Copy that stays: stage2/compiler/desugar_alias.kai:439
  - Defence: Scripted comparison: identical to 439-452.
- **Claim** (X-comments-history-5, C2-history, 448-452): Narrates the earlier behaviour ('where before the substitution skipped the row... paniced')
  - Evidence: past bug story on the surviving copy
  - Defence: Only the 'where before... paniced' story is history; the Foo[Int, Console] example still explains the rewrite and can stay in a shorter form.
- **Second judge** (remove, net 21, risk low): Keep one copy of the substitution rules (439-446); drop the duplicate and both bug-history paragraphs.

### 513-515  net 3, risk low, bloated-comment
- **Claim** (P34-16, C3-bloat, 513-515): The expand_ta_te comment is duplicated.
  - Evidence: Lines 513-514 and 516-517 are identical.
  - Defence: Lines 513-514 are repeated at 516-517.
- **Second judge** (remove, net 3, risk low): Exact duplicate; the second copy keeps the fuel bound.

### 625-629  net 5, risk low, bloated-comment
- **Claim** (P34-17, C3-bloat, 625-629): The expand_ta_row comment is duplicated.
  - Evidence: Lines 625-628 and 630-633 are identical.
  - Defence: Lines 625-628 are repeated at 630-633.
- **Claim** (X-comments-history-6, C3-bloat, 625-629): Duplicated expand_ta_row block
  - Evidence: identical to 630-633
  - Copy that stays: stage2/compiler/desugar_alias.kai:630
  - Defence: Scripted comparison: identical to 630-633.
- **Second judge** (remove, net 5, risk low): Exact duplicate block.

### 654-660  net 7, risk low, bloated-comment
- **Claim** (P34-18, C3-bloat, 654-660): The expand_ta_decls comment is written twice and then repeated a third time, truncated, in the #[doc] that follows.
  - Evidence: Lines 654-656 and 658-660 are identical, and the #[doc] on line 661 carries the same text.
  - Defence: The two comment copies duplicate the #[doc] on line 661, which must stay (pub symbol). That #[doc] is truncated ('deferred to...'), so complete its sentence when removing the comments.
- **Claim** (X-comments-history-7, C3-bloat, 654-657): Duplicated 'Walk every Decl' block
  - Evidence: identical to 658-660
  - Copy that stays: stage2/compiler/desugar_alias.kai:658
  - Defence: Scripted comparison: identical to 658-660; the #[doc] carries its own text.
- **Second judge** (remove, net 7, risk low): Both private copies are repeated by the #[doc] that follows.

## `stage2/compiler/desugar_mangle.kai`

### 22-22  net 1, risk low, restating-comment
- **Claim** (P34-9, C1-restates, 22-22): The comment repeats the #[doc] string on the next line word for word.
  - Evidence: Lines 22 and 23 carry the same sentence.
  - Defence: Same sentence as the #[doc] on line 23, which stays.
- **Second judge** (remove, net 1, risk low): Word-for-word copy of the #[doc].

### 681-694  net 14, risk low, false-comment
- **Claim** (P34-3, C4-false-comment, 681-694): Orphaned comment describing a display-time effect-alias picker that is not there; the next declaration is sig_of_decl.
  - Evidence: The comment promises 'Return the alias whose label set is a subset of labels' and 'this helper is the building block'. No such helper follows, and no function of that kind turned up in a grep of compiler/.
  - Defence: No display-time alias picker follows; the next declaration is sig_of_decl. It is a leftover section comment describing a helper that is not there.
- **Second judge** (remove, net 14, risk low): Describes an alias picker that is not there; sig_of_decl follows.

### 792-863  net 13, risk medium, bloated-comment
- **Claim** (P157-22, X1-duplicate, 792-863): mangle_name, mangle_unit and mangle_unit_ident(_loop) are a second copy of monomorph_mangle's mono_mangle_name family (with doubled comment blocks). The copies have diverged on units in types, refinement aliases and '_' escaping.
  - Evidence: grep shows mangle_name's only caller is dump_decls.kai:205. monomorph_mangle.kai:33-158 is what names real specs. mangle_ty stays because monomorph_subst uses it. See P157-B4.
  - Copy that stays: stage2/compiler/monomorph_mangle.kai:33
  - Defence: The only caller of mangle_name is dump_decls.kai:205, and mangle_unit/mangle_unit_ident serve only it. Only driver_dump imports dump_decls, so switching to mono_mangle_name makes no cycle. It changes --dump-mono-out text (which fixes P157-B4); I found no golden or Make target for that flag. mangle_ty stays.
- **Claim** (P34-10, C3-bloat, 815-821): The mangle_unit comment block is written twice in a row.
  - Evidence: Lines 815-820 and 822-827 are identical.
  - Defence: Lines 815-820 are repeated verbatim at 822-827. One copy stays.
- **Claim** (X-comments-history-8, C3-bloat, 815-821): Duplicated mangle_unit block
  - Evidence: identical to 822-827
  - Copy that stays: stage2/compiler/desugar_mangle.kai:822
  - Defence: Scripted comparison: identical to 822-827.
- **Claim** (P34-11, C3-bloat, 837-840): The mangle_unit_ident comment block is written twice.
  - Evidence: Lines 837-839 and 841-843 are identical.
  - Defence: Lines 837-839 are repeated at 841-843. One copy stays.
- **Claim** (X-comments-history-9, C3-bloat, 837-840): Duplicated mangle_unit_ident block
  - Evidence: identical to 841-843
  - Copy that stays: stage2/compiler/desugar_mangle.kai:841
  - Defence: Scripted comparison: identical to 841-843.
- **Second judge** (remove, net 13, risk low): Remove only the doubled comment blocks (815-821, 837-840 region). Do NOT merge with mono_mangle_name: the copies differ (units in TyDimT, refinement alias suffix, '_' escaped to $u), so --dump-mono-out output would change. That divergence may be a bug, to be treated separately.
- **Second judge** (remove, net 71, risk medium): The copies differ: mono_mangle_name adds _U_ and _A_ suffixes and escapes '_' as $u. mangle_name only feeds --dump-mono-out, documented as showing the planned mangled names, while monomorph_pass mints with mono_mangle_name. So the flag's output changes, to the correct names, and no test pins the old output. Call mono_mangle_name from dump_decls (no cycle); mangle_ty and mangle_ty_in must stay. Update the comments that name mangle_name. If byte-identical dump output is required, remove only the doubled comment blocks (about 11 lines).
- **Second judge** (remove, net 11, risk low): Remove only the two doubled comment blocks (mangle_unit and mangle_unit_ident). The code is not a behaviour-preserving duplicate: mono_mangle_name adds `_U_` units on dimensioned types, an `_A_` alias suffix, sym_tok on constructor names and `$u` escaping of '_'. mangle_name's only caller is --dump-mono-out, so redirecting it would change that flag's output. That is probably a worthwhile fix (about 60 more lines), but it should be decided as a behaviour change, not merged as a dedupe.

### 924-957  net 34, risk low, false-comment
- **Claim** (P34-2, C4-false-comment, 924-957): 34-line comment about per-module .h/.c emission and emit_program_modular at end of file, followed by no code.
  - Evidence: No emit_program or emit_program_modular definition exists in this file, and grep finds the name only in comments. The KAIDELIM stream is produced by compiler/kir_c_modular.kai.
  - Defence: The comment sits at end of file with no code after it and describes emit_program and emit_program_modular, neither of which exists. The live stream protocol is documented in kir_c_modular.kai (kc_modular_stream).
- **Second judge** (remove, net 34, risk low): Trailing essay with no code after it; no definition of emit_program_modular was found.

## `stage2/compiler/desugar_nursery.kai`

### 18-19  net 2, risk low, false-comment
- **Claim** (P37-6, C4-false-comment, 18-19): 'Top-level entry. Walks every Decl body...' sits on a type declaration, not on the entry function, which carries its own doc at line 22.
  - Evidence: Line 20 is pub(pkg) type NurseryRwProgram; rewrite_nursery_caps_decls starts at line 23.
  - Defence: The comment sits on a pub(pkg) record whose fields (decls, brands, calls) say the same. The function below has its own doc. No invariant.
- **Second judge** (remove, net 2, risk low): Entry-point comment sits on a type; the entry function has its own #[doc].

### 567-571  net 4, risk low, bloated-comment
- **Claim** (P37-5, C3-bloat, 567-571): Five lines of reasoning aloud about emulating dsg_map_expr_kind. One line saying the walk is explicit to thread the brand counter is enough.
  - Evidence: 'The simplest path is to emulate dsg_map_expr_kind here ... We handle them explicitly to keep the brand counter threaded.'
  - Defence: The only fact is that the walk is explicit so bw can be threaded, which fits in one line. It also names dsg_map_expr_kind, which would be stale after P37-1.
- **Second judge** (remove, net 4, risk low): One line saying composites are walked explicitly to thread the brand counter is enough.

### 863-869  net 3, risk low, false-comment
- **Claim** (P37-3, C4-false-comment, 863-869): The comment says 'we still loop over args so a future multi-arg form would not silently misbehave'. There is no loop: the code splits off the last argument with split_last_arg. The rest is speculation about a future form.
  - Evidence: Line 879 is let lr = split_last_arg(args_), followed by a match on NoLast and HasLast.
  - Defence: Only the speculative tail goes. Extra args are walked (prefix goes through rewrite_nursery_caps_exprs, which is recursive), but the text about looping over args for a future form is misleading. Keep the mint/push/strip description and the fact that the lambda is the last argument.
- **Second judge** (remove, net 4, risk low): There is no loop over args. Keep the mint, walk and strip summary and that the trailing lambda is the last argument.

## `stage2/compiler/desugar_record_lit.kai`

### 390-391  net 2, risk low, restating-comment
- **Claim** (P37-12, C4-false-comment, 390-391): Orphaned comment 'a named record literal lists each declared field exactly once', followed by a blank line and then a documented function that says the same.
  - Evidence: Line 392 #[doc] on record_lit_field_errors covers it.
  - Defence: Orphaned lowercase fragment. The #[doc] on the next declaration states the same rule.
- **Second judge** (remove, net 2, risk low): Orphaned line that the following #[doc] already states.

## `stage2/compiler/desugar_refine_pred.kai`

### 21-26  net 6, risk low, false-comment
- **Claim** (P37-15, C3-bloat, 21-26): The comment above lower_axioms repeats its doc and lower_axiom_one, and is out of date: it says every axiom gets a todo! body, but extern axioms get EExternBody.
  - Evidence: Lines 89-95 handle both cases and carry their own comment. The #[doc] at line 27 states the lowering.
  - Defence: The #[doc] states the lowering, and the comment inside lower_axiom_one covers the extern case and the unbound panic. The block is out of date because it omits EExternBody.
- **Second judge** (remove, net 6, risk low): Repeats the #[doc] and wrongly says every axiom gets a todo! body; extern ones get EExternBody, documented where it is built.

## `stage2/compiler/diag.kai`

### 4-22  net 19, risk low, false-comment
- **Claim** (P37-18, C4-false-comment, 4-22): The header inventory is wrong and repeats what the pub keywords state: it claims 19 pub items and omits diag_warning, render_diag, diag_is_error, mk_diag_rule and diag_error_from_src. It also narrates an audit rule.
  - Evidence: The file has 23 pub fn and type declarations. 'called only by the two caret-emitting fns' is also wrong: emit_src_snippet has one caller, emit_source_caret_from_src.
  - Defence: Hand-kept inventory that is wrong (23 pub lines, not 19, with several omitted). The pub keywords carry the same information, and I found nothing that reads this header.
- **Second judge** (remove, net 19, risk low): Stale public-surface inventory and audit narration; lines 1-3 keep the module purpose.

### 166-168  net 3, risk low, history-comment
- **Claim** (P37-20, C2-history, 166-168): 'Only the T1-T5 templates are wired into the collection path; the remaining legacy diag_* call-sites keep stderr-only behavior' is plan narration and no longer describes the code.
  - Evidence: T1-T5 are labels from an earlier lane (docs/lane-experience-issue-487). finalize_diags is now used by more than a dozen modules.
  - Defence: 'T1-T5 templates' is lane narration. Only that sentence and its separator go; the Severity and LSP notes stay.
- **Second judge** (remove, net 3, risk low): T1-T5 rollout narration. The LSP collection context around it stays.

### 189-194  net 5, risk low, false-comment
- **Claim** (P37-21, C4-false-comment, 189-194): Orphaned note on the DR tag that quotes a RecInfo shape that no longer exists and 'line 26701'.
  - Evidence: ast_decl.kai:330 is type RecInfo = RI(SymId, [TBinder], [FieldDecl], Option[String]). No file is 26701 lines long in this layout.
  - Defence: Explains a past tag-name choice and quotes an obsolete RecInfo shape and line number. The field order is already in the #[doc] of RelatedInfo. If tags still collide, a rename would fail at compile time, not silently.
- **Second judge** (remove, net 5, risk low): Quotes a stale RecInfo shape and a line number. Keep one line giving the positional fields (file, line, col, message).

## `stage2/compiler/diag_type_text.kai`

### 673-678  net 3, risk low, history-comment
- **Claim** (P40-17, C2-history, 673-678): ModuleEnvDelta comment carries lane and plan narration ('Scope A (this lane)', 'scope B/C can add fields').
  - Evidence: Lines 773-778. The durable fact is that the type is a per-module diff serialised for the core cache, with built-ins excluded.
  - Defence: The claimed range was wrong (the comment is 661-678). Lines 673-678 carry lane and scope narration, and the field list is stale (no constructors or must_use). Keep one sentence saying effect aliases, transparent aliases and protocol impls are threaded separately.
- **Claim** (X-comments-history-16, C4-false-comment, 673-678): 'Scope A (this lane)' field list and scope B/C plan
  - Evidence: ModuleEnvDelta at 680-691 also has constructors and must_use
  - Defence: Field list and scope B/C plan are stale (record has constructors and must_use); keep the sentence that aliases and protocol impls are threaded around the fold separately.
- **Second judge** (remove, net 4, risk low): Drop the scope and lane narration. Keep that effect aliases, transparent aliases and protocol impls come from the pre-typer cascade and are threaded separately.

### 707-711  net 2, risk low, history-comment
- **Claim** (X-comments-history-17, C2-history, 707-711): 'same precedence as the pre-refactor merged stream'
  - Evidence: refers to removed code
  - Defence: 'pre-refactor merged stream' points at removed code; the shadowing rule stays.
- **Claim** (P40-19, C2-history, 709-711): merge_env_deltas comment justifies ordering by reference to the 'pre-refactor merged stream'.
  - Evidence: Lines 808-809. The shadowing rule at 804-805 is the durable part.
  - Defence: The claimed range was wrong. The reference to the pre-refactor stream is history; the shadowing rule at 707-708 stays.
- **Second judge** (remove, net 3, risk low): The #[doc] already states shadowing. Keep only that child entries are prepended to set lookup precedence.

### 729-731  net 1, risk low, false-comment
- **Claim** (P40-21, C4-false-comment, 729-731): ModuleDecls comment says typecheck_program partitions all_decls, but no such function exists.
  - Evidence: grep -rnw typecheck_program hits only comments. The partitioning call is infer_apply.kai:526.
  - Defence: No typecheck_program function exists; the partitioner is partition_decls_by_home in infer_apply. A reword is enough, since the #[doc] already describes the type.
- **Second judge** (remove, net 2, risk low): No function named typecheck_program exists. The #[doc] covers the rest except that the root uses the file basename.

### 747-751  net 1, risk low, history-comment
- **Claim** (P40-18, C2-history, 747-751): ProgramData comment speaks of 'under scope A', a plan label.
  - Evidence: Line 749. The same label appears in the block at 773.
  - Defence: 'under scope A' is a plan label. Keep the fact that the tables are computed globally and inherited by the fold; only a small reword is needed.
- **Second judge** (remove, net 2, risk low): Plan label. Keep that the tables are collected once over the full stream and the per-module fold inherits them.

### 887-898  net 12, risk low, false-comment
- **Claim** (P40-20, C4-false-comment, 887-898): Orphaned comment documenting a typecheck entry point that is not here; it sits above TypecheckedModule and cites typecheck_program.
  - Evidence: typecheck_module is at infer_program.kai:537. grep finds typecheck_program only in comments (730, 897).
  - Defence: Orphaned above TypecheckedModule. typecheck_module lives at infer_program.kai:537, and no function is named typecheck_program (only typecheck_program_with_head_owners, _loop and tcut_). The type has its own #[doc].
- **Second judge** (remove, net 12, risk low): Orphaned above a type. typecheck_module lives in infer_program.kai with its own #[doc].

## `stage2/compiler/doc_attr.kai`

### 1-28  net 20, risk low, false-comment
- **Claim** (P40-23, C4-false-comment, 1-28): The header is a long function list with false claims: that kind decls are dropped and never seen after this pass, that parse.kai and infer.kai import the module, and that it depends on decl_text.
  - Evidence: Lines 441-461 keep DKind, and DModuleDoc is kept on the root path (552). stage2/compiler has no parse.kai, infer.kai or decl_text.kai. The real importers include parse_attrs, parse_state and infer_program.
  - Defence: Header is stale: DKind is kept, DModuleDoc stays on the root path, and parse.kai, infer.kai and decl_text do not exist. Keep the invariant that escapes stay verbatim because doc bodies are CommonMark.
- **Second judge** (remove, net 22, risk low): DKind survives the strip and parse does not import the module. Keep a short header with the invariant that no later stage but the formatter sees doc wrappers.

### 183-189  net 1, risk low, false-comment
- **Claim** (P40-29, C4-false-comment, 183-189): The comment points to ProtocolReg in 'ast.kai ~1077', which is not there.
  - Evidence: grep finds no ProtocolReg in ast.kai; it is used from the proto*.kai modules.
  - Defence: ast.kai has no ProtocolReg. Drop only that reference; keep the trap that a dot inside the key breaks 'kai doc mod.name'.
- **Second judge** (remove, net 1, risk low): Drop the stale ast.kai line reference. The shell-safe key and bare-head-name trap stay.

### 229-230  net 2, risk low, false-comment
- **Claim** (P40-30, C4-false-comment, 229-230): The comment justifies placement by parse.kai and infer.kai importing this module, and calls it the one surface renderer.
  - Evidence: Neither file exists, and type_text.kai is a second surface type renderer.
  - Defence: parse.kai and infer.kai do not exist, and type_text.kai is another surface renderer.
- **Second judge** (remove, net 2, risk low): The parse.kai import claim is false. The section marker remains.

## `stage2/compiler/driver_ast_dump.kai`

### 185-185  net 1, risk low, restating-comment
- **Claim** (P40-40, C1-restates, 185-185): 'Qualified module call. Two strings (module + fn).' restates the arm below.
  - Evidence: EModCall(m, fname) and its format string say the same.
  - Defence: The arm and its format string already say a modcall has module and fn.
- **Second judge** (remove, net 1, risk low): Restates the pattern on the next line.

### 605-605  net 1, risk low, restating-comment
- **Claim** (P40-41, C1-restates, 605-605): 'Compound row as a type argument.' adds nothing to the TyRow arm.
  - Evidence: The arm at 606-609 dumps ty_row and the row.
  - Defence: It only hints that TyRow is a row in type-argument position. That is no invariant or trap, and it is a private comment.
- **Second judge** (remove, net 1, risk low): Adds nothing useful to the TyRow arm.

## `stage2/compiler/driver_backend.kai`

### 188-194  net 7, risk medium, false-comment
- **Claim** (P43-2, C4-false-comment, 188-194): The comment warns that core_object_tag() is 'called at each use', never bound to a shared let, because a let 'consumed in this condition and reused in the branch below' is mis-counted. emit_native has no such condition or branch and calls it once.
  - Evidence: Lines 196-214 are a single native_single_emit call with one core_object_tag() at line 209. The branching lives in driver_modes.kai native_single_emit (446-473), which receives the tag inside NCoreCfg.
  - Defence: Added by ce0264ead, when the code had a condition and a branch in driver.kai sharing a let. emit_native now has one core_object_tag() use, passed straight into NCoreCfg. The Stage 1 ownership defect it works around appears addressed by a4988066e (#1650, judged from its title). test-native-core-obj assertion 4 covers the key, per ce0264ead.
- **Second judge** (remove, net 7, risk medium): The condition and reuse branch it warns about are gone; the function calls core_object_tag once. The underlying ownership miscount was not retested.

## `stage2/compiler/driver_cli.kai`

### 65-67  net 1, risk low, history-comment
- **Claim** (P43-6, C2-history, 65-67): Plan labels in the MDumpEvidenceArity comment: 'The §A.3 spike feeding the L3 individual-params-vs-packed-tuple ABI decision'.
  - Evidence: Spike and lane labels describe past planning, not the mode. Keep the histogram description and 'Analysis only'.
  - Defence: The spike and section labels are plan narrative that CLAUDE.md bans. The histogram description and 'Analysis only' carry everything durable.
- **Second judge** (remove, net 1, risk low): Drop the section and L3 plan labels. Keep what the dump prints and that it is analysis only.

### 112-127  net 5, risk low, history-comment
- **Claim** (P43-5, C2-history, 112-127): Mode comments narrate work that had not happened yet: 'before the unifier reshape consumes it', 'before any codegen pass consumes it', 'before the brand-mismatch check consumes it'. The brand check exists now.
  - Evidence: check_nursery_brand_mismatch_decls is in desugar_nursery.kai:141. compiler.intervals is imported by refine_pred.kai as well as infer_dump.kai. call_site_check.kai already makes a loose call an error.
  - Defence: The consumers the comments call future exist: check_nursery_brand_mismatch_decls is called from post_resolve.kai:45, and refine_pred imports compiler.intervals. Keep the description of each dump format.
- **Second judge** (remove, net 5, risk low): Drop the 'before X consumes it' clauses. Keep the output formats.

### 188-193  net 6, risk low, false-comment
- **Claim** (P43-3, C4-false-comment, 188-193): Orphaned comment for a .kab cache-blob emit mode that does not exist. It sits above the MBatchList description and documents no variant.
  - Evidence: The Mode type (lines 25-227) has no such constructor between MCacheRoundtrip (187) and MBatchList (203). Line 194 starts 'Internal batch driver'.
  - Defence: Lines 188-193 describe a .kab emit mode. The next constructor after them is MBatchList, described from line 194, and MCacheRoundtrip is described above. No constructor belongs to this text.
- **Second judge** (remove, net 6, risk low): Documents no variant; MBatchList has its own comment below.

### 235-243  net 2, risk low, history-comment
- **Claim** (P43-7, C2-history, 235-243): The Backend comment narrates a change: 'the dev-loop subcommands now run their runners on the native backend instead of being forced through the C oracle'.
  - Evidence: The durable facts are that Backend is orthogonal to Mode and what each constructor means.
  - Defence: 'Now run ... instead of being forced through' narrates a change. Keep the orthogonality statement and the meaning of each constructor.
- **Second judge** (remove, net 2, risk low): Drop the 'now ... instead of' narration. Keep the orthogonality and the meaning of each backend.

## `stage2/compiler/driver_core_load.kai`

### 119-124  net 1, risk low, history-comment
- **Claim** (P43-12, C2-history, 119-124): The collision-validation comment points to 'the json_hex_digit case study'.
  - Evidence: The reason (duplicate fn silently overwriting and surfacing as a cc redefinition) stands without the case-study pointer.
  - Defence: The invariant (a duplicate silently overwrites and only cc reports it) is stated here and again at infer_name_collisions.kai:281-295. Only the case-study pointer goes.
- **Second judge** (remove, net 2, risk low): Drop the case-study pointer. Keep that duplicates would silently overwrite and fail at cc time.

### 173-176  net 4, risk low, false-comment
- **Claim** (P43-8, C4-false-comment, 173-176): The comment says CoreSegment lives in compiler/modules.kai and that validate_pub_access is also there. Both are elsewhere.
  - Evidence: `pub(pkg) type CoreSegment = PSeg(...)` is in modules_segments.kai:29. validate_pub_access is in pub_access.kai:55.
  - Defence: CoreSegment is declared at modules_segments.kai:29 with its own comment, and validate_pub_access is at pub_access.kai:55. The comment names the wrong file for both.
- **Second judge** (remove, net 4, risk low): CoreSegment is in modules_segments.kai and validate_pub_access in pub_access.kai.

### 323-333  net 6, risk low, false-comment
- **Claim** (P43-9, C4-false-comment, 323-333): The load_core comment names a nonexistent core_cache.kai and adds history ('byte-for-byte unchanged', 'no negotiation', mirrors another loader).
  - Evidence: No core_cache.kai exists in stage2/compiler. cc_lookup and cc_write are in core_front.kai:459-484.
  - Defence: No core_cache.kai exists in stage2/compiler; only old docs mention it. Keep a short note that a non-empty cache_dir goes through the post-parse cache and that stats prints the hit/miss line.
- **Second judge** (remove, net 8, risk low): core_cache.kai does not exist. Keep two or three lines: all programs get the core set, and a non-empty cache_dir uses the per-module parse cache.

### 356-363  net 4, risk low, false-comment
- **Claim** (P43-10, C4-false-comment, 356-363): The load_core_cached comment refers to load_core_file_cached, which does not exist.
  - Evidence: grep over stage2 and stage1 finds that name only in this comment (line 359). The function actually used is load_core_module.
  - Defence: load_core_file_cached appears only in this comment and in an old lane doc. The durable point, that a miss parses and writes the blob, fits in about three lines.
- **Second judge** (remove, net 5, risk low): load_core_file_cached does not exist. Keep that a miss writes the cache and the return shape matches the uncached loader.

## `stage2/compiler/driver_enclosing.kai`

### 409-415  net 6, risk low, false-comment
- **Claim** (P43-18, C4-false-comment, 409-415): The compile_to_module doc claims it serves 'tests + cache prototypes', mirrors compile_source, and that consumers inspect tm_decls for emptiness.
  - Evidence: The only caller is driver_ast_dump.kai:958 (library mode). The body is a single infer_program call, and no consumer tests tm_decls for emptiness. The TypedModule doc (17-22) also mentions a 'module-table placeholder' field that does not exist.
  - Defence: The only caller is driver_ast_dump.kai:958, which runs probes and never tests tm_decls for emptiness. A pub(pkg) symbol still needs a one-line #[doc], so replace the text with a synopsis. The 'module-table placeholder' wording at lines 17-22 is also false.
- **Second judge** (remove, net 6, risk low): Shrink the #[doc] to a one-line synopsis; its only caller is the AST dump.

## `stage2/compiler/driver_exports.kai`

### 150-151  net 2, risk low, false-comment
- **Claim** (P43-22, C4-false-comment, 150-151): The comment describes a DAttribPure wrapper arm that is not there, and it sits above the DDerive arm.
  - Evidence: The Decl type in ast_decl.kai has DAttr but no DAttribPure constructor. The name survives only in comments (fnreg.kai:453, driver_lib_query.kai:257, ast_decl.kai:145).
  - Defence: No DAttribPure constructor exists; the name survives only in comments. The DDerive comment on lines 152-154 stays.
- **Second judge** (remove, net 2, risk low): There is no DAttribPure arm. The DDerive comment below stays.

### 275-283  net 2, risk low, history-comment
- **Claim** (P43-23, C2-history, 275-283): The tag_target_decl DType comment narrates an old failure ('falls back to "newest wins" — exactly the legacy bug').
  - Evidence: The durable fact is that root types need a module_origin for per-module resolution, and that pub only gates export.
  - Defence: Keep the invariant: root DTypes need module_origin for per-module type resolution, and pub only gates export. The 'legacy bug' narrative can go.
- **Second judge** (remove, net 5, risk low): Keep that root DTypes, pub or not, need module_origin for per-module type resolution.

## `stage2/compiler/driver_front.kai`

### 586-590  net 4, risk low, false-comment
- **Claim** (P46-11, C4-false-comment, 586-590): The doc on import_diag describes an `owner` parameter and how bindings are recorded; import_diag only builds and renders a diagnostic.
  - Evidence: Signature is import_diag(file, line, col, msg); the body is mk_diag plus render_diag. The doc needs replacing with a one-line synopsis.
  - Defence: The doc describes `owner`, which import_diag does not take. The owner invariant is already on rs_bind_in's doc. Replace the 5-line block with a one-line synopsis, since pub needs #[doc].
- **Second judge** (remove, net 4, risk low): There is no owner parameter. Replace with a one-line #[doc] synopsis, which pub requires.

## `stage2/compiler/driver_imports.kai`

### 319-322  net 3, risk low, false-comment
- **Claim** (P46-15, C4-false-comment, 319-322): The comment says the segment and scope are keyed by the name the importer bound the module under; they are keyed by the module's home.
  - Evidence: process_imports and rs_append_decls receive `home`, and load_fresh (198-200) says the home keys the segment and the imports, the importer's spelling being only a binding.
  - Defence: The keying sentence is false: `home` is passed to process_imports and rs_append_decls. Keep the first sentence ('The loaded file owns the imports it declares') as one line.
- **Second judge** (remove, net 3, risk low): The key is the module home, which the loader already explains where home is computed. At most one line stays.

## `stage2/compiler/driver_kinds.kai`

### 205-207  net 3, risk low, false-comment
- **Claim** (P46-16, C4-false-comment, 205-207): Orphaned comment about catching an unbound row variable sits above the Kinded record construction.
  - Evidence: The check it describes is validate_nominal_row_vars_decls at line 251, in stage_alias.
  - Defence: Orphaned. The panic trap it names is stated in full above validate_nominal_row_vars_decls (infer_row_kinds.kai:407-411), so nothing is lost.
- **Second judge** (remove, net 3, risk low): Orphaned above a record construction that checks nothing.

### 291-298  net 4, risk low, false-comment
- **Claim** (P46-17, C4-false-comment, 291-298): The comment says builtin effect injection runs first and auto-injects `type Console`; the call it annotates is an identity function.
  - Evidence: inject_builtin_effects(decls) = decls (driver_front.kai:687). Use `merged` directly and drop the injection sentences.
  - Defence: Only the injection-order sentences are false; inject_builtin_effects is identity. Keep the alias resolution, namespace and fatal-cycle text. The count includes the `let injected` line (use merged). Depends on P46-10.
- **Second judge** (remove, net 4, risk low): inject_builtin_effects is the identity. Keep the alias-resolution description and that cycles and non-effect labels are fatal.

## `stage2/compiler/driver_lib_query.kai`

### 255-258  net 1, risk low, false-comment
- **Claim** (P46-19, C4-false-comment, 255-258): The comment says the typer reshapes DConst into DAttribPure(DFn). No such constructor exists and driver_load.kai says DConst survives the whole pipeline.
  - Evidence: grep DAttribPure finds only comments (ast_decl, driver_exports, fnreg, here); driver_load.kai:592-595 states the opposite.
  - Defence: grep finds no DAttribPure constructor, only comments. The reason to walk raw_decls (the typer drops DType) is still useful, so keep that and drop only the DConst reshaping claim.
- **Second judge** (remove, net 1, risk low): DConst is not reshaped. Keep why raw_decls is walked: the typer drops DType.

## `stage2/compiler/driver_load.kai`

### 354-359  net 6, risk low, false-comment
- **Claim** (P46-29, C4-false-comment, 354-359): Comment about dissolving surface nodes into semantic lowerings sits above a binding that does not lower anything.
  - Evidence: The next code (363-365) only projects the decl list; lower_surface runs in stage_tables (505). The following --ast note (360-362) is accurate and stays.
  - Defence: The binding below only projects the decl list. Lowering happens in stage_tables via lower_surface, which has its own doc. The --ast note at 360-362 stays.
- **Second judge** (remove, net 6, risk low): Nothing is lowered at this binding. The following 'Kept un-lowered' comment stays.

### 463-464  net 2, risk low, false-comment
- **Claim** (P46-30, C4-false-comment, 463-464): Orphaned comment about keeping protocol bounds for the monomorphiser precedes the CutRun construction.
  - Evidence: No bounds are collected in stage_precut; collect_surface_bounds runs in stage_tables (500-503).
  - Defence: Orphaned: nothing is collected or lowered here. collect_surface_bounds' doc (fn_index.kai:166) already says it reads the surface stream.
- **Second judge** (remove, net 2, risk low): Orphaned; the bounds are collected earlier in the function, not at this constructor.

### 578-595  net 18, risk low, false-comment
- **Claim** (P46-31, C4-false-comment, 578-595): Comment blocks about rqc, qualified-type rewriting and DConst describe passes that are not run here.
  - Evidence: The code that follows builds mod_scopes, seg_marks, mod_tabs and mod_imps. rqc and qualtype run in a later stage module. Lines 596-602 still apply.
  - Defence: rqc and qualtype run in driver_scope.kai, where data flow fixes their order. Keep 596-597 (explains surface_lower_decls on core_decls) and 598-602 (per-segment alias rule).
- **Second judge** (remove, net 18, risk low): Describes rqc and qualified-type passes that do not run here. The later comments on core decls and per-segment scopes stay.

### 640-642  net 3, risk low, false-comment
- **Claim** (P46-32, C4-false-comment, 640-642): Orphaned comment saying every effect reference is settled to its declaration here.
  - Evidence: The next statement only constructs TablesRun; no effect settling happens in stage_tables.
  - Defence: Nothing is settled here. The ordering invariant (effects settle while the head still has its qualifier) is stated at effect_scope.kai:6-7, and home-spelled names at effect_scope.kai:204-209.
- **Second judge** (remove, net 3, risk low): Orphaned above the TablesRun constructor; no effect settling happens there.

## `stage2/compiler/driver_lower.kai`

### 105-106  net 2, risk low, false-comment
- **Claim** (P46-35, C4-false-comment, 105-106): Comment announces the `var name = init` desugar above a call to inherit_default_sites.
  - Evidence: Lines 107-108 call inherit_default_sites and split_resume_decls; neither desugars var.
  - Defence: var lowering is lower_vars_decls, run from post_resolve_decls, whose doc says so. The calls below do something else.
- **Second judge** (remove, net 2, risk low): The call below is inherit_default_sites, not the var desugar.

### 168-174  net 7, risk low, false-comment
- **Claim** (P46-36, C4-false-comment, 168-174): Comment describes a `use Effect` desugar that strips DUse and rewrites names, above a pure alias.
  - Evidence: Line 175 is `let post_use_decls = indexed`; DUse is handled by the resolver (resolve_names.kai:512 'opened and dropped by the resolver').
  - Defence: post_use_decls is a pure alias. resolve_names.kai:512 notes that the resolver drops DUse.
- **Second judge** (remove, net 7, risk low): Sits above a pure alias; no use-Effect desugar happens here.

### 253-259  net 7, risk low, false-comment
- **Claim** (P46-37, C4-false-comment, 253-259): Comment describes the nursery capability rewrite above `let all_decls = interp_decls`.
  - Evidence: The rewrite is rewrite_nursery_caps_decls, called from post_resolve.kai:38.
  - Defence: The rewrite is in desugar_nursery.kai, called from post_resolve.kai:38, and documented on rewrite_nursery_caps_decls.
- **Second judge** (remove, net 7, risk low): Sits above a pure alias; the nursery rewrite is not done here.

## `stage2/compiler/driver_modes.kai`

### 342-348  net 4, risk low, false-comment
- **Claim** (P49-5, C4-false-comment, 342-348): The # comments say a batch line without a tab is 'reported and dropped', but nothing reports it. They also repeat the two #[doc] strings below.
  - Evidence: parse_batch_entries_loop line 362 is `_ -> parse_batch_entries_loop(rest, acc)`, with no eprint and no Console effect in its signature. Lines 343 and 349 carry the same facts.
  - Defence: 'Reported' is false (B1 run: silent). Lines 342 and 346-348 repeat the doc strings; 343-344 are live code. If B1 is fixed by reporting the line, the #[doc] at 349 needs updating instead.
- **Second judge** (remove, net 4, risk low): Nothing reports a line without a tab, and the #[doc] strings say the rest.

## `stage2/compiler/driver_mono.kai`

### 199-205  net 7, risk low, false-comment
- **Claim** (P49-7, C4-false-comment, 199-205): Orphaned comment about computing the native backend flag before unbox. It sits in stage_mono in front of `Go(Monoed {`, where nothing of the kind is computed.
  - Evidence: stage_mono computes no backend flag; use_native is in stage_unbox (lines 281-285), which has its own comment.
  - Defence: Orphaned: stage_mono computes no backend flag, and unbox_pass takes no backend argument. The load-border trap it mentions is stated in full at unbox.kai:451-460 and 832-842, with the table rationale at 485-490.
- **Second judge** (remove, net 7, risk low): Orphaned. The native raw-binder rationale is already at native_raw_arm_binders and its call site.

### 301-315  net 9, risk low, bloated-comment
- **Claim** (P49-8, C4-false-comment, 301-315): The perceus-then-tcrec ordering essay sits in stage_unbox before the UnboxRun constructor. Neither pass runs there. It should be condensed and moved to stage_perceus.
  - Evidence: perceus_pass_in and tcrec_rewrite_decls are called in stage_perceus, lines 346-385. The ordering constraint is the fact to keep.
  - Defence: Neither perceus nor tcrec runs in stage_unbox. Move to stage_perceus and condense, keeping the perceus-before-tcrec order and why (tcrec would otherwise re-derive exit drops). Line 316 is a separate comment. tcrec_unwrap_pcs_ret appears only in this comment.
- **Second judge** (remove, net 9, risk low): Misplaced. Condense to about six lines at stage_perceus, keeping the perceus-then-tcrec order and why reversing it duplicates the exit-drop computation.

### 356-382  net 18, risk low, bloated-comment
- **Claim** (P49-9, C3-bloat, 356-382): 27 comment lines over one call, repeating three times that both backends run the rewrite and naming emitter internals of each.
  - Evidence: 'Running it for both keeps the analysis single-sourced', 'keeps the rewrite single-sourced so both backends get mandatory TCO' and 'both get the rewrite' state the same thing. About 8 lines carry it.
  - Defence: Repetitive and partly stale: llvm_emit_tcrec_goto, llvm_emit_trmc_goto, llvm_emit_trmc_apply and emit_trmc_cons_step are only mentioned in comments in the tree searched, with no definition found. Keep that both backends get TCO and TRMC, including the cons idiom.
- **Second judge** (remove, net 21, risk low): Keep a few lines: tail-call and modulo-cons rewrites are mandatory on both backends and single-sourced here.

## `stage2/compiler/driver_scope.kai`

### 229-245  net 10, risk low, false-comment
- **Claim** (P49-13, C4-false-comment, 229-245): The 'Mangle non-pub core DType names' block sits before the Scoped constructor in stage_scope. The mangling happens in stage_access.
  - Evidence: mangle_core_segments is called at lines 286-292, in stage_access. Nothing between lines 229 and 247 mangles. Move it there and condense; keep why core_segs supplies the home and why root decls are left alone.
  - Defence: The mangling happens in stage_access, not before Scoped. Move and condense, keeping why core_segs supplies the home module (DType has no module_origin) and why root decls are left alone.
- **Second judge** (remove, net 13, risk low): Mangling happens in stage_access. Move a short note there: core private type names are mangled per segment and root decls are left untouched.

### 366-368  net 2, risk low, history-comment
- **Claim** (P49-14, C2-history, 366-368): Parenthetical history, 'DConst survives unlowered now ... the established input'.
  - Evidence: 'now' and 'established input' narrate an earlier lowering. The present fact is only that the check walks the raw root decls.
  - Defence: History wording about an earlier lowering. The only present fact is that the check walks the raw root decls, which fits in one line.
- **Second judge** (remove, net 2, risk low): The parenthetical is history. At most one line stays, saying the check uses the raw root decls.

### 409-412  net 4, risk low, false-comment
- **Claim** (P49-15, C4-false-comment, 409-412): 'Synthesise __ref_pred_X fn' comment followed by no synthesis, only the Accessed constructor.
  - Evidence: Line 413 starts `Accessed {`. The synthesis is documented in desugar_refine_pred.kai (lines 134 and following).
  - Defence: No synthesis follows, only the Accessed constructor. The __ref_pred_X synthesis is documented at desugar_refine_pred.kai:134 onward.
- **Second judge** (remove, net 4, risk low): No synthesis here; desugar_refine_pred.kai does it and documents it.

## `stage2/compiler/driver_solve.kai`

### 260-268  net 9, risk low, false-comment
- **Claim** (P49-19, C4-false-comment, 260-268): Comment announces 'Build the per-compile head-owner cache', but the code under it is prune_note and the core cut.
  - Evidence: Line 269 is prune_note(...); stage_infer builds no head-owner cache. The pipe-dispatch cache is described at infer_program.kai:940.
  - Defence: No head-owner cache is built here (it is built in driver_front.kai:739). The description survives at infer_program.kai:796 and 937.
- **Second judge** (remove, net 9, risk low): No head-owner cache is built in the code below.

## `stage2/compiler/dump_decls.kai`

### 152-154  net 3, risk low, history-comment
- **Claim** (P49-22, C2-history, 152-154): Plan label and future tense: 'Monomorphisation (M4c) will de-duplicate these tuples'.
  - Evidence: Monomorphisation exists (monomorph_pass.kai, called from driver_mono.kai). M4c is a milestone label.
  - Defence: Milestone label and future tense for monomorphisation, which already exists. No invariant lost.
- **Second judge** (remove, net 3, risk low): Plan label and future tense; the preceding lines describe the dump.

### 167-177  net 8, risk low, bloated-comment
- **Claim** (P49-20, C3-bloat, 167-177): The comment above root_only_insts is pasted twice; it also carries history ('legacy behaviour before core became implicit').
  - Evidence: Lines 167-171 and 173-177 are identical.
  - Defence: The same comment block appears twice verbatim. One copy stays; its 'legacy behaviour' clause is history.
- **Claim** (X-comments-history-10, C3-bloat, 167-172): Duplicated root_only_insts block (both also narrate 'legacy behaviour before core became implicit')
  - Evidence: identical to 173-177
  - Copy that stays: stage2/compiler/dump_decls.kai:173
  - Defence: Scripted comparison: identical to 173-177.
- **Second judge** (remove, net 8, risk low): The comment is pasted twice. Keep one three-line copy without the legacy-behaviour clause.

### 216-236  net 21, risk low, false-comment
- **Claim** (P49-21, C4-false-comment, 216-236): Orphaned comment describing tcrec_has_tail_self_call at the end of the file, followed by no code.
  - Evidence: The file ends at line 236. The function and the same comment are in emit_c_tcrec_scan.kai (comment from line 15, definition at line 34).
  - Defence: Orphaned at end of file. A diff shows the same text sits above tcrec_has_tail_self_call in emit_c_tcrec_scan.kai.
- **Second judge** (remove, net 21, risk low): Orphan block at end of file; tcrec_has_tail_self_call lives in emit_c_tcrec_scan with the same comment.

## `stage2/compiler/effect_instance.kai`

### 407-419  net 4, risk low, history-comment
- **Claim** (P49-28, C2-history, 407-419): Evidence-frame essay narrating the previous design: 'the walk stays live as the retreatable fallback', 'the default-bearing property no longer decides'.
  - Evidence: 'no longer' and 'retreatable fallback' describe a migration. The durable fact is that slots derive from the row, not from local op calls. The supplier rule is repeated at lines 481-488.
  - Defence: Condense only. Drop 'retreatable fallback', 'no longer decides' and the supplier rule repeated at 481-488. Keep that slots derive from the row, the pure-forwarder case, and that the by-name walk is still live (lines 441-442 and 532).
- **Second judge** (remove, net 5, risk low): Drop the fallback and 'no longer decides' narrative; keep that slots derive from the row, pure forwarders included, in canonical order.

### 481-488  net 4, risk low, bloated-comment
- **Claim** (P49-29, C3-bloat, 481-488): The # block repeats the #[doc] on frame_effect_is_carried and the comment on frame_is_fiber_local.
  - Evidence: Line 489 doc states the same per-fiber exclusion; lines 505-506 state it again. Keep the list of per-fiber evidence and the Ffi note.
  - Defence: Repeats the #[doc] on line 489 and the frame_is_fiber_local comment. Keep the list of per-fiber evidence, the spawn reason once, and the Ffi note.
- **Second judge** (remove, net 4, risk low): Largely repeats the doc; keep the short reason: fiber-local evidence must not cross spawn, and Ffi has no ops.

## `stage2/compiler/emit_c_shims.kai`

### 1-22  net 14, risk low, false-comment
- **Claim** (P52-3, C4-false-comment, 1-22): The module doc describes C shim bodies, protocol-dispatch shims, a file compiler/emit_ffi_c.kai and an emit_c.kai scalar shim. The live code only emits the struct typedefs and kai_ffi.h.
  - Evidence: Neither emit_ffi_c.kai nor emit_c.kai exists. Every shim function in the file is unreferenced (P52-1).
  - Defence: emit_ffi_c.kai and emit_c.kai do not exist and the shim bodies described are unreferenced. A module doc should remain. The still-true facts to keep are the shared kai_ffi.h nominal-type rationale (nested struct first, a layout mismatch is a C compile error).
- **Second judge** (remove, net 14, risk low): Names emit_ffi_c.kai and emit_c.kai, which do not exist, and the shim bodies have no callers. Keep the shared kai_ffi.h nominal-type fact.

## `stage2/compiler/emit_c_tcrec_scan.kai`

### 43-67  net 12, risk low, bloated-comment
- **Claim** (P52-16, C3-bloat, 43-67): A 25-line essay mixes history ('neither fired and these loops grew the C stack') and emitter internals with the two facts that matter: the cons hole is always the tail, and the TsConsScr step must decref _scr because the goto skips the arm exit.
  - Evidence: It names emit_trmc_step and try_arm_top_reuse; emit_trmc_step has no definition in the tree. The shapes are repeated in the comments at 69-71 and 82-86.
  - Defence: Condense, do not delete. Keep that the hole is always the tail and that a TsConsScr step must decref _scr because the goto skips the arm exit (a leak trap), and optionally that no reuse-in-place is done for cons. emit_trmc_step no longer exists (it is nemit_trmc_step) and the history sentences are C2.
- **Second judge** (remove, net 12, risk low): Shrink, keeping: hole is always the tail, cons step fresh-allocs, and TsConsScr must decref _scr because the goto skips the arm exit.

## `stage2/compiler/emit_native.kai`

### 4-18  net 3, risk low, false-comment
- **Claim** (P52-17, C4-false-comment, 4-18): The module doc names a nonexistent compiler/emit_native_test.kai and describes the C backend in terms of emit_c's emit_main_wrapper.
  - Evidence: ls stage2/compiler/emit_native_test.kai fails; emit_c.kai does not exist. The driver it describes is in this file (nemit_build_runner_driver).
  - Defence: emit_native_test.kai, emit_c.kai and emit_main_wrapper do not exist. Keep the fact that runtime_llvm.c owns int main, so runner modes emit a kai_main driver and a user main keeps its own symbol.
- **Second judge** (remove, net 5, risk low): Nonexistent file name and emit_c reference. Keep that the runtime owns int main and calls kai_main, so user main keeps its own symbol in test mode.

### 30-34  net 4, risk low, false-comment
- **Claim** (P52-18, C4-false-comment, 30-34): It says native is opt-in 'this lane' and the C-text backend is the default, then breaks off mid-sentence at 'The flip to native-default is'.
  - Evidence: tools/kai/cli_compile.kai:46-52: with no flag or KAI_BACKEND the backend is `native`.
  - Defence: cli_compile.kai resolves an empty flag and env to native, and the sentence is truncated mid-way.
- **Second judge** (remove, net 5, risk low): Native is the default backend per the Makefile and release script; the paragraph also breaks off mid-sentence.

### 195-196  net 1, risk low, false-comment
- **Claim** (P52-19, C4-false-comment, 195-196): 'Opt-in entry for --emit=native' contradicts native being the default backend.
  - Evidence: tools/kai/cli_compile.kai:52 returns name "native" as the implicit default.
  - Defence: Native is the implicit default backend, so 'Opt-in entry' is false. The rest of the comment (return codes) stays.
- **Second judge** (remove, net 1, risk low): 'Opt-in entry' is false; the rest of the comment stays.

### 279-282  net 0, risk low, false-comment
- **Claim** (P52-20, C4-false-comment, 279-282): It lists the fn thunks among the singletons emitted only by the owner TU and says a leaf emits none of them.
  - Evidence: nemit_fn_thunks is called for every role at 288-295, and the next paragraph (283-287) says a thunk lives beside its function in each object.
  - Defence: nemit_fn_thunks runs for every role, and the next paragraph says thunks live beside their function. Remove thunks from the owner-only list; the rest of the sentence stays.
- **Second judge** (remove, net 0, risk low): Delete 'the fn thunks' from the owner-only list; the next paragraph says thunks sit beside their function.

### 375-388  net 8, risk low, bloated-comment
- **Claim** (P52-22, C3-bloat, 375-388): A crash narrative ('type-id flipped Function->ConstantVector') and design notes surround two constraints: bind the handle in a `let` so Perceus does not decref it, and forward-declare with the same type as the definition.
  - Evidence: 14 comment lines above two statements. Both constraints fit in about 5 lines.
  - Defence: Condense only. Both constraints are non-obvious traps that must survive: bind the raw handle in a let so Perceus does not decref it, and forward-declare with the definition's exact type because get_or_declare is type-keyed. The crash narrative and the P3 tag can go.
- **Second judge** (remove, net 8, risk low): Keep two traps: let-bind the handle so Perceus does not decref it, and forward-declare with the definition's exact type.

### 431-449  net 10, risk low, history-comment
- **Claim** (P52-21, C2-history, 431-449): 'carry REAL bodies now (effects subset 2c)', 'the old no-op', 'now carries a REAL body', plus references to a C-direct oracle and an LLVM-text backend that are gone.
  - Evidence: default_setups_for, default_pops_for and _kai_register_proto_tables appear only in comments on the compiler side; emit_c.kai and emit_llvm.kai no longer exist. The list of the three hooks and the empty-defaults behaviour should stay.
  - Defence: The references to a C-direct oracle, an LLVM-text backend and 'subset 2c' are history. Keep the three hook names, install order, the empty-defaults ret void, and that without the proto table init dispatch panics with 'no impl'.
- **Second judge** (remove, net 11, risk low): History plus references to removed backends, and the push/pop-per-default claim is stale. Keep the three hooks and why the proto table must be filled.

## `stage2/compiler/emit_native_core.kai`

### 1-61  net 25, risk low, false-comment
- **Claim** (P55-1, C4-false-comment, 1-61): The module doc is several former file headers pasted together. It titles a section as compiler/emit_native_modular.kai, which does not exist, repeats the file's own path as a title, and carries the review tag '(asu-reviewed)' and the plan label 'L2'. The partition, cache and soundness facts should survive in about half the lines.
  - Evidence: ls stage2/compiler/emit_native* shows no emit_native_modular.kai. Line 33 names it, line 45 says 'What lands where (asu-reviewed)', line 38 says 'home_tu partition L2 stamped'.
  - Defence: Searched the tree: emit_native_modular.kai does not exist. The doc stacks several file headers. Lines 56-58 also appear stale ('every program fn's SIGNATURE', while emit_native_def keys only referenced callees), and line 60 describes the unused no-cache mode. Keep a synopsis line, the partition and soundness facts, and the rule that a new owner singleton must enter the key text.
- **Second judge** (remove, net 25, risk low): Pasted headers, nonexistent file and review tags. Keep the cache-key rule for owner singletons, the core/user partition, soundness and root/leaf layout.

## `stage2/compiler/emit_native_def.kai`

### 2-39  net 20, risk low, bloated-comment
- **Claim** (P55-11, C3-bloat, 2-39): Three former module headers (declaration environment, partition declaration text, cache key) are stacked and repeat each other. The content-addressed key and 'the emitter takes the env the key was read from' facts fit in about 15 lines.
  - Evidence: Lines 4-15, 16-23 and 25-39 each restate what a partition depends on; the doc on nmodkey_of (622) states the key contents again.
  - Defence: Three stacked headers restate partition dependencies, and the nmodkey_of doc states the key contents again. Keep a synopsis (module docs are required), the content-addressed key and incrementality rationale, and 'the emitter takes the NDeclEnv the key was read from'.
- **Second judge** (remove, net 20, risk low): Stacked headers repeat each other. Keep the content-addressed key contents and that the emitter takes the same env the key read.

### 40-68  net 16, risk low, false-comment
- **Claim** (P55-12, C4-false-comment, 40-68): The install section of the module doc describes a removed design and removed files: evidence that 'stays pushed', teardown that 'pops in reverse install order', mirrors in emit_c.kai and emit_llvm.kai, a C-direct oracle, and emit_native_fx2. Defaults are not pushed and teardown is empty.
  - Evidence: Lines 410-413 and 425-433 say nothing is pushed and teardown only returns. emit_c.kai and emit_llvm.kai do not exist; grep finds no default_setups_from_block or lvm_default_install_for_effect; there is no emit_native_fx2.kai.
  - Defence: False against the code: teardown only returns, nothing is pushed, and emit_c.kai, emit_llvm.kai and emit_native_fx2 no longer exist (only old docs and comments mention them). Keep the intro about the two hooks and that KProgram.defaults arrives in install order. The handle-discipline paragraph at 70-75 is outside the range and must stay.
- **Second judge** (remove, net 18, risk low): Describes pushed evidence, LIFO teardown and removed files. Keep the handle-discipline note that follows.

### 425-427  net 1, risk low, history-comment
- **Claim** (P55-14, C2-history, 425-427): 'now empty' and 'the runtime entry that calls it needs no change' narrate the change. Keep only that the hook is empty because defaults are never pushed and that the runtime calls the symbol.
  - Evidence: stage0/runtime_llvm.c:2852 calls kai_main_teardown_defaults.
  - Defence: 'now empty' and 'needs no change' narrate an edit. Keep that the body is empty because defaults are never pushed, and that runtime_llvm.c:2852 calls the symbol, so it must exist.
- **Second judge** (remove, net 1, risk low): Keep: empty because defaults are never pushed; the runtime entry still calls the symbol.

### 526-537  net 5, risk low, false-comment
- **Claim** (P55-16, C4-false-comment, 526-537): The synthetic-handler comment names emit_native_fx2, which does not exist, and narrates the change ('with zero change to nemit_perform'). Only the reason for synthesising a handler (perform needs the op field index) needs to stay.
  - Evidence: stage2/compiler has emit_native_fx.kai and no emit_native_fx2.kai.
  - Defence: emit_native_fx2 does not exist and the closing clause narrates the change. Keep why the handler is synthesised (perform needs the op field index; the thunk symbol is never called). kir_c_prog.kai also uses ndef_synth_handlers, so the comment should not read as native-only.
- **Second judge** (remove, net 6, risk low): Names a nonexistent module. Keep that perform only needs the op field index and the thunk symbol is never called.

## `stage2/compiler/emit_native_fn.kai`

### 16-33  net 8, risk low, false-comment
- **Claim** (P58-2, C4-false-comment, 16-33): The module header still describes `compiler/emit_native_slot.kai` as a separate file (pasted in after a merge), including the history of the removed shim path ('used to route through'). The same slot-GEP rationale is repeated at lines 311-324.
  - Evidence: `ls stage2/compiler/emit_native*` shows no emit_native_slot.kai.
  - Defence: The pasted emit_native_slot.kai label and the history of the old shim path are stale. Do NOT drop all 18 lines. The comment above nkaivalue_header_type does not mention the -DKAI_TRACE_RC header growth, the never-hardcode-8 trap, or that the runtime bitcode is built without those defines. Those invariants exist only in this block. runtime_owner_c.c also refers to the slot layout pins by the old name.
- **Second judge** (remove, net 14, risk low): Pasted header for a nonexistent file plus shim history; the layout is documented at nkaivalue_header_type. Keep a line on not hardcoding offset 8 because KAI_TRACE_RC grows the header.

### 87-193  net 4, risk low, restating-comment
- **Claim** (P58-10, C1-restates, 87-193): The private comments at 87, 97, 165 and 193 repeat the `#[doc]` string directly below them.
  - Evidence: For example line 87 '`sym : ret (p0)` over one arg.' against line 88 'Call the runtime entry `sym : ret (p0)` with `a0`.'
  - Defence: Lines 87, 97, 165 and 193 repeat the #[doc] directly below. The mandatory pub doc stays.
- **Second judge** (remove, net 4, risk low): Each private comment repeats the #[doc] below it.

### 959-962  net 2, risk low, history-comment
- **Claim** (P58-7, C2-history, 959-962): Narrates a build incident ('selfhost catches the privacy; bundle-concat hides it') and names a nonexistent `emit_native_fx2` as the consumer.
  - Evidence: There is no emit_native_fx2.kai; KResume2 emission is in emit_native_fx.kai (nemit_resume2).
  - Defence: emit_native_fx2 does not exist, and the build anecdote is narrative. `pub` is still needed for cross-module use, so keep the first sentence.
- **Second judge** (remove, net 3, risk low): Keep only the one-line synopsis; the consumer module named does not exist.

### 1161-1168  net 2, risk low, history-comment
- **Claim** (P58-8, C2-history, 1161-1168): 'byte-identical to the prior inline KStore arm', 'it surfaced as invalid select-shaped CallInsts', 'mirrors the original inline arm'. Only the rule that the LLVM handle must not cross a return boundary is durable.
  - Evidence: No prior inline arm exists to compare against.
  - Defence: There is no inline arm left to compare with. Keep the rule that the handle must not cross a return boundary, plus a short note of the symptom (invalid CallInsts on unrelated declarations), which helps diagnose a recurrence.
- **Second judge** (remove, net 4, risk low): Keep the slot-aware materialisation and the rule that the LLVM handle must not cross a return boundary.

## `stage2/compiler/emit_native_fx.kai`

### 12-23  net 10, risk low, false-comment
- **Claim** (P58-16, C4-false-comment, 12-23): The header says this handles one-shot handlers with 'no state, no as-alias, no builtin defaults yet', and narrates a port from the abandoned emit_llvm.kai backend.
  - Evidence: State (nemit_install_state), alias (nfx_reserve_alias, nemit_install_alias) and default nodes (kaix_evidence_lookup_or_default_l, line 769) are all implemented. emit_llvm.kai does not exist; lines 46 and 337 cite it too.
  - Defence: State, alias and builtin defaults are all implemented, and emit_llvm.kai was removed. Keep that resume is one-shot and that the runtime contract lives in stage0/runtime_llvm.c.
- **Second judge** (remove, net 10, risk low): Stale feature limits and port narrative about an abandoned backend. The setjmp/mem2reg rule below stays.

### 40-50  net 9, risk low, false-comment
- **Claim** (P58-18, C4-false-comment, 40-50): Describes a separate `emit_native_fx2.kai` 'pass-2' module that this file is said to support.
  - Evidence: No emit_native_fx2.kai exists; the install, pop, perform and resume emitters are in this file.
  - Defence: emit_native_fx2.kai does not exist and these emitters are in this file. The allocas-only-in-entry and let-bound-handle rules are also stated in other comments.
- **Second judge** (remove, net 9, risk low): emit_native_fx2 does not exist. Keep the allocas-only-in-entry and let-bound-handle rules.

## `stage2/compiler/emit_native_ops.kai`

### 16-17  net 2, risk low, bloated-comment
- **Claim** (P58-28, C3-bloat, 16-17): The module doc is several file headers stacked together and ends in a stray banner line '--- KOp → an LLVM value handle ---' inside the doc string.
  - Evidence: Line 17 is a section divider with no section; lines 7-15 are fragments from split files.
  - Defence: Line 17 is a stray section banner inside the module doc string. The paragraphs above are still accurate summaries.
- **Second judge** (remove, net 2, risk low): Stray section banner inside the module doc.

### 709-711  net 3, risk low, false-comment
- **Claim** (P58-35, C4-false-comment, 709-711): The doc on nemit_unw_fiber opens by describing `kaix_unw_push(slots, n) -> fiber` over boxed registers, which belongs to nemit_unw_push.
  - Evidence: nemit_unw_fiber only allocates a null fiber slot in the entry block; nemit_unw_push carries its own doc at 722.
  - Defence: nemit_unw_fiber only allocates and nulls the fiber slot. The first sentences describe unw_push, which has its own doc.
- **Second judge** (remove, net 3, risk low): Lines describe nemit_unw_push, which already has its own doc; keep the fiber-cache sentences.

### 855-872  net 11, risk low, bloated-comment
- **Claim** (P58-36, C3-bloat, 855-872): The match arms KpAssertCheck and KpTagEq repeat in long form the docs on nemit_assert_check and nemit_tag_eq. Line 861 also wrongly says llvm_build_string_span strips quotes and decodes.
  - Evidence: Docs at 652-657 and 802-807 state the same mixed signatures. emit_native_fn.kai:705 says llvm_build_string_span stores bytes verbatim; nemit_decode_span does the decoding.
  - Defence: Repeats the helper docs, and the claim that build_string_span strips and decodes is false. Keep one line saying kir_lower_variant emits KpTagEq for shared-tag arms, which the helper doc does not say.
- **Second judge** (remove, net 13, risk low): The arm comments repeat the docs on nemit_assert_check and nemit_tag_eq.

### 905-906  net 1, risk low, false-comment
- **Claim** (P58-37, C4-false-comment, 905-906): Says KPerform and KSetjmp are later subsets that abort and yield a null placeholder.
  - Evidence: Line 984 lowers KSetjmp through nemit_setjmp_op.
  - Defence: KSetjmp is lowered through nemit_setjmp_op. Only KPerform aborts, and its own arm comment already says so. Keep the KTagOf note on line 905.
- **Second judge** (remove, net 1, risk low): Effects are no longer 'later subsets'; keep the result-type sentence.

### 966-969  net 1, risk low, false-comment
- **Claim** (P58-38, C4-false-comment, 966-969): Says the resume emitter lives in emit_native_fx2 and is unreachable from this module without an import cycle.
  - Evidence: emit_native_fx2 does not exist. nemit_resume is in emit_native_fx, which this module already imports (line 22).
  - Defence: The resume emitters are in emit_native_fx, which ops imports. Keep that resume ops are routed via nemit_op_fx and reaching this arm is a bug. emit_native_term.kai:689 has the same stale text.
- **Second judge** (remove, net 1, risk low): Named module does not exist; keep that resume must route through nemit_op_fx and that reaching here is a compiler bug.

### 1033-1043  net 3, risk low, false-comment
- **Claim** (P58-40, X1-duplicate, 1033-1043): The "__jmpbuf_" name is copied instead of calling nfx_jmpbuf_reg, justified by an import cycle that does not exist.
  - Evidence: Line 22 imports compiler.emit_native_fx, and emit_native_fx.kai (imports at 54-59) does not import ops. nfx_jmpbuf_reg is pub there (line 112).
  - Copy that stays: stage2/compiler/emit_native_fx.kai:112
  - Defence: ops imports emit_native_fx, and fx does not import ops, so the pub nfx_jmpbuf_reg is callable with no cycle. The stated reason is false.
- **Second judge** (remove, net 3, risk low): emit_native_ops already imports emit_native_fx (line 22), so the claimed import cycle does not exist. Call nfx_jmpbuf_reg(sym) and cut the justification.

## `stage2/compiler/emit_native_ops_calls.kai`

### 4-13  net 8, risk low, false-comment
- **Claim** (P61-1, C4-false-comment, 4-13): Module doc is a pile of section headings left by a file split, ending in a stray '--- KPrim / KCall symbol resolution ---' divider. One sentence covers it.
  - Evidence: The paragraphs head nothing: the string closes right after the divider, followed by imports.
  - Defence: Read the module doc. The paragraphs and the divider head nothing. A module doc can stay as one sentence. Nothing else found in it.
- **Second judge** (remove, net 8, risk low): Leftover section headings and divider from a file split; one sentence covers the module.

### 270-292  net 10, risk low, history-comment
- **Claim** (P61-4, C2-history, 270-292): P3 plan label, 'the prior unconditional behaviour' and 'legacy all-boxed funnel' narration; also names emit_ufn_boxed_call and emit_ufn_raw_call, which do not exist, and says a raw Bool is i1.
  - Evidence: grep finds no definition of emit_ufn_boxed_call or emit_ufn_raw_call. nslot_type (emit_native_fn.kai:464-471) gives SBool an i32. Lines 473-477 repeat the i1 claim.
  - Defence: The P3 label and prior/legacy narration are history, and emit_ufn_*_call do not exist. nslot_type gives SBool an i32, so the i1 claim is false. Keep the invariant that a raw dst takes the raw return without boxing and a boxed dst boxes once.
- **Second judge** (remove, net 13, risk low): Plan label, history and nonexistent emit_ufn functions. Keep raw args at param slots and boxing of a raw return only for a boxed dst.

### 507-508  net 2, risk low, restating-comment
- **Claim** (P61-7, C1-restates, 507-508): The # comment repeats the #[doc] on the line directly below it.
  - Evidence: Lines 507-509 state the same thing: push the callee's evidence frame and its type when it carries one.
  - Defence: The # comment restates the #[doc] below it. The [N x ptr] detail is documented on nemit_evf_build_frame.
- **Second judge** (remove, net 2, risk low): Repeats the #[doc] below.

## `stage2/compiler/emit_native_ops_cons.kai`

### 143-157  net 3, risk low, false-comment
- **Claim** (P61-9, C4-false-comment, 143-157): nemit_con doc has a stray section banner and an issue number (#1083), says the all-pointer route is kaix_variant (the code calls kaix_variant_fresh), and says nullary ctors such as Red/Black use kaix_nullary_fast (user ctors use a constant cell).
  - Evidence: Line 175 passes kaix_variant_fresh or kaix_arena_variant. nemit_nullary_fast (lines 211-217) sends tag >= user_variant_tag_base() to nemit_nullary_cell.
  - Defence: The banner and issue number are noise. User nullary ctors use a constant cell, and the call is kaix_variant_fresh. The interning rationale is still true: stage0/runtime_llvm.c kaix_variant_fresh interns immortal, internable, non-reusable args. Keep it under the right name.
- **Second judge** (remove, net 4, risk low): Banner and issue number, wrong runtime symbol (kaix_variant_fresh) and wrong nullary route for user ctors.

### 225-248  net 5, risk medium, history-comment
- **Claim** (P61-11, C2-history, 225-248): Bug history ('the ASAN UAF was the word freed while it waited in the buffer') and review labels (asu 'risk #1'). The claim that handles must not wait in a list also conflicts with nemit_slot_words.
  - Evidence: nemit_slot_words (lines 593-594) holds the same nemit_slot_word handles in a [Handle] list. Line 266 repeats the 'asu risk #1' label.
  - Defence: The UAF anecdote and 'asu risk #1' labels are history. Keep a short invariant: the entry-block alloca, store each word as soon as it is made, and ptrtoint for boxed slots. I did not settle whether the list in nemit_slot_words really is a hazard.
- **Second judge** (remove, net 8, risk medium): Bug history and review label. Keep the entry-block alloca rule and that a raw word is stored as soon as it is made.

### 342-346  net 2, risk low, false-comment
- **Claim** (P61-13, C4-false-comment, 342-346): Comment says nemit_variant_call is pub so emit_native_trmc's ntrmc_variant_step can use it; no such use exists, and it narrates a selfhost/bundle-concat incident.
  - Evidence: grep for nemit_variant_call finds only its definition and line 173 of the same file.
  - Defence: Tree-wide grep finds no use of nemit_variant_call outside its module; ntrmc_variant_step does not call it (only old lane docs mention that function). Keep the ABI line and drop the pub rationale and the selfhost note. The stage1 list entry is by name and unaffected.
- **Second judge** (remove, net 2, risk low): The claimed TRMC use of nemit_variant_call does not exist.

## `stage2/compiler/emit_native_proto.kai`

### 1-41  net 22, risk low, bloated-comment
- **Claim** (P61-17, C3-bloat, 1-41): Header essay with history (the old empty init hook, before/after P3). It gives kaix_register_one_impl without op_id and points at emit_c.kai, _kai_register_proto_tables and emit_impl_table_array_loop, none of which exist.
  - Evidence: nproto_register_one passes proto_id, op_id, head_tag, fn (lines 403-415). stage2/compiler/emit_c.kai is absent and grep finds neither symbol defined.
  - Defence: emit_c.kai is absent, the cited C symbols have no definition in it, and the P3 and empty-hook narrative is history. Keep why raw impls need boxed adapters (dispatch ABI, otherwise SIGSEGV) and the handle-discipline soundness note; fix the register_one_impl signature.
- **Second judge** (remove, net 22, risk low): History and dead references. Keep runtime dispatch, the two register calls, the raw-impl boxed adapter ABI and the handle discipline.

### 64-70  net 1, risk low, history-comment
- **Claim** (P61-18, C2-history, 64-70): 'in place of the old no-op' is history, and the doc names a 'fns' table that nproto_build_init does not take. Line 82 also carries the P3 label.
  - Evidence: The signature at lines 71-79 has ctx, decls, tab, impls, variants, adapters, reuse_tags.
  - Defence: History wording and a 'fns' table that is not in the signature. Keep the sentence that registration covers every row while adapters only limits which definitions are emitted.
- **Second judge** (remove, net 1, risk low): 'Old no-op' is history and there is no fns parameter; keep the adapters and link-resolution fact.

### 191-199  net 2, risk low, false-comment
- **Claim** (P61-19, C4-false-comment, 191-199): Says seeding makes kaix_nullary_fast always hit for Red/Black/RBLeaf, but native construction of user nullary ctors no longer calls it; also 'pre-lane RC accounting'.
  - Evidence: nemit_nullary_fast (emit_native_ops_cons.kai:211-217) routes user tags to nemit_nullary_cell. Seeding may still matter for enum-slot reads, so only the comment is flagged.
  - Defence: Native user nullary ctors use constant cells, so the kaix_nullary_fast claim is stale. The seeding itself is needed: the kaix_seed_nullary comment in stage0/runtime_llvm.c says enum-slot reads need the table populated. Keep that, and why builtins are not seeded.
- **Second judge** (remove, net 3, risk low): User nullaries no longer go through kaix_nullary_fast. Keep why builtins are not seeded (leak count).

## `stage2/compiler/emit_native_struct.kai`

### 34-35  net 2, risk low, restating-comment
- **Claim** (P61-22, C1-restates, 34-35): # comment restates the #[doc] just below.
  - Evidence: Both say: the LLVM struct type for a struct-by-value FFI type over its fields.
  - Defence: The # comment restates the #[doc]; recursion for nested structs is visible in the code.
- **Second judge** (remove, net 2, risk low): Restates the doc below.

## `stage2/compiler/emit_native_trmc.kai`

### 28-29  net 2, risk low, false-comment
- **Claim** (P64-18, C4-false-comment, 28-29): Header says the native walk is all-boxed and the TRMC cell has no kind-1 slot layout.
  - Evidence: ntrmc_slot_word (431-437) writes SlotInt, SlotReal and SlotEnum raw words, and ntrmc_variant_build passes slot_mask != 0.
  - Defence: False for variant spines: ntrmc_slot_word writes SlotInt, SlotReal and SlotEnum raw words and passes slot_mask. It holds only for the builtin cons cell, so rewording is the alternative to deletion.
- **Second judge** (remove, net 2, risk low): The native backend has raw slots and masked variants, so the all-boxed N/A note is wrong.

### 186-193  net 8, risk low, false-comment
- **Claim** (P64-19, C4-false-comment, 186-193): Says native fresh-allocates the variant and drops the consumed scrutinee here, unlike the C oracle's arm-top reuse token.
  - Evidence: ntrmc_variant_step (430-477) rebuilds into the _arm_ru token via ntrmc_variant_build and nemit_variant_into_kept; no scrutinee drop is emitted there.
  - Defence: Read ntrmc_variant_step, ntrmc_variant_build, the arena build and ntrmc_extend_and_loop. The token is rebuilt in place and no scrutinee drop is emitted; only params are dropped by mask. The comment is false.
- **Second judge** (remove, net 8, risk low): Native does use an arm-top reuse token (ntrmc_armru_reg, ntrmc_variant_build), contrary to the comment.

## `stage2/compiler/emit_reuse.kai`

### 1-50  net 30, risk low, bloated-comment
- **Claim** (P64-4, C3-bloat, 1-50): Module essay with Koka comparison, allocation figures and a soundness contract. Lines 4-16 describe the dead C-text slot and cell helpers; the file only needs to describe the capability pre-scan.
  - Evidence: After P64-1 and P64-2 the only exports are rd_scan_capable and rd_is_capable. Keep the donation definition and any soundness rule not already stated where donation is lowered.
  - Defence: The C-text slot and cell paragraphs and the Koka and allocation narrative can go. Keep a short statement of donation plus the soundness rules. Move, free-leftover and size-match are partly restated in kir.kai and emit_native_ops_cons, but I found the fiber-local rule stated nowhere else in the files searched. So the net is below 40.
- **Second judge** (remove, net 30, risk low): Comparison essay and allocation figures. Keep the capability pre-scan purpose and the _donor soundness contract.

### 437-439  net 2, risk low, false-comment
- **Claim** (P64-5, C4-false-comment, 437-439): Says an arm qualifies when its body constructs an uppercase-head data constructor embedding a nested one. The code checks only for Perceus reuse markers.
  - Evidence: rd_expr_builds_nested_ctor matches ECall(f, _) -> rd_is_reuse_marker(f) (EMark MkReuseVariant or MkReuseCons); the comment at 472-476 says a bare ctor head is not the signal.
  - Defence: Confirmed false. rd_expr_builds_nested_ctor tests only for EMark MkReuseVariant or MkReuseCons, and the nesting condition is on the pattern. The comments at 447-457 and 469-476 already give the real rule.
- **Second judge** (remove, net 2, risk low): The code checks for Perceus reuse markers, not uppercase constructors with nesting; reword in one line.

## `stage2/compiler/emit_shared_fv.kai`

### 17-19  net 3, risk low, false-comment
- **Claim** (P67-2, C4-false-comment, 17-19): Comment says find_lam keys on unit and position; it keys on unit and node id. It also sits above Capture, not above find_lam.
  - Evidence: find_lam (113-125) tests s == site and enc_same; its doc at 112 says two lambdas at one line/col stay apart.
  - Defence: Code at 113-125 keys on unit and node id, not position. The doc at 112 states the real contract. The comment also sits above Capture.
- **Second judge** (remove, net 3, risk low): Misplaced and wrong; the find_lam doc already states unit plus node id.

## `stage2/compiler/emit_shared_lams.kai`

### 70-73  net 4, risk low, false-comment
- **Claim** (P67-8, C4-false-comment, 70-73): Orphan comment about mapping builtins to C symbols and arity; no such table follows.
  - Evidence: The next item is the match fast-path predicate.
  - Defence: No table follows; the next item is the fast-path predicate. The note about stage0/stage1 tables documents nothing here.
- **Second judge** (remove, net 4, risk low): Orphan comment about a table that is not there.

### 137-140  net 4, risk low, false-comment
- **Claim** (P67-10, C4-false-comment, 137-140): Orphan comment about emitting the raw C scalar of a switch over literal patterns; the function is not there.
  - Evidence: It is followed by the LamCollect comment.
  - Defence: Orphan comment; no switch-scalar function follows, and the next comment is about LamCollect.
- **Second judge** (remove, net 4, risk low): Orphan comment for a function that is not there.

### 595-604  net 10, risk low, false-comment
- **Claim** (P67-13, C4-false-comment, 595-604): Orphan comment describing the lowering of handle with EvE alloca and evidence push/pop, placed above block_unused_lets.
  - Evidence: The doc at 605 and the code under it concern unused lets; no handle lowering is in this file.
  - Defence: Describes handle lowering, but the code below concerns unused lets, which has its own doc at 605.
- **Second judge** (remove, net 10, risk low): Orphan handle-lowering description above block_unused_lets.

## `stage2/compiler/emit_shared_proto.kai`

### 29-33  net 1, risk low, history-comment
- **Claim** (P68-1, C2-history, 29-33): Plan label 'Numeric lane A' and 'legacy' wording in the FfiRetFixedVal comment.
  - Evidence: The durable fact is that the kaikai side is a tagged fixed-width box.
  - Defence: Drop the plan label and 'legacy' wording; keep the contrast with FfiRetFixed (tagged fixed-width box against Int), which is a real fact.
- **Second judge** (remove, net 1, risk low): Drop the 'Numeric lane A' and 'legacy' wording. Keep the difference from FfiRetFixed: the kaikai side is a fixed-width box, not Int.

### 196-217  net 15, risk low, false-comment
- **Claim** (P68-4, C4-false-comment, 196-217): Essay says the row holds the impl's C symbol name and refers to emit_impl_shim_defs; it also cites a release version at 204.
  - Evidence: PimplRow's first field is a FnId (220) and the doc at 219 says the registry spells the symbol. emit_impl_shim_defs exists nowhere in stage2/compiler except this comment.
  - Defence: The row holds a FnId, not a C name, and emit_impl_shim_defs does not exist. The adapter rationale is also in the docs of pimpl_row_needs_adapter and pimpl_row_is_unboxed (including arity-0). Keep about 7 lines.
- **Second judge** (remove, net 15, risk low): The row holds an FnId, not the C symbol name, and the text cites a release. Keep that impls of one type share the (P,T) key, and that scalar or borrowing impls get a boxed shim.

### 391-397  net 7, risk low, false-comment
- **Claim** (P68-8, C4-false-comment, 391-397): Orphan 'C array body for the impl table' comment, plus a variant-to-head comment broken mid-sentence that contradicts itself on dense indexing.
  - Evidence: Line 395 ends 'indexes this array by' and line 396 starts an unrelated sentence. The doc at 398 states the contract.
  - Defence: One comment is orphaned and the other is broken mid-sentence; the doc at 398 states the contract, including sparse tags.
- **Second judge** (remove, net 7, risk low): One comment is orphaned and the other is broken mid-sentence. The #[doc] already states the sparse (tag, head) pairs.

## `stage2/compiler/emit_shared_rows.kai`

### 71-93  net 12, risk low, bloated-comment
- **Claim** (P68-10, C3-bloat, 71-93): 23-line rationale for a one-element list, ending with a note on what is out of scope.
  - Evidence: The facts to keep are the two criteria for base-installable effects and that user handlers push above the base node; about 7 lines.
  - Defence: Over-long, but more must stay than claimed: the two base-installable criteria, the invariant that unconditional install makes masking Mutable sound, and that user handlers push above the base node. The pub fn has no #[doc], so this comment is its only description.
- **Second judge** (remove, net 12, risk low): Condense to the base-installable criterion, why the unconditional Mutable default makes masking sound, and that user handlers sit above it.

### 144-181  net 38, risk low, false-comment
- **Claim** (P68-12, C4-false-comment, 144-181): Long orphan essay about typed _kai_default_*_shim wrappers for UBSan and a shim deriver that returns "".
  - Evidence: Nothing in stage2/compiler emits a default _shim symbol, and the next declaration is find_effect_default_block, which returns Option[DefaultBlock].
  - Defence: No default _shim symbol is emitted: the _kai_default_ hits are ev/node globals, and the fsanitize=function rationale appears nowhere else in runtime or emitters. The next item returns Option[DefaultBlock].
- **Second judge** (remove, net 38, risk low): Orphaned essay. No emitter defines a _kai_default_*_shim; a grep finds the name only in this comment.

### 198-203  net 4, risk low, history-comment
- **Claim** (P68-14, C2-history, 198-203): Plan-stage narration (Stage A, Stage C, 'no emitter path yet') that the doc string below already summarises.
  - Evidence: The doc at 204 states that only all-extern default blocks are installed by codegen.
  - Defence: Stage narration should go, but keep two lines for the trap: absorbing a kaikai-bodied default would type-check and then segfault. The doc only says which shape codegen installs.
- **Second judge** (remove, net 4, risk low): Remove the stage narration. Keep a short trap: a kaikai-bodied default has no emitter path, so absorbing it would segfault.

### 208-220  net 13, risk low, false-comment
- **Claim** (P68-15, C4-false-comment, 208-220): Orphan comments about searching the handle stack and assembling the setup block for main's row; neither function is here.
  - Evidence: The next declaration is ffi_extern_symbol_of.
  - Defence: Neither described function is here. Install order lives in core_types.default_install_order.
- **Second judge** (remove, net 13, risk low): Both comments describe functions that are not here; the next declaration is ffi_extern_symbol_of.

### 294-302  net 8, risk low, bloated-comment
- **Claim** (P68-17, C3-bloat, 294-302): The unit_name comment is written twice and a third time in the doc string.
  - Evidence: Lines 294-297 and 299-302 are identical; the doc at 303 says the same.
  - Defence: Two identical comment copies plus the doc. The doc is truncated, so its rewrite (P68-18) should keep the reason for the empty string.
- **Claim** (X-comments-history-11, C3-bloat, 294-298): Duplicated unit-symbol block
  - Evidence: identical to 299-302
  - Copy that stays: stage2/compiler/emit_shared_rows.kai:299
  - Defence: Scripted comparison: identical to 299-302.
- **Second judge** (remove, net 8, risk low): The block is duplicated and the #[doc] repeats it. At most one line about returning empty so the emitter never errors. The doc's 'x phase 2' label should also go.

### 318-338  net 21, risk low, false-comment
- **Claim** (P68-19, C4-false-comment, 318-338): Orphan essays on monomorph name mangling, the --types dump and 'downward glue mirrors'.
  - Evidence: mangle_name lives in desugar_mangle.kai:792; what follows is es_row_label_syms with its own comment.
  - Defence: None of the described code is here (mangle_name is in desugar_mangle.kai). The point that effects are erased from mangles could be moved there if wanted.
- **Second judge** (remove, net 21, risk low): Orphaned essays on mangling, --types and glue mirrors. The code that follows is es_row_label_syms, which has its own comment.

## `stage2/compiler/emit_shared_syms.kai`

### 19-23  net 3, risk low, history-comment
- **Claim** (P69-4, C2-history, 19-23): BuildMode comment narrates the Bool triple it replaced and repeats the doc string.
  - Evidence: 'Collapses the previous test_mode/bench_mode/check_mode Bool triple'; only the reason for living here needs to stay.
  - Defence: History of the Bool triple repeats the doc. Keep the two lines saying why the type lives here.
- **Second judge** (remove, net 3, risk low): The Bool-triple history goes. Keep the reason it lives here: both backends import it without depending on each other.

### 202-204  net 1, risk low, bloated-comment
- **Claim** (P69-9, C3-bloat, 202-204): BuiltinRow has two overlapping comment openings.
  - Evidence: Line 202 'A row of the fixed table, and the runtime head' is restated by lines 203-204.
  - Defence: Line 202 is restated by 203-204.
- **Second judge** (remove, net 1, risk low): Two overlapping openings; merge them and keep the meaning of everywhere.

## `stage2/compiler/evidence.kai`

### 10-17  net 7, risk low, false-comment
- **Claim** (P70-2, C4-false-comment, 10-17): The header says the pass is ANALYSIS ONLY, that codegen and compilation are unaffected, and narrates L2+, L0 fixtures and lane-plan sections.
  - Evidence: obl_is_collision from this module drives a compile error: evidence_inject.kai:77, called from driver_solve.kai:428 (check_op_collisions). The rest is plan narration banned by CLAUDE.md.
  - Defence: 'ANALYSIS ONLY' is false: obl_is_collision feeds check_op_collisions, a compile error. The rest is L0/L2/lane-plan narration. The one durable point, keeping aliased instances distinct, is restated at lines 19-23.
- **Claim** (X-comments-history-21, C2-history, 11-17): L1/L2+/L0, 'lane-plan §C' plan labels
  - Evidence: keep: analysis only, rendered by --dump=evidence-obligations
  - Defence: Plan labels can go, but the dump invariant (no-supplier obligation, two aliases never fused) in 15-17 must stay.
- **Second judge** (remove, net 7, risk low): 'Analysis only' is false, since evidence_inject raises a compile error from this model. The rest is plan narration; the instance-identity invariant remains in the next paragraph.

### 570-602  net 20, risk low, bloated-comment
- **Claim** (P70-4, C3-bloat, 570-602): Three stacked comment blocks explain the same collision predicate, with fixture labels m7b_14/m8_* mixed in.
  - Evidence: Lines 570-578, 581-584 and 586-602 each restate 'op name declared by two or more effects and not disambiguated'. The durable facts (cross-effect and cross-instance cases) fit in about 10 lines.
  - Defence: Three blocks restate one predicate. The cross-effect, cross-instance and cell-alias invariants are worth keeping in about 11 lines; fixture labels and repetition can go.
- **Second judge** (remove, net 20, risk low): Merge the three blocks. Keep the two or more declaring effects condition, the cross-effect and cross-instance cases, that a backed effect is not a collision, and that cell aliases keep their tag.

## `stage2/compiler/evidence_inject.kai`

### 12-29  net 15, risk low, false-comment
- **Claim** (P70-7, C4-false-comment, 12-29): The header describes evidence-param metadata that types params as TyHandle, is consumed by an L3 flip and survives monomorphisation re-keyed by specialisation. None of that exists here. The section banner at 163 and the doc at 166 ('discharge-backed', 'the row demands') repeat the false claims.
  - Evidence: inject_evidence_params has one caller, dump_evidence_arity (line 228), which only takes list_length. The file has no re-keying code and no TyHandle. obls_to_params filters only collisions, over locally performed ops.
  - Defence: evidence_inject.kai has no TyHandle typing and no mono re-keying. inject_evidence_params feeds only the arity dump; the real frames are FnEvidenceFrame in effect_instance.kai. Keep a short note that the file also raises the collision error and dumps arity. The banner at 163 and the doc at 166 need the same correction.
- **Claim** (X-comments-history-22, C2-history, 14-29): L2/L3 plan narrative ('the L3 flip materialises it', lane-plan §A.1/§A.3)
  - Evidence: inject_evidence_params output is consumed only by the arity dump
  - Defence: inject_evidence_params is referenced only by its definition and the arity dump at :228; plan labels go, but keep that it is metadata only and injects nothing.
- **Second judge** (remove, net 15, risk low): The metadata carries no TyHandle types or mono re-keying, and only the arity dump consumes it. Replace with a short true description and reword the doc at line 166.

### 221-228  net 2, risk low, history-comment
- **Claim** (P70-13, C2-history, 221-228): The comments cite '(asu A.3)' and what 'L3 sizes its ABI against', which is plan and person narration.
  - Evidence: Only the definitions of the two metrics are durable. CLAUDE.md line 130 bans lane and plan references.
  - Defence: 'asu A.3' and 'L3 sizes its ABI' are plan narration. Keep one line defining each metric.
- **Second judge** (remove, net 2, risk low): Remove the '(asu A.3)' and L3 narration. Keep the distinction between row cardinality and locally performed instances.

## `stage2/compiler/evidence_scan.kai`

### 12-14  net 3, risk low, false-comment
- **Claim** (P70-14, C4-false-comment, 12-14): The header says the module holds an AST descent with one arm per ExprKind.
  - Evidence: The module has no such match. obl_handle_nodes (74-77) descends via xp_children, and the only kind matches are for EHandle.
  - Defence: The module has no per-ExprKind descent; it uses xp_children.
- **Second judge** (remove, net 3, risk low): The module has no per-ExprKind descent; it collects handle nodes through small helpers.

## `stage2/compiler/exhaust.kai`

### 317-406  net 6, risk low, restating-comment
- **Claim** (P70-22, C1-restates, 317-406): Private helpers carry #[doc] strings that only reword their names: xh_head (317), xk_eq (350), xk_has (382), xh_row_tail (394), xh_is_odd (400), xh_is_lit (406). xh_take and xh_drop at 481 and 487 have the same problem, covered by P70-21.
  - Evidence: For example 'True when `k` is one of `keys`.' over xk_has. None is pub, so the doc mandate does not apply.
  - Defence: The six cited docs are on private items, where no doc is mandated, and reword the names or the XHead type doc.
- **Second judge** (remove, net 6, risk low): These are private functions, so #[doc] is not mandatory, and each string only rewords the name.

## `stage2/compiler/fmt.kai`

### 3-14  net 11, risk low, false-comment
- **Claim** (P73-8, C4-false-comment, 3-14): The module header names walkers in `fmt_decl / fmt_effect` modules that do not exist; declarations and effects are formatted in this file. The rest repeats the line-1 doc and the code.
  - Evidence: ls stage2/compiler/fmt* gives fmt, fmt_attrs, fmt_expr, fmt_form, fmt_layout, fmt_shape and fmt_writer only.
  - Defence: There is no fmt_decl or fmt_effect module (ls stage2/compiler/fmt*). Line 1 #[doc] already gives the synopsis and the import-block rule is repeated on fmt_decls. A short corrected module map could be kept, which would lower the net.
- **Second judge** (remove, net 11, risk low): Names fmt_decl and fmt_effect walkers that are not where declarations are formatted. The rest repeats the line-1 doc and the code.

### 63-63  net 1, risk low, bloated-comment
- **Claim** (P73-9, C3-bloat, 63-63): The private comment repeats the #[doc] on the next line.
  - Evidence: Line 64 doc already says there is no source text to recover spellings from, on a single line.
  - Defence: The #[doc] on line 64 already says there is no source text to recover spellings from.
- **Second judge** (remove, net 1, risk low): Repeats the #[doc] on the next line.

### 111-125  net 8, risk low, history-comment
- **Claim** (P73-10, C2-history, 111-125): The comment narrates the old `decl_line(d) + 1` bound and the bug it caused. Only the two cases and why 0 (unbounded) is sound need to stay.
  - Evidence: `so the old decl_line(d) + 1 bound missed it and the comment demoted to leading-position on re-format`.
  - Defence: Lines 120-123 narrate the old decl_line(d)+1 bound. The invariant (last decl uses 0, unbounded, because no code follows and a trailing comment can sit below decl_line) must be kept in the trimmed form.
- **Claim** (X-comments-history-27, C2-history, 120-122): 'the old decl_line(d) + 1 bound missed it'
  - Evidence: describes a fixed bug
  - Defence: Drop 'the old bound missed it'; keep why a trailing comment can sit below decl_line(d).
- **Second judge** (remove, net 8, risk low): Remove the old-bound bug story. Keep the two cases and why the unbounded 0 is sound for the last declaration.

### 216-222  net 5, risk low, false-comment
- **Claim** (P73-12, C4-false-comment, 216-222): Line 216 is cut off at `or` with the second form missing. Lines 219-222 restate the DConst arm and narrate a 'dedicated fmt arm'.
  - Evidence: `# `[pub] axiom name[tparams](params) : T / row` or` is followed directly by `DAxiom(...)`. The full sentence exists at lines 364-365.
  - Defence: Line 216 ends in a dangling 'or'; the full form is on fmt_axiom_decl. The DConst comment is also stale: it says the body goes through fmt_expr, but fmt_const_decl calls fmt_assign_body.
- **Second judge** (remove, net 5, risk low): Line 216 is truncated and lines 219-222 restate the DConst arm.

### 353-353  net 1, risk low, restating-comment
- **Claim** (P73-13, C1-restates, 353-353): Comment restates the signature of fmt_const_decl.
  - Evidence: `# Format a `[pub] const NAME : T = body` declaration.` directly above `fn fmt_const_decl(is_pub, name, ty, body, s)`.
  - Defence: The comment (line 353; line 354 is the fn) restates the function name and signature. The function is private, so no doc rule protects it.
- **Second judge** (remove, net 1, risk low): Restates the function name and signature.

### 808-810  net 2, risk low, false-comment
- **Claim** (P73-17, C4-false-comment, 808-810): Lines 808-810 say any one-member sum keeps its leading bar. The code and the comment at 814-815 say only a lone nullary variant does.
  - Evidence: fmt_sum_needs_bar matches only `[Var(_, [], _, _)]`; `= X(T)` gets no bar.
  - Defence: 'A one-member sum keeps its leading bar' is wrong: fmt_sum_needs_bar matches only a lone nullary variant, as lines 814-815 say. The first sentence on line 808 is true and should stay.
- **Second judge** (remove, net 2, risk low): Only a lone nullary variant needs the bar, not any one-member sum; the comment at 814-815 is the correct one.

## `stage2/compiler/fmt_expr.kai`

### 148-149  net 2, risk low, false-comment
- **Claim** (P73-19, C4-false-comment, 148-149): The `fn decls` banner heads fmt_bool_text and the call and expression printers; no function declarations are formatted there.
  - Evidence: After line 148 come fmt_bool_text, fmt_call_form, fmt_coalesce and others. fn declarations are formatted in fmt.kai.
  - Defence: The 'fn decls' banner heads bool text and call printers; no declaration printer follows.
- **Second judge** (remove, net 2, risk low): The 'fn decls' banner heads expression printers.

### 316-319  net 4, risk low, bloated-comment
- **Claim** (P73-20, C3-bloat, 316-319): Repeats the handle-syntax comment already on fmt_handle.
  - Evidence: Lines 22-25 give the same shape and the same optional-parts sentence.
  - Defence: Same content as the comment on fmt_handle (lines 22-25); the clause-block detail is visible in that function.
- **Second judge** (remove, net 4, risk low): Duplicates the syntax comment on fmt_handle.

### 1087-1088  net 1, risk low, false-comment
- **Claim** (P73-24, C4-false-comment, 1087-1088): Points to a `Stmt definition near line 1460`, which is not where it is.
  - Evidence: This file has 1147 lines and Stmt is declared in the AST modules.
  - Defence: The file has 1147 lines and line 1460 does not exist; Stmt is not defined here.
- **Second judge** (remove, net 1, risk low): The line-number pointer is stale; keep '`a[i] := v` indexed write'.

### 1122-1123  net 2, risk low, false-comment
- **Claim** (P73-25, C4-false-comment, 1122-1123): Orphaned `patterns` banner sits above the pipe-chain printer.
  - Evidence: Only fmt_pipes and fmt_stage follow; pattern printing is fmt_pat in fmt_form.
  - Defence: A 'patterns' banner heads only the pipe-chain printers.
- **Second judge** (remove, net 2, risk low): The 'patterns' banner sits above the pipe-chain printer.

## `stage2/compiler/fmt_form.kai`

### 348-348  net 1, risk low, false-comment
- **Claim** (P76-2, C4-false-comment, 348-348): Orphan section banner `# ---- pipes ----` at end of file with no code after it.
  - Evidence: Line 348 is the last line of the file; the section it heads is not in this file.
  - Defence: The `# ---- pipes ----` banner is the last line of the file and heads nothing.
- **Second judge** (remove, net 1, risk low): Banner at end of file with no code after it.

## `stage2/compiler/fmt_shape.kai`

### 555-563  net 4, risk low, bloated-comment
- **Claim** (P76-10, C3-bloat, 555-563): Ten-line comment above stmts_trailing_limit that points at another file's private decls_trailing_limit for rationale and partly repeats the #[doc] on line 565.
  - Evidence: Only the `last_limit == 0` fallback to stmt_line+1 is extra information; decls_trailing_limit is private in fmt.kai.
  - Defence: Only partly removable. The last_limit == 0 fallback and its consequence (multi-line trailing comments on a tail-less block are demoted) is a real trap that the #[doc] omits. The rest can be condensed, keeping that part.
- **Second judge** (remove, net 5, risk low): Keep the meaning of last_limit > 0 and == 0, including the fallback of stmt_line + 1. Drop the cross-file pointer and the repetition of the doc.

### 638-643  net 3, risk low, false-comment
- **Claim** (P76-11, C4-false-comment, 638-643): Comment contrasts with `unit_expr_display`, a function that does not exist.
  - Evidence: grep for unit_expr_display in stage2 finds only this comment (line 639).
  - Defence: A grep of stage0, stage1, stage2, tools and stdlib finds unit_expr_display only in this comment. Keep the statement that the parser accepts only *, / and + so output re-parses.
- **Second judge** (remove, net 5, risk low): unit_expr_display does not exist, and the #[doc] already states the explicit operators.

### 752-756  net 1, risk low, false-comment
- **Claim** (P76-12, C4-false-comment, 752-756): Comment says the decoder mirrors `regex_pattern_to_kai_str_body` in the sigil parser; no such symbol exists.
  - Evidence: grep for regex_pattern_to_kai_str_body in stage2 finds only this comment (line 753).
  - Defence: regex_pattern_to_kai_str_body does not exist in stage2; the encoder is parse_regex_sigil in parse_lexical.kai. The decoding rule and the empty-string-on-malformed contract must stay.
- **Second judge** (remove, net 3, risk low): regex_pattern_to_kai_str_body does not exist. Keep the quote stripping, the unescaping and the empty result on a malformed span.

## `stage2/compiler/fmt_writer.kai`

### 10-14  net 5, risk low, history-comment
- **Claim** (P76-15, C2-history, 10-14): Header argues the module placement in terms of branchiness and keeping 'one cohesive A-grade module' (a code-metrics score).
  - Evidence: Design debate about a metrics grade; it says nothing about the behaviour of the code.
  - Defence: The rationale is about reaching an A code-metrics grade. CLAUDE.md:105-108 now says A is not a goal. No invariant about the code is stated.
- **Second judge** (remove, net 5, risk low): Module placement is argued from a code-metrics grade and states no invariant.

### 31-34  net 4, risk low, false-comment
- **Claim** (P76-14, C4-false-comment, 31-34): Orphan field description floating after the Cmt type, repeating the doc on line 27.
  - Evidence: Lines 31-33 sit after the declaration they describe and are followed by the unrelated FmtSt comment.
  - Defence: Orphan field note after the type. The #[doc] on line 27 already lists the same four fields.
- **Second judge** (remove, net 4, risk low): Orphaned field list that repeats the doc on Cmt.

### 466-467  net 1, risk low, false-comment
- **Claim** (P76-22, C4-false-comment, 466-467): Comment says kaikai-minimal lacks multi-return, so a record wraps the tuple.
  - Evidence: The same file uses 3-tuples ([(Int, Int, String)], lines 68 and 575-592).
  - Defence: The missing-multi-return justification is stale, since this file uses 3-tuples. Keep a one-line 'Result of scanning one gap'; the record type itself stays.
- **Second judge** (remove, net 1, risk low): The kaikai-minimal multi-return justification is stale; keep 'Result of scanning one gap'.

### 499-507  net 4, risk low, bloated-comment
- **Claim** (P76-23, C3-bloat, 499-507): Nine lines of design reasoning for why trailing-ness is read from source rather than tracked through tokens.
  - Evidence: The durable fact fits in about three lines: TkNewline holds its `\n` inside the token span, so read back through the source.
  - Defence: Condense only. The definition of trailing and the trap (TkNewline holds its newline inside the token span, so a gap-local flag misclassifies) must stay.
- **Second judge** (remove, net 4, risk low): Condense, keeping the trap that TkNewline consumes its newline, so a gap-local flag would misclassify comments.

## `stage2/compiler/fnreg.kai`

### 22-25  net 3, risk low, false-comment
- **Claim** (P79-1, C4-false-comment, 22-25): The header says the bundle order is infer, fnreg, unbox, main, that fnreg imports `infer` for Use/unit_canon and has zero upward references.
  - Evidence: There is no `import compiler.infer`. Lines 27-45 import 19 modules, including infer_glue, infer_env, infer_unit_tables, infer_state and infer_env_exhaust.
  - Defence: Read the header and imports: there is no `import compiler.infer`. fnreg imports infer_glue, infer_env, infer_state, infer_env_exhaust and others, and fnreg reaches home_dup through infer_state. The 'bundle order' and 'zero upward references' text is stale and states no invariant.
- **Second judge** (remove, net 4, risk low): fnreg does not import infer (it imports infer_glue, infer_env and others), so the bundle-order paragraph is wrong.

### 47-70  net 10, risk low, false-comment
- **Claim** (P79-2, C4-false-comment, 47-70): The EFn description (module of origin, 'the fourth slot') sits above UFnSig. It gives `US(param_tys, ret_ty, raw_mask)` and ends with 'no effect row' as a global gate.
  - Evidence: UFnSig is declared at line 71 and EFn at line 80. Lines 133-135 say an effect row does not exclude a fn, and classify_unbox_sig never tests `row` for emptiness. The raw-mask paragraph is the part to keep.
  - Defence: False parts: 'AT LEAST ONE raw parameter' (a scalar return with an all-false mask also classifies, lines 219-221) and 'no effect row' as a gate (lines 133-135 say the opposite). The module-of-origin and raw_mask facts are real; move them, shortened, onto EFn and UFnSig rather than deleting them.
- **Second judge** (remove, net 10, risk low): Move the module-origin fact to EFn and condense the UFnSig text, keeping the raw_mask and param_tys semantics. The 'no effect row' gate is false.

### 73-79  net 3, risk low, history-comment
- **Claim** (P79-3, C2-history, 73-79): The EFn comment narrates the failure the former name plus module_origin pair covered with a first-match fallback.
  - Evidence: Lines 76-78 describe a removed design. The current facts are that the id is the identity and the name is for emission only.
  - Defence: The live invariant is that the id is the identity and the name is only for emission, which must stay. The sentence about the former name plus module_origin fallback is narrative about a removed design.
- **Second judge** (remove, net 3, risk low): Keep that SymId/FnId is the identity and the name is only emitted text, never a key. Drop the story of the old fallback.

### 82-98  net 17, risk low, false-comment
- **Claim** (P79-4, C4-false-comment, 82-98): Orphaned comment blocks about a variant payload type list, variant tags and an arity helper. None of them has a declaration.
  - Evidence: The next declaration after them is fn_emit_name at lines 99-102. No payload list, user_variant_tag_base or arity helper is declared in this file.
  - Defence: No declaration follows either block. It is also wrong: it says user variant tags start at 11, while user_variant_tag_base() in emit_shared_syms.kai:287 returns 12. The topic is covered by that function's doc.
- **Claim** (X-comments-history-15, C4-false-comment, 92-94): 'Today the matcher still routes through strcmp on the variant name'
  - Evidence: the only strcmp hit in stage2/compiler is this comment
  - Defence: stage2 C output compares ->variant_tag (kir_c_ops_cons.kai:288); name strcmp survives only in stage0/emit.c:1127 and in kaix_is_variant, which no stage2 compiler source references.
- **Second judge** (remove, net 17, risk low): Orphaned comments with no declarations under them.

### 125-143  net 6, risk low, false-comment
- **Claim** (P79-5, C4-false-comment, 125-143): The classify_unbox_sig comment says every param and return must be in {Int,Bool,Char,Real}, that extern shims are excluded, and that non-primitive params are not classified.
  - Evidence: Line 160 admits externs with a raw entry. Lines 219-221 classify when any param or the return is scalar, so signatures are mixed. ty_is_unboxable_t also accepts Byte, the fixed widths, Int128 and Handle.
  - Defence: Stale against the code: externs with a raw entry pass (line 160), signatures are mixed, and ty_is_unboxable_t admits Byte, fixed widths, Int128 and Handle. Keep the effect-row paragraph, the monomorphic-spec note and the handler exclusion.
- **Second judge** (remove, net 8, risk low): A scalar param or scalar return is enough, and externs with a raw entry qualify. Rewrite briefly, keeping the true exclusions and the effect-row note.

### 183-190  net 7, risk low, history-comment
- **Claim** (P79-6, C2-history, 183-190): The lambda bound carries an incident narrative: original repro, 'was wrongly believed safe', breaking tier1 and fixture names.
  - Evidence: The durable reason (a lambda capturing a raw param reads a boxed name that does not exist) is already stated at lines 174-181.
  - Defence: Lines 174-182 already give the trap, including that all-raw signatures are affected too. The rest is repro history and fixture names, which the repo CLAUDE.md bans.
- **Second judge** (remove, net 8, risk low): Incident narrative. The capture-array trap is already explained in lines 173-182.

### 194-218  net 16, risk low, bloated-comment
- **Claim** (P79-7, C3-bloat, 194-218): Long rationale for the scalar-return branch, with release numbers, callgrind percentages and the reasoning repeated twice.
  - Evidence: 'the mismatch that broke v0.85/0.86 releases' and '~5% of the rb-tree bench under callgrind' are history. The facts to keep are that a scalar return qualifies at any arity and that the boxed shim wraps it.
  - Defence: Release numbers and callgrind figures are history. Keep a few lines: a scalar return qualifies at any arity, and a raw return needs the boxed shim because the impl table calls every entry as KaiValue*.
- **Second judge** (remove, net 16, risk low): Keep that a scalar param or return qualifies at any arity, and that a raw-return impl needs the boxed shim in the impl table. Drop releases and callgrind figures.

### 363-366  net 4, risk low, false-comment
- **Claim** (P79-10, C4-false-comment, 363-366): Comment describing an ambiguous bare-name pair and the functions that build and consume it. None of these exist.
  - Evidence: grep for find_ambig_efns, report_ambig_efns and is_ambig_name across stage2/compiler matches only this comment.
  - Defence: find_ambig_efns, report_ambig_efns and is_ambig_name appear only in this comment and in an old lane doc. No code defines them.
- **Second judge** (remove, net 4, risk low): Describes a type and functions that do not exist here.

### 447-457  net 11, risk low, false-comment
- **Claim** (P79-13, C4-false-comment, 447-457): Two orphaned comments, on extracting an FFI C symbol and on collecting zero-arg consts for the const desugar. Neither function follows.
  - Evidence: Line 458 starts string_starts_with_q, which is unrelated to both.
  - Defence: Both comments describe functions that are not there; the next declaration is string_starts_with_q. The extern-symbol and const-desugar topics document nothing at this site.
- **Second judge** (remove, net 11, risk low): Two orphaned comments; the function that follows is string_starts_with_q.

### 565-568  net 4, risk low, false-comment
- **Claim** (P79-17, C4-false-comment, 565-568): Orphaned comment about resolving a row label list under a tparam binding.
  - Evidence: The next declaration is param_ty. No binding-aware row label resolver exists in the file.
  - Defence: The comment is followed by param_ty; no binding-aware row label resolver exists in the file.
- **Second judge** (remove, net 4, risk low): Orphaned; the function that follows is param_ty.

### 577-578  net 2, risk low, false-comment
- **Claim** (P79-18, C4-false-comment, 577-578): Orphaned comment about extracting a declared signature.
  - Evidence: It is followed by ty_is_unboxable_t, not by a signature extractor.
  - Defence: Orphaned: no signature extractor follows, only ty_is_unboxable_t.
- **Second judge** (remove, net 2, risk low): Orphaned: it sits above ty_is_unboxable_t, which extracts no signature.

### 651-652  net 2, risk low, false-comment
- **Claim** (P79-19, C4-false-comment, 651-652): Trailing orphaned comment about finding the last-use record.
  - Evidence: The file ends right after it. The function is last_use_for in perceus_reads.kai.
  - Defence: These are the last two lines of the file, with no declaration after them.
- **Second judge** (remove, net 2, risk low): Trailing orphan above an unrelated section.

## `stage2/compiler/home_dup.kai`

### 4-10  net 2, risk low, history-comment
- **Claim** (P79-28, C2-history, 4-10): The module doc opens by describing how the registries used to be keyed by spelling alone and what broke.
  - Evidence: 'Four registries were built on the spelling alone, first entry winning' describes the previous design. Lines 12-17 state the current rule.
  - Defence: Only 'Four registries were built...' is history. 'Keyed bare, such a registry either loses a declaration silently or rejects a legitimate one' is the reason for the module and should stay, so the net saving is smaller than claimed. It is inside #[doc].
- **Second judge** (remove, net 4, risk low): Shrink the past-tense opening to about two lines. Keep that bare-name keying silently drops one declaration or rejects a legitimate one.

## `stage2/compiler/impl_identity.kai`

### 357-366  net 6, risk low, bloated-comment
- **Claim** (P79-34, C3-bloat, 357-366): A mid-file essay on the lookup index, repeating what ii_fill (lines 410-412) and build_impl_index's doc already say.
  - Evidence: The one invariant to keep, that bucket order mirrors reg.impls, is stated again at lines 406 and 410-412.
  - Defence: Bucket-order invariant is repeated in the ii_fill comment and build_impl_index doc. Keep two or three lines for why the index exists (linear scan per call site), which is only said here.
- **Second judge** (remove, net 8, risk low): The bucket-order invariant is already on build_impl_index and ii_fill. Keep about two lines of purpose.

### 377-379  net 1, risk low, false-comment
- **Claim** (P79-35, C4-false-comment, 377-379): The comment says stage1 supports only % and +, so no bit ops are possible here.
  - Evidence: stage2/compiler/real_lit.kai:45 uses bit_and and bit_ushr, and it is part of the same compiler that kaic1 builds. The sign-handling explanation should stay.
  - Defence: The sign explanation stays. 'stage1 supports only % and +, so no bit ops' is contradicted by real_lit.kai, which is in the same kaic1-built package and uses bit_and and bit_ushr.
- **Second judge** (remove, net 1, risk low): Keep the negative-hash normalisation. Drop the 'stage1 supports only % and +' clause, which is wrong as worded.

## `stage2/compiler/infer_apply.kai`

### 40-42  net 2, risk low, false-comment
- **Claim** (P82-5, C4-false-comment, 40-42): Comment is a truncated fragment and claims unit_canon gets empty alias and tparam contexts here.
  - Evidence: Line 43 calls unit_canon(u) with a single argument, and its signature (infer_unit_tables.kai:356) takes no contexts.
  - Defence: The comment starts mid-sentence and mentions alias and tparam contexts, but unit_canon(u: UnitExprT) takes a single argument. Keep one line saying units are canonicalised so algebraically equal forms unify.
- **Second judge** (remove, net 2, risk low): Truncated, and unit_canon takes no alias or tparam contexts. Keep one line: canonicalised so equivalent units compare equal.

### 311-317  net 3, risk low, history-comment
- **Claim** (P82-7, C2-history, 311-317): Lane narration inside the non-divisible pivot comment.
  - Evidence: 'The lane fixtures don't exercise this path (every case the lane ships pivots with |k|=1)'. Keep the limitation and the reason for returning None.
  - Defence: The lane narration is history banned by CLAUDE.md. Keep the limitation (non-divisible pivot needs a fresh unit var and is refused) and the reason for returning None.
- **Claim** (X-comments-history-122, C2-history, 314-315): 'The lane fixtures don't exercise this path'
  - Evidence: lane narrative
  - Defence: Lane fixture narrative; keep that the unexercised path refuses loudly.
- **Second judge** (remove, net 4, risk low): Keep that the fresh-unit-var rewrite is not implemented, so it fails loudly, plus the doc reference. Drop the lane and fixture narration.

### 504-523  net 13, risk low, false-comment
- **Claim** (P82-8, C4-false-comment, 504-523): A long design note (codename, debate about another walker) that says attribution is decl-local, with a missing origin falling to the target.
  - Evidence: partition_by_homes_walk (540-555) threads a running anchor, and decide_partition_home (diag_type_text.kai:1035-1042) gives a decl with no origin slot the previous anchor, so the rule is not static and decl-local. A few lines stating the real rule are enough.
  - Defence: The comment says attribution is decl-local with a missing origin going to the target. decide_partition_home sends slotless decls to the running anchor, so that is only partly true. The accurate rule is already stated at diag_type_text.kai above decide_partition_home. The one real trap, not reusing imports_home_anchors (modules_homes.kai, which back-propagates homes), deserves a short line. The #[doc] stays.
- **Second judge** (remove, net 15, risk low): The walk threads a running anchor, so a decl with no origin inherits it; the decl-local, fall-to-target claim is wrong. Keep about four lines on bucketing and order.

## `stage2/compiler/infer_arms_vec.kai`

### 178-179  net 2, risk low, false-comment
- **Claim** (P82-12, C4-false-comment, 178-179): Comment justifies BlockTail with 'kaikai-minimal has no tuples'.
  - Evidence: This file matches on a tuple at line 334-335 and import_uses.kai returns (FileImports, ScanKind). BlockTail has its own required #[doc].
  - Defence: The justification is stale: this same file matches on a tuple (arm_head_eq). BlockTail keeps its own #[doc]. docs/kaikai-minimal.md still says there are no tuples, but stage2 source evidently uses them.
- **Second judge** (remove, net 2, risk low): Tuples are used in stage2 (for example [(Int, Int)]), and the #[doc] is already there.

### 254-267  net 8, risk low, history-comment
- **Claim** (P82-13, C2-history, 254-267): Essay that describes the behaviour before the check existed as current.
  - Evidence: 'Today the language accepts; the user's intent ... is silently dropped', but check_arms_redundancy makes it an error. It also has the garbled 'Some(x) vs Some(y) is shape 2'.
  - Defence: The comment describes pre-check behaviour as current. Keep the scope facts: the check is syntactic, does not recurse into variant payloads, and constructor repeats are handled by check_arms_ctor_repeats.
- **Second judge** (remove, net 9, risk low): Keep that the check is syntactic, payloads are not compared, catch-all makes later arms unreachable, and constructor repeats go to check_arms_ctor_repeats.

### 673-676  net 4, risk low, false-comment
- **Claim** (P82-18, C4-false-comment, 673-676): Orphaned 'Fix B helper' comment about list element checking and Byte retagging.
  - Evidence: It sits above ty_is_vec_head, which only tests whether the type head is Vec.
  - Defence: The comment describes list element checking and Byte retagging, but it sits above ty_is_vec_head, which only tests the type head. It is left over from the extraction into infer (git log -S).
- **Second judge** (remove, net 4, risk low): Orphaned over ty_is_vec_head, which walks no list elements.

## `stage2/compiler/infer_call_labels.kai`

### 211-225  net 1, risk low, false-comment
- **Claim** (P85-20, C4-false-comment, 211-225): The comments on the setters are wrong or misplaced. Line 211 says 'push / pop / read' over a setter only. Line 215 (handler op-clause body) sits on st_set_home but describes st_set_in_clause. Lines 222-224 (return type for `e!`) sit on st_set_refine_ctx but describe st_set_ret_ty. Move them.
  - Evidence: st_set_home sets `home`, st_set_in_clause (219) sets `in_clause`, st_set_refine_ctx sets `refine_ctx`, and st_set_ret_ty (229) sets `ret_ty`.
  - Defence: The comments are misplaced as claimed. The invariant that ret_ty is cleared inside closures is real (infer_forms:250 does it), so move it to st_set_ret_ty and the op-clause comment to st_set_in_clause rather than delete them.
- **Second judge** (remove, net 1, risk low): Drop 'push / pop / read' and move the other two comments to st_set_in_clause and st_set_ret_ty. Keep the reason synth_lambda clears ret_ty.

### 415-423  net 7, risk low, false-comment
- **Claim** (P85-22, C4-false-comment, 415-423): An orphaned comment about augmenting the 'type mismatch in function call' diagnostic (with a 'Template 1' plan label) sits on `callee_display_name`, which only extracts a name.
  - Evidence: The augmentation is in st_unify_call, whose own comment at infer_instantiate.kai:698-702 already says it.
  - Defence: The augmentation is described on st_unify_call in infer_instantiate. Only a short note on why the name is optional is worth keeping on callee_display_name.
- **Second judge** (remove, net 8, risk low): Describes the diagnostic augmentation, not this name extractor. The Template 1 wrapper in infer_instantiate has its own comment.

### 622-624  net 3, risk low, false-comment
- **Claim** (P85-24, C4-false-comment, 622-624): A comment about adding fn parameters to the type environment sits on the type `InferredParams`, away from the function it describes.
  - Evidence: The adding is done by add_infer_params and add_infer_params_with_binds in other modules. Only a type follows here.
  - Defence: The adding happens in add_infer_params (infer_instantiate:1005) and add_infer_params_with_binds (infer_env_schemes:670). The only residue is that InferredParams carries types and no exprs, which the type itself shows. No invariant.
- **Second judge** (remove, net 3, risk low): Sits on a result type, not on the parameter-adding function.

## `stage2/compiler/infer_calls.kai`

### 410-412  net 3, risk low, false-comment
- **Claim** (P85-25, C4-false-comment, 410-412): A comment about an unlowered `@x` in a const initialiser sits on `stage_hinted_call`, which does not handle that case.
  - Evidence: stage_hinted_call only runs st_unify_call and then stage_container_hint. `@` is handled by the MkDeref arm of synth_call_site.
  - Defence: stage_hinted_call does not handle '@'. The MkDeref arm goes to synth_ref_op, which reports '`@` reads a `Ref`' and not a missing method, so the comment is stale as well as misplaced.
- **Second judge** (remove, net 3, risk low): stage_hinted_call only unifies a call and stages a container hint; it does not handle an unlowered @x.

## `stage2/compiler/infer_clause_holes.kai`

### 75-81  net 7, risk low, false-comment
- **Claim** (P85-26, C4-false-comment, 75-81): A comment about typing handler clauses sits on the type ClausesTyped. It says clause arity validation is a separate task still to be done.
  - Evidence: The clause typing is check_clauses_types (infer_synth.kai:990), and check_clause_arity exists in this same file at line 216.
  - Defence: The comment sits on ClausesTyped, and 'arity validation is a separate task' is false: check_clause_arity exists and check_op_clause calls it. The resume-is-last convention is restated in check_clause_arity's comment.
- **Second judge** (remove, net 7, risk low): Sits on a type, and clause arity is already validated by check_clause_arity.

### 261-280  net 10, risk low, false-comment
- **Claim** (P85-27, C4-false-comment, 261-280): The long description of label filtering sits on the type FilterResult, while the functions it documents are in another module. It also carries history wording ('no longer cross-pairs'). Move a condensed version.
  - Evidence: filter_labels_matching_res and filter_labels_loop are in infer_tparam_escape.kai (around lines 308-330), and label_args_dischargeable is at line 350 there.
  - Defence: Misplaced, but not to be deleted outright. The rule that the handler unifies (not just shape-checks) and binds only after the guard passes is an invariant. Condense it onto filter_labels_matching_res in infer_tparam_escape, which has no header comment; label_args_dischargeable covers only part of it.
- **Second judge** (remove, net 14, risk low): Move about five lines to filter_labels_matching_res in infer_tparam_escape: the handler is authoritative, guard before unify, no partial bindings.

### 434-436  net 3, risk low, false-comment
- **Claim** (P85-28, C4-false-comment, 434-436): The comment about coining constructor arguments is stranded above `mint_bigint_home`, merged with that function's own comment. It says the scheme is instantiated, which happens in constructor_mint_args elsewhere.
  - Evidence: Lines 438-439 describe mint_bigint_home. constructor_mint_args is at infer_tparam_escape.kai:548.
  - Defence: Lines 434-436 describe constructor_mint_args and constructor_mint_zip and restate what that code does. Lines 437-438 belong to mint_bigint_home and stay.
- **Second judge** (remove, net 3, risk low): Stranded above mint_bigint_home. Keep that function's own two lines.

### 659-659  net 1, risk low, restating-comment
- **Claim** (P85-29, C1-restates, 659-659): The private comment repeats the #[doc] on the next line.
  - Evidence: Both say that `recv.f(args)` on a receiver without field f reports the pipe form as the fix.
  - Defence: Private comment repeats the #[doc] on the next line, which stays.
- **Second judge** (remove, net 1, risk low): The #[doc] on the next line says the same.

### 877-887  net 6, risk low, false-comment
- **Claim** (P85-30, C4-false-comment, 877-887): A binop typing essay sits on the node builder `binop_root` and says `%` pins operands to Int. The '% result type' comment sits on `ty_is_var_head` instead of `fixed_mod_result`.
  - Evidence: binop_root only builds an EBinop node. fixed_mod_result (893-915) keeps the Byte, Int32, UInt32, UInt64 and Int128 widths, so operands are not pinned to Int.
  - Defence: binop_root only builds a node. '% pins operands to Int' is false (infer_ops binop_mod has protocol, generic and fixed-width paths, each documented there). Delete the essay and move the '% result type' comment to fixed_mod_result.
- **Second judge** (remove, net 6, risk low): '% pins operands to Int' contradicts fixed_mod_result. Move the two-line % comment down to fixed_mod_result.

## `stage2/compiler/infer_decl_check.kai`

### 86-90  net 4, risk low, false-comment
- **Claim** (P88-1, C4-false-comment, 86-90): Comment justifies `mo` as overriding the mo carried on the CS and avoiding threading it through '28' InferState constructors. The CS mo is always None, and the count is stale.
  - Evidence: All CS( constructions (infer_clause_holes:599, infer_env_schemes:771, infer_instantiate:1119/1216, infer_fuse_arith:852) pass None; line 91 discards it. `InferState {` occurs about 80 times. The 7th field of CallSite (infer_state.kai:509) is therefore dead (A1, outside these pages).
  - Defence: All CS( constructions in infer_*.kai pass None and resolve_callsites discards the field. The '28' count is stale. Keep one line saying the instance is tagged with the enclosing decl's module_origin.
- **Second judge** (remove, net 4, risk low): Every CS is built with mo None, so there is nothing to override. One line is enough: the enclosing decl's module origin is stamped here.

### 1455-1460  net 4, risk low, history-comment
- **Claim** (P88-7, C2-history, 1455-1460): Comment narrates a past bug ('previously accepted, then segfaulted', 'this added pass').
  - Evidence: Durable fact: every label in main's declared row needs an emit_main_wrapper default handler. Two lines suffice.
  - Defence: Narrates a past segfault. The invariant (every label main declares needs an emit_main_wrapper default handler) fits in two lines.
- **Second judge** (remove, net 4, risk low): Keep the invariant: every label in main's row needs a default handler, or none is installed before kai_main.

## `stage2/compiler/infer_dump.kai`

### 145-150  net 4, risk medium, false-comment
- **Claim** (P88-12, C4-false-comment, 145-150): Says stage1 cannot compile pattern matching in inline lambdas, so every iteration in this dumper uses explicit recursive helpers.
  - Evidence: The same file uses lambdas with each/filter (lines 408, 417, 434, 506, 544, 555), and sibling modules bind match patterns inside lambdas (infer_decl_check.kai:70-72, 507-510, 1246-1248).
  - Defence: Sibling compiler modules use match with pattern bindings inside lambdas, including outer captures (report_partial_effects), and those build today. The stated limitation no longer constrains this code.
- **Second judge** (remove, net 4, risk medium): The file does use inline lambdas, so 'every iteration' is wrong. Keep the stage1 trap in two lines, since KAIC_BOOT=kaic1 still builds stage2.

### 315-320  net 4, risk low, history-comment
- **Claim** (P88-14, C2-history, 315-320): Comment uses the release codename and 'legacy behaviour before core became implicit'.
  - Evidence: Durable fact: only root-module decls are dumped, core and imports are skipped.
  - Defence: Codename and legacy narrative. Keep two lines saying that only root-module decls are dumped.
- **Second judge** (remove, net 5, risk low): One line suffices: dump only decls authored in the root file.

### 389-392  net 4, risk low, history-comment
- **Claim** (P88-15, C2-history, 389-392): Banner carries lane labels and line ranges of a former main.kai ('L7', 'main.kai 33266-34037', 'emit_c lane').
  - Evidence: It describes the file split, not current code.
  - Defence: Banner with a lane label and line ranges of a former main.kai; no invariant.
- **Second judge** (remove, net 4, risk low): Banner of lane labels and line ranges in a file that no longer matches them.

### 421-425  net 2, risk low, history-comment
- **Claim** (P88-16, C2-history, 421-425): Comment is plan narration: 'before the unifier reshape consumes it'.
  - Evidence: The current behaviour (print per-fn body intervals) fits in three lines.
  - Defence: Plan narration about a unifier reshape. What it prints can be said in three lines.
- **Second judge** (remove, net 4, risk low): Plan narration above a function that already has a #[doc].

### 428-432  net 3, risk low, history-comment
- **Claim** (P88-17, C2-history, 428-432): Comment narrates the 'pre-Hanga shape' and '~320 lines' explosion.
  - Evidence: Durable fact: keep only root-module decls.
  - Defence: History with a codename. The only durable fact is the root-module filter.
- **Second judge** (remove, net 4, risk low): Keep one line on filtering to root-file decls.

### 561-562  net 2, risk low, restating-comment
- **Claim** (P88-18, C1-restates, 561-562): Private comment restates the #[doc] on the next line.
  - Evidence: Line 563: 'surface spelling of a hole kind (`?`, `?name`, `todo!`)'.
  - Defence: Private comment repeating the #[doc] below; the 'used by --holes and --strict-holes' note is findable by grep.
- **Second judge** (remove, net 2, risk low): The #[doc] gives the same spellings.

## `stage2/compiler/infer_env.kai`

### 142-151  net 6, risk low, history-comment
- **Claim** (X-comments-history-19, C2-history, 142-151): Describes the old O(n) scan and 'this lane touches only infer.kai' (also cites absent desugar.kai)
  - Evidence: keep: one-pass table eff -> extern-handlerable default ops
  - Defence: Old-scan complexity and lane note; keep the table description and the None-means-empty rule.
- **Claim** (P88-20, C2-history, 143-151): Comment narrates what the coverage walk 'used to call' and 'this lane touches only infer.kai', naming a function that no longer exists.
  - Evidence: grep finds effect_default_op_names only in this comment and the one at line 169.
  - Defence: effect_default_op_names no longer exists and the lane narrative is banned. Keep about three lines: one walk, lookup per use site, absent effect gives [].
- **Second judge** (remove, net 8, risk low): Keep two lines: a one-pass table of each effect's default ops, where an absent effect means [].

### 169-171  net 2, risk low, false-comment
- **Claim** (P88-21, C4-false-comment, 169-171): Contract is defined by reference to the nonexistent effect_default_op_names.
  - Evidence: Only fact to keep: an effect with no table entry returns [].
  - Defence: Defines the contract by a function that no longer exists. One line suffices.
- **Second judge** (remove, net 2, risk low): Refers to a function that does not exist. One line: an effect with no entry yields [].

### 243-258  net 13, risk low, false-comment
- **Claim** (P88-23, C4-false-comment, 243-258): Orphaned block describing the `unions` and `head_owners` fields, sitting above CtorEntry. It also claims dump_typed does not run build_head_owner_map.
  - Evidence: The next declaration is CtorEntry (262-264). --dump-typed reads the driver's typed program, whose front end calls build_head_owner_map (driver_front.kai:739).
  - Defence: Describes TyEnv fields but sits above CtorEntry (lines 259-261 belong to CtorEntry and stay). The dump_typed claim is stale since typer_in builds head_owners. TyEnv, in infer_row_kinds.kai, has no comment on unions or head_owners, so move about 2-3 lines there.
- **Second judge** (remove, net 13, risk low): Orphaned above CtorEntry. Keep about three lines on unions and head_owners at the fields they describe.

### 526-527  net 2, risk low, false-comment
- **Claim** (P88-28, C4-false-comment, 526-527): Comment says 'Resolve a TypeExpr under a mapping ... for now' on the TPBind type; no resolver follows.
  - Evidence: Line 529 declares `type TPBind`, already covered by its #[doc].
  - Defence: Describes a resolver that is not there ('for now'); the #[doc] on TPBind covers the type.
- **Second judge** (remove, net 2, risk low): No resolver follows; the #[doc] describes TPBind.

## `stage2/compiler/infer_env_exhaust.kai`

### 123-133  net 9, risk low, false-comment
- **Claim** (P91-1, C4-false-comment, 123-133): This comment describes build_ty_env_module and the unions fold, neither of which is in this file. It says unions are not part of ModuleEnvDelta and compares against a 'monolithic builder' under 'scope A'.
  - Evidence: build_ty_env_module is at infer_env_schemes.kai:539. ModuleEnvDelta in diag_type_text.kai has a `unions: [UnionInfo]` field, which contradicts lines 132-133. build_ty_env calls build_ty_env_module, so there is no separate monolithic builder. Lines 117-121 about the seed stay.
  - Defence: Read the range, build_ty_env_module, build_ty_env and ModuleEnvDelta. build_ty_env calls build_ty_env_module, so no monolithic builder exists. ModuleEnvDelta has a `unions` field, contradicting 'not part of it'. Only the fact that unions is collected once over the whole program is worth about 2 lines.
- **Second judge** (remove, net 11, risk low): Describes build_ty_env_module and the unions fold, which live in infer_env_schemes, in plan terms.

### 955-963  net 2, risk low, false-comment
- **Claim** (P91-2, C4-false-comment, 955-963): The ResolvedCS description sits above RowBind, with the RowBind doc between it and ResolvedCS. It calls [UnitExprT] 'trailing' although three fields follow it, and ends with a 'Hanga Roa note' plan pointer (C2).
  - Evidence: Line 966 declares RowBind; line 972 is RCS(SymId, Int, Int, [Ty], [UnitExprT], [RowBind], Option[String], SymId). Move to line 969 and drop lines 962-963.
  - Defence: Move and reword, do not delete: the description of units and mo is live but sits above RowBind. 'Trailing [UnitExprT]' is wrong (three fields follow) and the Hanga Roa note is a plan pointer.
- **Second judge** (remove, net 6, risk low): Move about two lines to ResolvedCS, keeping that units distinguish specialisations. Drop the 'trailing' claim and the plan pointer.

### 1044-1052  net 2, risk low, history-comment
- **Claim** (P91-4, C2-history, 1044-1052): TypedDecl field comments carry plan labels (T1, T2, T4, T5) and narrate the aggregation.
  - Evidence: 'per-decl collected diagnostics (T1, T2, T4, T5)'. The labels refer to nothing in the code; only the source-order fact needs to stay.
  - Defence: T1/T2/T4/T5 refer to nothing in the code. Keep the invariant that the lists are stored in source order and reversed again into TypedProgram.
- **Second judge** (remove, net 4, risk low): Keep the ordering note: per-decl source order, reversed again when TypedProgram is assembled.

## `stage2/compiler/infer_env_schemes.kai`

### 92-121  net 11, risk low, bloated-comment
- **Claim** (P91-11, C3-bloat, 92-121): A long essay inside scheme_of_variant repeats the row-kind slot story three times and narrates a past 'nominal Stream carrier' bug.
  - Evidence: Lines 98 and 119-120 are history. The facts to keep are that row-position tparams resolve as row vars, that rbinds reuse the mk_tpbinds ids, and that the head slot shares that row id.
  - Defence: Only the history and repetition can go. Keep the trap the code does not show: rbinds must reuse the mk_tpbinds ids, or a stray row name in type position becomes an ungeneralised var, and the head slot shares that row id.
- **Second judge** (remove, net 14, risk low): Keep about eight lines: a row-position tparam is a row var, rbinds reuse the tpbind ids, and the head slot threads the same row id.

### 310-317  net 8, risk low, false-comment
- **Claim** (P91-12, C4-false-comment, 310-317): The comment says fn_scheme_of_decl auto-collects undeclared lowercase names and appends them to the declared tparams. No such code is here.
  - Evidence: Line 321 is only `tbs_positional(tparams)`, a filter of non-row binders (type_text.kai:322). Implicit binders already arrive marked from resolve (resolve_program.kai:545 reads b.implicit).
  - Defence: The code below only calls tbs_positional(tparams), which filters non-row binders (type_text.kai:322). Nothing auto-collects lowercase names here; resolve reads b.implicit, so implicit binders arrive already marked.
- **Second judge** (remove, net 8, risk low): The code collects only row variables and the declared tparams; no implicit type tparams are appended here.

### 449-463  net 4, risk low, false-comment
- **Claim** (P91-14, C4-false-comment, 449-463): The documentation of add_effect_op_sigs_loop sits above op_row, which has no explanation of its spawn-only special case. It also carries history ('as before', 'not (yet)').
  - Evidence: Lines 464-471 are op_row. The per-op tparam and row-generic behaviour described is implemented at 474-514.
  - Defence: Move above add_effect_op_sigs_loop, do not delete the per-op type and row generics rationale. Drop 'as before' and the 'not (yet)' offset history. op_row's spawn-only case has no comment.
- **Second judge** (remove, net 8, risk low): Move a condensed version to add_effect_op_sigs_loop (effect and op tparams, disjoint ids, per-op rows) and note the spawn case on op_row.

### 779-793  net 3, risk low, false-comment
- **Claim** (P91-17, C4-false-comment, 779-793): The documentation of drain_deferred_fields ('Called by infer_decl after check_body_row') sits above presettle_lambda_tails, which runs ahead of the body-row check. It includes 'Tier 1 escape' plan narrative.
  - Evidence: The #[doc] at line 794 says 'ahead of the body-row check'. drain_deferred_fields is at line 862 with no header.
  - Defence: This documents drain_deferred_fields (line 861, no header) but sits above presettle_lambda_tails. Move it; keep the four receiver cases and drop the Tier 1 and OCaml narrative.
- **Second judge** (remove, net 8, risk low): Move to drain_deferred_fields, shrunk to the four receiver cases, without the Tier 1 narrative.

### 870-878  net 4, risk low, bloated-comment
- **Claim** (P91-18, C3-bloat, 870-878): The inline essay on pinning a free receiver repeats the header of pin_free_receiver_from_decl.
  - Evidence: Lines 896-905 state the same rule, its no-op cases and its soundness condition.
  - Copy that stays: stage2/compiler/infer_env_schemes.kai:896
  - Defence: Compared with the header at 896-905: the pinning rule and no-op cases repeat. The header lacks why the receiver is still free (st_add_label dedup) and that the row partition and mismatch diagnostic are untouched, so keep those.
- **Second judge** (remove, net 7, risk low): pin_free_receiver_from_decl's header covers it. Keep about two lines, including the st_add_label dedup cause.

## `stage2/compiler/infer_forms.kai`

### 90-91  net 2, risk low, restating-comment
- **Claim** (P91-28, C1-restates, 90-91): The # comment is repeated by the #[doc] directly below it.
  - Evidence: Line 92: 'The tails among `us` that the function types inside `tys` run through.' The only extra words are 'rows the lambda's own parameters introduced', which can go into the doc.
  - Defence: Repeats the #[doc] on line 92. Fold 'rows the lambda's own parameters introduced' into the doc.
- **Second judge** (remove, net 2, risk low): The #[doc] repeats it, and the function name already says the tails are parameter-owned.

### 223-231  net 7, risk low, false-comment
- **Claim** (P91-25, C4-false-comment, 223-231): The closure-capture comment refers to kai_alias_<a>_id, emit_closure_caps and emit_lam_cap_reads, none of which exist. It also narrates a past failure and sits on code that does no tagging.
  - Evidence: grep over stage2/compiler finds no emit_closure_caps, emit_lam_cap_reads or kai_alias_ outside this comment. The code below only snapshots and resets row state.
  - Defence: emit_closure_caps and emit_lam_cap_reads exist only in stage1, and the code below does no tagging. The __alias_id__ capture mechanism does still exist (kir.kai, emit_native_fx), so keep at most a 2-line note that tagging stays on across the lambda boundary.
- **Second judge** (remove, net 9, risk low): Names identifiers that do not exist and sits on code that does no tagging.

### 262-282  net 12, risk low, history-comment
- **Claim** (P91-26, C2-history, 262-282): Long narrative of earlier behaviour: the 'previous apply_labels call' and the lambda body that 'never reached that pass' and leaked Mutable.
  - Evidence: Only two facts are current: the row labels stay unapplied so unify_row sees TyVar payloads, and local Mutable is masked as for a fn decl.
  - Defence: Reword rather than delete: keep that labels stay unapplied so unify_row sees TyVar payloads (find_remove_label_tyvar_args exists), and that local Mutable is masked over the lambda's params and body.
- **Second judge** (remove, net 16, risk low): Keep about four lines: leave row labels raw so unify_row sees TyVar payloads, and mask local Mutable as infer_decl does.

### 291-298  net 4, risk low, history-comment
- **Claim** (P91-27, C2-history, 291-298): The open-row rationale is told as the history of what closed rows used to break.
  - Evidence: 'Closed rows pinned row-polymorphic call sites too eagerly ...'. The current rule is that lambdas carry an open row with a fresh tail so sibling arguments' rows can unify.
  - Defence: Keep the current rule (open row with a fresh tail so sibling arguments' rows unify); the account of what closed rows broke is history.
- **Second judge** (remove, net 5, risk low): Keep the invariant: a lambda row is open, so sibling argument rows can unify through the tail.

## `stage2/compiler/infer_fuse_arith.kai`

### 54-57  net 3, risk low, history-comment
- **Claim** (P94-2, C2-history, 54-57): The comment narrates the previous `st_unify_flow` call and its wrong argument order.
  - Evidence: '(the previous `st_unify_flow(rt, TyInt, ...)` passed args in the wrong order and reported ...)'. No such call exists. Lines 51-53 already give the reason for the targeted diagnostic.
  - Defence: Narrates a previous st_unify_flow call. The reason for the targeted diagnostic is in lines 51-53; keep that and drop the parenthesis, rewrapping the sentence.
- **Second judge** (remove, net 3, risk low): Keep the reason for the targeted diagnostic and drop the account of the old call.

### 1140-1144  net 5, risk low, restating-comment
- **Claim** (P94-8, C3-bloat, 1140-1144): Five comment lines over a one-line body repeat what the header above finalise_typed_expr and the code already say.
  - Evidence: The body is `finalise_kind_pats(s, inf_map_expr_kind(k, sub => finalise_typed_expr(s, sub)))`. The comment only explains that the closure recurses.
  - Defence: Restates the one-line body and the header above finalise_typed_expr. No invariant or trap that the code does not show.
- **Second judge** (remove, net 5, risk low): The five lines repeat the finalise_typed_expr header and the one-line body.

## `stage2/compiler/infer_handle_walk.kai`

### 193-199  net 7, risk low, false-comment
- **Claim** (P94-17, C4-false-comment, 193-199): An orphaned header describing the typing of test, bench and check bodies sits on test_block_kind, which only returns a kind name.
  - Evidence: The described behaviour is infer_test_body at infer_decl_check.kai:992.
  - Defence: Misplaced on test_block_kind, which only returns a kind name. The described behaviour belongs to infer_test_body (infer_decl_check.kai), which has no comment there, so moving the useful sentence about absorbing effects the way main does is an option.
- **Second judge** (remove, net 7, risk low): Orphan on test_block_kind; it describes infer_test_body in infer_decl_check.kai. The effect absorption is documented at test_non_absorbed_labels.

### 379-386  net 6, risk low, history-comment
- **Claim** (P94-18, C4-false-comment, 379-386): The allow-list comment says new helpers must be added 'here', carries 'today' and 'not yet wired up' narration, and names a TyBranded design that does not exist.
  - Evidence: The list is whatever known_fn_of accepts, defined in core_refs.kai:218-250. Any new KnownFn is exempted from the escape check automatically. TyBranded appears only in this comment.
  - Defence: The list is known_fn_of in core_refs.kai, so 'added here' is false and TyBranded is only a plan. Keep about two lines: the exemption is deliberately narrow (Fiber/Pid constructors), and every new KnownFn is exempted automatically.
- **Second judge** (remove, net 6, risk low): Drop the TyBranded and 'not yet' narration. Keep two lines: only known_fn_of helpers may return Fiber/Pid, and a new one must be registered there.

### 392-399  net 4, risk low, history-comment
- **Claim** (P94-20, C2-history, 392-399): Plan residue '(option (a))' and a description of the walker placed on `type HandleBreach`. It also omits the HBRec variant.
  - Evidence: The walker is ty_expr_find_handle and handle_walk at lines 622-671. The type below has three variants, including HBRec.
  - Defence: '(option (a))' and the walker description are residue on the type. Keep a shorter note on what HBDirect, HBSum and HBRec mean; the recursion guard is already explained at the walker.
- **Second judge** (remove, net 5, risk low): '(option (a))' and the walker description sit on the type. Keep about three lines on the variants, including HBRec.

### 934-941  net 5, risk low, false-comment
- **Claim** (P94-25, C4-false-comment, 934-941): The comment cites `emit_main_wrapper`, `default_shims_for` and a fixed list of default-handled effects. None of these drives the code.
  - Evidence: Neither function exists in stage2. label_absorbed (line 966) decides from effect_decl_default_all_extern on the declaration, plus State, Reader and Writer.
  - Defence: default_shims_for and emit_main_wrapper have no definition in stage2 (only stage1 and history), and label_absorbed decides from the declarations. Keep the reason: a label that is not absorbed must be rejected in main, or the program segfaults.
- **Second judge** (remove, net 6, risk low): The hardcoded list does not drive the code (label_absorbed does). Keep two lines: labels with no default handler are not absorbed, else the program segfaults.

### 973-974  net 1, risk low, false-comment
- **Claim** (P94-27, C4-false-comment, 973-974): Points to a long comment on a 'legacy' `is_absorbable_stdlib_eff` that does not exist.
  - Evidence: A grep over stage2 finds the name only in this comment.
  - Defence: is_absorbable_stdlib_eff was deleted (docs/lane-experience-issue-558-stage-c.md), so the pointer is dead. The State/Reader/Writer explanation before it stays.
- **Second judge** (remove, net 1, risk low): is_absorbable_stdlib_eff does not exist. Drop the pointer and keep the var-desugar reason.

### 982-982  net 1, risk low, false-comment
- **Claim** (P94-28, C4-false-comment, 982-982): '`Ffi` is naturally caught here too' is the opposite of the code, which accepts Ffi.
  - Evidence: Line 1000 has `if effect_is_foreign(h.sym) or label_absorbed(h, decls) { st`, and the comment at 993-999 says Ffi is treated as handlable. The note text at line 1037 also offers `Ffi` as an example of a rejected effect.
  - Defence: False: the code accepts Ffi through effect_is_foreign, as the comment inside the body says.
- **Second judge** (remove, net 1, risk low): The code exempts foreign effects, so 'Ffi is naturally caught here' is the opposite.

### 1087-1090  net 4, risk low, false-comment
- **Claim** (P94-29, C4-false-comment, 1087-1090): A stale comment says label type arguments go through `inf_ty_to_string`. The #[doc] below already describes the function.
  - Evidence: label_display (1092-1097) calls ty_show_text with owners cleared.
  - Defence: label_display calls ty_show_text with owners cleared, not inf_ty_to_string. The #[doc] below already describes the behaviour.
- **Second judge** (remove, net 4, risk low): inf_ty_to_string is no longer used, and the #[doc] already describes the function.

## `stage2/compiler/infer_head_dispatch.kai`

### 141-152  net 11, risk low, false-comment
- **Claim** (P97-5, C4-false-comment, 141-152): Orphaned comment describing a function that returns Some or None, sitting on the BinopProtoChoice type.
  - Evidence: The described picker is binop_pick_proto_dispatch in infer_tparam_escape.kai (about line 859). What follows here is only 'pub type BinopProtoChoice = BPC(...)'.
  - Defence: The comment describes the picker (binop_pick_proto_dispatch in infer_tparam_escape.kai) but sits on the BPC type. The left-then-mirror order it states is visible in that function, which has its own inline comments.
- **Second judge** (remove, net 11, risk low): Orphan on the BPC type. At most one line (left operand's impl wins) belongs on binop_pick_proto_dispatch in infer_tparam_escape.kai.

### 376-396  net 8, risk low, bloated-comment
- **Claim** (P97-11, C4-false-comment, 376-396): The two comments say pre-hanga-roa keeps only the seeded 'List -> list' mapping, and state the same edition gate twice.
  - Evidence: head_owner_seed (lines 361-367) seeds CtList, CtArray, CtVec, CtOption and CtResult, not only List.
  - Defence: 'Only List' is false: head_owner_seed seeds CtList, CtArray, CtVec, CtOption and CtResult. The gate is also explained twice. Keep the root-file non-dispatch note (385-387) and the invariant that contested entries ride along in every edition (394-396).
- **Second judge** (remove, net 8, risk low): The edition gate is stated twice and 'only the seed' is inexact. Keep that root pub types are deliberately not dispatchable and that contested entries stay for diagnostics.

### 489-511  net 23, risk low, false-comment
- **Claim** (P97-8, C4-false-comment, 489-511): Orphaned essay about the EDispatchPipe lowering and its four diagnostics, placed above the unrelated pipe_op_has_impl.
  - Evidence: The lowering is synth_pipe_dispatch in infer_ops.kai:285, which has its own long comment (from line 221). Lines 512-514 are the comment that belongs to pipe_op_has_impl.
  - Defence: The essay sits above pipe_op_has_impl, not the lowering. The diagnostics are tabulated in docs/protocols.md:1175-1182, and the 'no module declaring type' text is pinned by .err.expected fixtures, so the stable-text note is enforced elsewhere. Lines 512-514 must stay.
- **Second judge** (remove, net 23, risk low): Orphan essay above pipe_op_has_impl. The diagnostics it lists are literal strings in infer_ops.kai. Keep lines 512-514.

### 578-589  net 9, risk low, bloated-comment
- **Claim** (P97-9, C4-false-comment, 578-589): Terminal-fold deforestation essay describing the rewrite and purity gate, attached to the FuseAttempt type.
  - Evidence: The rewrite and gate live in infer_ops.kai (around lines 565-640: fuse_terminal_gate, fuse_raw), which carry their own comments. Lines 590-594 do describe FuseAttempt and should stay.
  - Defence: Describes the rewrite and purity gate, which live in infer_ops.kai with their own comments (fuse_terminal_gate, fuse_raw). The next declaration is FuseAttempt, whose own comment (590-594) stays.
- **Second judge** (remove, net 9, risk low): The rewrite essay sits on FuseAttempt. Keep the st-threading trap (590-594) and at most three lines on the pure map-into-foldl rewrite at try_fuse_terminal_fold.

### 613-623  net 9, risk medium, bloated-comment
- **Claim** (P97-10, C4-false-comment, 613-623): Comment about peeking a fusion source (state threading and deferred-field rollback) sits on the FuseSeqPeek type.
  - Evidence: The described code is fuse_source_peek in infer_ops.kai:581-594. Lines 624-626 describe the type.
  - Defence: It sits on the FuseSeqPeek type. The counter-reuse trap is also stated on fuse_rewrite and FuseAttempt, and the deferred-field rollback rationale on fuse_raw. fuse_source_peek itself has no comment, so moving one or two lines there would be worthwhile. Lines 624-626 stay.
- **Second judge** (remove, net 9, risk medium): fuse_rewrite already states the fresh-counter trap. Move a two-line note about rolling back deferred fields to fuse_source_peek, and keep 624-626.

## `stage2/compiler/infer_index.kai`

### 1-24  net 8, risk low, false-comment
- **Claim** (P97-25, C4-false-comment, 1-24): The header describes a name-keyed typer index (last '::' segment) whose consumers re-filter by exact name. The typer's TyEnv index is now keyed by symbol id.
  - Evidence: TyEnv.index is documented as keyed by the id each entry binds (infer_row_kinds.kai:61-65). infer_env_exhaust builds it, and string-keyed idx_prepend/idx_chain are used by kir_syms, kir_c_prog, emit_native_fn, core_cut and infer_name_collisions, not by TyEnv lookup.
  - Defence: 'Name's last ::-segment' and 'drop-in for TyEnv' are stale: TyEnv.index is keyed by symbol id (infer_row_kinds.kai). String keys are still used widely outside the typer. Keep the AVL/Perceus read-walk trap and the hash-collision re-filter contract, which still hold, so only part of the header goes.
- **Second judge** (remove, net 10, risk low): The index is now also keyed by SymId and LocalId. Keep the newest-first order, the collision filtering for string keys and the Perceus read-walk trap.

## `stage2/compiler/infer_instantiate.kai`

### 105-107  net 2, risk low, false-comment
- **Claim** (P97-27, C4-false-comment, 105-107): Says a TyName(name, []) is first looked up as a type parameter; the function does no such lookup.
  - Evidence: Type parameters arrive as the separate TyParam node (line 127); the TyName arm goes straight to undeclared_ty_named and then tsh_tycon_at.
  - Defence: Type parameters are the separate TyParam arm. The TyName arm calls undeclared_ty_named(name, SnValue), which gets no tparam bindings, so the 'first looked up as a tparam' sentence is false.
- **Second judge** (remove, net 2, risk low): The TyName branch does no type-parameter lookup. Keep only the first sentence.

### 267-268  net 2, risk low, false-comment
- **Claim** (P97-28, C4-false-comment, 267-268): Orphaned comment about 'the declared type parameters among binds' glued onto the comment of st_annot_ty.
  - Evidence: Line 269 starts the unrelated annotation comment; no declaration matches the first sentence.
  - Defence: Orphaned on st_annot_ty. It describes the type-kind filtering of rigid_tparams (infer_state.kai:184-185), which has its own comment. The 'unit or shape stays flexible' reason could be moved there.
- **Second judge** (remove, net 2, risk low): Orphan two lines glued above the st_annot_ty comment.

### 698-702  net 2, risk low, false-comment
- **Claim** (P97-30, C4-false-comment, 698-702): Claims st_unify_call appends missing-effect notes (Template 5) when applicable; it does not. The 'Template N' labels here and at lines 675 and 780 are plan labels (C2).
  - Evidence: unify_widened_call adds only call_mismatch_notes (argument position and signature). 'Template 5' is the enclosing-row note in diag_type_text.kai:532, not called from this path.
  - Defence: Followed the failure path: st_unify_callee/st_unify_by adds union notes and type hints only, and unify_widened_call adds call_mismatch_notes. Template 5 (scope_row_line) is called only from infer_decl_check.kai:1545, so the missing-effect-notes claim is false.
- **Second judge** (remove, net 2, risk low): No missing-effect note is appended on this path. Also drop the 'Template N' labels at 675, 698 and 780.

### 1138-1138  net 1, risk low, false-comment
- **Claim** (P97-29, C4-false-comment, 1138-1138): 'A read of a local binder.' is orphaned above cap_effect_of_local.
  - Evidence: cap_effect_of_local returns a local's capability effect; the read function is synth_local_read at line 1174.
  - Defence: cap_effect_of_local does not read a binder. The read is synth_local_read further down; the line is orphaned.
- **Second judge** (remove, net 1, risk low): Orphan line above cap_effect_of_local.

## `stage2/compiler/infer_local_mutation.kai`

### 243-248  net 3, risk low, false-comment
- **Claim** (P100-3, C4-false-comment, 243-248): The comment says passing a local Array to any callee other than the safe array_* whitelist is a conservative escape. Named callees do not make arguments escape.
  - Evidence: callee_args_safe (324-335) returns true for ELocal, ESym and EName callees, and the comment at 319-323 says a named callee never makes its arguments escape.
  - Defence: The comment is false. callee_args_safe returns true for ELocal, ESym and EName callees, so their arguments take the _safe path and do not escape. The first sentence on the function's purpose should be rewritten, not just dropped.
- **Second judge** (remove, net 4, risk low): callee_args_safe shows named callees never make arguments escape. Replace with one or two lines.

### 363-368  net 6, risk low, history-comment
- **Claim** (P100-4, C2-history, 363-368): Narrates the array_concat_bytes and bin_write_len4 entries that were removed from the whitelist.
  - Evidence: 'previously this list also held ... They are gone'. Neither name appears in the match at 369-376.
  - Defence: History of removed whitelist entries, and neither name is in the match. The one durable point (no hardcoded stdlib symbols in the compiler) fits in a line if wanted; lines 359-362 already explain the whitelist.
- **Second judge** (remove, net 6, risk low): Narrates removed whitelist entries. The soundness reason at 359-362 stays.

### 683-688  net 6, risk low, false-comment
- **Claim** (P100-5, C4-false-comment, 683-688): Orphaned 'Pass 2' comment describing a function that walks array_set/array_grow sites and returns true iff every demand is local. It sits on ty_callee_has_mutable, which only tests a function type's row.
  - Evidence: Lines 693-696 only check labels_contain_mutable(row.labels). The nearest matching logic is external_demand (800), which returns Option[Expr] and has its own comment at 797-799.
  - Defence: Grep for 'Pass 2' finds only this block. It describes a boolean walker that no longer sits here and sits on ty_callee_has_mutable, which has its own comment at 689-692. external_demand has its own comment too.
- **Second judge** (remove, net 6, risk low): Orphan 'Pass 2' text above ty_callee_has_mutable. Lines 689-692 stay.

## `stage2/compiler/infer_match.kai`

### 136-146  net 7, risk low, bloated-comment
- **Claim** (P101-4, C3-bloat, 136-146): Long rationale for check_match, repeated almost verbatim above check_if (434-445), including 'preserved verbatim so existing inference is unchanged'.
  - Evidence: Both blocks carry the same union_upcast_ok sentence. The durable fact (arms are checked against the expected type so union upcasts apply) fits in about 4 lines.
  - Defence: The durable fact (arms are checked against the expected type so union upcasts apply) fits in about 4 lines. The rest is repetition and 'preserved verbatim' change narrative.
- **Second judge** (remove, net 7, risk low): Keep about four lines: arms check against the expected type so union upcast applies.

### 165-172  net 5, risk low, history-comment
- **Claim** (P101-6, C3-bloat, 165-172): Eight lines of rationale about the former synth_arms asymmetry, restating the header of check_arms (372-380).
  - Evidence: 'which re-exposed the same arm-vs-arm asymmetry already handled at the top level ... already covered'. The fact to keep is that the expected type propagates into nested match/if bodies.
  - Defence: Keep 2-3 lines: check_arms propagates the expected type into nested match/if bodies, which the multi-clause desugar produces for two or more parameters. The rest narrates the earlier synth_arms behaviour and repeats the check_arms header.
- **Second judge** (remove, net 6, risk low): Narrates the old synth_arms asymmetry. Two lines on propagating the expected type into nested arms are enough.

### 434-445  net 9, risk low, bloated-comment
- **Claim** (P101-5, C3-bloat, 434-445): Second copy of the check_match rationale above check_if.
  - Evidence: Lines 438-445 restate 140-146 with 'branch' in place of 'arm'.
  - Defence: Restates the check_match rationale with 'branch' in place of 'arm'. A short note pointing to check_match keeps the invariant.
- **Second judge** (remove, net 11, risk low): Copy of the check_match rationale. One line pointing to it is enough.

### 538-538  net 1, risk low, false-comment
- **Claim** (P101-7, C4-false-comment, 538-538): Trailing banner '# ---- per-decl entry + dumper ----' with no code after it.
  - Evidence: It is the last line of the 538-line file.
  - Defence: Section banner on the last line of the file with nothing after it.
- **Second judge** (remove, net 1, risk low): Banner with no code after it.

## `stage2/compiler/infer_name_collisions.kai`

### 26-49  net 15, risk low, bloated-comment
- **Claim** (P102-3, C3-bloat, 26-49): Header essay repeating the module doc, with design debate on why the type and union validators stay bespoke, including a claim that the type one has a distinct message.
  - Evidence: Lines 40-49 restate 'one parametric walker drives all four'. The type duplicate message is not distinct (see report_dup_type_decl at 558-569).
  - Defence: Mostly repeats the module doc and argues design. Keep the short trap: the resolver prepends decls, so a duplicate silently shadows, and cross-module shadowing is allowed. The type duplicate message is in fact not distinct.
- **Second judge** (remove, net 18, risk low): Design essay. Keep about five lines: same-module only, cross-module shadowing allowed, diagnostic anchored at the second site.

### 281-302  net 13, risk low, history-comment
- **Claim** (P102-4, C2-history, 281-302): Incident narrative ('json_hex_digit case', 'This wrapper closes the gap', 'Hanga Roa decision') around a short invariant.
  - Evidence: Durable facts are: it runs per freshly parsed module, returns the error count so the load aborts, and cross-module shadowing is out of scope.
  - Defence: Incident narrative around an invariant worth keeping: run on each freshly parsed module (not the global stream), since a stdlib duplicate otherwise fails at C link time, and abort the load on errors.
- **Second judge** (remove, net 15, risk low): Incident narrative. Keep that root-only walkers miss stdlib modules (duplicates fail at link time) and that the input must be one file's decls.

### 501-515  net 12, risk low, history-comment
- **Claim** (P102-5, C2-history, 501-515): Narrates a reverted commit (cb4bd6b), a codename and a 'tracked as a separate bug' note inside a match arm.
  - Evidence: Only two facts are current: cross-module same name is shadowing and allowed, and same-file duplicates remain an error.
  - Defence: Commit hash, codename and 'separate bug' note. About 3 lines cover it: cross-module same name is allowed shadowing; same-file duplicates are errors.
- **Second judge** (remove, net 13, risk low): Commit hash, codename and bug note. Two lines saying cross-module same-name types are legal shadowing are enough.

### 733-752  net 13, risk low, bloated-comment
- **Claim** (P102-6, C3-bloat, 733-752): Banner with plan labels (D2, D6) and a step-by-step algorithm that the code and the comments at 765-768 and 877-879 already state.
  - Evidence: The detection rules are repeated in find_other_claim's and variant_collision_step's comments.
  - Defence: The detection rules are restated at find_other_claim and variant_collision_step, and the pre-declare advice is in the diagnostic. A short statement that two unions implicitly declaring one component name is an error should remain. The D2 label is also used in docs, so keeping the label in that line is harmless.
- **Second judge** (remove, net 14, risk low): Keep the rule (two sums implicitly declaring one variant is an error unless the type is pre-declared). Drop the D2/D6 labels and the algorithm steps.

### 1011-1042  net 32, risk low, false-comment
- **Claim** (P102-1, C4-false-comment, 1011-1042): Orphaned essay on cross-module type-name collisions, followed by the unrelated Shape-formation banner. It also claims that a user type clashing with a pub type from a core or imported module is rejected.
  - Evidence: No such validator follows. The comment at 501-515 and driver_scope.kai:321-325 say that collision is shadowing and is not rejected.
  - Defence: No validator follows; validate_type_name_collisions lives earlier in the file. Point (a) contradicts the comment at 501-515 and driver_scope.kai, which treat the cross-module clash as shadowing. The Shape banner from 1043 stays.
- **Second judge** (remove, net 32, risk low): Orphan essay claiming clashes with imported pub types are rejected, which lines 501-515 contradict. The Shape banner stays.

## `stage2/compiler/infer_op_calls.kai`

### 282-285  net 4, risk low, restating-comment
- **Claim** (P103-13, C3-bloat, 282-285): Repeats inside the body what the function header already says about reading the receiver's evidence slot and adding no row label.
  - Evidence: Lines 259-264 state that the effect is not added to the row and that codegen reads the parameter's own evidence slot. The header also cites 'design §3' and '§6' at lines 260-262.
  - Defence: Each point (reads the receiver's own evidence slot, instances stay distinct, no row label) is already in the function header at 258-264.
- **Second judge** (remove, net 4, risk low): The function header already says the evidence comes from the parameter slot and no row label is added.

## `stage2/compiler/infer_ops.kai`

### 227-231  net 5, risk low, history-comment
- **Claim** (P103-3, C2-history, 227-231): Narrates the earlier hardcoded `if head == "List"` table and why it was replaced.
  - Evidence: 'Earlier this was a hardcoded ... table that knew exactly one entry ... required a recompile of kaic2.' Nothing here describes current behaviour.
  - Defence: It is pure history about a removed hardcoded table. The current behaviour, dispatch to the module that owns the head type, is already stated at 223-225.
- **Second judge** (remove, net 5, risk low): Narrates the former hardcoded List table.

### 233-247  net 13, risk low, bloated-comment
- **Claim** (P103-4, C3-bloat, 233-247): Design debate on convention versus protocol versus annotation, including LOC estimates. One line saying dispatch is by convention because protocols cannot express higher-kinded `map` is enough.
  - Evidence: 'Why convention beats annotation/protocol here', 'Convention is free at the surface, costs ~70 LOC inside the compiler'.
  - Defence: This is design debate with a LOC estimate. One fact is durable: dispatch is by convention because protocols cannot express higher-kinded `map`. Keep it as one line, so the 15 lines in the range become that line plus a separator, a net of 13.
- **Second judge** (remove, net 13, risk low): Design debate. Keep two lines: dispatch by convention because protocols cannot express higher-kinded, row-polymorphic map.

### 248-253  net 6, risk low, false-comment
- **Claim** (P103-5, C4-false-comment, 248-253): Describes the head-owner cache shape `[HOE(head type, [module_path])]` on `synth_pipe_dispatch`. The cache is defined and built in other files, and its entries are [SymId], not module paths.
  - Evidence: infer_env.kai:271 `pub type HeadOwnerEntry = HOE(SymId, [SymId])`; build_head_owner_map and find_head_owner are at infer_head_dispatch.kai:370 and :351. The '# head-owner cache.' title at line 221 is orphaned in the same way.
  - Defence: The comment gives the wrong element type: HeadOwnerEntry is HOE(SymId, [SymId]) (infer_env.kai:271), not module paths. The one-versus-many rule is already documented on HeadLookup (infer_head_dispatch.kai:326-331) and coded in find_head_owner_loop. The cache is also described at infer_env.kai:247-258.
- **Second judge** (remove, net 6, risk low): The entries are SymIds, not module paths, and HeadOwnerEntry's #[doc] in infer_env.kai covers the shape.

### 270-276  net 5, risk low, bloated-comment
- **Claim** (P103-6, C3-bloat, 270-276): Explains at length that a wrong `map` shape needs no dedicated diagnostic.
  - Evidence: 'the typer does not need a separate diagnostic for "your map shape is wrong"'. Only the (element, row) exception is a durable fact, already stated at 263-268.
  - Defence: It mostly argues that no dedicated diagnostic is needed. The one point not clearly stated at 263-268 is that an extra type parameter other than the trailing row slot still mismatches. Keep that as a short line, for a net of 5.
- **Second judge** (remove, net 7, risk low): Explains why no diagnostic is needed. The canonical signatures and the (element, row) paragraph stay.

### 277-283  net 7, risk low, false-comment
- **Claim** (P103-7, C4-false-comment, 277-283): Construction cost and data-structure rationale for the head-owner cache, placed on a function that does not build it.
  - Evidence: The text is about build_head_owner_map (infer_head_dispatch.kai:370, called from driver_front.kai:739) and performance speculation about hash maps.
  - Defence: It describes construction and performance of a cache built elsewhere (build_head_owner_map, called at driver_front.kai:739). 'Built once per compile by build_head_owner_map' is already at infer_env.kai:253-254. The rest is speculation about hash maps and carries no invariant.
- **Second judge** (remove, net 7, risk low): Construction cost notes on a function that does not build the cache, with speculative performance figures.

### 694-696  net 2, risk low, history-comment
- **Claim** (P103-8, C2-history, 694-696): Change-description wording that justifies the scope of a past fix.
  - Evidence: 'This is purely a timing fix in the field-access path; it touches neither effect-row inference nor the field read of resolved receivers.'
  - Defence: The wording justifies the scope of a past fix (git log -S points to 7aa2d3b7a). The sentence starts with 'This is' at the end of line 694, so line 694 must be trimmed to end at 'receiver settles.' and 695-696 deleted. Deleting only the cited lines leaves a fragment.
- **Second judge** (remove, net 2, risk low): Drop the 'purely a timing fix' sentence. The deferral rationale stays.

### 716-729  net 13, risk low, false-comment
- **Claim** (P103-10, C3-bloat, 716-729): Design-note defence against a smell audit for not using an `Index` protocol. It refers to a `name == "Map"` test and a 'closed 3-case dispatch' that no longer exist.
  - Evidence: 'a smell audit flagged the `name == "Map"` test'; synth_index has no name comparison and also has Vec and fixed-Vec arms.
  - Defence: The `name == "Map"` test and the 'closed 3-case' dispatch no longer match the code. The Array-fallback reason is already at 710-712. The decision against an Index protocol is recorded in docs/lane-experience-index-and-reader-getter.md and lane-experience-issue-374.md. One line saying there is deliberately no Index protocol can stay, giving a net of 13 over 716-729.
- **Second judge** (remove, net 13, risk low): Refers to a name == "Map" test and a 3-case dispatch that no longer exist; synth_index now also handles Vec and dimensioned Vec.

## `stage2/compiler/infer_patterns.kai`

### 418-421  net 4, risk low, false-comment
- **Claim** (P103-1, C4-false-comment, 418-421): Orphaned comment at end of file about synthesising a unit-annotated literal; no code follows it.
  - Evidence: Lines 418-421 are the last lines of the 421-line file and describe a function that is not in it (left behind by a file split).
  - Defence: The comment is the last 4 lines of the file and nothing follows it. It describes synth_lit_unit, which is in infer_forms.kai:39 and has no comment. I grepped the compiler for the text and the function. The note that unit aliases are already expanded by the resolver could be moved there, at the cost of those lines, but where it sits it documents nothing.
- **Second judge** (remove, net 4, risk low): Orphan comment at end of file with no code.

## `stage2/compiler/infer_program.kai`

### 796-798  net 3, risk low, history-comment
- **Claim** (P106-1, C2-history, 796-798): A leftover fragment 'variant accepting the per-compile head-owner cache...' follows the fold description. No other variant exists.
  - Evidence: typecheck_program_with_head_owners is the only such function. The 'variant' wording refers to a removed sibling.
  - Defence: Searched stage2, tools, docs and stdlib: typecheck_program_with_head_owners is the only such function (one caller, line 971). Lines 796-798 are a dangling 'variant' fragment. The cache reason is already in infer_env.kai:247 and driver_solve.kai:264. Keep the fold description at 793-795.
- **Second judge** (remove, net 3, risk low): Leftover fragment about a variant; the fold description above stays.

### 937-941  net 5, risk low, false-comment
- **Claim** (P106-2, C4-false-comment, 937-941): The comment says the compile_source driver builds the head-owner cache and passes it here. This is a private fn that the driver cannot call.
  - Evidence: infer_program_with_protos_cached is private. Its only caller is infer_program_collect (line 457), which forwards tin.head_owners.
  - Defence: The fn is private and only infer_program_collect calls it (line 456), forwarding tin.head_owners. The driver cannot pass anything here. The reason for the head-owner cache is documented at driver_solve.kai:260-268 and infer_env.kai:247-256, so nothing is lost.
- **Second judge** (remove, net 5, risk low): The driver cannot call this private fn, and the head-owner cache is described elsewhere.

### 954-963  net 4, risk low, history-comment
- **Claim** (P106-3, C2-history, 954-963): The comment carries a codename ('Hanga Roa'), 'byte-identical to the pre-refactor flatten-and-call path' and 'legacy callers'. Only the reason for partitioning by module needs to stay.
  - Evidence: There is no pre-refactor path left. The single-bucket behaviour is the match at lines 966-970.
  - Defence: Only part can go. Keep the partition-by-home trap (the user `type Pair` clobbering tuple.Pair). The codename, 'byte-identical to the pre-refactor path' and 'legacy callers' are history, and the single-bucket behaviour shows in the match at 966-970.
- **Claim** (X-comments-history-18, C2-history, 960-963): 'byte-identical to the pre-refactor flatten-and-call path... legacy callers'
  - Evidence: history of the fold
  - Defence: History phrasing; the leak invariant above it (955-960) stays.
- **Second judge** (remove, net 5, risk low): Keep the reason for partitioning by module (records and sums would leak into core). Drop the codename and the pre-refactor/legacy text.

### 1140-1141  net 0, risk low, false-comment
- **Claim** (P106-5, C4-false-comment, 1140-1141): The doc says SynthCtx is 'shared across the infer modules'. It is used only in this file, so it need not be pub.
  - Evidence: grep for SynthCtx in stage2/compiler and stdlib hits only infer_program.kai.
  - Defence: Grep over stage2, tools, docs and stdlib (.kai, .md, .sh, .txt) finds SynthCtx only in infer_program.kai. No pub signature exposes it (synth_candidates builds it internally), so drop `pub` and the #[doc] line.
- **Second judge** (remove, net 0, risk low): SynthCtx is not shared across modules. Correct the #[doc] wording; it cannot be removed while the type is pub.

## `stage2/compiler/infer_row_kinds.kai`

### 814-815  net 1, risk low, false-comment
- **Claim** (P108-7, C4-false-comment, 814-815): The comment says newest-first lookup means the reported duplicate never masks the first-registered target. A first-match walk over a prepended list returns the newest, which does mask it.
  - Evidence: ctor_add prepends the entry, and constructor_lookup returns the first match.
  - Defence: False as written. add_decls_loop walks decls head first and ctor_add prepends, so within a module the first match is the newest duplicate, which does mask the first. Across modules, inherited entries come first through list_append (infer_env_schemes.kai:581), not through newest-first order.
- **Second judge** (remove, net 1, risk low): ctor_add prepends and the lookup takes the first match, so the newest does mask earlier ones. Replace with one line saying newest wins.

### 845-867  net 5, risk medium, false-comment
- **Claim** (P108-9, C4-false-comment, 845-867): The aliasing essay calls Array a 'provisional audited escape' whose mutation 'is not visible in the type', and bans returning a Subst via Option. Keep the linear-threading and no-fork rules and drop the rest.
  - Evidence: subst_extend is typed `/ Mutable`. docs/design.md:199 says that debt was collapsed into the row discipline. unify returns Option[Subst] (infer_env_schemes.kai:621).
  - Defence: Only part can go. The in-place aliasing warning and rules 1 and 2 are needed: P106-B1 is a live violation of rule 2. 'Mutation is not visible in the type' and 'audited escape' are stale (subst_extend is / Mutable, design.md:199), and 'no returning via Option' is false since unify returns Option[Subst].
- **Second judge** (remove, net 13, risk medium): Array writes are now tracked by Mutable, so 'not visible in the type' is stale. Keep the aliasing fact, linear threading, no forking and no retaining outside inference in about seven lines.

### 1038-1039  net 1, risk low, false-comment
- **Claim** (P108-15, C4-false-comment, 1038-1039): The comment says FreshRow is a record 'because kaikai stage 2 has no tuples'. Stage 2 has tuples.
  - Evidence: infer_row_scc.kai, a stage2 module, uses [(Int, Decl)] and tuple patterns.
  - Defence: 'Stage 2 has no tuples' is false: infer_row_scc.kai and other stage2 modules use tuple types and patterns. Keep the line about allocating a fresh row id.
- **Second judge** (remove, net 1, risk low): Drop the 'no tuples' justification; keep a one-line 'allocate a fresh row variable id and bump the counter'.

## `stage2/compiler/infer_state.kai`

### 95-97  net 3, risk low, false-comment
- **Claim** (P109-5, C4-false-comment, 95-97): Comment describing registration of effect ops (a function) sits above the type EnvWithArities.
  - Evidence: 'register each effect op under its effect's id and its own label. When synth_call sees an op call...' is followed only by the doc and `type EnvWithArities`.
  - Defence: Orphaned comment about registering effect ops above the EnvWithArities type. It states no invariant about that type.
- **Second judge** (remove, net 3, risk low): Comment about op registration is orphaned above the EnvWithArities type.

### 296-298  net 3, risk low, false-comment
- **Claim** (P109-10, C4-false-comment, 296-298): Orphaned comment describing a scheme-instantiation function above the type Instantiated.
  - Evidence: 'Turn a TyScheme into a pair...'; the function is instantiate in infer_instantiate.kai:282.
  - Defence: Orphaned: it describes instantiate (infer_instantiate:282) but sits above the Instantiated type.
- **Second judge** (remove, net 3, risk low): Orphaned scheme-instantiation comment above the Instantiated type.

### 445-449  net 5, risk low, false-comment
- **Claim** (P109-14, C4-false-comment, 445-449): Section banner narrating a module split, with a wrong location for rec_find.
  - Evidence: Says RecInfo, rec_find and collect_records live in compiler.ast; rec_find is at ast_decl.kai:333.
  - Defence: Narrates a module split, and the location is wrong: rec_find and collect_records are in ast_decl. Line 450 belongs to rec_pick and is counted under P109-15.
- **Second judge** (remove, net 5, risk low): Module-split narration; rec_find and collect_records are in ast_decl, not compiler.ast.

### 501-506  net 3, risk low, history-comment
- **Claim** (P109-16, C2-history, 501-506): CallSite comment narrates the 'Hanga Roa' core auto-load change.
  - Evidence: 'Hanga Roa: with core auto-loaded into every program, downstream consumers...'. Only the meaning of mo needs to stay.
  - Defence: The Hanga Roa narrative can go. Keep what mo means and that consumers must tell root-file call sites from core or imported ones.
- **Second judge** (remove, net 3, risk low): Drop the 'Hanga Roa' narrative; keep that mo is the enclosing fn's module (None = root), which separates user call sites from core ones. The unit_fresh rationale above stays.

### 610-615  net 3, risk low, false-comment
- **Claim** (P109-17, C4-false-comment, 610-615): diags comment says emit sites push in parallel with existing stderr diag_* calls and lists T1, T2, T4, T5.
  - Evidence: Line 966 states diagnostics are only collected and rendered once at the end of the phase. The T labels are plan tags.
  - Defence: grep finds no diag_* calls in any infer_*.kai, and st_push_diag says diagnostics are only collected. Keep the reverse-order storage fact.
- **Second judge** (remove, net 3, risk low): The T1/T2 emit-site and parallel stderr text is rollout narrative; keep the reverse storage order, flipped by the entry point.

### 630-645  net 11, risk low, bloated-comment
- **Claim** (P109-18, C3-bloat, 630-645): 17-line essay on the op_payload_labels field.
  - Evidence: Facts to keep: live tyvar ids rather than resolved Ty (a snapshot would be stale), read by the deferred-field drain, never feeds row-subset checking.
  - Defence: The OpPayloadVars comment (723-729) already covers live ids and the final substitution. Keep a short form that says: live ids not resolved Ty, unified against the declared row at drain, never feeds row-subset checking.
- **Second judge** (remove, net 11, risk low): Shrink to about 5 lines: keep live tyvar ids rather than resolved Ty (a snapshot goes stale), resolved under the final substitution, never fed to row-subset checking.

### 647-657  net 8, risk low, bloated-comment
- **Claim** (P109-19, C3-bloat, 647-657): op_res field comment repeats the OpResolution type comment.
  - Evidence: The authoritative copy is at lines 734-749, with the same ambiguity-set and alias-tag rationale.
  - Defence: Repeats the OpResolution comment at 733-748. Keep a pointer and the 'read-only, never changes a resolution decision' line, which the type comment lacks.
- **Second judge** (remove, net 8, risk low): Shrink to about 3 lines: per effect-op call resolution, recorded in try_op_call, observation only.

### 705-717  net 6, risk low, false-comment
- **Claim** (P109-20, C4-false-comment, 705-717): DeferredField comment gives a five-field DFd signature and narrates a bug.
  - Evidence: Says DFd(recv_id, field, result_id, line, col); line 720 has six fields (named by a pattern). 'the bug was a timing problem' is history. DLamTail is not covered.
  - Defence: The DFd signature is stale (six fields) and the last clause is bug history. The drain-after-check_body_row ordering and the 'annotation needed' behaviour are real invariants and must survive.
- **Second judge** (remove, net 7, risk low): DFd has six fields, not five, and the bug story is narrative. Keep: drained after check_body_row; a receiver still unbound is an annotation-needed error.

### 782-783  net 0, risk low, history-comment
- **Claim** (P109-21, C2-history, 782-783): StTy comment carries the plan label 'M4+ passes'.
  - Evidence: 'every sub-node carrying its inferred Ty, which M4+ passes consume'.
  - Defence: Only the 'M4+ passes' label is history. The distinction between StTy and Inferred is useful and stays.
- **Second judge** (remove, net 0, risk low): Only the 'M4+' label goes ('later passes'); the StTy versus Inferred contrast is useful.

### 805-807  net 3, risk low, false-comment
- **Claim** (P109-22, C4-false-comment, 805-807): Orphaned comment about a variant taking type aliases and an 'empty form' sits above the Walker type.
  - Evidence: 'variant carrying type aliases + op-to-eff catalog... Older callers (no alias context) use the empty form.' Walker has neither. grep finds no other 'empty form'; the constructor is infer_state_new_full_aliases.
  - Defence: Orphaned: it speaks of type aliases and an empty form, but sits above Walker, which has neither.
- **Second judge** (remove, net 3, risk low): Orphaned comment about type aliases and an empty form above the Walker type.

## `stage2/compiler/infer_synth.kai`

### 765-767  net 2, risk low, false-comment
- **Claim** (P109-29, C4-false-comment, 765-767): synth_handle comment says clause bodies and the return clause are not type-checked and alias resolution is not handled.
  - Evidence: The function calls check_return_clause_opt (793), check_clauses_types (794) and st_push_alias (774).
  - Defence: The sentence about clause bodies, return clause and aliases is false: the function calls check_return_clause_opt, check_clauses_types and st_push_alias. The sentences about row accumulation are accurate and stay.
- **Second judge** (remove, net 2, risk low): Alias handling is visibly present (st_push_alias), so the 'not handled here' sentences are stale; keep the row-filtering description.

### 1412-1412  net 1, risk low, false-comment
- **Claim** (P112-1, C4-false-comment, 1412-1412): The banner '# ---- patterns ----' heads walker(), the recursion entry points; no pattern code follows it.
  - Evidence: Lines 1412-1421 end the file with walker() only.
  - Defence: walker() is the only thing under the banner. git log -S traces it to the split of the walker by construct; no pattern code is left and nothing reads the banner.
- **Second judge** (remove, net 1, risk low): 'patterns' banner heads walker(); no pattern code follows.

## `stage2/compiler/infer_tparam_escape.kai`

### 430-432  net 1, risk low, false-comment
- **Claim** (P112-5, C4-false-comment, 430-432): The comment says U is extracted via a fresh tyvar; no tyvar is minted.
  - Evidence: bang_finish_option only matches rargs against [_] (lines 444-455) and returns st unchanged.
  - Defence: The Option branch only matches [_] and mints no tyvar. The note that a generic return type checks can stay without the mechanism claim.
- **Second judge** (remove, net 1, risk low): No fresh tyvar is minted; the code only checks the return type is an Option of any U.

### 637-663  net 14, risk low, bloated-comment
- **Claim** (P112-7, C3-bloat, 637-663): 27-line comment over pick_by_first_arg; its last paragraph says the probe does not extend `sub`, while the probe_first_arg comment (739-746) says bindings persist in the mutable slots.
  - Evidence: subst_extend writes s.slots through array_set, so the probe's bindings are not discarded with the returned Subst. Keep the concrete-over-tyvar rule and the scope tie-break.
  - Defence: The last paragraph ('sub is not extended by the probe') reads against probe_first_arg's note that bindings persist in the mutable slots. The concrete-over-tyvar rule, its repeat example in short form and the scope tie-break must stay. tie_break exists in infer_head_dispatch.kai.
- **Second judge** (remove, net 16, risk low): Keep concrete-headed beats tyvar-headed (with the list.repeat/string.repeat trap), scope tie-break, and that only instantiation is committed. The rest is bloat.

### 800-802  net 3, risk low, false-comment
- **Claim** (P112-8, C4-false-comment, 800-802): Comment describing resolve_fresh_ids sits on phantom_eff_args.
  - Evidence: 'Apply the substitution to a list of fresh-tyvar ids' is followed by a second comment (803-805) and phantom_eff_args; resolve_fresh_ids is at 815. Its stage-1 capture-analyser rationale is at odds with the capturing lambdas already in this file (line 118).
  - Defence: The comment describes resolve_fresh_ids but sits on phantom_eff_args, which has its own comment. The capture-analyser rationale no longer constrains anything: the same file passes a capturing lambda (i => RigidTv(i, None, key)).
- **Second judge** (remove, net 3, risk low): Lines 800-802 describe another function; keep the phantom-argument lines below.

## `stage2/compiler/infer_unify_rows.kai`

### 43-90  net 25, risk medium, bloated-comment
- **Claim** (P112-12, C3-bloat, 43-90): 48-line essay on label matching whose tier rationale is repeated at 112-120 and 159-175.
  - Evidence: Keep the three-tier order, the reason eff-name-only matching is wrong, and the identity-first rule (87-90); the walkthroughs can go.
  - Defence: The essay is partly repeated at the tier functions. It does carry invariants that must stay: the insertion-order dependency (--core vs --path), the tier order, why eff-name-only matching is wrong, and the identity-first rule for homonyms.
- **Second judge** (remove, net 28, risk medium): Shrink to the three tiers in order plus the traps: eff-name-only matching depends on row order and collapses State[Bool]/State[Int]. The declaration-precedence paragraph at the end stays.

### 112-120  net 7, risk low, bloated-comment
- **Claim** (P112-13, C3-bloat, 112-120): Tier-3 comment repeats lines 69-85, with history wording ('no longer pair').
  - Evidence: Same State[Bool] vs State[Int] argument as the block over find_remove_label_best.
  - Defence: Repeats the State[Bool] vs State[Int] argument of the tier block and uses history wording. Keep a line or two saying tier 3 pairs only unifiable args.
- **Second judge** (remove, net 7, risk low): Repeats tier 3 of the header; two lines on pairing only unifiable args suffice.

### 225-228  net 2, risk low, false-comment
- **Claim** (P112-16, C4-false-comment, 225-228): Says ty_eq_shape_concrete is used only by the best-match label lookup.
  - Evidence: It is also called at infer_instance_pick.kai:134 and infer_env_schemes.kai:1069.
  - Defence: grep confirms further callers at infer_instance_pick.kai:134 and infer_env_schemes.kai:1069, so 'used only by' is false. Keep the statement that TyVar and TyAny are rejected.
- **Second judge** (remove, net 2, risk low): ty_eq_shape_concrete is also used in infer_instance_pick and infer_env_schemes; keep 'rejects TyVar/TyAny on either side'.

### 558-563  net 5, risk low, bloated-comment
- **Claim** (P112-18, C3-bloat, 558-563): Plain comment restates the #[doc] under it and wrongly says unify_core is the user and everywhere else uses apply_ty.
  - Evidence: apply_ty_keep_row_labels is also called by widen_rows (400), param_only_runs (500), erase_capture_arg (516), unify_join (653), unify_flow (733) and unify_callee (753).
  - Defence: The #[doc] below already gives the why (the row partition sees raw payload variables). The plain comment's claim about who uses it is contradicted by the other call sites (unify_join, unify_flow, unify_callee and others).
- **Second judge** (remove, net 5, risk low): The #[doc] below already says it; the usage claim is wrong (infer_instance_pick also calls it).

### 700-701  net 2, risk low, false-comment
- **Claim** (P112-20, C4-false-comment, 700-701): Comment about returns and parameter meet sits on unify_join_list, which only unifies two lists pairwise.
  - Evidence: The covariant return and parameter meet are done by ty_lub (674-699), already described at 670-672; unify_join_list (702-716) has no meet.
  - Defence: unify_join_list only unifies pairwise. The return join and parameter meet are done by ty_lub, whose own comment already states them, including the bottom case.
- **Second judge** (remove, net 2, risk low): unify_join_list only joins two lists pairwise; the parameter meet lives in ty_lub/ty_meet_list.

## `stage2/compiler/infer_unit_habitant.kai`

### 147-147  net 1, risk low, restating-comment
- **Claim** (P112-29, C1-restates, 147-147): #[doc] on private unit_err only restates its name and return.
  - Evidence: 'infer: one error diagnostic of a unit check.' over fn unit_err(...) : [Diagnostic]; private fns need no doc.
  - Defence: Private fn; CLAUDE.md makes #[doc] mandatory only on pub symbols, and this one restates the name.
- **Second judge** (remove, net 1, risk low): #[doc] on a private fn that restates its signature; only pub requires doc.

### 503-503  net 1, risk low, restating-comment
- **Claim** (P112-31, C1-restates, 503-503): #[doc] on private validate_unit_exprs restates the signature.
  - Evidence: 'check a list of unit expressions; returns their diagnostics' over a one-line concat(map(...)).
  - Defence: Private one-line concat(map(...)); the doc restates the signature and is not required.
- **Second judge** (remove, net 1, risk low): #[doc] on a private fn that restates its signature.

## `stage2/compiler/infer_unit_tables.kai`

### 142-144  net 2, risk low, false-comment
- **Claim** (P115-5, C4-false-comment, 142-144): Says renumbering tvars changes inf_mangle_ty strings, so the union must be re-sorted. The sort key is union_order_key, which ignores tvar ids.
  - Evidence: union_sort_insert compares union_order_key (line 704), and `TyVarT(_) -> "TVAR"` (line 746).
  - Defence: The comment is false: union_order_key maps every TyVarT to "TVAR", and inf_mangle_ty is not the sort key. The call to normalize_union is still needed because renumbering can make components equal and need dedup. Rewrite it to one line saying that.
- **Second judge** (remove, net 2, risk low): union_order_key maps every tvar to TVAR, so renumbering cannot change the order. At most one line on why it re-normalises (components may become equal).

### 300-301  net 2, risk low, history-comment
- **Claim** (P115-6, C4-false-comment, 300-301): Justifies the standalone helpers by a stage 1 lambda analysis limitation, but stage 1 no longer compiles stage 2.
  - Evidence: CLAUDE.md: stage 1 is frozen and stage 2 is built by the previous release (KAIC_BOOT).
  - Defence: CLAUDE.md says stage 2 is built by the previous release (KAIC_BOOT) and stage 1 is frozen. The stage 1 lambda limitation no longer constrains this file. Line 299 stays.
- **Second judge** (remove, net 2, risk low): Stage 1 lambda-analysis justification is obsolete for stage 2 source.

### 352-353  net 1, risk low, false-comment
- **Claim** (P115-7, C4-false-comment, 352-353): Refers to `resolve_ty_with_units below`, which is not in this file or anywhere in the compiler.
  - Evidence: grep for resolve_ty_with_units over stage2/compiler matches only this comment.
  - Defence: resolve_ty_with_units appears nowhere else in the tree. Keep the note that aliases are not expanded here and drop the dead pointer.
- **Second judge** (remove, net 1, risk low): resolve_ty_with_units does not exist; keep that aliases are not expanded here and lists canonicalise point to point.

### 756-758  net 2, risk low, false-comment
- **Claim** (P115-9, C4-false-comment, 756-758): Says `inf_ty_eq` is defined later in this file, with a note on forward references. It lives in another module.
  - Evidence: `pub fn inf_ty_eq` is at stage2/compiler/infer_glue.kai:335.
  - Defence: inf_ty_eq is in infer_glue.kai:335, not later in this file. The sorted-input precondition is the only part worth keeping.
- **Second judge** (remove, net 2, risk low): inf_ty_eq lives in infer_glue; drop the forward-reference note and keep the sorted-input precondition.

## `stage2/compiler/infer_unit_validate.kai`

### 258-259  net 2, risk low, false-comment
- **Claim** (P115-11, C4-false-comment, 258-259): Orphaned comment for a function that returns the head type name of a TyDim base. The next declaration is validate_unit_refs_row.
  - Evidence: Line 260 is `fn validate_unit_refs_row(...)`, which returns diagnostics for row labels.
  - Defence: The comment describes returning a head type name, but the next function returns diagnostics for row labels. It is orphaned.
- **Second judge** (remove, net 2, risk low): Orphaned comment for another function, above validate_unit_refs_row.

## `stage2/compiler/intervals.kai`

### 1-50  net 42, risk low, false-comment
- **Claim** (P115-14, C4-false-comment, 1-50): Stale file-header essay. It lists ival_of_match as private though it is pub, says 26 pub decls (there are 27), places the match_is_total stub in ival_of_match, names a nonexistent EVar, says diagnostics render in main.kai, and describes the lattice as for a future unifier reshape.
  - Evidence: `pub fn ival_of_match` is at line 419 and match_is_total is called at line 425 in ival_of_match_loop. refine_pred.kai already uses the lattice, and dump_intervals is in infer_dump.kai.
  - Defence: Verified stale: there are 27 pub decls, not 26; ival_of_match is pub but listed as private; refine_pred.kai already consumes the lattice. A short purpose header should stay.
- **Second judge** (remove, net 43, risk low): Stale header inventory (pub list, counts, private list). A 5-line purpose header is enough.

### 218-219  net 2, risk low, history-comment
- **Claim** (P115-16, C2-history, 218-219): 'Mirrors the three-valued logic that the unifier reshape will consume in the next sub-step.'
  - Evidence: refine_pred.kai:185-193 consumes these comparisons now.
  - Defence: refine_pred.kai:188-193 already calls these comparisons, so the 'next sub-step' text is history. The three-valued contract on the lines above stays.
- **Second judge** (remove, net 2, risk low): Plan narration; keep the Some(true)/Some(false)/None legend.

### 300-307  net 5, risk low, history-comment
- **Claim** (P115-15, C2-history, 300-307): Plan narration: 'This step adds the WALKER ONLY', 'unifier still ignores refinements', 'next sub-step adds a --dump-intervals flag'.
  - Evidence: --dump-intervals exists (driver_args.kai:38, driver_dump.kai:288) and refine_pred.kai discharges predicates with the lattice. Only the note that the walker reads Expr.ty after typing is still useful.
  - Defence: Plan narration that is now false: --dump-intervals exists and refine_pred consumes the lattice. Keep the lines saying the walker runs after typing and reads Expr.ty.
- **Second judge** (remove, net 5, risk low): Drop the 'this step / next sub-step' paragraph; keep that the walker runs after typing and reads Expr.ty, outside InferState.

## `stage2/compiler/json_shape.kai`

### 89-91  net 1, risk low, false-comment
- **Claim** (P115-34, C4-false-comment, 89-91): Says the derive emits a call to the `<lower(T)>_of_json` shim for a nested record. Nested decode actually dispatches the `of_json` protocol op.
  - Evidence: json_derive.kai:450-457 jd_nested_decode calls jd_deep(d, "of_json", ...), which emits d.op(op).
  - Defence: Nested decode calls the of_json op through jd_deep, not the lowercase shim. Rewrite to keep the invariant that only arity-0 heads are bindable records.
- **Second judge** (remove, net 2, risk low): Nested decode dispatches of_json (jd_nested_decode), not the shim. One line, 'only a monomorphic record is JSON-bindable', suffices.

## `stage2/compiler/kind_resolve.kai`

### 19-21  net 2, risk low, history-comment
- **Claim** (P118-8, C2-history, 19-21): The module doc narrates that the pass replaced the old unit-hygiene validator and how the two differ.
  - Evidence: 'and replaces the old unit-hygiene validator: undeclared, resolved, and ambiguous are one walk...'.
  - Defence: History narration. It is also inaccurate: a validator still runs after the rewrite, and line 18 says the pass runs after alias expansion while the driver runs it before and then again after. Keep the fact that alias factors get the use-site kind, stated correctly.
- **Second judge** (remove, net 2, risk low): Drop 'replaces the old unit-hygiene validator'; keep that undeclared, resolved and ambiguous come from one walk.

### 187-188  net 1, risk low, false-comment
- **Claim** (P118-10, C4-false-comment, 187-188): Claims habitant_slot_decls is 'The one reader of the DType slot field'.
  - Evidence: fmt.kai:181-182 destructures the DType slots and formats them (fmt.kai:640-651).
  - Defence: fmt.kai:181-182 reads the DType slots and prints them; the other DType patterns found only pass them through. 'The one reader' is literally false. The first sentence (what the function collects) should stay.
- **Second judge** (remove, net 1, risk low): fmt.kai and unit_walk.kai also read the slots field, so 'the one reader' is false.

### 340-342  net 1, risk low, false-comment
- **Claim** (P118-11, C4-false-comment, 340-342): The comment says a built-in symbol is returned unchanged, but resolve_sym_from has no built-in check. It also repeats the doc string below it.
  - Evidence: Line 350 only tests kind_sym_is_qualified or mod_sym_has_home.
  - Defence: resolve_sym_from tests only kind_sym_is_qualified and mod_sym_has_home, so there is no built-in pass-through. Keep the live fact that an already qualified symbol is unchanged, which the second driver pass relies on.
- **Second judge** (remove, net 3, risk low): Plain comment duplicates the doc and claims a built-in check that resolve_sym_from lacks; the inner 'already qualified' comment keeps the invariant.

## `stage2/compiler/kind_theory.kai`

### 121-124  net 3, risk low, bloated-comment
- **Claim** (P118-14, C3-bloat, 121-124): Design argument that the rejection is 'a property of the engines, not an external guard', appended to the formation rule already stated in lines 118-120.
  - Evidence: The facts that must survive (a lone atom with exponent 1, returns the offending symbol) are in lines 118-120.
  - Defence: Lines 118-120 already state the rule and the return value. The rest is design argument with examples; no caller depends on it.
- **Second judge** (remove, net 3, risk low): Design argument after the formation rule is already stated.

## `stage2/compiler/kinds.kai`

### 88-89  net 1, risk low, history-comment
- **Claim** (P119-5, C2-history, 88-89): 'so pre-`Dim` programs keep their resolution unchanged', and similarly 'the pre-slot behaviour' (line 496) and 'byte-identical to pre-kind mangling' (lines 309-310 and 354-355).
  - Evidence: These describe behaviour relative to earlier compiler versions. The durable rule (a user declaration shadows the base entry) is already stated.
  - Defence: Only the history wording goes. Keep the invariants: a user declaration shadows the base Dim entry; Measure is elided so alias factors unify with qualified literals (309-310) and C symbols stay plain (354-355).
- **Second judge** (remove, net 1, risk low): Drop the 'pre-Dim programs' and similar pre-kind clauses; keep the shadowing rule and the elision/mangling rules.

## `stage2/compiler/kir.kai`

### 149-151  net 2, risk low, history-comment
- **Claim** (P120-7, C2-history, 149-151): Narrates the original native bug (every reuse routed through the variant helper, double-free).
  - Evidence: '(The original native bug routed every reuse ... )'.
  - Defence: The parenthetical is history. The live trap (MOVE semantics, eager decref double-frees a non-bijective rotation) is stated just above, and records using KRecordReuse is stated at 146. Keep 'RkCons keeps the binary-cons helper' on line 149.
- **Second judge** (remove, net 3, risk low): Drop the parenthetical about the original native bug; the double-free trap for RkVariant is already stated.

### 304-312  net 1, risk low, false-comment
- **Claim** (P120-4, C4-false-comment, 304-312): Cites emit_c.kai and a 'C-direct oracle' as the reference shape. Same stale reference at lines 485-486, 538-541 (emit_c/emit_llvm 'still read ClauseInfo.stateful directly since they emit from the AST') and 650-653.
  - Evidence: stage2/compiler has no emit_c.kai or emit_llvm.kai; C is printed from KIR by kir_c_*.
  - Defence: Only the emit_c.kai, oracle and 'Doc C' references are stale (also 485-486, 538-541). Keep the trap: resume is an expression call, not a terminator, so a second resume still runs and trips the one-shot check.
- **Second judge** (remove, net 2, risk low): emit_c.kai and the C-direct AST emitter no longer exist; strip those references, keeping the reason resume is a call and not a terminator.

### 381-384  net 2, risk low, history-comment
- **Claim** (P120-8, C2-history, 381-384): 'Note vs design §4.2: the single KTrmcGoto is split into ...' records a deviation from the plan.
  - Evidence: KTrmcGoto no longer exists; only the two terminators need documenting.
  - Defence: KTrmcGoto exists only in this comment. Keep a short line saying KTrmcStep is the modulo-cons site and KTrmcApply the terminal leaf plug.
- **Second judge** (remove, net 2, risk low): Drop the 'vs design §4.2' framing; two lines saying KTrmcStep is the cons site and KTrmcApply the leaf plug suffice.

### 551-553  net 2, risk low, false-comment
- **Claim** (P120-5, C4-false-comment, 551-553): Says the C backend derives the donor set independently through `emit_reuse_donate`, a function that does not exist. Line 709 likewise cites a nonexistent `lvm_kaix_symbol`.
  - Evidence: grep finds both names only in comments, with no fn definition.
  - Defence: emit_reuse_donate has no definition. The C backend reads f.donor from the KFn (kir_c_fn.kai:94, 310, 344), so it derives nothing on its own. The set comes from rd_scan_capable. kir_lower_fns.kai:102 repeats the stale name, and lvm_kaix_symbol (line 709) also has no definition.
- **Second judge** (remove, net 2, risk low): emit_reuse_donate and lvm_kaix_symbol do not exist; keep that the KIR carries donor so signatures and call sites agree.

### 638-639  net 1, risk low, false-comment
- **Claim** (P120-2, C4-false-comment, 638-639): Claims the C/LLVM-text emitters do not consume KIR, so `defaults` is native-only.
  - Evidence: kir_c_prog.kai:262 and 436 take nemit_entry_defaults(kp, bmode), which reads kp.defaults (emit_native.kai:191), and feed kcg_defaults_hooks. The C backend is a KIR printer and there is no LLVM-text emitter.
  - Defence: False: kir_c_prog.kai reads kp.defaults through nemit_entry_defaults (262, 436) and kp.synth_defaults. Line 638 also ends the preceding sentence about KDOp, which stays.
- **Second judge** (remove, net 2, risk low): The C backend consumes KIR, including defaults (kir_c_ops_calls), so 'native-only' is false.

### 641-656  net 9, risk medium, bloated-comment
- **Claim** (P120-10, C3-bloat, 641-656): 16 lines of rationale for synth_defaults being a superset of defaults, with examples and oracle comparisons.
  - Evidence: Facts to keep: it covers every install_order effect with a default block, without the main_row filter, because dead fns still need a dispatch shape; install and teardown use `defaults`. About 5 lines.
  - Defence: Trim the examples and oracle comparison. Keep: superset without the main_row filter because dead fns still need a dispatch shape; install and teardown use defaults only; effects with no default block stay aborting. The sentence 'feeds ONLY ndef_synth_handlers' is false (also read by kir_c_prog 267-268 and 443-452, emit_native 277, emit_native_core 93), so do not carry it over.
- **Second judge** (remove, net 9, risk medium): Shrink to: superset of defaults for dispatch shape only, so dead fns lower; install/teardown use defaults (push/pop balance); effects without a default block still abort.

### 696-697  net 1, risk low, false-comment
- **Claim** (P120-3, C4-false-comment, 696-697): Claims the C-direct backend ignores `runners` and drives DTest/DBench/DCheck from the AST.
  - Evidence: kir_c_prog.kai:272 calls kcg_runner_driver(base, kp.runners, bmode). emit_c.kai does not exist.
  - Defence: False: kir_c_prog.kai:272 and 455 call kcg_runner_driver with kp.runners, and there is no emit_c.kai. Keep that the backends build the entry from this list.
- **Second judge** (remove, net 1, risk low): kir_c_prog drives runners from kp.runners, so the C backend does not ignore them.

## `stage2/compiler/kir_dump.kai`

### 3-8  net 2, risk low, history-comment
- **Claim** (P124-11, C2-history, 3-8): The header carries plan references ('design §7', 'Risk 2') and claims the lowering is exercised over the whole examples/ corpus. Line 79 has another '(design §5)'.
  - Evidence: test-kir (stage2/Makefile around line 11593) only iterates ../examples/kir/*.kai. The durable fact is that the output is deterministic and pinned by .kir.expected goldens.
  - Defence: The 'whole examples/ corpus' claim is wrong: test-kir walks only ../examples/kir/*.kai, and I found no corpus-wide --emit=kir walk in tools or CI. 'design §7' and 'Risk 2' are plan references (docs/kir-design.md exists). Keep the invariant that output is byte-deterministic and pinned by goldens.
- **Second judge** (remove, net 2, risk low): Drop design section and Risk labels; keep the byte-identical determinism invariant and the .kir.expected goldens.

### 9-15  net 5, risk low, false-comment
- **Claim** (P124-10, C4-false-comment, 9-15): The header says emit_kir runs the preamble 'alias-resolve, op-call desugar, register fns/variants', and that dump_* names belong to driver.kai / emit_c.kai.
  - Evidence: Lines 45-47 in the same file say alias-resolve and op-call desugar ran upstream and re-running them would double-desugar; the body only calls register_fn_decls and register_variants. There is no stage2/compiler/emit_c.kai (only emit_c_dropmask/shims/tcrec_scan).
  - Defence: The header says emit_kir runs alias-resolve and op-call desugar, but the body comment at 45-47 says those ran upstream and must not be re-run. The named emit_c.kai does not exist (only emit_c_dropmask, emit_c_shims and emit_c_tcrec_scan). At most a short note on the kir_ prefix is worth keeping.
- **Second judge** (remove, net 6, risk low): emit_kir does not run alias-resolve or desugar; its own body comment says they ran upstream. The dump_* owners named are stale.

## `stage2/compiler/kir_inline_beta.kai`

### 9-10  net 2, risk low, false-comment
- **Claim** (P127-1, C4-false-comment, 9-10): The section header names compiler/kir_uses.kai, but this code lives in kir_inline_beta.kai.
  - Evidence: ls stage2/compiler/kir_uses.kai gives No such file. The durable facts (one atom walk, binders are not uses) are in lines 11-14.
  - Defence: kir_uses.kai does not exist in stage2/compiler. git log -S shows it predates the 118e9dbc3 module merge. The invariant in lines 11-14 stays; only the file header and its blank comment line go.
- **Second judge** (remove, net 2, risk low): The header names kir_uses.kai, which does not exist. Keep lines 11-14.

## `stage2/compiler/kir_lower.kai`

### 32-34  net 3, risk low, false-comment
- **Claim** (P130-16, C4-false-comment, 32-34): Truncated LowerSt header comment ('Fields: per-function') stranded on top of the RNSlot comment.
  - Evidence: LowerSt is declared at line 70 with its own comment at 64-69. Line 35 starts the unrelated RNSlot description. The text also mirrors EmitCtx, which no longer has a definition.
  - Defence: This is the severed first half of the LowerSt comment; it continues at line 64 ('reg + block-label counters') and cites the nonexistent EmitCtx. The only rationale (a record so adding a field does not touch destructure sites) is not a trap. Restore an opening phrase at line 64.
- **Second judge** (remove, net 3, risk low): Truncated LowerSt comment stranded above the RNSlot comment.

### 537-550  net 9, risk low, bloated-comment
- **Claim** (P130-19, C3-bloat, 537-550): Fourteen-line rationale for the leading '.' in temporaries, built around surface names emitted verbatim by bind_pattern_fields.
  - Evidence: Binder registers now come from kir_local_reg (emitted name of the binder id). The fact to keep: '.tN' can never collide with a surface binder because the lexer rejects '.'; the number is per function.
  - Defence: Binder registers now come from kir_local_reg (name_place), so the verbatim-surface-name story is stale. The shortened comment must still say the leading '.' is load-bearing: it cannot collide with a binder, and kir_lower_exits.kai:71 tests for that prefix.
- **Second judge** (remove, net 11, risk low): Shrink to 3 lines: the leading '.' is rejected by the lexer, so temporaries cannot alias surface binders in the string-keyed register table.

### 619-619  net 1, risk low, false-comment
- **Claim** (P130-20, C4-false-comment, 619-619): Orphan section banner 'Top-level consts' at end of file with no code under it.
  - Evidence: It is the last line of the file, left over from a file split.
  - Defence: Section banner at end of file with no code under it. No script or gate greps for it.
- **Second judge** (remove, net 1, risk low): Banner at end of file with no code under it.

## `stage2/compiler/kir_lower_arms.kai`

### 32-37  net 6, risk low, false-comment
- **Claim** (P130-22, C4-false-comment, 32-37): Two overlapping descriptions of lowering `match scr { arms }`, placed above match_scr_is_borrowed.
  - Evidence: The function described (tag read and switch emission) is not here; line 38 starts the real comment for match_scr_is_borrowed.
  - Defence: Two duplicate descriptions of match lowering placed above match_scr_is_borrowed, which does neither. The real comment starts at line 38. No invariant is lost.
- **Second judge** (remove, net 6, risk low): Two duplicate match-lowering descriptions above match_scr_is_borrowed, which has its own comment.

### 41-47  net 4, risk low, history-comment
- **Claim** (P130-23, C2-history, 41-47): Narrates the earlier native path's leak ('mirrored only the borrowed case', 'super-linear collapse') and cites emit_c.kai match_borrow_inner as the oracle.
  - Evidence: Neither emit_c.kai nor match_borrow_inner exists. Keep: only __perceus_borrow marks a borrow; __strip_unit does not.
  - Defence: History, plus a cite of the nonexistent match_borrow_inner. Keep: owned is decref'd at exit and borrowed is not; __strip_unit is not a borrow (it erases a unit, whose decref short-circuits).
- **Second judge** (remove, net 5, risk low): Cites the nonexistent emit_c.kai and narrates a leak. Keep owned/borrowed (__perceus_borrow) and that __strip_unit is not a borrow.

### 56-64  net 2, risk low, false-comment
- **Claim** (P130-24, C4-false-comment, 56-64): Describes match_finish as mirroring emit_match_default_owned in emit_c.kai, names the drop binder __pcs_scr_drop and calls the result identical to the C oracle.
  - Evidence: Neither the file nor the function exists, and the binder is `<join>$sd` (scr_drop_name, line 342).
  - Defence: emit_c.kai and __pcs_scr_drop are stale; the binder is <join>$sd. Keep the drop placement, borrowed drops nothing, reuse-arm soundness and the self-tail ledger sentence.
- **Second judge** (remove, net 5, risk low): emit_c.kai is gone and the binder is now a fresh $sd name. Keep the drop placement, reuse-arm soundness and self-tail ledger notes.

### 317-341  net 15, risk low, bloated-comment
- **Claim** (P130-26, C3-bloat, 317-341): 25-line essay above scr_drop_name with a double-free story, a reviewer tag '(Linus #1)', a nonexistent push_local in emit_c / emit_llvm, and the stale name __pcs_scr_drop.
  - Evidence: push_local has no definition; __pcs_scr_drop occurs only in comments, and lines 326-328 (declared as such) contradict 332-333. Facts to keep: join is allocated before the fork; __pcs_scr is always declared; the drop binder is fresh per match because registers dedupe by name and nested matches would share one alloca.
  - Defence: push_local and emit_c are gone, the reviewer tag is noise, and the drop binder is <join>$sd. Keep: __pcs_scr (mark_name(MkScrutinee)) is always bound or the reuse donor is a free variable; join is allocated before the fork; only owned matches bind the drop binder; it is fresh per match because registers dedupe by name (nested double free).
- **Second judge** (remove, net 17, risk low): Keep about 8 lines: __pcs_scr is always declared under that exact name, the exit binder is owned-only and fresh per match to avoid a nested double free, and join is materialised before the fork.

### 361-365  net 3, risk low, history-comment
- **Claim** (P130-27, C2-history, 361-365): Explains that reuse-arm matches are 'no longer special-cased' and the old scrutinee dup is dead.
  - Evidence: Describes removed code. Keep: every owned match binds the exit-drop binder without a dup; the shared-donor incref is done by KConReuse.
  - Defence: Narrates removed behaviour. Keep that reuse-arm matches also bind without a dup because KConReuse increfs kept children; lines 357-360 (why no blanket dup) stay.
- **Claim** (X-comments-history-26, C2-history, 361-365): 'no longer special-cased... the old scrutinee dup that masked the under-incref'
  - Evidence: keep: every owned match binds the exit-drop binder bare
  - Defence: History of the removed scrutinee dup; keep that KConReuse increfs the shared donor so the binder is bound bare.
- **Second judge** (remove, net 4, risk low): The reuse-arm 'no longer special-cased' text is history. Keep the warning that a blanket dup over-increfs.

### 539-563  net 12, risk medium, false-comment
- **Claim** (P130-28, C4-false-comment, 539-563): The comment for dup_variant_arm_binders sits above arm_reuses, and contradicts itself: 547 says the dup is gated on `owned`, 556-557 says it must not be.
  - Evidence: dup_variant_arm_binders (567-573) gates only on arm_reuses and ignores owned. Keep: dup pointer-slot alias binders unless the arm reuses; no reuse under a region.
  - Defence: Misplaced above arm_reuses, and line 547 ('gated on owned') contradicts 555-557 and the code. Keep: pointer slots only, borrowed scrutinees need the dup too, only a reuse arm suppresses it, and no reuse under a region. The nested-binder trap is already in the pat_alias_binders doc.
- **Second judge** (remove, net 14, risk medium): Contradicts itself on gating by owned and sits above the wrong function. Keep the recursive alias set, dup for owned and borrowed, reuse arms excluded, and the region rule on arm_reuses.

### 775-775  net 1, risk low, false-comment
- **Claim** (P130-21, C4-false-comment, 775-775): Orphan section banner 'Effect handlers' at end of file.
  - Evidence: Nothing follows it.
  - Defence: Banner at end of file with nothing after it; no tool greps for it.
- **Second judge** (remove, net 1, risk low): Banner at end of file with no code under it.

## `stage2/compiler/kir_lower_bind.kai`

### 20-26  net 6, risk low, false-comment
- **Claim** (P130-29, C4-false-comment, 20-26): Header for a file compiler/kir_lower_variant.kai, citing kir_lower_ptest.
  - Evidence: Neither file exists under stage2/compiler; the code now lives in this file and kir_lower_match.kai.
  - Defence: kir_lower_variant.kai and kir_lower_ptest do not exist, and psub_is_discriminating's doc covers the question. A mention of the old filename in tools/native-parity-baseline.txt is a comment, not a dependency.
- **Second judge** (remove, net 7, risk low): Header for a nonexistent file; the #[doc] below already says what discriminates.

### 100-117  net 15, risk low, false-comment
- **Claim** (P130-30, C4-false-comment, 100-117): Header for a nonexistent kir_pat_alias.kai, narrating the earlier ad-hoc collectors and mirroring emit_pat_binds in emit_c.kai.
  - Evidence: No kir_pat_alias.kai, emit_c.kai or emit_pat_binds definition. Keep: pat_alias_binders is the single collector of alias binders that need a dup.
  - Defence: Stale header about a nonexistent kir_pat_alias.kai and emit_c.kai (emit_pat_binds survives only in frozen stage1). The single-collector rule and the alias rule are already in the pat_alias_binders #[doc]. Lines 118-123 are a separate comment and stay.
- **Second judge** (remove, net 15, risk low): Nonexistent file and emit_c oracle. Keep that pat_alias_binders is the single alias set and consumers do not re-walk patterns.

### 250-270  net 15, risk low, false-comment
- **Claim** (P130-31, C4-false-comment, 250-270): A mid-file 'compiler/kir_lower_bind.kai' header with a stale design: mirrors emit_c's emit_pat_binds*, and cites kir_lower_ptest and kir_lower_rec.
  - Evidence: Those files and functions do not exist. Keep: binds run after the arm's tests, never incref (Perceus KRC nodes own refcounting) and never recurse into lower_expr.
  - Defence: Mid-file header citing nonexistent kir_lower_ptest, kir_lower_rec and emit_c. Keep: binds run after the arm's tests, never incref (KRC nodes own it) and never recurse into lower_expr (keeps imports acyclic).
- **Second judge** (remove, net 18, risk low): Stale mid-file header. Keep that bare KLet/KProj never increfs (Perceus KRC owns it) and that binds run after the tests.

## `stage2/compiler/kir_lower_calls.kai`

### 484-504  net 12, risk low, bloated-comment
- **Claim** (P133-3, C3-bloat, 484-504): 21-line essay above lower_direct_call, with history ('Without this the args round-tripped ... the other half of the residual', 'exactly as before'). The facts to keep are: args lower at param slots, result binds at the return slot, a None sig means all boxed, raw values carry no RC.
  - Evidence: Read of lines 484-504; the P3 label and 'residual' narrate an earlier version.
  - Defence: 'Without this the args round-tripped ... residual' and 'exactly as before' narrate an earlier version. The invariants to keep are param and return slots, None sig meaning all boxed, and raw values carrying no RC. The #[doc] on line 505 is separate and stays.
- **Second judge** (remove, net 15, risk low): Keep: args lower at param slots, result binds at the return slot, a None sig is all boxed, raw values carry no RC.

### 639-650  net 3, risk low, history-comment
- **Claim** (P133-6, C2-history, 639-650): The lower_trmc_step block narrates a fixed bug ('Lowering ALL cargs (the old bug) emits ...'). Keep the present-tense warning that the self-call must not be lowered as a value.
  - Evidence: Line 642-643: 'Lowering ALL cargs (the old bug) emits the recursion `t = sym(t)` into the KIR, defeating TRMC.'
  - Defence: 'the old bug' is history. The warning not to lower the self-call as a value, and the hole-slot handling, are real invariants and stay in present tense.
- **Second judge** (remove, net 4, risk low): Drop the old-bug story and oracle names. Keep that the self-call is never lowered as a value, plus the slot and dropmask rules.

## `stage2/compiler/kir_lower_ctors.kai`

### 100-131  net 15, risk medium, bloated-comment
- **Claim** (P133-11, C3-bloat, 100-131): 32-line essay above lower_reuse_con with a change label ('native variant reuse leak.') and history ('As the old emit_reuse_gc_increfs(.., st1) did) protected only ...'). Keep: flat vs nested shapes, and shared-donor increfs must precede lower_exprs.
  - Evidence: Lines 100, 127-129 narrate the previous implementation; the dual-fork explanation is repeated at lines 313-328.
  - Defence: The 'native variant reuse leak.' label and the 'old emit_reuse_gc_increfs' narrative are history. The nested paragraph largely overlaps the lower_reuse_nested_dual comment. Keep flat versus nested, the fresh-path fallback conditions, and incref before lower_exprs.
- **Claim** (X-comments-history-25, C2-history, 126-128): 'as the old emit_reuse_gc_increfs(.., st1) did'
  - Evidence: ordering invariant survives without it
  - Defence: Reference to the old call; the incref-before-lowering ordering stays.
- **Second judge** (remove, net 18, risk medium): Keep the flat versus nested shapes, shared-donor increfs, and that they must precede lower_exprs. Drop the label and history.

### 733-735  net 1, risk low, false-comment
- **Claim** (P133-15, C4-false-comment, 733-735): The comment says a malformed record rebuild 'fall[s] back to unit defensively', but the code aborts through kir_unsupported.
  - Evidence: Lines 757 and 759-760 of lower_reuse_record call kir_unsupported, and kir_lower_scalar.kai:101-113 shows it is a panic.
  - Defence: The comment says it falls back to unit, but both arms call kir_unsupported, which panics (kir_lower_scalar.kai:101-102). The comment is false.
- **Second judge** (remove, net 1, risk low): The code aborts through kir_unsupported; it does not fall back to unit.

## `stage2/compiler/kir_lower_exits.kai`

### 45-46  net 2, risk low, false-comment
- **Claim** (P133-17, C4-false-comment, 45-46): Orphaned section banner 'variants[T]() / record literal / range / modcall-value' left over from a file split; none of those follow.
  - Evidence: The next declarations are fn_body_lowers_raw, block_value_out and lower_block_exit_drops.
  - Defence: The banner names variants, record literal, range and modcall-value lowering. The declarations that follow are fn_body_lowers_raw, block_value_out and exit drops.
- **Second judge** (remove, net 2, risk low): Banner names forms that do not follow it.

### 272-282  net 8, risk low, false-comment
- **Claim** (P133-21, C4-false-comment, 272-282): Orphaned comment for the `if` lowering (with a 'Guard #3 (P1)' plan label) sits above mk_typed_bool. The function it describes, lower_if_blocks, is in kir_lower_stmts.kai.
  - Evidence: Line 274 says 'the block-building (flat) is `lower_if_blocks`', defined at kir_lower_stmts.kai:298. Line 285 declares mk_typed_bool, whose own comment is lines 283-284.
  - Defence: It describes if lowering, which lives in kir_lower_stmts (lower_if and lower_if_blocks, the latter with its own comment). The raw-condition branch note is also at emit_native_term.kai:908. Lines 283-284 belong to mk_typed_bool and stay.
- **Second judge** (remove, net 8, risk low): Orphan above mk_typed_bool. Move about 3 lines on the raw condition staying unboxed to lower_if.

### 398-399  net 2, risk low, false-comment
- **Claim** (P133-23, C4-false-comment, 398-399): Section banner '--- match ---' heads exit-drop helpers, not match lowering.
  - Evidence: The next declarations are tcp_drop_entries, HandleAlias and handle env helpers.
  - Defence: The '--- match ---' banner heads tail-call drop entries and handle helpers, not match lowering.
- **Second judge** (remove, net 2, risk low): The 'match' banner heads exit-drop helpers.

### 508-512  net 5, risk low, false-comment
- **Claim** (P133-24, C4-false-comment, 508-512): The setjmp-split description, including the `stateful` threading from lower_handle, is attached to the HandleFork type. The code it describes is in kir_lower_calls.kai (lower_handle_fork / lower_handle_body).
  - Evidence: Line 515 declares `type HandleFork`; its own comment is lines 513-514.
  - Defence: It sits on the HandleFork type, which has its own comment at 513-514. The setjmp split is already described above lower_handle in kir_lower_calls.kai:39-46, and Ldiscard has its own comment at line 535.
- **Second judge** (remove, net 5, risk low): The setjmp split is implemented in kir_lower_calls.kai; HandleFork has its own comment.

### 537-538  net 0, risk low, false-comment
- **Claim** (P133-25, C4-false-comment, 537-538): The comment says the discard value is 'modelled as a unit store placeholder the backend fills', but the code stores KVar("__kai_discard_<sym>"), not unit.
  - Evidence: Line 551: KStore(result, KVar(cat2("__kai_discard_", sym)), KNoPos).
  - Defence: The code stores KVar(__kai_discard_<sym>), not a unit placeholder. Keep the discard-slot sentence and lines 539-543 on per-site naming.
- **Second judge** (remove, net 0, risk low): The stored value is KVar(__kai_discard_<sym>), not a unit placeholder; correct the wording.

### 643-644  net 2, risk low, false-comment
- **Claim** (P133-26, C4-false-comment, 643-644): Orphaned banner 'Perceus RC marks -> first-class KRC statements' heads lower_unit_name and kir_unw_enter, which emit no RC marks.
  - Evidence: The declarations after line 643 are lower_unit_name and kir_unw_enter.
  - Defence: The banner announces RC marks to KRC statements, but what follows is lower_unit_name and kir_unw_enter, and the file ends there.
- **Second judge** (remove, net 2, risk low): RC-mark banner heads unit_name lowering.

## `stage2/compiler/kir_lower_fns.kai`

### 317-339  net 2, risk low, false-comment
- **Claim** (P136-5, A1-speculative, 317-339): The body_fns parameter of lower_fn, lower_lam_fn, lower_clause_fn and lower_runner_loop always equals the state's own fns.
  - Evidence: Every call site passes st.fns or st0.fns (lines 154, 301, 532, 669), and ls_enter_fn_with only assigns fns: body_fns (kir_lower.kai:303).
  - Defence: The only ls_enter_fn_with callers (lines 333, 542, 687) receive st.fns or st0.fns, and the state is not changed between. In lower_runner_loop st stays st0. No other caller of these private fns.
- **Claim** (P136-6, C4-false-comment, 331-332): The comment says lower_fn enters with the EFn table already rotated to prefer `mo` by a cached lower_fns loop. Line 117 likewise says target_origin rotates the table.
  - Evidence: lower_fns passes st.fns unchanged (line 301). No rotation code exists in kir_lower*.kai; grep for 'rotat' finds only these comments and unrelated reuse rotation.
  - Defence: lower_fns passes st.fns unchanged and no EFn rotation exists in kir_lower*.kai; the 'rotation' hits are reuse rotations. Line 117 carries the same false claim.
- **Second judge** (remove, net 2, risk low): Every caller passes the state's own fns, so no rotation happens by a cached loop. Delete lines 331-332; the parameter cleanup is a separate code change.

### 363-372  net 4, risk low, false-comment
- **Claim** (P136-7, C4-false-comment, 363-372): The FFI comment says C / LLVM-text intercept the tag in emit_fn_body and build the shim from the AST, so only the native path reaches here.
  - Evidence: There is no emit_c.kai and no LLVM-text emitter in stage2; emit_fn_body exists only in stage1. The C backend (kir_c_*) consumes the KIR produced by lower_to_kir. It also carries the '(asu review)' tag on line 372.
  - Defence: body_is_ffi_extern users are extern_fn_types, ffi_callback_check, perceus_decl and KIR lowering. No C or LLVM-text path builds a shim from the AST, and stage2 has no emit_fn_body. Keep that the ETodo tag is classified here into a body-less KFnFfi, and the later note on the kai_ symbol prefix.
- **Second judge** (remove, net 6, risk low): The emit_fn_body interception by C/LLVM-text no longer exists. Keep why the body becomes KFnFfi: otherwise it lowers to a panic stub.

### 398-405  net 3, risk low, false-comment
- **Claim** (P136-8, C4-false-comment, 398-405): The comment says C / LLVM-text re-emit the protocol dispatcher body from the AST and never reach this branch.
  - Evidence: lower_to_kir is the input of every current backend (driver_emit.kai:102, driver_backend.kai:57/241/308), and no LLVM-text or AST C emitter remains in stage2.
  - Defence: Every backend consumes KIR from lower_to_kir, so no C or LLVM-text path re-emits the dispatcher from the AST. Rewrite: keep why the marker becomes a runtime dispatch here (otherwise it lowers to a panic stub).
- **Second judge** (remove, net 5, risk low): C/LLVM-text AST re-emission no longer exists. Keep that the marker lowers to a boxed kaix_proto_dispatch call, else it panics.

## `stage2/compiler/kir_lower_forms.kai`

### 192-193  net 1, risk low, false-comment
- **Claim** (P136-21, C4-false-comment, 192-193): The comment says this mirrors the C backend's materialize_fixed_vec reached from box_wrap.
  - Evidence: grep finds no definition of materialize_fixed_vec in stage1 or stage2.
  - Defence: No definition of materialize_fixed_vec exists in stage0, stage1 or stage2; only two comments name it (here and emit_native_vec.kai:379). Keep the border-copy description.
- **Second judge** (remove, net 1, risk low): materialize_fixed_vec does not exist anywhere outside comments.

### 420-421  net 2, risk low, false-comment
- **Claim** (P136-19, C4-false-comment, 420-421): Orphaned banner 'Holes / todo! → panic stub' sits above record-literal lowering.
  - Evidence: The next declaration is lower_record_lit and its comment; no hole or todo lowering follows.
  - Defence: The banner is at line 420 (not 421-422) and is followed by record-literal lowering. No hole or todo lowering sits under it.
- **Second judge** (remove, net 2, risk low): Panic-stub banner sits above record-literal lowering.

## `stage2/compiler/kir_lower_match.kai`

### 18-20  net 1, risk low, false-comment
- **Claim** (P136-30, C4-false-comment, 18-20): File header for kir_lower_ptest_seal.kai in the middle of kir_lower_match.kai.
  - Evidence: No such file exists in stage2/compiler.
  - Defence: kir_lower_ptest_seal.kai does not exist. The description of the sealing helpers is useful as a section banner, so only the false file header needs to go.
- **Second judge** (remove, net 1, risk low): Drop the nonexistent file name; keep the description of the test-sealing section.

### 140-147  net 4, risk low, false-comment
- **Claim** (P136-31, C4-false-comment, 140-147): Header for the non-existent kir_lower_ptest.kai.
  - Evidence: No such file exists; the 'a test not emitted is a silent miscompile' sentence is the part worth keeping.
  - Defence: kir_lower_ptest.kai does not exist, though kir_lower_bind comments also cite it. Keep 'a test that is not emitted is a silent miscompile' and that binds run after the tests.
- **Second judge** (remove, net 4, risk low): Nonexistent file header. Keep that tests read borrowed and that a missing test is a silent miscompile.

### 371-387  net 12, risk low, false-comment
- **Claim** (P136-32, C4-false-comment, 371-387): Mid-file module header that claims this module holds only list-pattern test and bind emission, with the driver in kir_lower_walk, and cites C-direct and LLVM emitters.
  - Evidence: The file also holds the ptest, literal and record lowering. lower_list_match is in kir_lower_stmts.kai:530. There is no llvm_emit_pat_list, and emit_pat_test_list exists only in stage1.
  - Defence: The module-ownership claim is false, and there is no llvm_emit_pat_list; emit_pat_test_list exists only in stage1. Keep that cons arms share one runtime tag and so need length-aware tests.
- **Second judge** (remove, net 14, risk low): Stale module header citing removed emitters. Keep 2 lines: cons arms share a tag, so lists need a length-aware decision tree.

### 665-685  net 10, risk medium, history-comment
- **Claim** (P136-35, C2-history, 665-685): The structural-incref comment narrates a past omission and its fix, and cites a kir_pat_alias.kai that does not exist.
  - Evidence: 'The KIR emitter omitted that structural incref ... over-freed'. pat_alias_binders is defined in kir_lower_bind.kai:145. The reuse-arm gating rule must stay.
  - Defence: It narrates a past omission, and kir_pat_alias.kai does not exist (pat_alias_binders is in kir_lower_bind.kai). Keep the rule that alias binders are borrows that need a dup, gated off for reuse arms.
- **Second judge** (remove, net 14, risk medium): Keep that alias binders are borrows needing a KDup before the exit decref, and that reuse arms are excluded. Drop the past omission and nonexistent files.

### 713-719  net 5, risk low, history-comment
- **Claim** (P136-36, C2-history, 713-719): Bug story ('the gap3 rotation UAF ... recycled into a cycle') appended to the EMatch boundary rule.
  - Evidence: Lines 709-712 already state the durable invariant: a reuse consumes the nearest enclosing match's scrutinee.
  - Defence: Bug story after the rule. Keep: do not descend into a nested EMatch, because that under-increfs the outer arm's kept children.
- **Second judge** (remove, net 5, risk low): Keep that the search stops at a nested EMatch because its reuse consumes the inner scrutinee; drop the UAF story.

### 788-804  net 13, risk low, bloated-comment
- **Claim** (P136-33, C3-bloat, 788-804): Seventeen-line essay under a header for the non-existent kir_lower_lit.kai, naming the wrong driver module.
  - Evidence: lower_lit_match is in kir_lower_stmts.kai:624, not kir_lower_walk. kir_lower_stmts.kai:490-496 already explains why literal arms need an equality tree.
  - Defence: kir_lower_lit.kai does not exist and the driver is in kir_lower_stmts.kai:624. The reason for an equality tree is at kir_lower_stmts.kai:490-496, which also cites the missing file.
- **Second judge** (remove, net 15, risk low): Essay under a nonexistent file name; the next comment already describes literal matches.

### 904-933  net 23, risk low, bloated-comment
- **Claim** (P136-34, C3-bloat, 904-933): Thirty-line essay under a header for the non-existent kir_lower_rec.kai, describing past failure modes and saying only literal fields are tests.
  - Evidence: rec_has_discriminating_field (lines 967-971) also counts variant, list and nested patterns. lower_record_match is in kir_lower_stmts.kai:697. The reason is already given at kir_lower_stmts.kai:499-508.
  - Defence: kir_lower_rec.kai does not exist. 'Literal fields are the tests' is contradicted by psub_is_discriminating, and lines 952-960 already state the current rule. Keep a short section note.
- **Second judge** (remove, net 27, risk low): Nonexistent file, past failure modes, and a wrong claim that only literal fields test. About 2 lines suffice.

### 958-960  net 2, risk low, history-comment
- **Claim** (P136-37, C2-history, 958-960): 'The old check counted ONLY literal fields ... (hashmap_collision miscompile)'.
  - Evidence: It describes removed code; lines 954-958 state the current rule.
  - Defence: It describes removed code; the preceding lines state the rule that variant, list and nested record fields discriminate.
- **Claim** (X-comments-history-24, C2-history, 958-960): 'The old check counted ONLY literal fields... miscompile'
  - Evidence: rule is stated at 953-958
  - Defence: Past miscompile story; the discrimination rule above states the invariant.
- **Second judge** (remove, net 2, risk low): Drop the old-check story; keep what makes a field discriminate.

## `stage2/compiler/kir_lower_raw.kai`

### 1-56  net 36, risk medium, bloated-comment
- **Claim** (P139-2, C3-bloat, 1-56): 56-line module essay with design history and lane labels ('asu, Camino A', 'P1', 'the under-ref fix', 'The fix', the 9.88131e-324 corruption anecdote). It can be about 16 lines: the KIR follows the .mode of the unbox pass, the operand type gates comparisons, a Char box is minted fresh per use, and Byte ops mask at 8 bits.
  - Evidence: Lines 11-12, 24, 33 carry plan labels; the rest restates what kir_kind_is_raw (222-292) and its local comments describe.
  - Defence: The header carries plan labels and narrative. Keep about 18-20 lines: mode-slave and perceus skip-raw (re-boxing is a use-after-free), a fresh box per Char or Byte use, the operand-type gate, the slot-per-family rule, and Byte 8-bit masking with checked division.
- **Second judge** (remove, net 38, risk medium): Keep the mode-following rule, operand-type gating, fresh Char/Byte boxes, 8-bit masking and checked division. Drop labels, anecdotes and stale file names.

### 207-215  net 5, risk low, false-comment
- **Claim** (P139-5, C4-false-comment, 207-215): kir_node_is_raw comment lists only Real forms and says a call or field read of an MUnboxed Real is not raw-promoted.
  - Evidence: kir_kind_is_raw returns true for EField (283) and for ECall vec_get, unit coercion, scalar conversion and bit op (284-289).
  - Defence: False on field reads and calls (lines 283-289 promote some) and it lists only Real. Keep that the operand type gates comparisons and logicals, and that other forms stay boxed to avoid an unbox/rebox round trip.
- **Second judge** (remove, net 7, risk low): Field reads and vec_get calls can be raw. About 2 lines: true only for MUnboxed nodes of a raw form.

### 222-228  net 3, risk low, false-comment
- **Claim** (P139-6, C4-false-comment, 222-228): Says Int arithmetic is raw for `i+ i- i*` with `/` and `%` excluded (P1 guard #2).
  - Evidence: Line 256 calls kir_op_is_raw_iint_arith, which is binop_is_arith (operators.kai:71-78) and includes BoDiv and BoMod.
  - Defence: False: binop_is_arith (operators.kai:71-78) includes BoDiv and BoMod. Keep that children are inspected so boxed nodes never enter the scalar path.
- **Second judge** (remove, net 4, risk low): / and % are raw (binop_is_arith). Keep that comparisons route by operand type.

### 247-251  net 0, risk low, false-comment
- **Claim** (P139-7, C4-false-comment, 247-251): Inline comment says `/` is excluded from the Int raw set.
  - Evidence: binop_is_arith includes BoDiv; the comment at 367-370 says `/` and `%` are raw.
  - Defence: Only the parenthesis saying `/` is excluded is false. The type-before-operator gating trap in the rest of the comment is real and should stay.
- **Second judge** (remove, net 0, risk low): Delete the '/ excluded' parenthetical; keep the trap about routing by result type.

## `stage2/compiler/kir_lower_scalar.kai`

### 56-64  net 9, risk low, false-comment
- **Claim** (P139-25, C4-false-comment, 56-64): Orphaned block left by a file split: 'This module is the Expr-SCC: the mutual recursion lower_expr, lower_call, ...'.
  - Evidence: This file holds scalar, list, lambda and vec helpers; the recursive walk is in kir_lower_walk.kai (kir_lower_raw.kai:15-16 says so).
  - Defence: The block describes the Expr recursion, which is not in this file (it holds helpers; the walk is in kir_lower_walk.kai). It is an orphan of a file split.
- **Second judge** (remove, net 9, risk low): Orphan from a file split; this module is not the Expr-SCC.

### 298-299  net 2, risk low, false-comment
- **Claim** (P139-29, C3-bloat, 298-299): '--- Blocks ---' banner with no block lowering under it.
  - Evidence: What follows is lower_field_read, then Vec read/write helpers.
  - Defence: The '--- Blocks ---' banner is followed by field-read and Vec helpers, with no block lowering under it.
- **Second judge** (remove, net 2, risk low): 'Blocks' banner heads field-read lowering.

## `stage2/compiler/kir_lower_sig.kai`

### 606-618  net 2, risk low, false-comment
- **Claim** (P139-37, C4-false-comment, 606-618): Comments claim to mirror emit_llvm's lvm_default_install_for_effect and lvm_kaix_symbol, which no longer exist.
  - Evidence: No stage2/compiler/emit_llvm* file and no `fn lvm_*` definition; only comment mentions remain.
  - Defence: There is no emit_llvm* file and no lvm_* function, only comment mentions (also kir.kai:709 and emit_native_def.kai:56). Drop the two 'mirror of' sentences and keep the KDefault and kaix_ forwarder explanation.
- **Second judge** (remove, net 2, risk low): The mirrored emit_llvm functions do not exist; drop those two sentences and keep the mapping explanation.

### 741-764  net 14, risk low, bloated-comment
- **Claim** (P139-39, C3-bloat, 741-764): 24-line essay with fixture names and parity history over kir_synth_handler_effects. The facts to keep: it covers every declared effect because dead fns still emit KPerform, and op position is the Ev field offset.
  - Evidence: Lines 750-763 narrate specific programs (today : Date, pump_lines, stream_early_stop) and C-direct byte parity.
  - Defence: Drop the fixture and parity narrative. Keep about 9-10 lines: superset of the install set; a dead fn's KPerform needs a synth decl or nemit_perform aborts; the thunk symbol is never called; op order is the Ev field offset; iterate declared effects, not install_order.
- **Second judge** (remove, net 18, risk low): Shrink 24 lines to about 6. Keep: it is a superset of the install set; dead fns still emit KPerform and nemit_perform aborts without it; op declaration order is the Ev field offset; iterate declared effects, not install_order.

## `stage2/compiler/kir_lower_stmts.kai`

### 272-334  net 9, risk low, history-comment
- **Claim** (P142-9, X1-duplicate, 272-334): `lower_if_discard` repeats `lower_if`'s raw-or-boxed condition lowering. A shared condition helper covers both.
  - Evidence: Lines 272-280 and 326-334 are the same fork, differing only in the continuation.
  - Copy that stays: stage2/compiler/kir_lower_stmts.kai:272
  - Defence: Both forks lower raw or boxed and then apply tcp_after. A small lower_cond helper covers them. lower_expr alone is not a substitute because it boxes raw nodes. After the helper's own lines the net is about 3, not 6.
- **Claim** (P142-20, C3-bloat, 283-297): The raw-if join essay includes a review reference `(Linus review #1)` and the history of the removed box/unbox round trip.
  - Evidence: Lines 285 and 292-293 narrate review and history. The durable facts are: declare the join before the condbr, a raw join takes the raw slot, and it carries no RC.
  - Defence: The review tag and the removed round-trip history can go. Keep: join declared by KLet before the condbr, a raw join takes the raw slot, Bool/Char ifs stay SBoxed, and a raw join carries no RC.
- **Second judge** (remove, net 9, risk low): Lines 283-297 carry a review tag and removed round-trip history. Keep: join KLet precedes the condbr, a raw if joins in a raw slot, no RC on it. The duplicated condition code is a code finding and is not counted here.

### 463-481  net 3, risk low, history-comment
- **Claim** (P142-21, C2-history, 463-481): Narrates the former single match_finish (`lower_match no longer wraps`) and cites `asu review`. The same review tag is at line 514, and `rule 4` at line 580.
  - Evidence: Lines 463-466 and 479; the repo bans narrative and plan labels in comments.
  - Defence: Lines 463-466 narrate the former single match_finish, and 'asu review' and 'rule 4' are process labels. Keep the fresh per-match $sd invariant and the guard/all-binder rationale, including the KTagOf-on-scalar fault.
- **Second judge** (remove, net 8, risk low): Drop the former-behaviour narrative and review tag. Keep: a fresh drop binder per match path; guarded or all-binder matches need the linear chain; KTagOf on a scalar segfaults.

### 548-554  net 5, risk low, false-comment
- **Claim** (P142-14, C4-false-comment, 548-554): The header of `lower_list_arms` says the alias dup is gated on `owned` and not reuse. The code dups owned or borrowed arms alike. The in-body comments at 571-583 already describe the real rule.
  - Evidence: Line 579 is `if not arm_reuses(body, st_body)` with no `owned` test, and line 580 says `Owned OR borrowed`.
  - Defence: The header says the dup is gated on owned, but line 579 tests only arm_reuses, and lm_dup_alias_binders (kir_lower_match.kai:697) has no ownership gate. The in-body comment states the real rule. Keep a short line saying each alias binder gets a KDup. Line 570 ('non-reuse owned arm') has the same error.
- **Second judge** (remove, net 6, risk low): Header says the dup is gated on owned, but the code gates only on not arm_reuses; the in-body comment states the real rule.

### 810-822  net 5, risk low, history-comment
- **Claim** (P142-22, C2-history, 810-822): The default-arm comment narrates how the path used to behave (`This path now only runs`, `no longer collapse`, `was an unbound register`).
  - Evidence: Lines 811-815 and 819-820.
  - Defence: 'This path now only runs', 'no longer collapse' and 'was an unbound register' are history. Keep that literal matches are diverted before the switch and that PBind, PNarrow and PAs defaults must bind scrv.
- **Second judge** (remove, net 7, risk low): Narrates past behaviour. Keep: only reached for a variant match with one catch-all; PBind, PNarrow and PAs must bind the scrutinee before the body.

### 1044-1045  net 1, risk low, false-comment
- **Claim** (P142-16, C4-false-comment, 1044-1045): Says a non-discriminating pattern's fail label is its body label. The fail label is kept distinct from the body label.
  - Evidence: The comment above lower_guard_arms says `Keeping next_fail distinct from the body label`, and guard_emit_pat_test in kir_lower_arms.kai branches to a fresh body label and leaves fail_lbl live.
  - Defence: False: guard_pat_passthrough (kir_lower_arms.kai) opens a fresh body label, branches to it and returns fail_lbl untouched and distinct. The comment at 1070-1072 already says so.
- **Second judge** (remove, net 1, risk low): lower_guard_arms says next_fail is deliberately kept distinct from the body label, contradicting this claim.

## `stage2/compiler/kir_lower_walk.kai`

### 36-42  net 1, risk low, history-comment
- **Claim** (P142-23, C2-history, 36-42): Author and track labels (`asu, Camino A`, `the boxed families other lanes own ... purely additive`).
  - Evidence: Lines 36 and 41-42.
  - Defence: 'asu, Camino A' and 'other lanes own ... purely additive' are process labels banned by the repo rules. The MUnboxed boxing invariant around them stays, so the net saving is about 1 line.
- **Second judge** (remove, net 2, risk low): Author, track and lane labels go. The raw-then-box-at-border rule stays.

### 104-122  net 9, risk low, bloated-comment
- **Claim** (P142-18, C3-bloat, 104-122): Long field-read and and/or explanations at the dispatch arms repeat the comments on lower_field_boxed and lower_binop_boxed. Keep the short-circuit rationale once, at the function.
  - Evidence: Lines 209-210 and 248-249 state the same facts.
  - Defence: The field-read text largely repeats lines 209-210. The and/or block has facts that 248-249 lack: the divide-by-zero guard case, and that the C backend hides the problem through ?: while the native kaix_and gets materialised arguments. Move that trap to lower_binop_boxed rather than delete it, so the saving is about 9, not 14.
- **Second judge** (remove, net 14, risk low): lower_field_boxed and lower_binop_boxed already state both the drop-the-base rule and the short-circuit rule.

### 185-188  net 3, risk low, false-comment
- **Claim** (P142-17, C4-false-comment, 185-188): Names a nonexistent `bang_success_variant` (the function is `bang_success_ctor`) and repeats the full comment on `lower_bang`.
  - Evidence: grep finds bang_success_ctor at emit_shared_lams.kai:583 and no bang_success_variant definition. The same text is at kir_lower_stmts.kai:428-436.
  - Defence: bang_success_variant does not exist in code (only in old lane-experience docs); the function is bang_success_ctor. The full explanation is at stmts.kai:428-436, so one line is enough here.
- **Second judge** (remove, net 3, risk low): Names bang_success_variant, but the function is bang_success_ctor; the full explanation sits on lower_bang.

### 202-205  net 2, risk low, history-comment
- **Claim** (P142-24, C2-history, 202-205): Process narration (`during development`, `lane discipline`). Related labels: `original lower_expr body` (63), `asu review` (172), `the family's root bug` (555), `Risk 2a` (592).
  - Evidence: grep for lane, asu, Risk 2a, original in the file.
  - Defence: 'during development' and 'lane discipline' are process narration. Keep the one fact that an unhandled node must fail the build and not lower to unit. This range does not overlap P142-11.
- **Second judge** (remove, net 2, risk low): Lane-discipline narration. Keep that an unlowered node must trap rather than become unit.

### 607-623  net 10, risk medium, bloated-comment
- **Claim** (P142-19, C3-bloat, 607-623): The comment on lower_tcrec_args states the param-slot rule twice in two stacked paragraphs, with a P3 plan label, a past timing figure and past miscompile results. A few lines on the slot-versus-mask rule are enough.
  - Evidence: Lines 607-615 and 616-623 both say an arg lowers raw only at a raw param slot.
  - Defence: The two paragraphs state the slot rule twice, with a plan label and a past timing. Keep the trap that a Char or Handle param is mask=true but SBoxed, which is why the slot is used and not the mask.
- **Second judge** (remove, net 11, risk medium): Two stacked paragraphs with plan label and timings. Keep the trap: use the param slot, not mask[i], because Char and Handle are masked but boxed.

## `stage2/compiler/kir_sroa_flow.kai`

### 7-8  net 2, risk low, restating-comment
- **Claim** (P145-1, C3-bloat, 7-8): Private comment above sr_alias_names says the same thing as the #[doc] on line 9.
  - Evidence: Lines 7-9 both say 'The registers that only ever carry the record'. The extra words (copies and join registers) can go into the one-line doc.
  - Defence: The comment only adds what the set contains (copies and join registers), which sr_grow_stmts shows directly and which can be folded into the #[doc] synopsis. It holds no invariant or trap.
- **Second judge** (remove, net 2, risk low): Repeats the doc line below; the detail about copies and join registers is evident from the code.

## `stage2/compiler/kir_syms.kai`

### 279-280  net 2, risk low, false-comment
- **Claim** (P145-5, C4-false-comment, 279-280): Leftover file header naming compiler/kir_reach.kai, which does not exist; it now sits in the middle of kir_syms.kai.
  - Evidence: ls compiler/kir_reach.kai: no such file. The explanatory paragraph below it (281-289) is still valid.
  - Defence: Searched stage2, docs and tools for kir_reach: no such file, and this header is the only file reference. The explanation below it stays.
- **Second judge** (remove, net 2, risk low): Header names kir_reach.kai, which does not exist.

## `stage2/compiler/layout_derive.kai`

### 11-14  net 1, risk low, false-comment
- **Claim** (P145-22, C4-false-comment, 11-14): Module doc refers to a `layout_synth` that does not exist.
  - Evidence: grep for layout_synth over the tree's compiler sources finds only this line.
  - Defence: No layout_synth source exists; the other mentions are historical lane notes in docs. The sentence about the bin_put_uint_be/le fold should be kept without the comparison.
- **Second judge** (remove, net 2, risk low): Refers to layout_synth, which does not exist; drop that comparison from the module doc.

### 338-339  net 2, risk low, bloated-comment
- **Claim** (P145-26, C3-bloat, 338-339): Orphaned column-header comment after the type it was meant to label.
  - Evidence: '#                         name    width  order' follows 'type LayoutField = LFld(String, Int, ByteOrder)' and labels nothing.
  - Defence: A column header placed after the single-line type it describes. The type's own comment already says name, byte width and byte order.
- **Second judge** (remove, net 2, risk low): Orphaned column header; the accessors below name the fields.

### 340-350  net 3, risk low, restating-comment
- **Claim** (P145-27, C1-restates, 340-350): #[doc] strings on the private accessors lf_name, lf_width and lf_order only restate their names.
  - Evidence: 'The field name of a Layout field.' on lf_name, and likewise for width and order. All three are private, so the pub doc requirement does not apply.
  - Defence: lf_name, lf_width and lf_order are private. CLAUDE.md requires #[doc] only on pub symbols, and these strings restate the names.
- **Second judge** (remove, net 3, risk low): Doc strings on private accessors only restate their names; the mandatory-doc rule covers pub only.

## `stage2/compiler/lex.kai`

### 388-393  net 4, risk low, false-comment
- **Claim** (P148-1, C4-false-comment, 388-393): The TkRegex comment says it is `/pattern/`, emitted only after the identifier `matches`.
  - Evidence: The only producer is lex_tilde/lex_regex (lines 296-297, 828), which fires on `~r/` with no look at the previous token.
  - Defence: False: lex_tilde/lex_regex fire on `~r/` with no previous-token check. Keep a short note that the span covers both delimiters (now `~r/` and `/`), since the parser slices the pattern from it.
- **Second judge** (remove, net 4, risk low): The literal is ~r/.../, not /pattern/ after matches. Keep a short note that the span covers the delimiters.

### 1023-1025  net 1, risk low, false-comment
- **Claim** (P148-2, C4-false-comment, 1023-1025): Says `42i64` is rejected as a lex error instead of becoming complex `42i` plus `64`.
  - Evidence: lex_width_after_i returns None, then line 1099 emits TkComplex and `64` follows. docs/info/syntax.md:980-983 documents exactly that; `kai lint` reports a parse error, not a lex error.
  - Defence: The 'lex error' clause is false: the code emits TkComplex then `64`, and docs/info/syntax.md:980-983 says it is a parse error. The fact that `i64` is deliberately not a suffix is worth keeping, so this is a rewrite.
- **Second judge** (remove, net 1, risk low): 42i64 is not rejected by the lexer: it falls to TkComplex followed by 64.

### 1071-1077  net 3, risk low, false-comment
- **Claim** (P148-3, C4-false-comment, 1071-1077): Header lists 'Three outcomes' (width, complex, fallback) and omits the Decimal `d` and BigInt `n` branches.
  - Evidence: Lines 1090-1098 produce TkDecimal and TkBigInt.
  - Defence: The 'Three outcomes' list omits `d` and `n`, which carry their own inline comments. Keep the whitespace and Real-base invariant at 1078-1081.
- **Second judge** (remove, net 3, risk low): Lists three outcomes but omits the d and n suffixes. Keep that whitespace ends the scan and widths apply to integers only.

## `stage2/compiler/lint.kai`

### 30-32  net 2, risk low, restating-comment
- **Claim** (P148-14, C3-bloat, 30-32): Note on where LintFinding is defined, repeated across the lint modules.
  - Evidence: The type and its doc are at lint_idiom.kai:19-21; the import line already says where it comes from.
  - Defence: Private comment restating where the type lives (and 're-exported' is loose); the type is declared and documented in lint_idiom.
- **Second judge** (remove, net 2, risk low): Provenance note that the import and type definition already show.

### 33-34  net 2, risk low, false-comment
- **Claim** (P148-20, C4-false-comment, 33-34): Section banner 'discard_pure_value' sits above lint_program; the discard code is at lines 218-293.
  - Evidence: Line 35 documents lint_program, which runs every lint.
  - Defence: Banner sits above lint_program, which runs every lint; the discard code is much further down.
- **Second judge** (remove, net 2, risk low): discard_pure_value banner sits above lint_program, far from the discard code.

## `stage2/compiler/lint_idiom.kai`

### 261-262  net 2, risk low, false-comment
- **Claim** (P148-15, C4-false-comment, 261-262): Orphaned note saying LintFinding is defined in compiler.lint_idiom, placed mid-file inside that module.
  - Evidence: Followed by deadcode_file_findings; the type is declared at line 21.
  - Defence: Orphan note inside the module that declares LintFinding at line 21.
- **Second judge** (remove, net 2, risk low): Orphaned note inside the very module it names.

### 411-412  net 2, risk low, false-comment
- **Claim** (P148-16, C4-false-comment, 411-412): Same orphaned LintFinding note above effect_findings.
  - Evidence: Duplicate of lines 261-262.
  - Defence: Same orphan note; no invariant.
- **Second judge** (remove, net 2, risk low): Same orphaned note above effect_findings.

### 532-533  net 1, risk low, false-comment
- **Claim** (P148-21, C4-false-comment, 532-533): Says the scan mirrors lint.kai's 'purity sources'; lint.kai has no purity analysis.
  - Evidence: grep 'pure' in lint.kai matches only the discard_pure_value rule name.
  - Defence: lint.kai has no purity analysis (grep 'pur' finds only the rule name). Lines 530-532 up to 'handler for it.' stay.
- **Second judge** (remove, net 1, risk low): lint.kai has no purity analysis to mirror.

## `stage2/compiler/lint_redundant.kai`

### 11-12  net 2, risk low, restating-comment
- **Claim** (P148-17, C3-bloat, 11-12): First copy of the LintFinding provenance note.
  - Evidence: Repeated three times in this file (11, 130, 390).
  - Defence: Provenance only; the import of lint_idiom and the LF constructions already show it.
- **Second judge** (remove, net 2, risk low): LintFinding provenance is visible from the code.

### 130-131  net 2, risk low, restating-comment
- **Claim** (P148-18, C3-bloat, 130-131): Second copy of the LintFinding provenance note.
  - Evidence: Same text as lines 390-391.
  - Defence: Repeated provenance note with no invariant.
- **Second judge** (remove, net 2, risk low): Second copy of the same provenance note.

### 390-391  net 2, risk low, restating-comment
- **Claim** (P148-19, C3-bloat, 390-391): Third copy of the LintFinding provenance note.
  - Evidence: Same text as lines 130-131.
  - Defence: Third copy of the same note.
- **Second judge** (remove, net 2, risk low): Third copy of the same provenance note.

## `stage2/compiler/migrate.kai`

### 587-587  net 1, risk low, bloated-comment
- **Claim** (P151-17, C3-bloat, 587-587): Comment explaining that a list match runs on an already-mapped list; no fact a reader needs. Same remark at lines 614-615.
  - Evidence: mig_tykind and mig_result_args are ordinary matches.
  - Defence: Only says where an ordinary match happens; no invariant.
- **Second judge** (remove, net 1, risk low): States nothing beyond the call on the lines below.

### 614-615  net 1, risk low, bloated-comment
- **Claim** (P151-18, C3-bloat, 614-615): 'The input is a fresh runtime list (post-map), so this list-match is safe' is leftover rationale. Only the first sentence says anything.
  - Evidence: A two-element list match needs no safety argument.
  - Defence: The first sentence is useful. The safety argument is leftover: migrate.kai does ordinary list matches elsewhere (is_core_site, last_import_loop).
- **Second judge** (remove, net 1, risk low): Only the first sentence, flip a two-element list, says anything.

## `stage2/compiler/module_table.kai`

### 22-24  net 2, risk low, false-comment
- **Claim** (P151-23, C4-false-comment, 22-24): Says selective imports bring every public decl into the unqualified scope. They do not.
  - Evidence: On kai 0.210.2, 'import m.{a}' followed by a call to b() fails with '`b` is not imported in this file'. The file's own lines 152-154 also say a selective import binds the qualifier alone.
  - Defence: Verified false with kai 0.210.2: after import m.{a}, a bare b() is rejected while m.b() passes. Keep the short true part, that selective imports do not pre-filter the exports list.
- **Second judge** (remove, net 2, risk low): scope_imports documents that selective imports open nothing, contrary to this claim.

### 47-49  net 3, risk low, restating-comment
- **Claim** (P151-24, C1-restates, 47-49): Comment repeats the doc string on line 50 and names the caller.
  - Evidence: 'Returns true when fn_name is in the module's unstable export list' is the same as #[doc] 'True when the module marks fn_name unstable.'
  - Defence: Repeats the doc string; the caller note carries no invariant.
- **Second judge** (remove, net 3, risk low): Repeats the doc string below and names the caller.

## `stage2/compiler/modules.kai`

### 642-644  net 3, risk low, false-comment
- **Claim** (P154-5, C4-false-comment, 642-644): The comment says SVar should not survive the desugar pass that runs before rqc, so the arm is only defensive. It does survive.
  - Evidence: surface_lower.kai:492 keeps SVar. var lowering (lower_vars_decls) is called only from post_resolve.kai:36, after the scoping chain (front_chain.kai) that runs rqc_segmented. The arm is live.
  - Defence: The comment is false. front_chain.kai runs rqc_segmented and core_front.kai:108 runs rqc_decls, both before post_resolve.kai:36 lowers var. surface_lower keeps SVar. Only the comment goes: the arm is live and must stay (see B1).
- **Second judge** (remove, net 3, risk low): rqc_decls runs before surface lowering (core_front.kai 108 vs 114) and later passes still match SVar, so the arm is live.

## `stage2/compiler/modules_homes.kai`

### 36-40  net 3, risk low, history-comment
- **Claim** (P154-11, C2-history, 36-40): Comment narrates a past omission ('silently inherited the PREVIOUS decl's home ... this walker owes the same reads').
  - Evidence: Only 'forms with a module_origin slot reset from it, like DFn' describes current behaviour.
  - Defence: Narrates a past omission and points to decl_names.kai and nt_home, neither of which exists in the tree (grep -rnw and find). Keep two lines: forms with a module_origin slot reset from it, and a missing case would inherit the previous decl's home.
- **Second judge** (remove, net 3, risk low): Drop the past-omission story. Keep: every form with a module_origin must reset the home or it inherits the previous one.

### 91-107  net 8, risk medium, bloated-comment
- **Claim** (P154-10, C3-bloat, 91-107): A 17-line essay on home back-propagation, much of it a narrative of the failure that happens without the anchored flag.
  - Evidence: The facts to keep are the left-to-right scan, the retroactive assignment to derived entries only, and that the walk stops at anchored entries. About 8 lines. propagate_home_back (166-171) already restates the rule.
  - Defence: The HomeAnchor and propagate_home_back comments already state the anchored-flag rule. Keep the algorithm summary and one line saying imports land depth-first (leaf before mid), which the neighbouring comments do not state.
- **Second judge** (remove, net 10, risk medium): Shrink to the algorithm plus the trap: the anchored flag stops the back-walk from overrunning an imported module's own decls.

### 408-414  net 6, risk low, false-comment
- **Claim** (P154-9, C4-false-comment, 408-414): An orphaned comment about the module name an EModCall must carry sits above scope_imports, which has its own different doc.
  - Evidence: The function it describes, me_emit_name, lives in module_table.kai:336-340 with its own #[doc].
  - Defence: Orphaned comment above scope_imports. The alias and last-entry trap is already stated at module_table.kai:146-172 and in the #[doc] of me_emit_name.
- **Second judge** (remove, net 6, risk low): Orphaned above scope_imports. Keep one line at me_last_name_for_origin: per-file aliases are prepended, so the last entry is the global one.

## `stage2/compiler/modules_paths.kai`

### 64-76  net 10, risk low, false-comment
- **Claim** (P154-12, C4-false-comment, 64-76): The doc of core_module_files first describes a loader (paths, caches, PLS, .kab fallback) that it is not, then claims there is no escape hatch beyond rebuilding with another KAI_STDLIB_PATH.
  - Evidence: core_module_files takes no arguments and returns a literal list (lines 78-115). stage2/runtime/core_ops_io.h:486-493 reads the KAIKAI_STDLIB_PATH env override.
  - Defence: The doc describes a loader with paths, caches and a .kab fallback, but the function takes no arguments and returns a literal list. 'No escape hatch' is false: core_ops_io.h:492 reads KAIKAI_STDLIB_PATH, which the Makefile also uses. A short #[doc] synopsis must remain.
- **Second judge** (remove, net 10, risk low): Describes paths, caches and a PLS result for a zero-argument list function. Keep a short doc saying these core modules are always loaded.

### 266-275  net 10, risk low, false-comment
- **Claim** (P154-14, C4-false-comment, 266-275): A comment about the import_name parameter and ModuleEntry registration sits above format_cycle_chain, which has no such parameter.
  - Evidence: import_name exists only in driver_imports.kai (lines 37, 110, 155).
  - Defence: Describes an import_name parameter that format_cycle_chain does not have. import_name lives in driver_imports.kai, and I found no handling of an empty import_name there, so the second paragraph is stale too.
- **Second judge** (remove, net 10, risk low): Describes an import_name parameter that format_cycle_chain does not have.

## `stage2/compiler/monomorph.kai`

### 34-59  net 26, risk low, false-comment
- **Claim** (P157-2, C4-false-comment, 34-59): A '---- monomorphise ----' essay with no code under it. monomorphise lives in monomorph_pass.kai. It names a nonexistent rewrite_callsites_decls and narrates the removed try_rewrite_show_dim_real workaround.
  - Evidence: The next item is the doc of type LeakTy. The only rewriter is rewrite_callsites_decls_full. try_rewrite_show_dim_real appears in no compiler source other than this comment. monomorphise already has a doc at monomorph_pass.kai:46.
  - Defence: No code sits under it. Its facts survive elsewhere: monomorphise doc in monomorph_pass.kai, the units-distinguish-specs comments in monomorph_mangle.kai, ty_eq, and the emit_spec comments on body substitution. try_rewrite_show_dim_real occurs only here, in CHANGELOG and in an example header.
- **Second judge** (remove, net 26, risk low): Essay with no code under it, naming a nonexistent function and a removed workaround; monomorphise has its own doc.

### 60-76  net 14, risk low, false-comment
- **Claim** (P157-3, C4-false-comment, 60-76): The doc block describes a walk that returns a leak count, but it is attached to `pub type LeakTy` (the position and type of the first leak). Only its last line describes the type.
  - Evidence: Lines 61-68 say 'Walks the post-monomorphise [Decl] ... Returns the count of leaks'; line 77 declares a three-field type. Keep the domain-scoping fact, already stated at 87-89.
  - Defence: The block describes a count-returning walk but documents type LeakTy. Keep a one-line #[doc]. The domain-scoping fact also survives in the 'Invariant' comment in emit_spec (monomorph_pass.kai), which matters because P157-5 deletes the comment at 87-89.
- **Second judge** (remove, net 14, risk low): Describes a leak-count walk but is attached to LeakTy. Keep the last line, and move to count_spec_leaks that free tyvars outside the domain are not leaks.

## `stage2/compiler/monomorph_discover.kai`

### 905-927  net 14, risk low, false-comment
- **Claim** (P157-11, C4-false-comment, 905-927): A long essay headed 'm4c Phase 2' (plan label). It says a reference to a generic outside callee position is left untouched, but the rewriter it delegates to retargets such references for instance-parameter generics.
  - Evidence: Lines 918-920 versus rewrite_callsites_expr_sm lines 831-832 and rewrite_instance_ref lines 843-859.
  - Defence: Has a plan label and a value-reference rule that is incomplete: generics with instance parameters are retargeted by rewrite_instance_ref. Keep a shorter doc with the (id,line,col) keying invariant, the corrected value-reference rule and the flow-through-left-alone rule.
- **Second judge** (remove, net 17, risk low): Non-callee references are retargeted through lookup_instance_poly_at, contrary to the doc. Keep: empty SubstMap, so only concrete tuples retarget here.

## `stage2/compiler/monomorph_mangle.kai`

### 106-108  net 1, risk low, false-comment
- **Claim** (P157-18, C4-false-comment, 106-108): The comment says refinements erase like units and mangle the same as the base. Units are not erased here, and aliased refinements get an _A_<alias> suffix.
  - Evidence: Lines 97-105 keep units (_U_ / _D); lines 109-113 append _A_ when al is Some.
  - Defence: False: units are kept (_U_) and aliased refinements get _A_. Replace with a shorter note that anonymous refinements mangle as the base and aliases keep their own impls.
- **Second judge** (remove, net 2, risk low): Units are not erased here (_U_ suffix) and aliased refinements get _A_.

## `stage2/compiler/monomorph_pass.kai`

### 56-63  net 6, risk low, bloated-comment
- **Claim** (P157-25, C3-bloat, 56-63): Repeats the explanation of impl-side tuple discovery and inline synthesis that sits on the functions in monomorph_discover.kai.
  - Evidence: The same facts are at monomorph_discover.kai:227-236 and 348-355.
  - Copy that stays: stage2/compiler/monomorph_discover.kai:348
  - Defence: The same facts (retarget after tp.insts, inline synthesis, shared line/col under interpolation) are in monomorph_discover.kai comments on resolve_call_inst and collect_impl_tuples_in_decls. A one or two line pointer suffices.
- **Second judge** (remove, net 6, risk low): Repeats the doc on collect_impl_tuples_in_decls. A line saying protocol retargeting leaves no inst for the impl is enough.

### 325-331  net 3, risk low, false-comment
- **Claim** (P157-28, C4-false-comment, 325-331): A file header for compiler/mono_front.kai left in the middle of monomorph_pass.kai.
  - Evidence: No mono_front.kai exists; mono_front is defined at line 343 here. Keep the fact that every verdict mode runs this prefix.
  - Defence: The mono_front.kai file name is stale and the first sentence repeats the mono_front doc. The invariant that every verdict mode runs this prefix, so check matches build, must stay (2-3 lines).
- **Second judge** (remove, net 3, risk low): Drop only the mono_front.kai filename header. Keep the invariant that check-only and build verdicts share this prefix.

## `stage2/compiler/monomorph_polys.kai`

### 68-74  net 3, risk low, false-comment
- **Claim** (P157-30, C4-false-comment, 68-74): The doc on PolyFn says any DFn with non-empty tparams is polymorphic and that one check covers implicit tparams too. The collector applies a different criterion.
  - Evidence: collect_poly_fns_loop (139-142) requires tbs_declared != [], or instance parameters, or dispatches_on_implicit, and a non-extern body.
  - Defence: The stated criterion is wrong: collect_poly_fns_loop needs declared tparams, instance parameters or implicit dispatch, and a non-extern body. Keep a shorter correct #[doc].
- **Second judge** (remove, net 6, risk low): The collector also takes instance-param and implicit-dispatch fns and skips extern bodies. Keep a one-line doc.

## `stage2/compiler/monomorph_subst.kai`

### 174-183  net 5, risk medium, false-comment
- **Claim** (P160-5, C4-false-comment, 174-183): The doc describing SubstMap (tvars and uvars lists) is attached to SubstPairTy, and opens with a plan-phase banner 'm4c Phase 3'.
  - Evidence: The declaration under it is `type SubstPairTy = STP(Int, Ty)` (line 184). SubstMap is declared at line 190 with its own one-line doc.
  - Defence: The doc describes SubstMap but sits on SubstPairTy, with a plan-phase banner. SubstPairTy still needs a one-line #[doc]. The id allocation invariant (tparam_id_split order, infer_env.kai:432) is worth keeping and should move to SubstMap.
- **Second judge** (remove, net 5, risk medium): SubstMap doc attached to SubstPairTy with a phase banner. Give SubstPairTy one line and move to SubstMap that ids follow tparam_id_split's inferencer order.

## `stage2/compiler/mutate.kai`

### 360-365  net 0, risk low, false-comment
- **Claim** (P160-13, C4-false-comment, 360-365): The comment says the arm site carries the next arm's position in its `from` field. MutSite has no such field: the position goes in the end slot. The closing note about not list-matching on the EMatch binder is incidental.
  - Evidence: mut_arm_site (384-386) builds MS(MOpArm, l, c, mut_next_pos_key(rest), "", ""), and the fourth slot is read by ms_end.
  - Defence: MutSite has no `from` field; the position goes in the slot read by ms_end. Keep the arm-extent invariant and fix that sentence. Lines 364-365 may hint at a workaround for an ownership hazard, but git log -S shows only the squash commit that added the feature, with nothing about it.
- **Second judge** (remove, net 0, risk low): MutSite has no `from` field; the next arm's position is the end slot (ms_end). Correct the word only. Keep the note about not list-matching on the EMatch binder, a possible compiler trap.

### 373-375  net 2, risk low, bloated-comment
- **Claim** (P160-14, C3-bloat, 373-375): The reason the last arm yields no site is stated twice.
  - Evidence: Lines 353-355 already give the same non-exhaustive, compile-fail rationale in nearly the same words.
  - Defence: Repeats the non-exhaustive rationale from lines 353-355. Keep only 'Pair each arm with its successor'.
- **Second judge** (remove, net 2, risk low): Lines 352-355 already explain why the last arm is never dropped. One line suffices.

## `stage2/compiler/mutate_splice.kai`

### 8-13  net 3, risk low, history-comment
- **Claim** (P160-17, C2-history, 8-13): Narrates a rejected design with a measurement that is now stale.
  - Evidence: It says perceus.kai is 5918 lines and formats to 7626. `wc -l stage2/compiler/perceus.kai` gives 622. Only the reason (splicing keeps the diff to the mutation) needs to stay.
  - Defence: The measurement is stale (perceus.kai is now 622 lines). Keep the reason: splicing keeps the diff to the mutation alone, which reprinting would not.
- **Second judge** (remove, net 4, risk low): Rejected-design story with stale line counts. Keep one line saying a reprinted AST would bury the mutation in reflow.

### 25-27  net 2, risk low, false-comment
- **Claim** (P160-16, C4-false-comment, 25-27): tok_at's comment says it returns the first token at or after (line, col), with an 'after' case for zero-width insertions. It matches only exact equality.
  - Evidence: Lines 32-35 return Some only when line and col are both equal, and otherwise recurse until None.
  - Defence: The code matches only exact line and col; there is no 'at or after' behaviour. 'Sites are anchored on a real token' can stay.
- **Second judge** (remove, net 2, risk low): tok_at matches only the exact (line, col); there is no 'at or after' case. Replace with one line.

## `stage2/compiler/name_uses.kai`

### 205-206  net 1, risk low, false-comment
- **Claim** (P163-3, C4-false-comment, 205-206): The comment says a row label with no type argument falls back to the declaration site the caller reports. No such fallback exists.
  - Evidence: nu_row_hit passes line 0, col 0 (line 208); name_report's nr_ambiguous_diag (lines 18-37) puts line and col into the diagnostic unchanged.
  - Defence: nu_row_hit passes 0,0, and nr_use (name_report.kai:159) hands line and col unchanged to nr_ambiguous_diag, so no fallback exists on that path. A contested `/ Log` run with kai 0.210.2 showed the declaration line, which fits the separate effect_scope.kai eschk_name check. The 0,0 path itself was not reproduced. The first half of the comment stays.
- **Second judge** (remove, net 1, risk low): With no type argument, 0:0 is passed and name_report has no declaration-site fallback. One accurate line.

### 360-366  net 1, risk low, history-comment
- **Claim** (P163-6, C2-history, 360-366): The const-keying banner contrasts the current design with a former 'streaming scan'.
  - Evidence: 'boundary-stamped homes, not a streaming scan' describes what the code is not. The same framing recurs at line 583 ('no segment view is replayed').
  - Defence: 'not a streaming scan' contrasts with an earlier design. Keep the invariant that a DConst's home is stamped where it is parsed. The banner's 'else the first exported one of another home' also disagrees with nu_const_owner, which leaves such reads bare, so rewrite that too.
- **Second judge** (remove, net 1, risk low): Drop the 'not a streaming scan' contrast and reflow. The keying rule and where the identity is set stay.

### 579-586  net 1, risk low, history-comment
- **Claim** (P163-7, C2-history, 579-586): The unit-habitant banner narrates the absent old mechanism: 'no segment view is replayed'.
  - Evidence: The clause states no current behaviour; the rest of the block (distinct atoms, per-site home stamp) is the durable part.
  - Defence: 'no segment view is replayed' refers to the retired unit_scope mechanism (deb16964d). The rest of the block carries the live rules: distinct atoms, home stamping and per-segment introducers.
- **Second judge** (remove, net 1, risk low): 'No segment view is replayed' refers to an absent mechanism. The home-stamping rule stays.

## `stage2/compiler/native_prims.kai`

### 9-12  net 2, risk low, history-comment
- **Claim** (P163-13, C2-history, 9-12): Narrates a spike and a lane retrospective to justify the registry.
  - Evidence: 'The spike (lane retro) showed ...' is lane narration. Only the constraint that neither boxed core-EP nor extern-C can carry a raw handle needs to stay.
  - Defence: The spike and lane-retro narration is banned by the repo's comment rules. Keep a short statement that neither the boxed core-EP path nor the extern-C shim can carry a raw handle.
- **Second judge** (remove, net 2, risk low): Drop the spike and lane narrative. Keep the trap: neither the boxed path nor the FFI shim (reboxes through kai_int) can carry a handle.

### 32-39  net 6, risk low, history-comment
- **Claim** (P163-15, C2-history, 32-39): The table comment is a development plan ('the current step', 'Step 1 (main -> 42) needs', 'grows one step at a time').
  - Evidence: The table now holds 128 rows covering FFI, DWARF and more. Only the lockstep rule is durable, and the header at line 19 already states it.
  - Defence: This is a step-by-step development plan. The only durable part is the lockstep rule, which the header already states at line 19.
- **Second judge** (remove, net 6, risk low): Step-by-step development plan. Keep only the lockstep rule between forwarder, table entry, typer scheme and resolver name.

## `stage2/compiler/parse_expr.kai`

### 540-540  net 1, risk low, history-comment
- **Claim** (P166-8, C2-history, 540-540): Comment narrates a removed attribute and repeats the #[doc] on the next line.
  - Evidence: Line 540: "# The `[<attr>]` fn attribute is gone; the shape is still recognised to give a migration error." The doc at 541 says "Rejects the removed `[<attr>]` fn attribute, leaving the parser unchanged when absent."
  - Defence: The #[doc] on the next line already says the attribute was removed and is rejected. The only extra, that the shape is recognised to give a migration error, is visible in the p_error call in the body. It carries no hidden invariant.
- **Second judge** (remove, net 1, risk low): The #[doc] on the next line and the function name already say it rejects the removed attribute.

## `stage2/compiler/parse_state.kai`

### 450-532  net 22, risk low, false-comment
- **Claim** (P169-12, C4-false-comment, 450-532): Doc blocks on the result record types LamBlockParams, PArgs, LamParams, PScruts, PMArm and PPatN describe parser functions (what they scan, consume and return), not the types they sit on.
  - Evidence: For example PArgs (461-466) says 'Parse the argument list of a call. Position is AT the token after the opening `(`' above `pub type PArgs = { p: Parser, r: Option[[Expr]] }`. The same holds for 'Bounded-lookahead: tentatively scan' (LamBlockParams), 'This scan is non-destructive' (LamParams), 'Collect additional scrutinees' (PScruts) and 'Parse exactly `n` patterns' (PPatN). Each needs only a one-line synopsis of the type; move any live fact to the function.
  - Defence: The docs sit on result records shared by many functions (PArgs is also returned by map_entry, set_elem and parse_interp_bodies) and describe parser behaviour. Each type still needs a one-line #[doc]. Keep two live facts: what the `wrap` field of LamBlockParams means, and the reverse-order accumulator, moved to parse_more_scruts. The net saving is therefore below 32.
- **Second judge** (remove, net 22, risk low): Parser-behaviour docs sit on result record types. Shrink to type synopses, keeping the meaning of `wrap` and moving the arity and reverse-accumulator contracts to the parser functions.

### 569-577  net 6, risk low, false-comment
- **Claim** (P169-13, C4-false-comment, 569-577): The PUnit doc carries a unit grammar that is wrong and sits on a result type, not on the parser.
  - Evidence: It says `unit_factor := IDENT | INT('1') | '(' unit_expr ')'`. parse_unit_factor (parse_lexical.kai:446-456) also accepts a quoted string, any integer (parse_unit_int makes USym for values other than 1) and qualified `Kind.sym`.
  - Defence: The grammar is wrong: parse_unit_factor also accepts strings, any integer and qualified Kind.sym. PUnit still needs a synopsis, and the note that `+` is a semilattice join that validation restricts is worth keeping near the parser.
- **Second judge** (remove, net 6, risk low): The grammar omits signed exponents, strings, qualified units and integers other than 1. parse_unit_expr is documented. Keep a synopsis and the note that `+` is valid only for Semilattice kinds.

## `stage2/compiler/perceus.kai`

### 64-64  net 1, risk low, restating-comment
- **Claim** (P174-4, C1-restates, 64-64): 'The actual rewrite: wrap a non-last local read in __perceus_dup' restates the section header and the code.
  - Evidence: Line 18 already says 'wrap non-last in-scope local reads in __perceus_dup'.
  - Defence: Repeats the section header at line 18 and the code directly below.
- **Second judge** (remove, net 1, risk low): Restates the code directly below.

### 101-104  net 4, risk low, restating-comment
- **Claim** (P174-3, C1-restates, 101-104): A summary of what each scope-aware arm below does, placed above ELambda. It also mentions a 'state/log' clause scope.
  - Evidence: The ELambda, EBlock, EMatch and EHandle arms at 105-174 show each point directly and carry their own comments. Clauses receive scope plus aliases and op params; nothing named 'log' appears.
  - Defence: Each point is visible in the arms below (scope extension, rewrite_arms, the HReturn binder prefix, clause scope), and ELambda and EHandle have their own comments. No 'log' scope exists. No additional trap found in these lines.
- **Second judge** (remove, net 4, risk low): Summarises arms that are visible and individually commented below.

### 400-403  net 2, risk low, false-comment
- **Claim** (P174-2, C4-false-comment, 400-403): The SLet comment points to a nonexistent function and a stale node name.
  - Evidence: grep finds `pcs_collect_uses_in_block` only in this comment. It also says 'EVar reads', while the rewrite matches ELocal (line 65). The durable fact is that raw locals stay out of the Perceus scope because dup expects boxed arguments.
  - Defence: pcs_collect_uses_in_block appears nowhere except this comment, and the rewrite matches ELocal, not EVar. Keep a shorter comment stating that raw locals stay out of the scope because __perceus_dup expects boxed arguments.
- **Second judge** (remove, net 2, risk low): pcs_collect_uses_in_block does not exist and EVar is stale. Keep the rule that raw locals stay out of scope because dup expects a boxed argument.

## `stage2/compiler/perceus_arm.kai`

### 601-602  net 1, risk low, false-comment
- **Claim** (P175-2, C4-false-comment, 601-602): The comment says the function mirrors emit_c's tcrec_tail_always_sentinel and duplicates it to avoid an emit dependency. No such function exists.
  - Evidence: grep -rnw tcrec_tail_always_sentinel stage2/compiler finds only comments (perceus_arm.kai:601 and :609, kir_lower_arms.kai:232), no definition in any emit_c*.kai.
  - Defence: grep -rnw over the whole tree finds tcrec_tail_always_sentinel only in comments and lane docs. Grepping emit_c*.kai for likely renamed equivalents found nothing. Line 601 starts with 'into.', which ends the previous sentence, so net 1. The same stale name also appears at kir_lower_arms.kai:232 and stage2/Makefile:6071.
- **Second judge** (remove, net 1, risk low): tcrec_tail_always_sentinel exists only in comments. Drop the mirroring sentence and keep the tail-shape explanation.

### 607-611  net 4, risk low, false-comment
- **Claim** (P175-3, C4-false-comment, 607-611): The comment describes an EModCall arm ('Without the EModCall arm ... falls through'), but pcs_atsc_kind has only the ECall arm.
  - Evidence: Lines 606-631 match ECall, EIf, EMatch, EBlock and _. Line 612 is `ECall(f, _) -> is_self_callee(f, self_name)`.
  - Defence: pcs_atsc_kind has no EModCall arm, and is_self_callee (trmc_self_call.kai:83) matches only ESym against the declaration id, so the bare versus qualified distinction no longer exists.
- **Second judge** (remove, net 4, risk low): Describes an EModCall arm that does not exist and mirrors a nonexistent function.

### 734-736  net 2, risk low, bloated-comment
- **Claim** (P175-13, C3-bloat, 734-736): Repeats the cons-cascade explanation already given on pcs_cons_cascade_safe.
  - Evidence: Lines 569-571 state the same 'cascades decref to every slot ... consumed twice' rule.
  - Defence: It repeats the cascade rule at lines 569-571. The one extra fact, that moving a binder strips the dup that kept it alive, should move into that header.
- **Second judge** (remove, net 2, risk low): Repeats the cascade explanation on pcs_cons_cascade_safe. A one-line pointer is enough.

### 870-877  net 3, risk low, false-comment
- **Claim** (P175-9, C4-false-comment, 870-877): The comment says the set is precomputed in perceus_decl_b so that pcs_rewrite_arms need not thread the borrow map through '59 rewrite call sites'. The call is in perceus_decl_boxed, and pcs_rewrite_arms does receive bmap. It also says only guard-less arms passing a safety check are collected, omitting the reuse-shape gate.
  - Evidence: perceus.kai:139 is `pcs_rewrite_arms(arms, scope, uses, skip_set, force_set, bmap, move_last_set)`, the only call site. The collector is called at perceus_decl.kai:236. The reuse_shape gate is at lines 970-975.
  - Defence: pcs_rewrite_arms does receive bmap (perceus.kai:139 and 336) and has one call site, and the caller is perceus_decl_boxed, not perceus_decl_b. Keep the three soundness conditions (max-path <= 1 borrow-aware, consumed on every path, all consumers linear) and add the reuse-shape gate.
- **Second judge** (remove, net 4, risk low): Wrong caller and wrong bmap rationale, and it omits the reuse-shape gate. Rewrite briefly with the safety conditions and that gate.

### 1046-1057  net 8, risk medium, false-comment
- **Claim** (P175-10, C4-false-comment, 1046-1057): The comment says a nested ctor that embeds a pointer binder is NOT simple and that cons-overwrite is restricted to flat rebuilds. The code accepts any ctor whose slots are recursively simple, including binders. This also contradicts the comments at 1022-1023 and 1038-1041.
  - Evidence: Line 1074: `_ -> pcs_callee_is_ctor(tab, f) and pcs_all_slots_simple(xs, tab)`, with ELocal simple at line 1059. git shows comment and code disagreeing since 01f1da72c. Whether nested rebuilds still corrupt memory was not verified.
  - Defence: The comment contradicts line 1074: nested ctors with simple slots are accepted, and git show 01f1da72c shows they were from the start. It must be rewritten to match the code, not just deleted, and should keep the corruption trap (in-place overwrite, gap3_balance_minimal). Lines 1037-1040 already state the correct rule. Line 1058 is code. Whether nested rebuilds are safe was not tested.
- **Second judge** (remove, net 12, risk medium): Says nested ctors with binders are not simple, but the code accepts them recursively. The comment above pcs_all_slots_simple already states the actual rule.

### 1071-1072  net 1, risk low, false-comment
- **Claim** (P175-11, C4-false-comment, 1071-1072): 'A ctor WITH slots embeds children, therefore NOT simple' is contradicted by the next arm, which accepts ctors with simple slots.
  - Evidence: Line 1074 `_ -> pcs_callee_is_ctor(tab, f) and pcs_all_slots_simple(xs, tab)`.
  - Defence: The next arm accepts a ctor with slots when pcs_all_slots_simple holds, and pcs_callee_is_ctor (perceus_borrow.kai:199) has no nullary restriction. The sentence is false.
- **Second judge** (remove, net 2, risk low): 'Ctor with slots is not simple' is contradicted by the next arm.

## `stage2/compiler/perceus_borrow.kai`

### 51-86  net 1, risk low, false-comment
- **Claim** (P175-15, C4-false-comment, 51-86): The #[doc] on type StripCx starts by documenting pcs_strip_borrow_args_d (which has no doc). It also points to a perceus_raw_slot.kai that does not exist.
  - Evidence: Line 53 'Caller side: strip the __perceus_dup...' sits above `type StripCx`, and pcs_strip_borrow_args_d is at line 97. ls perceus* shows no perceus_raw_slot.kai, and the prs_ helpers live in perceus_lend.kai.
  - Defence: perceus_raw_slot.kai does not exist (ls and grep; this comment is the only mention). The caller-side paragraph describes pcs_strip_borrow_args_d and should move there, not be deleted. StripCx still needs a doc, and the field notes are needed. Net about 1.
- **Second judge** (remove, net 1, risk low): Move the caller-side strip text, including the borrow_last invariant, to pcs_strip_borrow_args_d, and drop the pointer to the nonexistent perceus_raw_slot.kai. Field docs stay on StripCx.

## `stage2/compiler/perceus_decl.kai`

### 53-55  net 2, risk low, false-comment
- **Claim** (P175-23, C4-false-comment, 53-55): The comment says closure params are excluded from the effective borrow set 'until a borrowing call variant exists'. The variant exists and closure params do participate.
  - Evidence: pcs_apply_borrow_call (MkApplyBorrow) is in perceus_borrow.kai:1042 and used via pcs_wrap_borrow_calls at perceus_decl.kai:440. perceus_arm.kai:1219-1223 says CLOSURE params participate.
  - Defence: pcs_closure_param_names is used only by pcs_borrowed_closure_names, which feeds pcs_wrap_borrow_calls (perceus_decl.kai:439-440). Closure params are borrowed and the borrowing call exists, so the 'excluded until' text is false.
- **Second judge** (remove, net 2, risk low): The borrowing indirect call exists (pcs_wrap_borrow_calls), so closure params are not excluded. Keep one line saying what the function returns.

### 89-97  net 6, risk low, false-comment
- **Claim** (P175-24, C4-false-comment, 89-97): Orphaned comment about the move-at-last-use arm binders (pcs_collect_move_last_set) sits above pcs_strs_minus, which only subtracts two lists.
  - Evidence: Line 99 'Binders in `xs` not present in `ys`' is the only line describing the following function. pcs_collect_move_last_set is in perceus_borrow.kai:450.
  - Defence: It sits on pcs_strs_minus and describes pcs_collect_move_last_set (perceus_borrow.kai:450). That function has no comment, and this is the only explanation found for its '>= 2 reads' filter. Move about 3 lines of rationale there and cut the rest.
- **Second judge** (remove, net 7, risk low): Orphaned move-at-last-use essay above a list subtraction. Keep the one-line synopsis, plus at most two lines moved to the collector.

### 191-202  net 3, risk low, history-comment
- **Claim** (P175-25, C2-history, 191-202): Narrates the old all-UFn branch and benchmark measurements.
  - Evidence: Lines 194-198: 'skipping it (the old all-UFn branch) ... (rb-tree: reuse 19.6M→6.2M, 19.3M leaked)'.
  - Defence: The old all-UFn branch and the benchmark figures are history. Keep the invariants: boxed params of mixed signatures need the full discipline, and raw and capability params must not be dup'd or dropped.
- **Second judge** (remove, net 6, risk low): Drop the old-branch story and benchmark figures. Keep that boxed params of mixed fns need the full discipline, and that raw and capability params carry no rc and must not be dup'd or dropped.

### 223-235  net 3, risk low, false-comment
- **Claim** (P175-26, C4-false-comment, 223-235): Says arm moves are restricted to self-recursive modulo-cons arms. The collector also admits top-level cons-overwrite arms. The comment also carries measurement history ('~8.8-nodes-per-insert spine leak').
  - Evidence: perceus_arm.kai:970-971: `reuse_shape = pcs_arm_self_modulo_cons(..) or (tl and pcs_arm_cons_overwrite(..))`.
  - Defence: The collector also admits top-level cons-overwrite arms (perceus_arm.kai:970-971), so the restriction as written is false. Cut the leak measurement, but keep the double-free warning and the unique-binder-name invariant.
- **Second judge** (remove, net 7, risk low): The collector also admits top-level cons-overwrite arms. Keep the double-free trap for other arms and the unique-binder-name assumption, without measurements.

### 267-284  net 8, risk low, bloated-comment
- **Claim** (P175-27, C3-bloat, 267-284): Two overlapping paragraphs explain the move-at-last-use set. The second restates the first and narrates what the gate wins.
  - Evidence: Lines 267-272 and 273-281 both say 'move only the last read, minus skip_set'. About 9 lines carry the facts (goto-tail cascade safety, subset relation).
  - Defence: Two paragraphs restate 'move only the last read, minus skip_set'. Keep the goto-tail cascade safety condition and the subset relation. Line 285 is code.
- **Second judge** (remove, net 10, risk low): Two overlapping paragraphs. Keep that only the last read moves, only in cascade-safe goto-tail arms, minus skip_set.

### 520-532  net 4, risk low, history-comment
- **Claim** (P175-28, C2-history, 520-532): Narrates the previous implementation and the bug it had.
  - Evidence: Lines 525-529: 'The previous code skipped Perceus for the *entire* UFn body, so the second `match v` dispatched on a freed chunk ...'.
  - Defence: Only the 'previous code ... LLVM happened not to' part is history. The invariant (the body may bind boxed locals needing dup and drop; run with an empty param scope) stays. Line 533 is code.
- **Second judge** (remove, net 9, risk low): Old bug narrative. Keep the trap: all-raw fn bodies can bind boxed locals consumed by match, so rewrite with an empty param scope.

### 631-661  net 29, risk low, false-comment
- **Claim** (P175-29, C4-false-comment, 631-661): Orphaned essay on the reuse-in-place recogniser, left behind after the file split. The recogniser is in perceus_reuse.kai and nothing here but a one-line wrapper follows. It also uses pre-AST-mark names (__pcs_scr as identifier, EName).
  - Evidence: pcs_recognise_reuse_expr_b and its kind, arm and try functions are in perceus_reuse.kai:76 onward. Lines 662-673 here are the wrapper and lend-move helpers. ECall(EName(C), args) at line 651 matches no current node.
  - Defence: The recogniser lives in perceus_reuse.kai, which documents the scrutinee mark (line 155, replacing the stale __pcs_scr/EName text), the ownership guard and the per-shape cases inline. No marker or script reads this block. It sits above the wrapper, so leave a line or two saying a missed recognition only loses an optimisation.
- **Second judge** (remove, net 30, risk low): Orphaned essay with old names for a recogniser that lives in perceus_reuse.kai, which has its own documentation. Only a one-line wrapper follows.

## `stage2/compiler/perceus_lend.kai`

### 217-224  net 3, risk low, history-comment
- **Claim** (P178-24, C2-history, 217-224): Past-tense bug story: a bare read 'looked like a move and the dup survived ... kept all of its structure'.
  - Evidence: The durable fact is that the goto ledger judges consumption syntactically, so borrowed reads must be marked __perceus_borrow. Both backends emit the wrapped read unchanged.
  - Defence: Past-tense bug story. Restate in present tense: the goto ledger judges consumption syntactically, so a borrowed read must be marked or the arm-bind dup is never released.
- **Second judge** (remove, net 3, risk low): Rewrite in present tense: the goto ledger judges consumption syntactically, so an unmarked bare read leaves the bind's dup and leaks. The back-edge rules after it stay.

## `stage2/compiler/perceus_linear.kai`

### 22-45  net 17, risk low, false-comment
- **Claim** (P178-25, C4-false-comment, 22-45): The header names a non-existent pcs_count_non_lam_uses, says pcs_is_non_last invokes this count, narrates the absence of effects, and adds a 'Back-compat wrapper' note.
  - Evidence: pcs_count_non_lam_uses has no definition. pcs_is_non_last (perceus.kai:479-495) never calls pcs_max_paths_in_expr; its callers are perceus_decl.kai:341 and lines 76, 106, 356, 1009. The facts to keep are max over branches, sum over sequence, lambdas count 0.
  - Defence: pcs_count_non_lam_uses has no definition (only old docs), and pcs_is_non_last never calls this count. Keep the facts: max over branches, sum over sequence, lambdas count 0.
- **Second judge** (remove, net 17, risk low): Names a nonexistent function and carries purity and back-compat narrative. Keep the max-reads-per-path definition, that lambdas count 0, and the <=1 meaning.

### 49-64  net 4, risk low, false-comment
- **Claim** (P178-26, C4-false-comment, 49-64): Condition 2 names pcs_consumed_on_every_path, but the code calls pcs_consumed_b_expr with the borrow map. Condition 3 lists raw field access as non-linear, but the EField arm treats it as a consumer.
  - Evidence: Line 79 calls pcs_consumed_b_expr(h, body, bmap). Lines 133-139 return true for nm.field.
  - Defence: Condition 3 lists raw field access as non-linear, but the EField arm treats it as a consumer. Condition 2 names the borrow-unaware wrapper while the code calls pcs_consumed_b_expr with bmap. The rest of the three conditions is useful.
- **Second judge** (remove, net 4, risk low): Wrong function name for condition 2, and raw field access is in fact a consumer. Fix and tighten, keeping the three conditions and the leak or double-free trap.

### 219-219  net 1, risk low, restating-comment
- **Claim** (P178-31, C1-restates, 219-219): 'Recurse into each arg.' restates the function below it.
  - Evidence: pcs_all_args_consumers_linear is a four-line recursion over xs.
  - Defence: Restates a four-line recursion.
- **Second judge** (remove, net 1, risk low): Restates the function.

### 821-825  net 1, risk low, false-comment
- **Claim** (P178-41, C4-false-comment, 821-825): The comment says to 'pass [] for the borrow-unaware behaviour', but bmap is a BorrowMap whose empty value is bm_empty(). 'Variant' also has no unsuffixed counterpart.
  - Evidence: Line 830 declares bmap: BorrowMap; line 48 uses bm_empty(). No pcs_branch_aware_skip_locals without _b exists.
  - Defence: bmap is a BorrowMap whose empty value is bm_empty(), not []. The explanation of the borrowed-slot discount stays; only the last sentence and the 'variant' wording change.
- **Second judge** (remove, net 1, risk low): The empty BorrowMap is bm_empty(), not [], and there is no unsuffixed variant. Keep the is_red(l) borrowed-slot discount.

## `stage2/compiler/protos.kai`

### 233-262  net 22, risk low, history-comment
- **Claim** (P184-26, C2-history, 233-262): A thirty-line design essay about impl method validation: failures 'previously accepted silently', 'Implementation strategy', 'v1'.
  - Evidence: The durable facts (missing method, arity, head-name signature check, why head-name only, unknown protocols reported elsewhere) fit in about eight lines.
  - Defence: Narrative with 'previously' and 'v1'. Keep the head-name-only rationale and that unknown protocols are reported by validate_impls.
- **Second judge** (remove, net 22, risk low): Design essay. Keep the three checks, that signatures compare by head name only, and that unknown protocols are reported elsewhere.

### 519-521  net 3, risk low, false-comment
- **Claim** (P184-29, C4-false-comment, 519-521): 'Top-level entry point' comment sits above the LoweredProtocols type, not the entry function lower_protocols.
  - Evidence: Line 523 documents and line 524 declares the type; lower_protocols starts at line 535 with its own doc.
  - Defence: An entry-point comment sitting on the LoweredProtocols type. Both the type and lower_protocols have their own #[doc].
- **Second judge** (remove, net 3, risk low): Entry-point comment sits on a result type; the type and lower_protocols both have docs.

### 550-559  net 7, risk low, false-comment
- **Claim** (P184-27, C4-false-comment, 550-559): The comment says missing-impl calls are silently routed to the dispatcher's runtime panic for hand-written impls, and points to a section 'resolve_protocol_calls' that is not in this file.
  - Evidence: A hand-written missing impl is a compile error: on kai 0.210.2, 'protocol Sh { sh(x: Self) : String }; type T = T(Int); main calls sh(T(1))' reports 'no impl of `Sh` for type `T`' (validate_proto_call_at, line 692).
  - Defence: Ran it: a direct hand-written missing-impl call is a compile error, so the claim is false in general (the runtime panic only leaks through the B1/B2 holes). The referenced section does not exist in this file. Keep that the pass runs on DDerive nodes to name the field.
- **Second judge** (remove, net 7, risk low): Refers to a section not in this file and an outdated runtime-panic fallback. Keep that derive checks run before expansion so errors name the offending field.

### 598-599  net 2, risk low, false-comment
- **Claim** (P184-28, C4-false-comment, 598-599): The comment says validation needs reg0.origins to resolve each impl's protocol name. validate_impls resolves through PScope and never reads reg.
  - Evidence: validate_impl (lines 104-147) calls proto_ref_res(ps, pref, from); reg is not passed to it (see P184-8).
  - Defence: validate_impl resolves names through PScope and never receives reg, so the origins claim is false.
- **Second judge** (remove, net 2, risk low): validate_impls does not resolve names through reg0.origins. Keep the one-line step label.

### 807-815  net 1, risk low, history-comment
- **Claim** (P184-30, C2-history, 807-815): The doc of try_rewrite_ret_candidates carries tracker and history wording: '(issue Form 1)' and 'preserving the prior behaviour'.
  - Evidence: Lines 812 and 814. The repo bans issue references and narrative in comments.
  - Defence: '(issue Form 1)' and 'preserving the prior behaviour' break the repo comment rule. The rest of the doc stays because the symbol is pub.
- **Second judge** (remove, net 1, risk low): Drop the '(issue Form 1)' and 'prior behaviour' wording; the rest of the doc stays.

## `stage2/compiler/protos_calls.kai`

### 201-211  net 7, risk low, bloated-comment
- **Claim** (P184-22, C3-bloat, 201-211): An eleven-line narrative for one call that corrects the node type to the impl's return type.
  - Evidence: The durable facts fit in about four lines: a heterogeneous impl may return a type other than Self, and the node type must be fixed before unboxing. proto_rewrite_corrected_ty's own comment (216-218) repeats part of it.
  - Defence: The invariant (heterogeneous impls may return a non-Self type, and it must be corrected before unboxing) has to be kept, in about four lines.
- **Second judge** (remove, net 7, risk low): Keep that a heterogeneous binop was typed as Self, takes the impl's return type, and must be corrected before unboxing.

### 481-484  net 4, risk low, bloated-comment
- **Claim** (P184-23, C3-bloat, 481-484): Private comment duplicates the #[doc] immediately below it for prc_reg_has_impl.
  - Evidence: Line 485: 'True iff reg holds an impl proto entry for the receiver h ...; O(1) via the impl index when built.' The narrowing detail belongs to impl_pool.
  - Defence: The #[doc] below covers it, and the bucket-versus-table equivalence is already documented on impl_pool in protos_find_impl.kai.
- **Second judge** (remove, net 4, risk low): The #[doc] below already states the predicate and the index behaviour.

### 572-578  net 1, risk low, history-comment
- **Claim** (P184-24, C2-history, 572-578): The comment describes behaviour relative to a removed single-protocol implementation ('preserves the prior single-protocol behaviour').
  - Evidence: Lines 576-578. The live facts are the registry-order choice, skipping return-only Self, and leaving the dispatcher when nothing matches.
  - Defence: The 'preserves the prior single-protocol behaviour' wording is history. Keep registry order, the return-only skip and the residual dispatcher.
- **Second judge** (remove, net 1, risk low): Replace 'preserves the prior single-protocol behaviour' with the current fact that None keeps the residual dispatcher. Return-only Self skip stays.

### 601-610  net 6, risk low, bloated-comment
- **Claim** (P184-25, C3-bloat, 601-610): Ten-line preamble over validate_resolved_protocols, followed by a doc string saying the same; it includes 'This is the compile-time error the negative fixtures expect'.
  - Evidence: The only fact not in the doc is that TyVar receivers are left to the dispatcher panic.
  - Defence: It mostly repeats the doc. Keep the fact that TyVar receivers are left to the runtime panic.
- **Second judge** (remove, net 6, risk low): Duplicates the doc and mentions fixtures. Keep that TyVar receivers are deliberately allowed and hit the dispatcher panic at runtime.

## `stage2/compiler/protos_check.kai`

### 629-631  net 1, risk low, history-comment
- **Claim** (P187-12, C2-history, 629-631): Comment justifies the separate whitelist by which protocols 'pre-existed' BinSerialize.
  - Evidence: 'kept separate to avoid coupling BinSerialize's whitelist to the protocols that pre-existed it' is history; the Byte/Char facts after it should stay.
  - Defence: Only the 'protocols that pre-existed it' rationale is history. The note that the list differs from derive_builtin_impl (Byte and Char here, no fixed-width ints) is a real do-not-merge warning and should stay in reworded form, along with the Byte/Char facts.
- **Second judge** (remove, net 1, risk low): Drop the 'pre-existed' justification; keep the pointer to the stdlib impls, the mirror function and the Byte and Char handling.

## `stage2/compiler/protos_derive.kai`

### 26-29  net 4, risk low, false-comment
- **Claim** (P187-13, C4-false-comment, 26-29): The doc on `type Expanded` starts with the description of the expand_derives pass, not of the type.
  - Evidence: Lines 26-29 ('Phase 1: expand each DDerive...') belong to expand_derives at line 45, which has its own doc; lines 30-32 are the type's description.
  - Defence: Lines 26-29 describe the expand_derives pass, which has its own doc. Lines 30-32 already describe the type, and the required pub(pkg) doc survives.
- **Second judge** (remove, net 4, risk low): Pass description on the Expanded type; expand_derives already has its own doc. The rest of the doc describes the type.

## `stage2/compiler/protos_derive_binser.kai`

### 126-133  net 4, risk low, bloated-comment
- **Claim** (P187-26, C3-bloat, 126-133): The comment on make_binser_impl runs into a garbled note about Byte being a nominal primitive and byte_to_int/int_to_byte conversions, which this function does not use.
  - Evidence: make_binser_impl only builds types and two methods. The one local fact is that Array[Byte] is the carrier so reads are O(1).
  - Defence: make_binser_impl uses neither byte_to_int nor int_to_byte. Keep the header line and the Array[Byte] O(1) array_get rationale.
- **Second judge** (remove, net 5, risk low): The Byte nominal and conversion sentences are unrelated garble. Keep the title and why Array[Byte] is used (O(1) reads).

### 559-565  net 5, risk low, false-comment
- **Claim** (P187-30, C4-false-comment, 559-565): The doc on `type DerivedType` begins with a description of derive generation ('Generate structural impls ... on the wrapped DType'), which this record type does not do.
  - Evidence: Generation lives in derive_impls_for and derive_impls_loop (protos_derive.kai:104-182); only the sentences from line 566 describe the type's fields.
  - Defence: The text describes generation, not the record type. derive_impls_for has no doc, so the one non-obvious fact (field types must implement the same protocol, checked by the typer) is worth moving there, about 1-2 lines.
- **Second judge** (remove, net 5, risk low): The opening describes derive generation, not this record. Replace it with a one-line synopsis and keep the field explanations from `tsym` on.

## `stage2/compiler/protos_find_impl.kai`

### 122-132  net 11, risk low, false-comment
- **Claim** (P190-11, C4-false-comment, 122-132): The first 11 lines of impl_pool's doc describe a two-pass table walk, find_impl_legacy and find_impl_for. Only lines 133-136 describe impl_pool.
  - Evidence: impl_pool (lines 138-143) only returns an index bucket or the reordered table. grep for find_impl_legacy finds only this comment (line 130).
  - Defence: These lines describe a two-pass walk that impl_pool does not perform, and find_impl_legacy exists nowhere in the compiler. Lines 133-136 are the real doc and satisfy the #[doc] requirement.
- **Second judge** (remove, net 11, risk low): Lines 122-132 describe another function, and find_impl_legacy exists only in this comment. Keep lines 133-136.

### 518-520  net 3, risk low, false-comment
- **Claim** (P190-15, C4-false-comment, 518-520): The comment says a pattern binding named args resolves to the core args() builtin and silently returns a closure. That is not true now.
  - Evidence: protos_derive_check.kai:118-119 binds args in TyName(_, args) -> args. A scratch program that binds args in list and constructor patterns ran with installed kai 0.210.2 and printed the bound value 7.
  - Defence: The trap is historical (docs lane notes on #209 and #585). te_type_args in protos_derive_check.kai binds args in this same bootstrap-compiled package and returns it, so the comment no longer guards anything.
- **Second judge** (remove, net 3, risk low): A pattern binder named `args` compiled and ran correctly on installed kai 0.210.2, so the described trap no longer applies.

## `stage2/compiler/protos_impls.kai`

### 31-36  net 4, risk low, history-comment
- **Claim** (P190-19, C2-history, 31-36): The generate_dispatchers doc narrates a change ('stays byte-identical', 'now produce') and a cache-loader rationale. Keep only that a dispatcher inherits its protocol's home module.
  - Evidence: grep for 'cache loader' in stage2/compiler finds only line 35.
  - Defence: Narrates a past change. The one durable fact, that a dispatcher takes its protocol's home module (none for the root file), fits in one or two lines.
- **Second judge** (remove, net 5, risk low): Change narrative. Keep one sentence: a dispatcher inherits its protocol's home module.

### 544-553  net 5, risk low, history-comment
- **Claim** (P190-20, C2-history, 544-553): The return-check comment includes roadmap narrative ('out of scope for v1', 'leak here'). Keep that heterogeneous impls may promote the result type, so the return is not checked.
  - Evidence: The code at lines 554-556 just skips the return check for heterogeneous impls.
  - Defence: Roadmap narrative. The invariant (heterogeneous impls may promote the result, e.g. Add[Complex] for Real at stdlib/math/complex.kai:113, so the return is unchecked while parameters are checked) must stay in about three or four lines.
- **Second judge** (remove, net 6, risk low): Drop the v1 and roadmap talk. Keep that heterogeneous impls may promote the result type, so the return is not checked.

## `stage2/compiler/protos_registry.kai`

### 22-33  net 5, risk low, bloated-comment
- **Claim** (P193-8, C3-bloat, 22-33): The doc of proto_ops_lookup_all narrates why a single-result lookup would misdispatch.
  - Evidence: The facts to keep are: two protocols may share an op name, so all matches are returned in registry order and the caller picks by receiver type.
  - Defence: The doc must stay because the symbol is pub(pkg), and the shared-op-name trap is worth keeping: all matches in registry order, and the caller picks by receiver type. The worked misdispatch narrative can be condensed without losing that.
- **Second judge** (remove, net 6, risk low): Shrink the #[doc]: it returns every op with that name in registry order, because protocols may share op names and the receiver picks.

### 307-312  net 5, risk low, restating-comment
- **Claim** (P193-7, C3-bloat, 307-312): The comment block repeats the #[doc] directly below (head collapse, Money[USD] to Money, list to List) and calls the function impl-name mangling.
  - Evidence: The doc at line 313 states the same mapping; the per-arm comments at 319-327 cover the remaining cases.
  - Defence: The mapping is restated by the #[doc] directly below, and the dimension case has its own arm comment. The only extra text is the one-impl-per-type-constructor rationale, which 'single-dispatch head' already implies.
- **Second judge** (remove, net 5, risk low): Repeats the #[doc] below. At most keep one line saying there is a single impl per type constructor.

## `stage2/compiler/purity.kai`

### 23-28  net 1, risk low, history-comment
- **Claim** (P196-11, C2-history, 23-28): Review and lane narration: '(asu review)' and 'a separate lane'.
  - Evidence: The durable reason (kai_op_field_at increfs, reused cells may alias) stays. The attribution and plan wording go. Line 297 also says 'the issue's mechanism demands'.
  - Defence: '(asu review)' and 'a separate lane' are the narration the repo CLAUDE.md bans. The technical reason (the builtin increfs, reuse cells may alias) must stay.
- **Second judge** (remove, net 1, risk low): Remove '(asu review)' and 'a separate lane'. Keep the reasons read-only and noalias are not inferred.

### 35-39  net 5, risk low, false-comment
- **Claim** (P196-3, C4-false-comment, 35-39): 'Every list match carries a `_` arm' is false. The rationale about a null ECall argument list does not apply to the walks that have the arm.
  - Evidence: pty_merge_loop (275-280) matches [LImpure,..] and [LConst,..] with no `_` arm, and it is the walk that consumes ECall args (via pty_scan_args and map). The `_` arms left are on decls, marks, candidates, bools and FnIds.
  - Defence: The claim 'every list match carries a `_` arm' is false: pty_merge_loop has none. git log -S shows it arrived with the file in 444665df8, and no other compiler comment mentions a null argument list. The ECall args are consumed through map and pty_merge_loop, not through the arms that exist. Goes together with P196-4.
- **Second judge** (remove, net 5, risk low): Several list matches in purity.kai have no `_` arm, and argument lists are walked with map.

## `stage2/compiler/refine_entail.kai`

### 22-23  net 2, risk low, bloated-comment
- **Claim** (P196-25, C3-bloat, 22-23): Stray caret column annotation that lines up with nothing useful.
  - Evidence: `#                       ^pname  ^pred ast` sits below the type declaration. The same kind of line is at 181-182 (`^mask  ^quant`).
  - Defence: Caret labels under the type. The comment above already says the pair holds the owning parameter name and its predicate.
- **Second judge** (remove, net 2, risk low): Stray caret annotation and its blank line.

### 73-96  net 14, risk low, bloated-comment
- **Claim** (P196-23, C3-bloat, 73-96): 24-line essay on regex subsumption with future-work and DFA-bound design talk.
  - Evidence: The facts to keep are the anchored `^ atom quant? $` shape, the same-quantifier rule, ASCII mask containment and fail-closed. The DFA state bounds and the future regex_compile lift describe code that does not exist.
  - Defence: The DFA bounds and the future engine lift describe code that does not exist. Keep the anchored shape, same-quantifier rule, ASCII containment and fail-closed contract.
- **Second judge** (remove, net 14, risk low): Keep the anchored atom-and-quantifier shape, the same-quantifier requirement, ASCII containment and fail-closed. Drop the future-work and DFA-bound talk.

### 181-182  net 2, risk low, bloated-comment
- **Claim** (P196-26, C3-bloat, 181-182): Stray caret column annotation after the AnchoredClass type.
  - Evidence: The comment block at 174-179 already states mask and quant.
  - Defence: The comment above the type already describes the mask and the quantifier.
- **Second judge** (remove, net 2, risk low): Stray caret annotation; the comment above already explains mask and quant.

### 330-333  net 1, risk low, false-comment
- **Claim** (P196-27, C4-false-comment, 330-333): Says the Char field is ignored for BClass, but BClass has no Char field.
  - Evidence: Lines 334-336: `BFirst(String, Int, Char) | BClass(String, Int)`.
  - Defence: BClass(String, Int) has no Char field, so the sentence about ignoring it is wrong.
- **Second judge** (remove, net 1, risk low): BClass has no Char field. Drop that sentence.

## `stage2/compiler/refine_pred.kai`

### 307-312  net 4, risk low, bloated-comment
- **Claim** (P196-31, C3-bloat, 307-312): Comment restates the #[doc] on the next line and adds plan talk ('next step', 'in v1').
  - Evidence: The doc at 313 gives the same contract: best-effort, Some(b) when it reduces to a literal, else None.
  - Defence: The first sentences repeat the #[doc] and 'next step / v1' is plan talk. Keep the scope limit (no symbolic reasoning, no SMT, no propagation through refined arguments), which the doc does not state.
- **Second judge** (remove, net 4, risk low): Restates the #[doc] and adds plan talk. Keep one or two lines: deliberately narrow, no SMT or propagation.

### 348-348  net 1, risk low, restating-comment
- **Claim** (P196-32, C1-restates, 348-348): Comment repeats the #[doc] directly below it.
  - Evidence: 'Evaluate an Int-typed closed expression to a literal value.' followed by the doc 'Fold a closed Int Expr ... to a literal value'.
  - Defence: Restates the #[doc] on the next line.
- **Second judge** (remove, net 1, risk low): Same as the #[doc] directly below.

## `stage2/compiler/refinements.kai`

### 15-17  net 2, risk low, restating-comment
- **Claim** (P199-5, C3-bloat, 15-17): Comment above synth_refine_pred_fn_name repeats the #[doc] on line 18.
  - Evidence: The doc already says it mints the predicate-fn name for an alias. The only caller outside is desugar_refine_pred.kai:154.
  - Defence: The #[doc] on line 18 says the same. The 'call-site builder and generator agree' rationale is stale: grep over stage2 finds one caller, desugar_refine_pred.kai:154.
- **Second judge** (remove, net 2, risk low): The name is in the #[doc]. Keep one line that call-site builder and generator must agree on the spelling.

### 22-30  net 6, risk low, bloated-comment
- **Claim** (P199-6, C3-bloat, 22-30): Nine-line essay over wrap_with_contracts duplicates its #[doc]. Lines 53-55 restate the block shape again.
  - Evidence: The #[doc] on line 31 states the wrapping and the unchanged-body case. Only the block shape on line 27 adds information.
  - Defence: The #[doc] on line 31 states the wrapping and the unchanged-body case. Only the block shape, about 3 lines, adds information.
- **Second judge** (remove, net 9, risk low): The #[doc] already gives the behaviour and unchanged-body case, and the block shape is visible at lines 53-64.

### 53-55  net 2, risk low, restating-comment
- **Claim** (P199-7, C1-restates, 53-55): Narrates the SLet, assert and result block built on the next lines, already described at lines 22-30.
  - Evidence: Same shape string '{ req_asserts; let result = body; ens_asserts; result }' as line 27.
  - Defence: Repeats the block shape from the header and narrates the PBind("result") line below. No separate trap is recorded.
- **Second judge** (remove, net 2, risk low): Keep one line saying `result` is bound so `ensures` can read it; the shape is in the code.

### 89-99  net 6, risk low, bloated-comment
- **Claim** (P199-8, C3-bloat, 89-99): Garbled stack of three comments inside one match arm: broken sentences ('# build a structured message containing the'), 'at parse time', and message-format detail that belongs to build_violation_msg_span.
  - Evidence: The facts to keep are that trivially-true and param-entailed predicates are dropped, and that the message prefix is load-bearing. The latter is repeated at lines 133-135.
  - Defence: Garbled. Keep two facts in about 5 lines: why a param-entailed predicate is safe to drop (the caller carries the proof obligation), and that the message prefix is load-bearing (call_site_check.kai:124 keys on it).
- **Second judge** (remove, net 7, risk low): Broken sentences. Keep why a predicate implied by a param refinement is dropped, and that the message prefix is matched by the detectors.

### 124-135  net 6, risk low, bloated-comment
- **Claim** (P199-9, C3-bloat, 124-135): Long header for build_violation_msg_span repeats the prefix-detector warning of lines 96-99 and narrates how the panic renders.
  - Evidence: Durable facts are the raw quoted EStr span, the format line and the load-bearing prefix.
  - Defence: The raw quoted span with escapes, the format line and the load-bearing prefix are real traps and must stay. The narration of how kai_core_panic renders and the duplicated prefix warning can go.
- **Second judge** (remove, net 8, risk low): Keep that the result is a raw EStr span with quotes and escapes, and that the violated prefix is matched by detectors.

### 161-167  net 2, risk low, history-comment
- **Claim** (P199-10, C2-history, 161-167): Plan labels 'piece-2' and 'piece-1 with no regression' in the help-suffix comment.
  - Evidence: 'piece' labels name delivery stages, not anything in the code.
  - Defence: 'piece-2' and 'piece-1 with no regression' are plan labels, banned by the repo rules. Keep the why: only requires with the single-ident shape gets a help line, and an unannotated param yields none.
- **Second judge** (remove, net 2, risk low): Remove the piece-1 and piece-2 labels. Keep the single-ident requires restriction and that an unannotated param gives no help.

### 295-317  net 14, risk low, false-comment
- **Claim** (P199-11, C4-false-comment, 295-317): The ContractIdent essay says the emitter mirrors emit_expr, picks kair_/kai_ names from the ident mode and uses the literal as a box-type oracle. It also carries the '(piece 2)' label.
  - Evidence: No fn emit_expr exists in stage2/compiler. The only consumer, kir_lower_stmts.kai:227, matches CtrId(ident, idnode, _) and discards the literal.
  - Defence: No emit_expr function exists and kir_lower_stmts.kai:227 discards the literal, so lines 307-317 are false. Lines 299-305 (reference only an already-bound local; re-evaluating would double-evaluate and break Perceus RC) are a real invariant and should stay.
- **Second judge** (remove, net 15, risk low): The KIR lowering discards the literal and takes the name from the binding, so the oracle text is stale. Keep the shape and why only an already-bound local is safe (no re-evaluation, RC).

### 348-351  net 2, risk low, false-comment
- **Claim** (P199-13, C4-false-comment, 348-351): Says the detector serves the C and LLVM emitters and returns a literal as box-type oracle. No emitter calls it and the literal is unused.
  - Evidence: The only path is assert_reported_binding, then kir_lower_stmts.kai:226. The literal is discarded there.
  - Defence: No emitter calls the detector. The only path is assert_reported_binding into KIR lowering, which ignores the literal. 'Only a local binding has a value to report' should stay.
- **Second judge** (remove, net 2, risk low): No emitter calls this detector and the literal oracle is unused. Keep that only a local binding has a value to report.

### 377-382  net 1, risk low, false-comment
- **Claim** (P199-14, C4-false-comment, 377-382): assert_span_is_requires is described as 'Shared by the C and LLVM emitters' and carries the '(piece 2)' label. No emitter calls it.
  - Evidence: Callers are refine_coerce.kai:339 and refinements.kai:369 and 409 only.
  - Defence: 'Shared by the C and LLVM emitters' is false (callers are refine_coerce.kai:339 and refinements.kai), and '(piece 2)' is a plan label. The requires-only liveness reason is a real invariant and stays.
- **Second judge** (remove, net 1, risk low): Drop '(piece 2)' and the C/LLVM sharing claim. Keep the liveness reason for restricting to requires.

### 475-477  net 3, risk low, restating-comment
- **Claim** (P199-16, C3-bloat, 475-477): Comment above classify_requires_clause repeats the #[doc] on line 478. Lines 491-493 say it a third time.
  - Evidence: All three say: substitute params, fold, or check entailment against a refined caller binding.
  - Defence: Says what the #[doc] on line 478 says, with no extra invariant.
- **Second judge** (remove, net 3, risk low): Duplicates the #[doc] below.

## `stage2/compiler/region.kai`

### 103-104  net 1, risk low, false-comment
- **Claim** (P199-19, C4-false-comment, 103-104): Says the C backend reads this predicate inline and the native backend consults it per KCon. There is one consumer, in KIR lowering.
  - Evidence: grep fn_has_region_brand shows the only call is kir_lower_fns.kai:416. No emit_c*.kai mentions in_region.
  - Defence: The only call of fn_has_region_brand is kir_lower_fns.kai:416, and no emit_c file mentions in_region. The claim about two consumers is stale.
- **Second judge** (remove, net 1, risk low): The only consumer of fn_has_region_brand is KIR lowering; there is no separate C backend reader.

## `stage2/compiler/resolve.kai`

### 711-713  net 2, risk low, false-comment
- **Claim** (P199-25, C4-false-comment, 711-713): Says var, assignment and use are desugared away before this pass. var and use reach the resolver, which handles them.
  - Evidence: chk_stmts_loop drops SUse itself (line 703), and SUse opens effects through use_open_block. resolve_cells.kai:21 says var is lowered by 'the lowering after the resolver'.
  - Defence: SVar, SAssign and SUse all have live arms. SUse opens effects and is then dropped by the loop, and resolve_cells.kai says var is lowered after the resolver. The comment is false.
- **Second judge** (remove, net 3, risk low): var and use reach the resolver (desugar_var runs after it), so the premise is false and the arms explain themselves.

## `stage2/compiler/resolve_env.kai`

### 35-38  net 2, risk low, history-comment
- **Claim** (P199-27, C2-history, 35-38): The plan label 'T3' appears in the diags field comment, and also in the #[doc] on line 19.
  - Evidence: 'T3' names a work stage; the behaviour is 'cannot find name' diagnostics accumulated in reverse order.
  - Defence: T3 is an emit-site label from docs/lane-experience-issue-487, so it is plan history. Keep the reverse-order invariant. The range is lines 35-38, not 36-39.
- **Second judge** (remove, net 2, risk low): Remove the T3 label here and in the #[doc]. Keep reverse order, flipped at the entry point.

### 196-199  net 3, risk low, false-comment
- **Claim** (P199-29, C4-false-comment, 196-199): env_push_diag claims to be used by 'the T3 emit site in parallel with its existing diag_error call'. No diag_error call exists in the resolver.
  - Evidence: grep diag_error in resolve*.kai and name_report.kai finds only this comment. The sites use render_diag.
  - Defence: grep finds diag_error in the resolver only in this doc, and env_push_diag has many callers. A one-line #[doc] is enough.
- **Second judge** (remove, net 3, risk low): No diag_error call exists. Shrink the #[doc] to 'Push a Diagnostic onto the Env accumulator'.

## `stage2/compiler/resolve_names.kai`

### 552-554  net 2, risk low, false-comment
- **Claim** (P202-16, C4-false-comment, 552-554): The comment says deeper module resolution 'is a stage 2 concern', but this is stage 2. It also sits above `last_segment` although it describes `register_import` (line 576).
  - Evidence: The file is stage2/compiler/resolve_names.kai. 'Stage 0 does the same' is cross-stage narration.
  - Defence: 'Stage 2 concern' is false inside stage 2, and the comment sits above last_segment while describing register_import. Keeping one sentence on register_import preserves the only useful fact.
- **Second judge** (remove, net 2, risk low): Misplaced and refers to 'stage 2' as later work. At most one line on register_import about which names are bound.

### 756-761  net 4, risk low, restating-comment
- **Claim** (P202-18, C3-bloat, 756-761): A six-line comment repeats the #[doc] of `requires_help_line` just below. Only the pre-escaping note adds a fact.
  - Evidence: The doc at line 762 already states that it renders the help suffix and returns an empty string when the type is not renderable.
  - Defence: Most of it repeats the #[doc] at line 762. The one fact to keep is that the result is pre-escaped for a C string literal (newline as backslash-n).
- **Second judge** (remove, net 4, risk low): Repeats the #[doc]. Keep the note that the output is pre-escaped for a C string literal.

## `stage2/compiler/rows.kai`

### 1-25  net 11, risk low, bloated-comment
- **Claim** (P205-11, C3-bloat, 1-25): A 25-line header essay, including a long soundness argument, over a module with two small public fusion functions.
  - Evidence: The facts to keep fit in about 12 lines: a compound row argument is fused at the substitution point, TyRow is dissolved by alias substitution, and the result has at most one open tail.
  - Defence: Long essay over a small fusion function. Keep that compound row arguments are fused at the substitution point, that TyRow never survives into a resolved Ty, and the invariant that the result has at most one open tail.
- **Second judge** (remove, net 11, risk low): Keep the syntax example, that TyRow is consumed here and never reaches Ty, and a one-line one-open-tail invariant.

## `stage2/compiler/scc.kai`

### 1-9  net 4, risk low, bloated-comment
- **Claim** (P205-18, C3-bloat, 1-9): Two header comments that repeat each other and the doc of scc_groups.
  - Evidence: Line 1 and lines 5-6 both say 'strongly connected components ... node indices'. The member-order rule in lines 8-9 is restated in the #[doc] at line 11. Keep only the reason: member order is output where callers number members by it.
  - Defence: The header repeats itself and the #[doc] of scc_groups. Keep the file line, the linear-time/Kosaraju note and the reason member order is fixed (callers number members by it, tailfuse tags).
- **Second judge** (remove, net 4, risk low): Duplicates the scc_groups doc. Keep the linear Kosaraju note and that member order is observable (tailfuse tags).

## `stage2/compiler/scope_view.kai`

### 642-644  net 2, risk low, restating-comment
- **Claim** (P205-23, C3-bloat, 642-644): The comment repeats the pick-outranks-import rationale already given above sv_pick_homes.
  - Evidence: Lines 184-186 state the same rule. Only 'Only the picks the file itself wrote' is new.
  - Defence: The rationale is already stated above sv_pick_homes. Keep 'Only the picks the file itself wrote'.
- **Second judge** (remove, net 2, risk low): The outranking rationale is already above sv_pick_homes. Keep 'Only the picks the file itself wrote'.

## `stage2/compiler/spec_names.kai`

### 8-9  net 1, risk low, false-comment
- **Claim** (P208-16, C4-false-comment, 8-9): A leftover file header names compiler/home_spell.kai, which does not exist; the comment sits in the middle of spec_names.kai.
  - Evidence: ls stage2/compiler/home_spell.kai fails and the only mention of home_spell is this line. The note about the `<name>__<home>` suffix is still valid and should stay without the file name.
  - Defence: home_spell.kai does not exist; the only other mention is prose in docs/formal/Naming.lean. Only the file name is wrong. The `<name>__<home>` suffix note and the rt_name pointer (lines 11-13) carry an invariant and must stay.
- **Second judge** (remove, net 1, risk low): Remove the nonexistent file name. Keep the `<name>__<home>` suffix invariant and the rt_name pointer.

## `stage2/compiler/surface_lower.kai`

### 417-419  net 1, risk low, false-comment
- **Claim** (P208-18, C4-false-comment, 417-419): The comment says sfl_pairs re-pairs the flattened [k1, v1, ...] children, but it only maps sfl_expr over the list and is a one-line wrapper with a single caller.
  - Evidence: Line 418 is `map(flat, x => sfl_expr(x))`; the pairing happens in sfl_pair_elems (437-451) and sfl_map_puts. The sole caller is line 243.
  - Defence: The comment is false: sfl_pairs only lowers each element, and the pairing is in sfl_pair_elems and sfl_map_puts, which have their own panics documenting the shape. Single caller at line 243; inlining may wrap that line, hence net 2.
- **Second judge** (remove, net 1, risk low): The function re-pairs nothing; it only maps sfl_expr over the flat list.

## `stage2/compiler/unbox.kai`

### 521-523  net 1, risk low, false-comment
- **Claim** (P220-8, C4-false-comment, 521-523): The comment says nrab_expr mirrors 'the emit-side walk (nab_mentions)' and that no arm-carrying form is skipped. nab_mentions is a same-file xp_exists call, and nrab_expr does skip forms.
  - Evidence: nrab_expr ends in `_ -> acc` with no ERegionBlk arm. nrab_stmt drops SAssign. nrab_arms ignores guards (`Arm(p, _, b)`). unbox_kind_aware descends all three.
  - Defence: The mirroring claim is false. nab_mentions is an xp_exists scan, while nrab_expr has no ERegionBlk arm, nrab_stmt drops SAssign and nrab_arms ignores guards. Keep the first sentence, which says what the walk seeds.
- **Second judge** (remove, net 1, risk low): Drop the mirror sentence: nrab_expr has a `_ -> acc` arm and nab_mentions is an xp_exists call.

### 831-851  net 20, risk low, false-comment
- **Claim** (P220-5, C4-false-comment, 831-851): Orphaned module header for compiler/unbox_native_raw.kai. It says the predicate was split into its own module that unbox imports, but the code is inside unbox.kai. Its rawness rationale also repeats lines 451-461.
  - Evidence: Lines 848-850: 'Split into its own module (not folded into the unbox.kai monolith)... and unbox imports IT'. No such file exists or is imported.
  - Defence: compiler/unbox_native_raw.kai does not exist, so the module-split rationale is false. The one-verdict invariant is already stated at 451-461 and in the function comment below.
- **Second judge** (remove, net 20, risk low): Header for a module that does not exist. The border rationale is already at lines 451-461.

### 852-875  net 12, risk low, bloated-comment
- **Claim** (P220-6, C3-bloat, 852-875): A 24-line doc essay on native_arm_binder_raw_safe, with benchmark narrative ('rb-tree descent win'). It restates what nab_uses_ok, nab_ctor_args_ok and nab_call_args_ok already document.
  - Evidence: The facts to keep are the raw-safe shapes (raw-op operand, Int ctor slot, raw call param; everything else boxed). They fit in about 10 lines and are repeated at 920-923 and 946-948.
  - Defence: This is a condensation, not a deletion. Keep the raw-safe shapes, the point that cis carries the builtin-tag guard so a mixed-writer ctor is never marked raw, and 'unmodelled form forces boxed'. The rest repeats the nab_ helper comments or is benchmark narrative.
- **Second judge** (remove, net 14, risk low): Keep the list of raw-safe shapes, conservative by exclusion and stricter than C. Drop benchmark narrative and helper detail.

### 993-995  net 2, risk low, false-comment
- **Claim** (P220-7, C4-false-comment, 993-995): The comment says nab_op_is_raw is kept local to avoid importing `unbox` and creating a cycle. It is in unbox.kai, so it duplicates op_is_raw_arith/op_is_raw_cmp in the same file.
  - Evidence: Line 996 is binop_is_arith(op) or binop_is_comparison(op). Lines 321 and 325 define the same two predicates in this file.
  - Defence: The comment is false: nab_op_is_raw lives in unbox.kai, so there is no import cycle to avoid. A one-line description of the arith and comparison set is enough.
- **Second judge** (remove, net 2, risk low): The import-cycle rationale is false inside unbox.kai. Keep the first sentence.

## `stage2/compiler/unbox_pass.kai`

### 24-46  net 17, risk low, false-comment
- **Claim** (P220-11, C4-false-comment, 24-46): Stale pass header. It says parameters and returns stay MBoxed, narrates milestones ('M3 (this commit)', 'Subsequent milestones') and cites a nonexistent emit_call_value with line numbers.
  - Evidence: Lines 71-75 seed UFn parameters MUnboxed via ufn_param_env. grep for emit_call_value in stage2/compiler finds only this comment.
  - Defence: 'Parameters and returns stay MBoxed' is contradicted by ufn_param_env seeding MUnboxed, and emit_call_value exists only in this comment. Keep a few lines on pass placement and the MBoxed/MUnboxed meaning.
- **Second judge** (remove, net 17, risk low): Params can be MUnboxed now, and the milestones and emit_call_value line numbers are stale. Keep what the pass does with Expr.mode and its place in the pipeline.

## `stage2/compiler/unused_diag.kai`

### 26-36  net 9, risk low, bloated-comment
- **Claim** (P220-19, X1-duplicate, 26-36): The pat_ubinds comment block is pasted twice. Its claim that all sub-binders share the outer pattern's location is also inaccurate.
  - Evidence: Lines 26-30 and 32-36 are identical. pat_ubinds recurses and reads each sub-pattern's own pat.line/col (lines 40-41); only the list-rest and `as` binders use the enclosing pattern's.
  - Defence: The two comment blocks are identical. Keep one and correct it: sub-patterns use their own line and col.
- **Claim** (X-comments-history-13, C3-bloat, 26-31): Duplicated pattern-binder block
  - Evidence: identical to 32-36
  - Copy that stays: stage2/compiler/unused_diag.kai:32
  - Defence: Scripted comparison: identical to 32-36.
- **Second judge** (remove, net 9, risk low): The block is pasted twice. Keep a one or two line synopsis without the stage 1 claim.

## `stage2/compiler/unwind_pend.kai`

### 17-19  net 1, risk low, false-comment
- **Claim** (P223-7, C4-false-comment, 17-19): The module doc says sites are keyed by source position and that two sites sharing a position keep the intersection of their names. Sites are keyed by site id, and a re-registration with different binders panics. The docs at lines 353 and 537 repeat the 'shares its position' wording.
  - Evidence: UnwSite carries e.site; unw_add (397-410) calls panic("registered twice with different binders") and no intersection is taken. site_ids.kai says no two nodes of a declaration share an id.
  - Defence: unw_add keys on kind and site id and panics on differing binders; no intersection on shared position is taken there. Rewrite the sentence; lines 353 and 537 carry the same stale wording.
- **Second judge** (remove, net 1, risk low): unw_add keys sites by site id and panics on differing binders; there is no intersection. Also fix the similar wording at lines 353 and 537.

## `stage2/compiler/user_cache.kai`

### 22-23  net 2, risk low, false-comment
- **Claim** (P223-21, C4-false-comment, 22-23): The header says the typer still runs over the merged core++user decl stream. The typed cut now looks up each module by key and infers only on a miss.
  - Evidence: typed_cut.kai:291-295: 'each module is looked up by key first and only inferred on a miss'.
  - Defence: typed_cut.kai:291-295 looks up each module by key and infers only on a miss, so the claim that the typer runs over the merged stream is stale.
- **Second judge** (remove, net 3, risk low): The typed cut restores modules under the user cache, so the typer does not always run over the merged stream.

### 24-29  net 3, risk low, false-comment
- **Claim** (P223-20, C4-false-comment, 24-29): The header describes a hex conversion 'below' that normalises the sign. That code is not in this file; it is ck_hex16 in cache_key.kai, which carries its own note.
  - Evidence: user_cache.kai has no hex conversion; cache_key.kai:10-22 defines ck_nibble and ck_hex16 with the same explanation.
  - Defence: There is no hex conversion in user_cache.kai, and cache_key.kai already explains it at ck_nibble. At most keep one line saying the digest is non-cryptographic.
- **Second judge** (remove, net 3, risk low): user_cache.kai has no hex conversion below. Keep that the hash may be negative, is not cryptographic and only tracks content changes.

### 79-81  net 3, risk low, restating-comment
- **Claim** (P223-18, C1-restates, 79-81): The comment narrates what the body of uc_scan_one_import does.
  - Evidence: The function name and its three-line body say the same.
  - Defence: Private # comment that narrates the three-line body; it carries no trap.
- **Second judge** (remove, net 3, risk low): Narrates the short body of uc_scan_one_import.

### 105-114  net 4, risk low, restating-comment
- **Claim** (P223-19, C1-restates, 105-114): The comments on uc_scan_path_seg (105-106) and uc_scan_dot (113-114) restate their few lines.
  - Evidence: They add no rule beyond the grammar already stated at lines 93-96.
  - Defence: Comments on lines 105-106 and 113-114 restate the code. The import grammar and the `import ?hole` trap are documented above, on lines 93-96.
- **Second judge** (remove, net 4, risk low): Both comments restate functions of a few lines.

## `stage2/compiler/util.kai`

### 5-24  net 18, risk low, false-comment
- **Claim** (P223-25, C4-false-comment, 5-24): The hand-kept 'Public surface' and dependency list is stale: it omits join_with, SB, string_index_of_char, list_uniq, json_*, has_interp, and the dependencies they use (string_join, array_*, string_byte_at_int).
  - Evidence: Compare lines 7-19 and 23-24 with the pub declarations from line 44 to 285. Each function already has a #[doc].
  - Defence: The hand-kept list omits many pub symbols and dependencies, and every function has #[doc]. The leaf-module sentence on lines 1-3 should stay.
- **Second judge** (remove, net 20, risk low): Hand-kept surface and dependency list is stale. The leaf-module and no-cycle note in lines 1-3 stays.

### 150-151  net 2, risk low, restating-comment
- **Claim** (P223-29, C3-bloat, 150-151): The comment above string_lt repeats its #[doc] string.
  - Evidence: Line 152 says 'Lexicographic less-than over ASCII strings (a complete order for plain identifiers)'.
  - Defence: Repeats the #[doc] on line 152.
- **Second judge** (remove, net 2, risk low): Repeats the #[doc] of string_lt.
