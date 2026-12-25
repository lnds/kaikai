# com: examples

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `examples/actors/dual_actor_receive_only.kai`

### 1-11  net 4, risk low, history-comment
- **Claim** (P277-32, C2-history, 1-11): Header narrates issue numbers, pre-fix behaviour and a future scheduler milestone.
  - Evidence: 'issue #472', 'Pre-#472 the typer accepted the first instantiation only', 'arrives with the m8.x scheduler'; 'Issue #532' at line 13.
  - Defence: Issue numbers, pre-fix narration and a future-scheduler note. The golden is program output, so comment edits are safe.
- **Second judge** (remove, net 7, risk low): Issue and pre-fix story. Keep that it checks per-instantiation row typing of receive.

### 13-19  net 5, risk low, false-comment
- **Claim** (P277-30, C4-false-comment, 13-19): Header says the body preloads a Request on the outer mailbox before the inner handler is installed. The code sends inside the inner with_mailbox.
  - Evidence: Lines 35-43: Actor.send is inside both with_mailbox blocks, and the inline comment says 'innermost mailbox'.
  - Defence: The send happens inside the inner with_mailbox, so the header's 'preloads on the outer mailbox' is wrong. One line about one mailbox per instantiation is enough.
- **Second judge** (remove, net 5, risk low): Says the preload happens before the inner handler, but the send is inside the inner with_mailbox. Keep a short correct note.

## `examples/actors/dual_actor_send_only.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P277-33, C2-history, 1-5): Header carries the issue number and pre-fix narration.
  - Evidence: 'issue #472 — minimal ... pre-#472 the typer collapsed both instantiations'.
  - Defence: Issue number and pre-fix narration. The description of the shape under test stays.
- **Second judge** (remove, net 2, risk low): Keep that the pid argument disambiguates the two Actor[T] instantiations.

## `examples/aspirational/audit_handler/audit_handler.kai`

### 1-18  net 7, risk low, history-comment
- **Claim** (P280-13, C2-history, 1-18): The header narrates who proposed the probe, review names, commit hashes and when it was wired into the gate.
  - Evidence: 'Eric proposed this exact shape during the Core RE-CLOSED review', '10a1e7b', '257b247', 'post-Bug-4'. Only the list of exercised features is durable.
  - Defence: Lines 1-7 are history (review names, commit hashes). Lines 9-18 say what is exercised and are worth keeping, so the net removal is about 7, not 11.
- **Second judge** (remove, net 9, risk low): Reviewer names, commit hashes and gate wiring. Keep the list of combined features.

## `examples/aspirational/calculator/calculator.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P280-14, C2-history, 1-6): Milestone-plan narration in the header.
  - Evidence: 'Aspirational program — Full language Level 3 candidate (#2)' and 'NOT in any milestone plan.'
  - Defence: Only the milestone title and 'NOT in any milestone plan' are narration. Lines 3-6 describe the program and should stay.
- **Second judge** (remove, net 2, risk low): Level candidate and milestone-plan narration. The description of the program stays.

## `examples/aspirational/event_logger/event_logger.kai`

### 1-21  net 15, risk low, history-comment
- **Claim** (P280-15, C2-history, 1-21): The header is milestone and bug-reopen history with commit hashes.
  - Evidence: 'Eric level 3 gate', 'm12.8 milestone plan', 'b528655', '4b137d4', 'post-Core REOPEN bugs'.
  - Defence: Milestone and bug-reopen history with commit hashes. The durable feature list (custom effect, handler over typed events, effectful each callback, derived Show in interpolation) needs about five or six lines.
- **Second judge** (remove, net 16, risk low): Milestone and reopen history. Keep a few lines listing the typer paths exercised.

## `examples/aspirational/issue_312_real_division/issue_312_real_division.kai`

### 1-6  net 4, risk low, history-comment
- **Claim** (P280-16, C2-history, 1-6): Issue number and pre-fix story. The durable fact is that Real literals must stay Real through inline division.
  - Evidence: 'Regression for #312 ... Pre-fix ... The fix adds a `.0` suffix'.
  - Defence: Issue number and pre-fix story. Keep two lines: inline Real division must not lower to C integer division.
- **Second judge** (remove, net 4, risk low): Keep the invariant that Real literals stay Real in inline division.

## `examples/aspirational/issue_315_no_double_slash.err.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P280-17, C2-history, 1-5): Issue numbers and removal narrative in the fixture header.
  - Evidence: 'Issue #315 — the `//` integer-division operator is removed. Post-#246 ...'. Line 1 is not the expected diagnostic, which lives in .err.expected.
  - Defence: Issue numbers and removal narrative. The Makefile greps head -1 of the .err.expected file, so header edits do not affect the gate. Keep a short statement of what is rejected.
- **Second judge** (remove, net 3, risk low): Keep that `//` must be rejected at lex time with an error pointing at `/`.

## `examples/aspirational/pipeline_reorder_smoke/pipeline_reorder_smoke.kai`

### 1-27  net 21, risk low, false-comment
- **Claim** (P280-12, C4-false-comment, 1-27): A long header of lane and review history (C2/C3) that also states a 1M-iteration run and a KAI_TRACE_RC check which do not exist.
  - Evidence: 'Eric review 2026-05-06', 'After this lane', 'Pre-reorder ... issue #92 R6'. The code at lines 40-41 uses 1000. About six lines on what is exercised would suffice.
  - Defence: Review dates, lane narrative and an issue number, plus a false 1M-iteration and KAI_TRACE_RC statement. Keep about six lines: the exit-drop wrap with a tail call in match position that must still become a goto.
- **Second judge** (remove, net 21, risk low): The list has 1000 elements, not 1M. Keep the invariant that tcrec runs after perceus and preserves the exit drops.

## `examples/attributes/attr_derive_basic.kai`

### 1-3  net 2, risk low, history-comment
- **Claim** (P280-22, C2-history, 1-3): Issue number and comparison with the pre-#608 syntax. The same `Issue #608` prefix is on attr_unstable_basic, attr_legacy_deprecated, attr_block_comment_error and attr_double_slash_error.
  - Evidence: 'the migrated annotation syntax is functionally identical to the pre-#608 `#derive(Show, Eq)` form'.
  - Defence: Issue number and comparison with old syntax. The legacy form has its own negative fixture, attr_legacy_deprecated.
- **Second judge** (remove, net 2, risk low): Issue number and comparison with the old syntax.

## `examples/attributes/attr_unknown_ignored.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P280-18, C4-false-comment, 1-4): The header says the compiler keeps no semantics for anything but `derive` and `unstable`, and calls `#[doc]` a future attribute. Line 6 of this very file uses doc.
  - Evidence: stage2/compiler/parse_attrs.kai handles derive, doc, must_use, unstable, constructor and native_stack.
  - Defence: parse_attrs.kai handles doc, must_use, unstable, constructor, native_stack and derive, so the header is false. The durable fact that unknown attributes parse and are dropped fits in two lines.
- **Second judge** (remove, net 2, risk low): Calls #[doc] a future attribute although the file uses it and the parser handles it. Keep that unknown attributes parse and are dropped.

## `examples/attributes/attr_unstable_alias_transparent.kai`

### 1-6  net 4, risk low, history-comment
- **Claim** (P280-20, C2-history, 1-6): Issue number and 'Before the fix' narrative.
  - Evidence: 'Issue #602 regression ... Before the fix, `transparent_alias_of_decl` matched ...'.
  - Defence: Issue number and 'Before the fix' story; the invariant that #[unstable] is transparent to alias expansion fits in two lines.
- **Second judge** (remove, net 4, risk low): Keep that #[unstable] must be transparent to type-alias expansion.

## `examples/attributes/attr_unstable_refine_narrow.kai`

### 1-10  net 5, risk low, history-comment
- **Claim** (P280-19, C2-history, 1-10): Issue number plus the narrative of the three functions that used to drop the wrapper.
  - Evidence: 'Issue #602 regression ... dropped the `DUnstable` wrapper into a catch-all'.
  - Defence: Issue number and a past-bug narrative. Keep the invariant and the note that classify checks the consuming function's wrapper.
- **Second judge** (remove, net 6, risk low): Keep the invariant that unstable is transparent to refinement narrowing, including on the consuming fn.

## `examples/attributes/attr_unstable_var_transparent.kai`

### 1-6  net 4, risk low, history-comment
- **Claim** (P280-21, C2-history, 1-6): Issue number and 'Before the fix' narrative.
  - Evidence: 'Issue #602 regression ... Before the fix, `desugar_var_decl` matched ...'.
  - Defence: Same pattern: keep that #[unstable] is transparent to the var-to-State desugar.
- **Second judge** (remove, net 4, risk low): Keep that var desugaring must see through the #[unstable] wrapper.

## `examples/cache/typedc_symtab_gates.sh`

### 4-6  net 1, risk low, false-comment
- **Claim** (P283-10, C4-false-comment, 4-6): Says nothing consumes the symbol table yet and these checks are the whole safety net.
  - Evidence: compiler.symtab is imported by resolve_env, resolve_names, resolve_use and resolve_program; resolve_use.kai:41 calls st_candidates. The selftest doc (symtab_test.kai) also lists seven properties, including 'Resolution reads the owners'.
  - Defence: False: st_candidates is used by resolve_program, type_scope_check, proto_resolve, name_uses, infer and others.
- **Second judge** (remove, net 1, risk low): st_lookup is now used across the compiler, so 'nothing consumes it' is false.

## `examples/cache/userb_corrupt_blob.sh`

### 4-9  net 2, risk low, false-comment
- **Claim** (P283-6, C4-false-comment, 4-9): Says the header validates only magic, format and version, and that the AST decoder is what rejects a corrupt payload. The header also checks the key and a payload checksum.
  - Evidence: stage2/compiler/cache.kai cache_read_header compares the checksum at offset 76 with ck_sum_hex of the payload before any decoding.
  - Defence: cache_read_header also checks the key and a payload checksum, so the comment is wrong about which layer rejects corruption. The torn-write intent is worth one or two lines.
- **Second judge** (remove, net 2, risk low): The header also checks the key and a payload checksum. Keep that any corruption is a cache miss.

### 39-42  net 2, risk low, false-comment
- **Claim** (P283-7, C4-false-comment, 39-42): Says the header still validates a truncated blob, the decoder returns None, and the header alone cannot catch this.
  - Evidence: Truncating to 100 bytes changes the payload, so the checksum test in cache_read_header returns None and the decoder is never reached.
  - Defence: A truncated payload fails the checksum in the header read, so the decoder is never reached.
- **Second judge** (remove, net 2, risk low): cache.kai's header check includes length and checksum, so a truncated blob is rejected there.

## `examples/cache/userb_edit_transitive.sh`

### 4-7  net 2, risk medium, false-comment
- **Claim** (P283-4, C4-false-comment, 4-7): Claims a dependency hash over the whole transitive import closure, so mid and main miss the cache after a leaf edit. Lines 35-37 repeat the claim.
  - Evidence: stage2/compiler/user_cache.kai header: 'an edit to an import never invalidates its importers' parse'; blob names are '<content>-<zeros>.kab'. userb_chain_edit_isolated.sh gate 3 asserts exactly one new parse blob after a deep edit.
  - Defence: False: the user_cache.kai header says the key is version, home and source bytes, and an edit to an import never invalidates importers. Rewrite the comment; the test itself stays.
- **Second judge** (remove, net 2, risk medium): Keys fold the inherited interface hash, so a body-only leaf edit need not rebuild mid and main. Inferred from source, not run. Keep that the output must not be stale.

### 35-37  net 2, risk medium, false-comment
- **Claim** (P283-5, C4-false-comment, 35-37): Says mid.kai and main.kai change dependency hashes and both miss the cache.
  - Evidence: user_cache.kai keys a parse blob by key version, home and source bytes only.
  - Defence: Same false dependency-hash claim; no dependency hash exists in the parse key.
- **Second judge** (remove, net 2, risk medium): Repeats the closure-hash claim. Keep the 'expect 105' line.

## `examples/cache/wrapper_backend_hit_stats.sh`

### 2-14  net 4, risk low, history-comment
- **Claim** (P284-1, C2-history, 2-14): Header carries an issue number and the story of a past bug ('the cache stayed dead for two releases').
  - Evidence: Lines 2-7: 'Issue #1430 ... which silently swallowed the ... line'. Only the invariant (the stats line must reach the user through the wrapper) needs to stay.
  - Defence: Issue number and bug story. Keep the invariant that the stats line must reach the user through the wrapper on native builds.
- **Second judge** (remove, net 5, risk low): Drop the issue and past-bug story. Keep the trap that the wrapper's stderr capture can swallow the stats line, and the negative control.

### 84-93  net 7, risk low, bloated-comment
- **Claim** (P284-2, C3-bloat, 84-93): Ten lines of reasoning about manually reverting a redirect-order fix, above a three-line negative check.
  - Evidence: The durable fact is that KAI_CORE_CACHE=0 suppresses --core-cache-stats, so no stats line may appear.
  - Defence: The redirect-order trap it describes names emit_core_cache_stats and bin/kai shell redirects, which are not in the current tools/kai wrapper sources. Only the KAI_CORE_CACHE=0 control needs stating.
- **Second judge** (remove, net 7, risk low): Only needs to say this is the negative control: with KAI_CORE_CACHE=0 no stats line appears.

## `examples/cache/wrapper_pkg_helper_missing.sh`

### 2-6  net 1, risk low, history-comment
- **Claim** (P284-6, C2-history, 2-6): Header narrates earlier behaviour ('the wrapper used to read the failed mkdir ... and waited two minutes').
  - Evidence: The present-tense contract is: with the helper source missing, fail at once and name it.
  - Defence: Past-behaviour narrative. Keep the trap in present tense: a failed mkdir must not be read as a held lock.
- **Second judge** (remove, net 2, risk low): Keep that a lock that cannot be created must fail at once, not be treated as held.

## `examples/effects/alias_hardcoded_row.kai`

### 1-3  net 2, risk low, history-comment
- **Claim** (P286-13, C2-history, 1-3): Issue number, variant label and 'never paniced' narration.
  - Evidence: Only 'alias with a hardcoded row, no row variable' describes current behaviour.
  - Defence: Issue number and history. Keep one line: alias with a hardcoded row, no row variable. No line-number expectations.
- **Second judge** (remove, net 2, risk low): One line: alias with a hardcoded row and no row variable.

## `examples/effects/alias_inline_row.kai`

### 1-4  net 3, risk low, history-comment
- **Claim** (P286-14, C2-history, 1-4): Issue number, variant label and 'never paniced' narration.
  - Evidence: One line stating 'inline function type with a concrete row, no alias' keeps the fact.
  - Defence: Issue number and history. Keep: inline function type with a concrete row, no alias.
- **Second judge** (remove, net 3, risk low): One line: inline function type with a concrete row, no alias.

## `examples/effects/alias_row_arg_builtin_alias.kai`

### 1-8  net 3, risk low, history-comment
- **Claim** (P286-15, C2-history, 1-8): Issue number and 'Before #772 ... reported effect not handled: Console' narration.
  - Evidence: The durable rule is that a builtin alias used as a type argument expands in the nested row.
  - Defence: Issue number and 'Before #772' narration. Keep the rule that a builtin alias used as a type argument must expand in nested rows, including return, param and let annotations.
- **Second judge** (remove, net 5, risk low): Keep that a builtin effect alias used as a type argument must expand inside nested rows.

## `examples/effects/alias_row_arg_compound.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P286-16, C2-history, 1-7): Issue numbers and 'this is its follow-up' narration.
  - Evidence: Lines 1-4 refer to #772 and #624 instead of describing behaviour.
  - Defence: Issue numbers and follow-up narration. Keep the TyRow carrier and alias-substitution explanation.
- **Second judge** (remove, net 4, risk low): Keep that a `+`-joined row is accepted as an alias type argument.

## `examples/effects/alias_row_arg_named.kai`

### 1-8  net 3, risk low, history-comment
- **Claim** (P286-17, C2-history, 1-8): Issue number and 'Before #772' failure narration.
  - Evidence: The expansion rule in lines 1-4 is the only durable part.
  - Defence: Issue number and 'Before #772'. Keep the named-alias expansion rule.
- **Second judge** (remove, net 5, risk low): Keep that a named row alias as a type argument expands to its base labels.

## `examples/effects/alias_row_var_basic.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P286-18, C2-history, 1-6): Narrates a former typer panic and how the fix works.
  - Evidence: 'used to panic the typer (array_get: index -1 ...) The fix substitutes ...'.
  - Defence: Former panic narration. Keep that a row tparam is substituted via apply_tp_subst_te and effect aliases are re-expanded after type-alias expansion (about two to three lines).
- **Second judge** (remove, net 4, risk low): Panic story. Keep that a row-variable tparam is instantiated with a concrete effect.

## `examples/effects/alias_row_var_compound.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P286-19, C2-history, 1-6): Issue number, external-file layer label and before/after fix narration.
  - Evidence: 'Before the fix this tripped the same subst_row_lookup panic; after the fix ...'.
  - Defence: Issue number, layer label and before/after narration. Keep the shape: fixed Mutable label plus row variable, concrete row gives a closed row.
- **Second judge** (remove, net 4, risk low): Keep the shape tested: a fixed Mutable label plus a row-variable tail.

## `examples/effects/alias_two_type_params.kai`

### 1-4  net 3, risk low, history-comment
- **Claim** (P286-20, C2-history, 1-4): Issue number, variant label and 'was always fine' narration.
  - Evidence: One line naming the two-type-parameter, no-row-variable alias suffices.
  - Defence: Issue number and 'was always fine'. One line naming the two-type-parameter alias is enough.
- **Second judge** (remove, net 3, risk low): One line: alias with two type parameters and no row variable.

## `examples/effects/cancel_discard_minimal.kai`

### 1-8  net 4, risk low, history-comment
- **Claim** (P286-25, C2-history, 1-8): Lane name, issue ref, milestone label and account of the former LLVM lowering bug.
  - Evidence: 'parity lane, refs #622 ... the body used to run to completion ... omitted the m7a #6e setjmp/longjmp landing pad'.
  - Defence: Lane, issue, milestone and former-bug narration. Keep the discard semantics (body tail never runs, handle value is 42 on both backends).
- **Second judge** (remove, net 4, risk low): Drop lane, issue and milestone labels and the old bug account. Keep: clause discards resume, the tail 99 never runs, handle yields 42.

## `examples/effects/cancel_discard_nested.kai`

### 1-9  net 2, risk low, history-comment
- **Claim** (P286-26, C2-history, 1-9): Lane name, issue ref and a note about who flagged the case.
  - Evidence: '(parity lane, refs #622)' and 'This is the case asu flagged for Tier1-ASAN'.
  - Defence: Only the lane/issue label and 'asu flagged' are slop. Keep the trap: jmp_buf size or frame-layout faults show only on multi-frame unwind under ASAN or Linux.
- **Second judge** (remove, net 4, risk low): Drop lane, issue and who flagged it. Keep the trap: jmp_buf size or frame layout errors show only on a multi-frame unwind under ASAN/Linux.

### 10-12  net 1, risk low, false-comment
- **Claim** (P286-27, C4-false-comment, 10-12): Comment describes a body tail '99' and output of only '41' then '42'; neither matches the code.
  - Evidence: The body tail is 'z + 50' (line 40), there is no 99, and main and the callees print several other lines before 41 and 42.
  - Defence: Code has tail 'z + 50', no 99, and prints several lines before 41 and 42. Fix the wording; keep that 'never reached' lines are skipped.
- **Second judge** (remove, net 1, risk low): The body tail is z + 50, not 99. Keep the expected 41 then 42 and that the unwind skips the 'never reached' lines.

## `examples/effects/cap_read_in_interp.kai`

### 1-16  net 12, risk low, false-comment
- **Claim** (P286-28, C4-false-comment, 1-16): Long history of a fixed bug that also describes syntax the code does not use.
  - Evidence: Comment says 'var tally = 0' and reads via '@tally'; the code is 'var tally := 0' and reads bare 'tally'. 'The fix forces ...' is history (issue #672).
  - Defence: Comment says 'var tally = 0' and '@tally'; code uses ':=' and bare reads. Keep about three lines: a var read inside #{...} must count for the escape check and resolve to the enclosing binder.
- **Second judge** (remove, net 13, risk low): The code has no `@tally` read; it uses `var tally := 0` and `#{int_to_string(tally)}`. Two or three lines stating that a var read inside interpolation must resolve are enough.

## `examples/effects/clause_capture_subset_order.kai`

### 1-20  net 12, risk low, bloated-comment
- **Claim** (P286-29, C3-bloat, 1-20): Essay with lane name and history about the clause-capture ABI; the durable fact is that mark captures a subset, so suffix must be read at union slot 1.
  - Evidence: 'Clause-capture ABI ... r9_clause_capture ... false-green for the ordering bug the native clause-capture ABI had to solve'.
  - Defence: History and lane wording. Keep the invariant: env is in cross-clause union order, mark captures a subset so suffix is at slot 1, and same-position captures would not catch it. This header copy is the one to survive relative to P286-31.
- **Second judge** (remove, net 12, risk low): Keep the invariant: captures are indexed by the handle-union order, so mark's `suffix` is slot 1, not 0. The rest is history.

### 21-25  net 2, risk low, false-comment
- **Claim** (P286-30, C4-false-comment, 21-25): Says a per-clause-index backend prints '<<' where the oracle prints '>>'.
  - Evidence: prefix is '[' and suffix ']\n' (line 62). '>>' and '<<' are loud's messages; the wrong-slot read would make mark print '[' instead of ']'.
  - Defence: False symptom: the wrong slot would make mark print '[' instead of ']', unrelated to '<<'/'>>', which are loud's arguments. Keep the note that only output comparison catches it.
- **Second judge** (remove, net 3, risk low): A wrong slot would print `prefix` in mark's line, not `<<` for `>>`. Keep that only the output comparison against the oracle catches the bug (no crash, no RC imbalance).

### 32-35  net 4, risk low, bloated-comment
- **Claim** (P286-31, C3-bloat, 32-35): Repeats the union-order explanation from the file header.
  - Evidence: Same facts as lines 11-19.
  - Defence: Repeats header lines 11-19. Removable only if the header keeps the union-order explanation (see P286-29).
- **Second judge** (remove, net 4, risk low): Repeats the union-order explanation in the file header.

## `examples/effects/ctor_field_effect_row.kai`

### 1-12  net 6, risk low, history-comment
- **Claim** (P286-32, C2-history, 1-12): Issue number and 'Before the fix in scheme_of_variant' narration.
  - Evidence: 'Issue #801 typer regression ... Before the fix ... the row was dropped'.
  - Defence: Issue number and before-fix story. Keep that the ctor field's effect row, in both nested positions, must survive instantiation. The gate greps output, not comment lines.
- **Second judge** (remove, net 6, risk low): Drop issue number and pre-fix story. Keep that the constructor field's effect row must survive instantiation in both nested positions, and the expected output.

## `examples/effects/dead_perform_no_default_block.kai`

### 1-13  net 8, risk low, history-comment
- **Claim** (P286-33, C2-history, 1-13): Lane names, burn-down number and account of the former native backend abort.
  - Evidence: 'np-handlers lane ... used to abort the whole build ... burn-down 6 ... Reduced from stream_early_stop'.
  - Defence: Lane and burn-down history. Keep: an effect with no default block performed only in dead code still needs a field-index map from the effect decl in the native walk.
- **Second judge** (remove, net 9, risk low): Keep: a pub effect with no default block, performed only in dead code, must still build and not abort. The rest is lane and burn-down history.

## `examples/effects/default_block_full_user_handle.kai`

### 1-10  net 6, risk low, history-comment
- **Claim** (P286-34, C2-history, 1-10): Issue number and Stage A/Stage B/trilogy plan labels.
  - Evidence: 'Issue #557 (Stage B) ... same one Stage A's fixture uses ... the trilogy's positive fixtures'.
  - Defence: Issue number and Stage/trilogy labels. Keep: a handle covering every performed op discharges the obligation and the default block is unused.
- **Second judge** (remove, net 6, risk low): Keep: a handle covering every op discharges the obligation and the unused default block does not interfere. Drop issue and stage labels.

## `examples/effects/ffi_extern_c_basic.kai`

### 1-5  net 3, risk low, history-comment
- **Claim** (P286-35, C2-history, 1-5): Version label and an implementation walk-through of the lowering path.
  - Evidence: 'FFI v1 regression ... exercises the lexer's extern keyword, parse_extern_decl, DAxiom extern_c flag, lower_axiom_one'.
  - Defence: Version label and implementation walk-through naming internal functions. Keep that extern "C" fn lowers to a direct C call; lines 7-12 stay.
- **Second judge** (remove, net 4, risk low): Lines 1-5 are a version label and an implementation walk-through; one synopsis line suffices. The later libc and I32 notes stay.

## `examples/effects/ffi_native_symbol_separation.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P286-36, C2-history, 1-7): Lane name and 'before this lane ... SIGSEGV' narration.
  - Evidence: '(lane native-ffi-extern-c)' and 'so before this lane the kaikai wrapper abs ... recursed into itself'.
  - Defence: Lane name and 'before this lane'. A real invariant sits inside: native does not kai_-prefix user symbols, so the wrapper must be __ffi_<c_sym> or it recurses into itself. Keep that.
- **Second judge** (remove, net 3, risk low): Keep: native does not kai_-prefix user symbols, so the wrapper is named __ffi_<c_sym> to avoid recursing into itself. Drop the lane narration.

## `examples/effects/ffi_pub_axiom_cross_module/main.kai`

### 1-9  net 6, risk low, false-comment
- **Claim** (P286-37, C4-false-comment, 1-9): Calls the import a 'pub axiom' and the name override 'planned'; also pre-fix history and issue numbers.
  - Evidence: myffi.kai declares 'extern "C" pub fn', and the name override already exists (ffi_native_symbol_separation.kai:24 uses extern "C"("atoi")).
  - Defence: myffi.kai declares 'extern "C" pub fn', not a pub axiom, and the name override already exists. Keep that the C symbol is the kaikai identifier verbatim.
- **Second judge** (remove, net 6, risk low): The import is a pub extern "C" fn, not a pub axiom, and the name override already exists. Keep that the call resolves to the bare C symbol.

## `examples/effects/ffi_pub_axiom_cross_module/myffi.kai`

### 1-19  net 10, risk low, history-comment
- **Claim** (P286-38, C2-history, 1-19): Issue numbers and pre-fix story around the one durable fact that the C symbol is the kaikai identifier verbatim.
  - Evidence: 'Issue #244 ... Pre-fix bug ... corrected per #259 ... issue #261'.
  - Defence: Issue numbers and pre-fix story. Keep the verbatim-symbol rule, the override syntax and the libc-only I32 return-width note.
- **Second judge** (remove, net 10, risk low): Keep: the C symbol is the kaikai identifier verbatim unless overridden, libc-only linking, and the I32 return width matching the header.

## `examples/effects/file_stream_mock.kai`

### 1-6  net 1, risk low, false-comment
- **Claim** (P286-39, C4-false-comment, 1-6): Header says the mocked chunk stream EOFs after two reads; it never EOFs. Also carries an issue number and phase label.
  - Evidence: read_chunk always resumes Ok("ab") (line 34), and lines 27-29 say every read returns 'ab', giving 'ababab'.
  - Defence: read_chunk always resumes Ok("ab"), so no EOF. Keep the point that the File ops are interceptable because they are on the effect.
- **Second judge** (remove, net 2, risk low): The mocked read_chunk always returns Ok("ab") and never EOFs. Keep that the ops are interceptable because they are on the File effect.

## `examples/effects/finally_cancel_scope.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P286-42, C2-history, 1-5): Describes behaviour before finally existed.
  - Evidence: 'which before `finally` meant the resource was never released ... now drains'.
  - Defence: 'before finally' and 'now' are history. The facts that there is no Cancel handler and the cancel path drains the evidence chain are invariants; reword rather than drop.
- **Second judge** (remove, net 2, risk low): Drop the 'before finally' behaviour. Keep that the scheduler's cancel path drains the evidence chain so cleanup runs without a Cancel handler.

## `examples/effects/foreign_prelude_lib.kai`

### 1-18  net 7, risk low, history-comment
- **Claim** (P286-45, C2-history, 1-18): Issue number, milestone labels, commit hash and fix history.
  - Evidence: 'm5x-followup #3 inherited from m5 #0 ... The fix landed in b13bc78 (R1) ... m14 / m12.8 chain'.
  - Defence: Issue, milestone and commit-hash history in lines 4-10. Keep the importer line and the list of covered shapes.
- **Second judge** (remove, net 7, risk low): Drop issue, milestone labels and commit hash. Keep the importer pointer and the list of scheme shapes covered.

## `examples/effects/handle_alias.kai`

### 1-4  net 1, risk low, history-comment
- **Claim** (P286-48, C2-history, 1-4): Milestone label and 'The checker now accepts' wording.
  - Evidence: 'm7a #4e smoke test ... The checker now accepts log.print'.
  - Defence: Milestone label and 'now accepts'. Keep the alias scoping rule.
- **Second judge** (remove, net 1, risk low): Drop the milestone label and 'now accepts'. Keep that the alias resolves only inside the handle body.

## `examples/effects/handle_basic.kai`

### 1-12  net 3, risk low, false-comment
- **Claim** (P286-49, C4-false-comment, 1-12): Header says type-checking and runtime are deferred and only the parser is exercised; both are implemented.
  - Evidence: Lines 3-4 'Type-checking and runtime are deferred to m7a #4d / #6', contradicted by lines 10-12 'With m7a #4d in place ...' and the assert on line 21; the fixture is compiled and run by backend parity.
  - Defence: 'Type-checking and runtime are deferred' is false; the body is typed and asserted. Lines 6-8 are code, so the claimed 7 is too many. The dedicated gate only greps --ast, so say that, and keep the note that the handle strips Io from main's row.
- **Second judge** (remove, net 3, risk low): Type-checking and runtime are not deferred: the program asserts r == 42. Also drop the milestone labels, keeping that handle strips Io from the row.

## `examples/effects/handle_removes_effect.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P289-42, C2-history, 1-7): m7a #4c/#4d plan labels.
  - Evidence: Lines 1 and 5.
  - Defence: Plan labels only. Keep that the handle removes the effect from the row.
- **Second judge** (remove, net 4, risk low): Drop plan labels. One or two lines saying handle removes Eff from the row, so main needs no `/ Io`, are enough.

## `examples/effects/interp_recursive_walk.kai`

### 1-22  net 19, risk low, history-comment
- **Claim** (P289-40, C2-history, 1-22): Commit hashes, date and pre/post-fix story; also names `show`, `eval` and emit_match_expr, which do not exist (the fns are sketch/weight).
  - Evidence: grep finds no emit_match_expr or pcs_rewrite_estr_span in stage2/compiler.
  - Defence: History with stale names (show/eval, emit_match_expr). coverage-probe simulated with headers stripped shows no dependency.
- **Second judge** (remove, net 19, risk low): Commit hashes, date and pre/post-fix story naming `show`/`eval`, while the fns are sketch/weight. Keep: a sum value read twice in one interpolation must not be freed early.

### 44-45  net 1, risk low, history-comment
- **Claim** (P289-41, C2-history, 44-45): Pre-R3-fix narration.
  - Evidence: 'Pre-R3-fix this UAFed the variant.'
  - Defence: Keep the multi-read note on line 44; drop the pre-fix sentence.
- **Second judge** (remove, net 1, risk low): Drop the pre-fix UAF note; keep that `tree` is read by both calls in one expression.

## `examples/effects/issue_103_trap_exit_cancel_handler.kai`

### 1-11  net 3, risk low, history-comment
- **Claim** (P289-43, C2-history, 1-11): Issue number and pre/post-fix narration.
  - Evidence: 'Pre-fix ... post-fix'.
  - Defence: Issue and pre/post narration. Keep the trap-exit/outer Cancel invariant and spec pointer.
- **Second judge** (remove, net 3, risk low): Drop issue and pre-fix path. Keep that the child's cancel stops at the runtime cancel_pad and posts to the supervisor mailbox, plus the spec pointer.

## `examples/effects/issue_1051_spawn_parent_handled_builtin_default.kai`

### 1-14  net 5, risk low, history-comment
- **Claim** (P289-44, C2-history, 1-14): #820 and the pre-fix segfault story; keep the per-fiber evidence and op-slot facts.
  - Evidence: 'Pre-fix the parent handler absorbed Log'.
  - Defence: History goes; keep per-fiber evidence, default node installed when absorbed, and op-slot order facts.
- **Second judge** (remove, net 5, risk low): Keep per-fiber evidence, default-node installation for absorbed effects and the op-slot order (info, not warn). Drop #820 and the segfault story.

## `examples/effects/issue_1051_spawn_parent_handled_env_default.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P289-45, C2-history, 1-7): 'show the fix is general' and pre-fix narration.
  - Evidence: Lines 1-7.
  - Defence: Narration; keep that the child resolves to the stdlib default, not the parent handler.
- **Second judge** (remove, net 3, risk low): Keep that the child resolves Env to the stdlib default, not the parent handler. Drop the 'shows the fix' and pre-fix narration.

## `examples/effects/issue_1067_trap_top_level_exits.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P289-47, C2-history, 1-5): Issue number and 'pre-existing behaviour' narration.
  - Evidence: Lines 1-4.
  - Defence: Issue number and 'pre-existing' wording; keep the no-longjmp-to-nowhere invariant.
- **Second judge** (remove, net 1, risk low): Drop issue number and 'pre-existing behaviour'. Keep that a top-level trap with no fiber pad exits non-zero with a message.

## `examples/effects/issue_107_signal_trap.kai`

### 1-32  net 4, risk low, history-comment
- **Claim** (P289-48, C2-history, 1-32): Issue number, lnds/ahu lane narration and the story of the removed fixed sleep.
  - Evidence: 'gated lnds/ahu's run_app Tongariki lane', 'the fixed post-ready sleep that once covered this window is gone'.
  - Defence: Lane narration (lines 11-13) and the removed-sleep sentence go. The SIGTERM choice and the arm-before-'ready' ordering are real traps and must stay.
- **Second judge** (remove, net 7, risk low): Drop the ahu lane paragraph and the removed-sleep story. Keep the SIGTERM-not-SIGINT reason and the trap that the handler must be armed before 'ready'.

## `examples/effects/issue_115_default_handler_typed_dispatch.kai`

### 1-17  net 10, risk low, false-comment
- **Claim** (P289-32, C4-false-comment, 1-17): Describes typed _kai_default_*_shim functions and default_shims_for wiring as the fix; keep only the purpose (default Stdout/Stderr dispatch under UBSan function checks).
  - Evidence: default_shims_for and the shim names survive only in comments in stage2/compiler; the C path installs forwarders through kaix_ev_set_op.
  - Defence: No shim is emitted: emitted C passes kaix_default_stdout_print directly to kaix_ev_set_op. Keep the purpose and the UBSan -fsanitize=function concern.
- **Second judge** (remove, net 12, risk low): default_shims_for does not exist and no emitter string produces the _shim functions described. Keep only that default Stdout/Stderr dispatch must pass -fsanitize=function.

## `examples/effects/issue_1331_op_arg_release.kai`

### 1-15  net 1, risk low, history-comment
- **Claim** (P289-53, C2-history, 1-15): 'used to be orphaned' narration.
  - Evidence: Line 3.
  - Defence: Only the tense needs rewording; both ownership causes and the KAI_TRACE_RC gate note are invariants.
- **Second judge** (remove, net 1, risk low): Reword 'used to be orphaned' as an invariant. Keep both release cases and the KAI_TRACE_RC leak-count gate.

## `examples/effects/issue_1539_select_races.kai`

### 1-13  net 5, risk low, history-comment
- **Claim** (P289-55, C2-history, 1-13): Issue number and pre-fix / old-code vs new-code narration.
  - Evidence: 'Pre-fix: select scanned once'.
  - Defence: Issue and pre-fix narration; keep why the sleeper-first shape discriminates and is cancellable.
- **Second judge** (remove, net 5, risk low): Keep: select follows completion order, the head sleeps 60s so a regression is visible, and the loser is cancellable so the nursery can join.

## `examples/effects/issue_1542_row_kind_slot_wrong_effect.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P289-56, C2-history, 1-4): 'used to be bound as a generalised row variable'.
  - Evidence: Line 2.
  - Defence: History sentence. The .err.expected has no line numbers, so shifting is safe.
- **Second judge** (remove, net 2, risk low): Keep: the row-kind slot must not be generalised, or Box[Beep] unifies with Box[Log] and the effect goes unhandled. It must be a compile error.

## `examples/effects/issue_1564_promoted_cell_across_discarding_handle.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P289-57, C2-history, 1-6): Issue number and 'used to rewrite' narration.
  - Evidence: Lines 1 and 3.
  - Defence: History goes, but keep the word 'classes' (line 5): coverage-probe's only match for 'Three classes of builtin effect'. Simulated removal opens a gap and fails the daily.
- **Second judge** (remove, net 1, risk low): Drop issue and 'used to'. Keep the trap: a cell promoted to a raw local is indeterminate on setjmp's second return.

## `examples/effects/issue_308_user_log_effect.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P289-60, C2-history, 1-7): Without-the-fix / with-the-fix narration.
  - Evidence: Lines 2-6.
  - Defence: Without/with-fix narration; keep that a user effect Log shadows stdlib and skips default wiring.
- **Second judge** (remove, net 3, risk low): State the rule: default-handler wiring is skipped for a user-declared effect that shadows a stdlib one. Drop the before/after story.

## `examples/effects/issue_501_handler_no_resume_nothing_op_int_let.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P289-61, C2-history, 1-7): Issue number and 'Without the fix' narration.
  - Evidence: Lines 1 and 6.
  - Defence: Narration goes; the volatile-across-longjmp requirement is a trap and stays.
- **Second judge** (remove, net 2, risk low): Drop issue and 'without the fix'. Keep that the discard local must be volatile to survive longjmp under -O2.

## `examples/effects/issue_558_user_effect_default_main_install.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P289-64, C2-history, 1-6): Issue number, 'Stage C', 'not a hardcoded table'.
  - Evidence: Lines 1-5.
  - Defence: Issue and stage labels; keep the default{} plus extern_handler path.
- **Second judge** (remove, net 1, risk low): Drop issue, 'Stage C' and 'not a hardcoded table'. Keep how the default block installs at main entry.

## `examples/effects/issue_668_map_large_in_fiber.kai`

### 1-13  net 5, risk low, history-comment
- **Claim** (P289-65, C2-history, 1-13): Issue number and why-it-hid / the-fix narration.
  - Evidence: 'which is why it hid for so long'.
  - Defence: Story goes; keep the non-tail recursion versus 64 KiB fiber stack invariant.
- **Second judge** (remove, net 5, risk low): Keep: map/filter/flat_map must stay tail-recursive or 40K elements overflow the 64 KiB fiber stack.

## `examples/effects/issue_679_cancel_reaches_parked.kai`

### 1-27  net 16, risk low, history-comment
- **Claim** (P289-66, C2-history, 1-27): Pre-fix and Fix essay; keep that cancel must unpark a reactor-parked fiber.
  - Evidence: Lines 4-21.
  - Defence: Essay goes; keep that cancel must detach and unpark a reactor-parked fiber, and why time.sleep stands in for sockets.
- **Second judge** (remove, net 18, risk low): Keep: cancel must detach and unpark a reactor-parked fiber, await accepts CANCELLED, and sleep stands in for network waits.

## `examples/effects/issue_682_cancel_sibling_handler.kai`

### 1-26  net 17, risk low, history-comment
- **Claim** (P289-67, C2-history, 1-26): Pre-fix and Fix essay plus a copy of the golden output.
  - Evidence: Lines 5-25; output is in the .out.expected.
  - Defence: Pre-fix narration and copied golden go; keep that a yield-point cancel dispatches to the user handler, else cancel_pad.
- **Second judge** (remove, net 18, risk low): Keep: a cancel at a yield point dispatches the user Cancel clause when one is in scope, otherwise goes to cancel_pad. The golden output copy is redundant.

## `examples/effects/issue_743_generic_effect_payload_bad_field.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P289-68, C2-history, 1-7): Issue number and 'Before the fix' narration.
  - Evidence: Lines 1-5.
  - Defence: Issue and before-fix narration; keep that a nonexistent field on a generic payload must be rejected.
- **Second judge** (remove, net 4, risk low): Keep: a nonexistent field on a generic op payload must be rejected on the concrete type. The expected file has no line numbers.

## `examples/effects/issue_743_generic_effect_payload_field.kai`

### 1-12  net 6, risk low, history-comment
- **Claim** (P289-69, C2-history, 1-12): Issue number and root-cause debugging narration.
  - Evidence: 'Root cause was a timing problem ... An eager guess then misfired'.
  - Defence: Debugging story; keep the deferred field read and the triple condition.
- **Second judge** (remove, net 7, risk low): Keep: the field read is deferred until the receiver resolves, and the trigger is a same-named `id` binding in scope. Drop the root-cause narration.

## `examples/effects/issue_78_runtime_name_shadow.kai`

### 1-13  net 6, risk low, history-comment
- **Claim** (P289-71, C2-history, 1-13): Issue number and pre/post-fix rename story.
  - Evidence: Lines 4-10.
  - Defence: Rename story; keep that user names like add/sub must not collide with runtime helpers and that bodies use the operators.
- **Second judge** (remove, net 7, risk low): Keep: user names like add/sub must not collide with runtime helpers (kai_op_<name>), and each body exercises the operator.

## `examples/effects/issue_842_multi_param_op_payload_bad_field.kai`

### 1-9  net 3, risk low, history-comment
- **Claim** (P289-72, C2-history, 1-9): Issue number and regression narration.
  - Evidence: 'the order that regressed', 'proving the fix'.
  - Defence: Narration; keep that save-before-find order matters and u.zzz must be rejected.
- **Second judge** (remove, net 4, risk low): Keep: `save` is raised before `find`, and `u.zzz` must be rejected on User. Drop issue and regression narration.

## `examples/effects/issue_842_multi_param_op_payload_field.kai`

### 1-16  net 6, risk low, history-comment
- **Claim** (P289-73, C2-history, 1-16): Issue number and before-the-fix essay.
  - Evidence: Lines 9-15.
  - Defence: Before-fix essay; keep the row-dedup and op-order invariant in short form.
- **Second judge** (remove, net 8, risk low): Keep: row dedup must pin the dropped label's payload from the declared row, with `save` first as the failing order. Drop the before-the-fix essay.

## `examples/effects/issue_997_spawn_cell_read_rejected.kai`

### 1-11  net 5, risk low, history-comment
- **Claim** (P289-74, C2-history, 1-11): #997/#820 and pre-fix segfault narration.
  - Evidence: Lines 1-6.
  - Defence: Issue and segfault narration; keep the fiber-local cell reject rule.
- **Second judge** (remove, net 5, risk low): Keep: State evidence is fiber-local, so a cell captured by a spawned closure is a compile-time reject, even for a read only.

## `examples/effects/local_hashmap_masks_mutable.kai`

### 1-16  net 8, risk low, history-comment
- **Claim** (P289-83, C2-history, 1-16): Issue numbers and former-negative-fixture history.
  - Evidence: 'This was previously a NEGATIVE fixture'.
  - Defence: History goes; keep that the Mutable default is installed unconditionally, which makes local masking safe.
- **Second judge** (remove, net 9, risk low): Keep: a local HashMap masks Mutable, which relies on the Mutable default handler always being installed; only escape matters. Drop the former-negative history.

## `examples/effects/local_ref_masks_mutable.kai`

### 1-12  net 4, risk low, history-comment
- **Claim** (P289-84, C2-history, 1-12): Issue number, acceptance-criterion and before-the-fix narration.
  - Evidence: Lines 7-12.
  - Defence: Narration goes; keep the same unconditional-default invariant.
- **Second judge** (remove, net 6, risk low): Issue and pre-fix narration. Keep that a local Ref masks Mutable and that the Mutable default handler is always installed at the base of the evidence stack.

## `examples/effects/m12_8_y_phase4_alias_in_clause.kai`

### 1-10  net 5, risk low, history-comment
- **Claim** (P289-85, C2-history, 1-10): Phase label and pre-fix emit narration.
  - Evidence: Lines 1-9.
  - Defence: Phase and pre-fix emit story; keep that alias resolution must reach clause bodies.
- **Second judge** (remove, net 6, risk low): Keep that alias-aware op resolution must reach handler-clause bodies; the pre-fix emit story goes.

## `examples/effects/m12_8_y_phase4_helper_explicit.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P289-86, C2-history, 1-6): Phase/bug labels and shim narration.
  - Evidence: 'm12.8.x phase 4 (Bug 6)'.
  - Defence: Phase/bug labels and shim narration; keep the helper-must-declare-Console purpose.
- **Second judge** (remove, net 3, risk low): Drop phase and bug labels and shim narration; keep that a helper calling print must declare the effect.

## `examples/effects/m12_8_y_phase4_lambda_open_row.kai`

### 1-14  net 4, risk low, history-comment
- **Claim** (P289-87, C2-history, 1-14): Phase label and pre-fix error text.
  - Evidence: Lines 12-14.
  - Defence: Pre-fix error text and phase label go; the open lambda row invariant (lines 1-7) stays.
- **Second judge** (remove, net 6, risk low): Keep the open-row invariant for lambdas and the shared row variable case; drop the phase label and old error text.

## `examples/effects/m12_8_y_phase4_no_row_negative.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P289-88, C2-history, 1-6): Phase/bug labels and a CLAUDE.md tier reference.
  - Evidence: Lines 1 and 5.
  - Defence: Labels and CLAUDE.md reference. The .err.expected carries no line numbers.
- **Second judge** (remove, net 2, risk low): Phase, bug and tier references go. The rejection rule stays.

## `examples/effects/m4c_flow_through.kai`

### 1-17  net 8, risk low, history-comment
- **Claim** (P289-89, C2-history, 1-17): Phase 3 pre-fix narration.
  - Evidence: 'Pre-Phase 3 ... Phase 3 fixes the gap'.
  - Defence: Pre-phase narration; keep that specialisations substitute types before call-site rewrite and are gated by KIR greps.
- **Second judge** (remove, net 10, risk low): Keep that the spec body is substituted before the call-site rewrite and that the Makefile gate pins outer to inner specialisations.

## `examples/effects/m4c_handler_in_body.kai`

### 1-31  net 17, risk low, false-comment
- **Claim** (P289-36, C4-false-comment, 1-31): Says call sites are not yet rewritten to the specialisations; plus long pre-fix and date narration (C2).
  - Evidence: test-m4c in stage2/Makefile asserts main calls process_with_log__mono__* in the KIR.
  - Defence: test-m4c asserts call sites are rewritten, so the comment is false. The range includes the effect decl (code), so net is lower than claimed; keep the collision-free clause symbol purpose.
- **Second judge** (remove, net 18, risk low): 'Call sites are not yet rewritten' is contradicted by the Makefile test-m4c, which asserts they are. Keep a short note on distinct clause symbols per specialisation.

## `examples/effects/m4c_run_with.kai`

### 1-18  net 12, risk low, false-comment
- **Claim** (P289-37, C4-false-comment, 1-18): Claims the LLVM backend cannot build closures that invoke an op through the evidence stack; plus pre-fix history (C2).
  - Evidence: m7b_14_* fixtures do exactly that and have no backend-parity skip.
  - Defence: LLVM closure limitation is stale: m7b_14 helpers do this and have no parity skip. Keep the purpose lines.
- **Second judge** (remove, net 12, risk low): Pre-fix history plus an old LLVM backend gap. Keep that the fixture checks distinct clause symbols across two type tuples.

## `examples/effects/m7a_6b_handle_runs.kai`

### 1-8  net 4, risk low, false-comment
- **Claim** (P289-35, C4-false-comment, 1-8): Says main returns 43 as the process exit code; main returns 0 and asserts r == 43. Also m7a #6b/#6c labels.
  - Evidence: Lines 22 and 31 of the file.
  - Defence: main returns 0 and asserts r == 43; 'exit code 43' is false. Keep the body-calls-no-op note briefly.
- **Second judge** (remove, net 5, risk low): The exit-code claim is wrong and the milestone labels are stale. Keep that the return clause applies to the body value.

## `examples/effects/m7a_6c_op_dispatch.kai`

### 1-15  net 8, risk low, false-comment
- **Claim** (P289-34, C4-false-comment, 1-15): Says resume is direct-style identity and clauses are named _kai_<fn>__clause_*; also milestone narration.
  - Evidence: m7a_6d_resume_value_used.kai asserts resume runs the rest of the body (403, not 421); clause symbols carry the _kaiu_ prefix (m4c recipe).
  - Defence: Emitted clause symbol is _kaiu_main__clause_*, and m7a_6d_resume_value_used shows resume is not identity. Keep what the program exercises.
- **Second judge** (remove, net 10, risk low): Milestone narration and stale resume and naming claims. Keep that ops dispatch to the handler and the expected value 7.

## `examples/effects/m7a_7_default_console.kai`

### 1-13  net 4, risk low, history-comment
- **Claim** (P289-92, C2-history, 1-13): Milestone labels and 'the way print does today'.
  - Evidence: Lines 1 and 9.
  - Defence: Labels and 'today' wording; keep the alias expansion and default install.
- **Second judge** (remove, net 6, risk low): Keep the Console alias expansion and the runtime default handlers; drop milestone labels and 'today'.

## `examples/effects/m7b_11_followup_distinct_types.kai`

### 1-7  net 4, risk low, false-comment
- **Claim** (P289-38, C4-false-comment, 1-7): Says higher-order calls cannot propagate effect rows through a fn-typed argument.
  - Evidence: m7b_14_reader_helper.kai passes a Reader-performing lambda to with_reader and runs.
  - Defence: m7b_14_reader_helper propagates Reader through a fn-typed argument. Keep the distinct-labels statement.
- **Second judge** (remove, net 4, risk low): The higher-order row limitation is stale: the m7b_14 helpers propagate rows through fn arguments. Keep the distinct-labels sentence.

## `examples/effects/m7b_11_state_basic.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P289-98, C2-history, 1-6): Milestone label and 'The brief asks' task context.
  - Evidence: Lines 1 and 5.
  - Defence: Label and 'The brief asks'; keep the state-threading explanation.
- **Second judge** (remove, net 1, risk low): Milestone label and 'the brief asks' go.

## `examples/effects/m7b_14_reader_helper.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P289-100, C2-history, 1-6): 'used to leak ... pre-#14 / After #14'.
  - Evidence: Lines 2-3.
  - Defence: Pre/after narration; keep that the lambda carries the Reader row.
- **Second judge** (remove, net 3, risk low): Keep that the lambda's row carries Reader[Int] and the helper contains it.

## `examples/effects/m7b_14_state_helper.kai`

### 1-7  net 4, risk low, history-comment
- **Claim** (P289-101, C2-history, 1-7): m7b #13/#14 narration.
  - Evidence: Lines 1-6.
  - Defence: Milestone narration.
- **Second judge** (remove, net 4, risk low): Milestone narration; the State row stays in the lambda type.

## `examples/effects/m7b_14_writer_helper.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P289-102, C2-history, 1-7): Without/After #14 narration.
  - Evidence: Lines 2-5.
  - Defence: Without/after narration; keep that Writer has no default and the helper harvests it.
- **Second judge** (remove, net 3, risk low): Keep that Writer has no default handler and the helper harvests the log.

## `examples/effects/m7b_15_nested_alias.kai`

### 1-15  net 8, risk low, history-comment
- **Claim** (P289-103, C2-history, 1-15): Milestone label and without-the-fix lowering narration.
  - Evidence: Lines 7-15.
  - Defence: Without-fix lowering narration; the outer-alias-routes-to-outer-node invariant in lines 2-5 stays.
- **Second judge** (remove, net 9, risk low): Keep that ops through the outer alias route to the outer node by handler id, not by name.

## `examples/effects/m7b_alias_no_capture.kai`

### 1-15  net 9, risk low, history-comment
- **Claim** (P289-39, C4-false-comment, 1-15): Says bare `n` does not auto-deref to n.get() for var bindings; plus pre-fix narration.
  - Evidence: issue_997_spawn_inner_cell_ok.kai reads a var bare (int_to_string(local)) and runs.
  - Defence: Ran a variant with print(int_to_string(n)): it builds and prints 1 2 3, so the auto-deref claim is false. Keep the alias-not-captured invariant.
- **Second judge** (remove, net 11, risk low): Lines 1-4 hold the no-capture invariant. The pre-fix narration and the deeper-gap note go.

## `examples/effects/m8_12_self_delegating_handler.kai`

### 1-24  net 14, risk low, false-comment
- **Claim** (P289-33, C4-false-comment, 1-24): Describes a KaiEvidence in_dispatch flag and a Makefile count of `_node_op->in_dispatch = 1/0`; also dated commit narration.
  - Evidence: test-effects-m8_12 counts kaix_disp_enter/kaix_disp_leave; the runtime uses a per-fiber in_dispatch_node.
  - Defence: in_dispatch flag no longer exists (runtime.h has per-fiber in_dispatch_node) and the gate counts kaix_disp_enter/leave. Keep the skip-own-node semantics and the evaluate-args-before-marking trap.
- **Second judge** (remove, net 15, risk low): The Makefile now counts kaix_disp_enter/leave, not _node_op->in_dispatch. Keep that the lookup skips the dispatching node, args are evaluated first, and set and restore are paired.

## `examples/effects/m8_2_yield_noop.kai`

### 9-12  net 3, risk low, false-comment
- **Claim** (P292-11, C4-false-comment, 9-12): Says there is a single implicit fiber, no real ready queue, and that the scheduler lands later. The scheduler has landed.
  - Evidence: m8x_2_yield_interleave.kai shows yield rotating the run queue.
  - Defence: 'No real ready queue (lands in #3)' is stale: m8x_2_yield_interleave shows yield rotating. No invariant beyond 'both lines print in order'.
- **Second judge** (remove, net 3, risk low): The scheduler has landed. Keep only that both lines print in order.

## `examples/effects/m8_6_fiber_escapes.kai`

### 4-5  net 1, risk low, false-comment
- **Claim** (P292-18, C4-false-comment, 4-5): Says stdlib helpers are exempt from the escape check by file path.
  - Evidence: stage2/compiler/infer_handle_walk.kai:387 is_fiber_producer_helper decides by known_fn_of(SymId), not by path.
  - Defence: is_fiber_producer_helper decides through known_fn_of(SymId), a table of compiler-known functions, not by file path.
- **Second judge** (remove, net 1, risk low): is_fiber_producer_helper matches known function identity, not file path.

## `examples/effects/m8_7_actor_self_send.kai`

### 3-10  net 7, risk low, false-comment
- **Claim** (P292-12, C4-false-comment, 3-10): Says there is no blocking receive yet, and cites a closure-capture-through-let emitter bug from an agent memory file (project_stage0_bugs.md).
  - Evidence: m8x_4_recv_blocking.kai exercises blocking receive. m8_monitor.kai binds `let` inside a with_mailbox trailing lambda and runs.
  - Defence: Blocking receive exists (m8x_4_recv_blocking). A scratch program on installed kai with a let captured inside a with_mailbox block runs correctly, so the cited emitter bug no longer applies. The memory file it cites is not part of the project.
- **Second judge** (remove, net 7, risk low): Blocking receive exists, and the rest cites an agent memory file for an old emitter bug.

## `examples/effects/m8_9_supervision_pattern.kai`

### 15-23  net 3, risk low, history-comment
- **Claim** (P292-13, C2-history, 15-23): Narrates Link/Monitor landing by 'Phase 5 + Tier 2' and points to a lane audit document.
  - Evidence: 'has landed (Phase 5 + Tier 2; see docs/lane-audit-m8x-state.md)'. CLAUDE.md bans lane and plan narration.
  - Defence: The phase and lane-audit reference is narration, but the rationale for using explicit send instead of Link/Monitor, and the pointers to m8_monitor/m8_trap_exit, explain the fixture's design and should stay. Only about 3 lines can go.
- **Second judge** (remove, net 5, risk low): Keep that explicit send is used for status messages and Link/Monitor are for crash signalling. Drop phases and the audit doc.

### 24-27  net 4, risk low, false-comment
- **Claim** (P292-14, C4-false-comment, 24-27): Claims that pattern binders in match arms inside a trailing lambda are misclassified as free vars.
  - Evidence: monitor_after_scope_close.kai uses `Hello(p) -> watch(p)` inside a with_mailbox trailing block and runs under the goldens gate. monitor_ended_actor.kai nests a with_mailbox body under `Some(gone)`.
  - Defence: A scratch program with a pattern binder in a match arm inside with_mailbox runs correctly on kai 0.210.2 (prints 5). The claim is stale. print_status can stay at top level without the comment.
- **Second judge** (remove, net 4, risk low): A match binder inside a trailing lambda compiled and ran with installed kai 0.210.2, so the stated bug is gone.

## `examples/effects/m8_fiber_discard.kai`

### 8-9  net 1, risk low, history-comment
- **Claim** (P292-27, C2-history, 8-9): Tombstone pointing to a retired document and git log.
  - Evidence: '(Was R4 in the retired `docs/known-regressions.md`; closure recoverable from `git log`.)'
  - Defence: Tombstone to a retired document. It shares line 8 with the end of a live sentence, so the net saving is about one line.
- **Second judge** (remove, net 1, risk low): Tombstone for a retired document. 'entry/resume.' on line 8 stays.

## `examples/effects/m8_spawn_per_op_generics.kai`

### 3-15  net 6, risk low, false-comment
- **Claim** (P292-15, C4-false-comment, 3-15): Says per-op row generics are a separate unimplemented extension and the thunk is typed Nothing (TyAny). It also narrates 'the previous TyAny'.
  - Evidence: The sibling m8_spawn_per_op_row_generics.kai states and tests that Spawn.spawn accepts `() -> T / e`.
  - Defence: Lines 6-9 contradict the sibling m8_spawn_per_op_row_generics fixture, which is gated. Keep a short statement that this pins type generics on the four ops.
- **Second judge** (remove, net 8, risk low): Per-op row generics exist (see the row_generics fixture). Keep that direct Spawn ops return T.

## `examples/effects/m8_spawn_per_op_row_generics.kai`

### 6-15  net 8, risk low, history-comment
- **Claim** (P292-16, C2-history, 6-15): Issue and lane narration: how #72 changed add_effect_op_sigs_loop and how the thunk was typed 'before this lane'.
  - Evidence: 'Issue #72 closes this by ...' and 'Before this lane, ...'.
  - Defence: Issue and lane narration banned by CLAUDE.md. The durable fact, that Spawn.spawn accepts `() -> T / e` directly, needs about two lines; the inferred_main_row explanation that follows is outside the cut.
- **Second judge** (remove, net 9, risk low): Issue and lane narration; the header above already states the row-variable behaviour.

## `examples/effects/m8_trap_exit.kai`

### 39-43  net 4, risk low, false-comment
- **Claim** (P292-17, C4-false-comment, 39-43): Says awaiting a CANCELLED fiber parks indefinitely under the v1 scheduler.
  - Evidence: kai_default_spawn_await in stage0/runtime.h and stage2/runtime/mn_boot.h treats KAI_FIBER_CANCELLED as terminated and returns.
  - Defence: kai_default_spawn_await in mn_boot.h treats CANCELLED as terminal and returns, so 'would park indefinitely' is false. Keep one line saying the mailbox message is the synchronisation.
- **Second judge** (remove, net 4, risk low): The await and awaiter walk handle CANCELLED, so the v1 parking claim is stale. Keep one line: the Exit message is the sync.

## `examples/effects/m8x_4_request_reply.kai`

### 8-31  net 20, risk low, bloated-comment
- **Claim** (P292-28, C3-bloat, 8-31): A nine-step scheduler trace and design commentary for a small request/reply program. The trace assumes a cooperative single thread, although the gate comparing it does not pin KAI_THREADS in a .env.
  - Evidence: Lines 8-26 walk through setcontext and recv_waiter internals. The surviving fact is that it covers the round trip complementing m8x_4_recv_blocking.
  - Defence: Step-by-step cooperative scheduler trace with no invariant the code needs; only the round-trip coverage note survives.
- **Second judge** (remove, net 21, risk low): The step-by-step trace assumes one thread and is not needed. Keep a two or three line purpose.

## `examples/effects/m8x_6_fiber_in_result.kai`

### 1-15  net 9, risk low, false-comment
- **Claim** (P292-19, C4-false-comment, 1-15): Cites ty_expr_contains_fiber in compiler.kai, which does not exist, plus Phase 6 v1 narration.
  - Evidence: The walker is ty_expr_find_handle in stage2/compiler/infer_handle_walk.kai. ty_expr_contains_fiber survives only as a comment mention in ast_decl.kai.
  - Defence: ty_expr_contains_fiber exists only in a comment; the walker is ty_expr_find_handle. Keep the durable fact that Fiber inside a parametric type's args is rejected. The .err.expected is what gates it.
- **Second judge** (remove, net 10, risk low): ty_expr_contains_fiber was not found and compiler.kai is the wrong place. Keep that Fiber inside type arguments is rejected.

## `examples/effects/m8x_7_fiber_in_sum.kai`

### 1-10  net 6, risk low, history-comment
- **Claim** (P292-20, C2-history, 1-10): Narrates the old shallow walker and how the return value used to escape it.
  - Evidence: 'used to escape the shallow walker ... the old walker traversed'.
  - Defence: History of the old walker. Keep that the walker substitutes tparams into variant payloads and recurses.
- **Second judge** (remove, net 6, risk low): Keep that the walker descends into variant payloads; drop the old walker story.

## `examples/effects/m8x_7_pid_in_sum.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P292-21, C2-history, 1-5): Issue and 'no longer escapes' narration.
  - Evidence: 'Issue #71 (option (a)) ... no longer escapes the region-brand walker'.
  - Defence: Issue number and 'no longer' narration; the Pid-in-sum fact fits in about 3 lines.
- **Second judge** (remove, net 2, risk low): Issue number and 'no longer' wording.

## `examples/effects/m8x_8_brand_through_generic.kai`

### 5-6  net 0, risk low, history-comment
- **Claim** (P292-23, C2-history, 5-6): Describes the behaviour before brand-transparency summaries existed.
  - Evidence: 'Before brand-transparency summaries the helper stripped the brand and this program compiled clean.'
  - Defence: Pre-fix behaviour; the preceding sentences already state the invariant that id() is brand-transparent and the breach is rejected.
- **Second judge** (remove, net 0, risk low): Reword to the present tense: without brand-transparency summaries the helper would strip the brand.

## `examples/effects/m8x_8_nursery_cap.kai`

### 1-12  net 7, risk low, history-comment
- **Claim** (P292-22, C2-history, 1-12): Narrates the surface 'before this lane' and PR #74's deferred section.
  - Evidence: 'Before this lane the surface was ... (PR #74 deferred section)'.
  - Defence: PR and lane narration. The cap rewrite description is the only durable part.
- **Second judge** (remove, net 7, risk low): Keep the cap-binding form and that n.<op> rewrites to Spawn.<op>.

## `examples/effects/m8x_9_nested_mailbox_under_trap_exit.kai`

### 1-10  net 4, risk low, history-comment
- **Claim** (P292-24, C2-history, 1-10): Crash post-mortem (used to SIGSEGV, root cause, the fix) under an issue number.
  - Evidence: 'Issue #104 — ... used to SIGSEGV ... Root cause: ... The fix pins'.
  - Defence: Issue number and crash history can go, but the invariant (spawn-ancestor chain stays pinned while a descendant may walk its evidence frames) must be reworded and kept.
- **Second judge** (remove, net 5, risk low): Keep the invariant that the spawn-ancestor chain stays alive while a descendant may walk its evidence frames.

## `examples/effects/m8x_9_nursery_autojoin.kai`

### 5-6  net 1, risk low, history-comment
- **Claim** (P292-25, C2-history, 5-6): Narrates the pre-#959 behaviour.
  - Evidence: 'Before #959 `nursery` was a typed pass-through'.
  - Defence: Pre-fix narration; the contract is stated just above.
- **Second judge** (remove, net 1, risk low): Pre-#959 behaviour narration.

## `examples/effects/m8x_signal_await_parks.kai`

### 1-10  net 4, risk low, history-comment
- **Claim** (P292-26, C2-history, 1-10): Issue number and Pre-R4/Post-R4 plan narration.
  - Evidence: 'Issue #671 — Phase R4 reactor proof ... Pre-R4 ... Post-R4'.
  - Defence: Plan and issue narration. Keep that Signal.await parks the fiber and that a blocked thread would hang this run.
- **Second judge** (remove, net 4, risk low): Keep that await parks the fiber on the signal self-pipe and that finishing the compute steps proves no starvation.

## `examples/effects/match_list_head_in_list.kai`

### 1-12  net 7, risk low, history-comment
- **Claim** (P293-14, C2-history, 1-12): Post-mortem with fix date and commit hash.
  - Evidence: 'Fixed 2026-06-14 by re-entering `lm_emit_cells`' and '(242e33eb)'.
  - Defence: Dated fix and commit hash. Keep the shape under test and that the expected values differ from the wrong branch.
- **Second judge** (remove, net 8, risk low): Keep that a list head must lower its test and binds interleaved, and that probe values differ from the failure outcome.

## `examples/effects/match_list_in_variant_slot.kai`

### 1-10  net 6, risk low, history-comment
- **Claim** (P293-15, C2-history, 1-10): Dated fix narration.
  - Evidence: 'The native KIR `bind_slot_pattern` had no PList case ... Fixed 2026-06-14'.
  - Defence: Dated fix narration; the shape under test fits in a few lines.
- **Second judge** (remove, net 6, risk low): Keep that a list in a variant slot is discriminating and must test length and bind.

## `examples/effects/match_literal_list_head.kai`

### 1-9  net 5, risk low, history-comment
- **Claim** (P293-16, C2-history, 1-9): Dated fix narration.
  - Evidence: 'This silently broke `string.lines` ... Fixed 2026-06-14 by emitting `kai_eq_raw`'.
  - Defence: Dated narration. Keep that literal heads must be compared and that this is the string.lines shape.
- **Second judge** (remove, net 6, risk low): Keep that a literal list head must be compared; drop the dated fix story.

## `examples/effects/match_lone_variant_arm_subtest.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P293-17, C2-history, 1-7): Narrates the former fast path and a dated failure cluster.
  - Evidence: 'used to jump straight to the body ... (the json/regex/jwt native-parity cluster, 2026-06-14)'.
  - Defence: Former fast path and dated cluster; keep that a lone arm must still test its payload.
- **Second judge** (remove, net 3, risk low): Keep that a lone discriminating arm must still test its slot; drop the former fast path and date.

## `examples/effects/mn_await_result_share.kai`

### 4-12  net 3, risk low, history-comment
- **Claim** (P293-11, C2-history, 4-12): Narrates the former await implementation and pre-fix behaviour.
  - Evidence: '`await` used to return `kai_incref(f->result)`' and 'Pre-fix that is one shared spine'.
  - Defence: 'Used to' and 'Pre-fix' wording, but the reason all awaiters must share one producer is a needed invariant; reword and keep it.
- **Second judge** (remove, net 4, risk low): Keep the ownership trap: the producer still owns the result and awaiters wake together, so each must get its own copy.

## `examples/effects/mn_cross_thread_copy_stress.kai`

### 7-8  net 0, risk low, false-comment
- **Claim** (P293-8, C4-false-comment, 7-8): Says it is wired into the effects tier as a positive fixture.
  - Evidence: It has no golden and no test-effects target; only the determinism, soundness and TSAN scripts list it.
  - Defence: No golden and no test-effects case; it runs only in the M:N scripts, so 'wired into the effects tier' is false.
- **Second judge** (remove, net 0, risk low): The fixture is run by the tools/run-mn-*.sh scripts, not wired into the effects tier.

## `examples/effects/mn_cross_thread_scalar_share.kai`

### 4-9  net 2, risk low, history-comment
- **Claim** (P293-10, C2-history, 4-9): Narrates how the deep-copy walk used to end.
  - Evidence: 'The deep-copy walk used to end in `default: return kai_incref(v)`'.
  - Defence: History of the old default branch. The invariant (a retained sender reference leaves one non-atomic rc under two threads) must be kept.
- **Second judge** (remove, net 3, risk low): Keep that scalar leaves must be copied because a sender keeping its reference would share a non-atomic rc across threads.

### 16-18  net 2, risk low, false-comment
- **Claim** (P293-9, C4-false-comment, 16-18): Says a record with a Byte field segfaults on the native backend (issue #1394). That bug is fixed.
  - Evidence: CHANGELOG.md:3594 records 'closes #1394', and stage2/Makefile test-issue-1394-byte-box covers it.
  - Defence: #1394 is closed (CHANGELOG, test-issue-1394-byte-box). Keep at most the line saying Real/Char/Int32 stand for the shared-leaf class.
- **Second judge** (remove, net 2, risk low): #1394 was fixed by commit 8bff9e1b4. Keep the first sentence about the shared-leaf class.

## `examples/effects/mn_str_intern_race.kai`

### 3-7  net 2, risk low, history-comment
- **Claim** (P293-12, C2-history, 3-7): Narrates the former missing lock and publish order.
  - Evidence: 'had no lock at all, and the insert published the bucket key ... BEFORE the value'.
  - Defence: Narrates the former missing lock. Keep that the table is written from all threads and the value must be published before the key is visible.
- **Second judge** (remove, net 2, risk low): Keep the trap: publish value before key on a shared-locked table. Drop the past-bug narration.

## `examples/effects/multi_var_closure_capture.kai`

### 1-16  net 6, risk low, history-comment
- **Claim** (P293-18, C2-history, 1-16): Bug and fix narration with an issue ref. Only the need to touch both cells has to survive.
  - Evidence: '(refs #789) ... The bug: ... The fix names the evidence frame'.
  - Defence: Issue ref and bug story. The invariants to keep are one evidence frame per install site and that the body must touch both cells.
- **Second judge** (remove, net 9, risk low): Keep that both cells must be read and written, and that each install site needs its own evidence frame.

## `examples/effects/multi_var_state_index.kai`

### 1-9  net 4, risk low, history-comment
- **Claim** (P294-1, C2-history, 1-9): LLVM-backend bug post-mortem with an issue ref.
  - Evidence: '(refs #622) ... The LLVM backend used to resolve every aliased read'.
  - Defence: Post-mortem with issue ref. Keep that an aliased @var read must resolve to its own handler instance, not the innermost State.
- **Second judge** (remove, net 5, risk low): Keep that @name must resolve by handler_id rather than by effect name. The rest is a post-mortem.

## `examples/effects/net_tcp_localhost.kai`

### 6-14  net 4, risk low, false-comment
- **Claim** (P294-4, C4-false-comment, 6-14): Says socket reads and writes block the OS thread because no readiness reactor is wired in.
  - Evidence: stage0/runtime.h makes sockets O_NONBLOCK and parks on kai_reactor_park_socket_read and _write.
  - Defence: stage0/runtime.h uses O_NONBLOCK sockets and reactor parking, so the blocking claim is false. Lines 6-8 (the queued SYN lets one fiber sequence both roles) are still needed.
- **Second judge** (remove, net 4, risk low): net_handlers.h parks fibers on socket readiness. Keep only why connect before accept works.

### 26-29  net 2, risk low, false-comment
- **Claim** (P294-5, C4-false-comment, 26-29): Says kaikai has no first-class Byte type yet.
  - Evidence: net_tcp_bytes.kai in the same directory uses Array[Byte] with NetTcp.send_bytes and recv_bytes.
  - Defence: net_tcp_bytes.kai uses Array[Byte], so 'no Byte type' is false. Keep the note that the [Int] API expects 0..255 and truncates.
- **Second judge** (remove, net 2, risk low): Byte exists (NetTcp has Array[Byte] ops). Keep the [0,255] range and truncation.

## `examples/effects/net_udp_localhost.kai`

### 18-23  net 3, risk low, false-comment
- **Claim** (P295-1, C4-false-comment, 18-23): The header says kaikai has no first-class Byte type, that kaikai has no tuples, and that the shape is pinned in a NetUdp catalog note in stdlib/effects.kai. All three are false.
  - Evidence: examples/effects/net_unix_bytes.kai uses Array[Byte], bin.byte and `let (sent, got) = ...` tuples. NetUdp is declared in stdlib/net/udp.kai; the only NetUdp mention in stdlib/effects.kai is line 10, a pointer to net/.
  - Defence: Only part is false. The 'no Byte type', 'no tuples' and stdlib/effects.kai pointer statements are stale: net_unix_bytes.kai uses Array[Byte] and tuples, NetUdp lives in stdlib/net/udp.kai, and effects.kai only points to net/. Keep that payloads are [Int] in 0..255 (truncated) and recv returns a Pair with fst/snd, which is still the API in udp.kai. udp.kai's recv doc repeats the no-tuples line.
- **Second judge** (remove, net 3, risk low): The no-Byte and catalog-note claims are stale. Keep the value range and the Pair[SocketAddr,[Int]] shape.

## `examples/effects/op_call_basic.kai`

### 1-12  net 8, risk low, history-comment
- **Claim** (P295-4, C2-history, 1-12): Milestone and issue narration (m7a #4a/#4c, #6, #517), including 'Runtime lowering is m7a #6', which shipped long ago.
  - Evidence: handle and op lowering exist: test-effects-op_call_basic emits C for this file, and sibling fixtures run handlers. Only the reason for wrapping the call in a handle needs to stay.
  - Defence: Milestone and issue narration; 'runtime lowering is m7a #6' is stale. Keep the fact that the user effect has no default handler, so the call sits in a handle. The gate only compiles the file (stage2/Makefile test-effects-op_call_basic) and reads no header text.
- **Second judge** (remove, net 8, risk low): Milestone labels and stale 'lowering is later'. A short line on why the handle is needed suffices.

## `examples/effects/parse_effect.kai`

### 1-7  net 5, risk low, false-comment
- **Claim** (P295-5, C4-false-comment, 1-7): Says name resolution and codegen for `effect` are deferred (m7a #3c/#3d) and the program only round-trips through lex and parse.
  - Evidence: Effects are resolved, typed and lowered throughout examples/effects. The gate (stage2/Makefile test-effects-parse_effect) only needs --ast.
  - Defence: Deferred resolution and codegen is stale. The gate greps --ast output for effect and op names only, so nothing depends on the header. Keep a line saying it is a parser fixture.
- **Claim** (X-comments-history-56, C4-false-comment, 4-7): 'Name resolution and codegen for effect are deferred'
  - Evidence: effects are fully implemented
  - Defence: Effects are implemented; the gate only greps the --ast dump, so comment lines do not matter.
- **Second judge** (remove, net 5, risk low): Effect resolution and codegen shipped. The test only greps --ast output, so line shifts are harmless.

### 18-19  net 1, risk low, history-comment
- **Claim** (P295-6, C2-history, 18-19): Open plan note: 'm7a #3c may decide whether this is meaningful'.
  - Evidence: A plan label about a decision long past.
  - Defence: The plan note about m7a #3c is open-ended history. The fact that an effect with no ops is legal stays.
- **Second judge** (remove, net 1, risk low): Keep that an empty effect is legal; drop the plan note.

## `examples/effects/parse_row_syntax.kai`

### 1-7  net 3, risk low, false-comment
- **Claim** (P295-7, C4-false-comment, 1-7): Says row semantic checks are a later milestone (m7a #8).
  - Evidence: Row checking is enforced now: open_row_extra_label.kai and pipe_callee_row_propagates.kai carry .err.expected rejections.
  - Defence: 'Row checks are a later milestone' is stale: check_body_row enforces rows in infer_decl_check.kai. The gate only greps --ast for 'row Io' and 'row Io + Fail'.
- **Second judge** (remove, net 3, risk low): Row checks exist. Keep the parsed shapes covered.

## `examples/effects/prelude_effect_via_scheme.kai`

### 1-9  net 5, risk low, false-comment
- **Claim** (P295-8, C4-false-comment, 1-9): The header names add_prelude_sigs and fn_ty_eff, and narrates the removed prelude_effect_for / add_prelude_effect_label shim.
  - Evidence: grep for add_prelude_sigs and fn_ty_eff across stage0, stage1, stage2 and stdlib returns nothing. The rest is removal history (C2).
  - Defence: grep over stage0/1/2 and stdlib finds no add_prelude_sigs, fn_ty_eff or prelude_effect_for. Keep that bare print carries Stdout in its scheme and must propagate through a helper.
- **Second judge** (remove, net 5, risk low): add_prelude_sigs and fn_ty_eff are not in stage2/compiler. Keep that the builtin's effect must propagate to callers.

## `examples/effects/r11_repro.kai`

### 1-23  net 14, risk low, history-comment
- **Claim** (P296-1, C4-false-comment, 1-23): The header says the fix special-cases `state` / `log` in pcs_is_non_last, and wraps that in issue and lane history.
  - Evidence: stage2/compiler/perceus.kai:479-497 has no `state` or `log` case, and grep for those string literals in perceus*.kai is empty. Only the invariant (a single read of handler state must be dup'ed) and the failure symptoms need to stay.
  - Defence: Issue and lane history can go. The 'false' part is largely refuted: state/log are still special-cased, through user_state_aliases (handler_alias.kai:16) and pcs_handle_aliases feeding force_set in perceus.kai; only the wording 'in pcs_is_non_last' is loose. Keep the dup-every-read invariant and the failure symptoms (crash, garbage prefix, ASAN). The r10 reference goes if r10 is removed.
- **Second judge** (remove, net 15, risk low): Keep the invariant that a single state read must dup, and the use-after-free symptom. Drop issue and lane history.

### 50-52  net 2, risk low, history-comment
- **Claim** (P296-2, C2-history, 50-52): Pre-fix narration on the single read of state.
  - Evidence: Describes past behaviour and repeats the header.
  - Defence: Pre-fix narration that repeats the header. One line saying this single read of state must be dup'ed is enough.
- **Second judge** (remove, net 2, risk low): One line is enough: the single state read must dup.

## `examples/effects/r9_clause_capture.kai`

### 1-15  net 10, risk low, history-comment
- **Claim** (P296-3, C2-history, 1-15): Issue #60 and pre-fix narration with implementation walk-through of clause captures.
  - Evidence: The present-tense fact (clause bodies are top-level C functions, so enclosing bindings travel through the env) fits in about 4 lines.
  - Defence: Issue and pre-fix walk-through. Keep that clause bodies are top-level functions, so enclosing bindings travel through the env, and that this covers one and two captures.
- **Second judge** (remove, net 10, risk low): Keep that clause bodies reach enclosing-fn bindings through the env. The rest is pre-fix narration.

## `examples/effects/row_carrier_naming.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P296-6, C2-history, 1-7): Issue #773 and 'Before the fix the row slot was a phantom type var' narration.
  - Evidence: Only the present behaviour and the expected output are durable.
  - Defence: Issue and before-the-fix narration. Keep that a concrete row in the carrier's row slot resolves as a row, and the expected output. The gate greps output only.
- **Second judge** (remove, net 2, risk low): Drop the issue number and before-the-fix text. Keep that the row slot resolves as a row, and the expected output.

## `examples/effects/row_carrier_pipe.kai`

### 1-7  net 1, risk low, history-comment
- **Claim** (P296-7, C2-history, 1-7): Issue #773 and before-the-fix narration.
  - Evidence: Same pattern as row_carrier_naming.
  - Defence: Same history pattern. Keep that the carrier rides | and |? and threads the row. The gate greps '^ticks=3$'.
- **Second judge** (remove, net 1, risk low): Drop the issue number and before-the-fix parenthetical.

## `examples/effects/row_pure_to_effectful.kai`

### 1-11  net 6, risk low, history-comment
- **Claim** (P296-9, C2-history, 1-11): 'issue #645 — UPDATED from m7a #2's original negative shape' and the story of how the rule changed.
  - Evidence: Only the current rule (pure callbacks lift into effectful slots, the reverse is rejected) is durable.
  - Defence: Change history. Keep the current rule (pure lifts to effectful, reverse rejected, see row_mismatch_higher_order) and that it works through the phantom row in fn_scheme_of_decl.
- **Second judge** (remove, net 6, risk low): Keep that pure-to-effectful is accepted and the reverse rejected.

## `examples/effects/stream_mock_disk.kai`

### 1-9  net 1, risk low, history-comment
- **Claim** (P296-12, C2-history, 1-9): Issue #801 'gallery (f)' labels and a remark about the rejected pull design.
  - Evidence: Lines 1-2 and 6-7 narrate the design history, not the fixture.
  - Defence: Gallery labels and the rejected pull design are history. Keep the invariant that the push carrier forces the pipeline at the sink, so the handle covers every read_chunk.
- **Second judge** (remove, net 2, risk low): Issue and gallery labels plus the rejected pull design. Keep what the mock proves and the expected count.

## `examples/effects/stream_shout_roundtrip.kai`

### 1-9  net 1, risk low, history-comment
- **Claim** (P296-13, C2-history, 1-9): Issue #801 'gallery (b)' label and design-lesson narration about Elixir.
  - Evidence: Plan and design debate inline.
  - Defence: Gallery label and Elixir design lesson. Keep why open_fault cannot resume (returns Nothing) and what the round-trip checks.
- **Second judge** (remove, net 2, risk low): Issue label and Elixir aside. Keep the abort policy and expected output.

## `examples/effects/stream_skip_policy.kai`

### 1-9  net 2, risk low, history-comment
- **Claim** (P296-14, C2-history, 1-9): 'Issue #801 — S2 ... the flagship of the design' and referent comparison.
  - Evidence: Plan label and design advocacy. The skip-versus-abort contract stays.
  - Defence: Plan label and design advocacy. The skip-versus-abort contract stays.
- **Second judge** (remove, net 2, risk low): Issue and design-flagship narrative. Keep the skip-versus-abort behaviour.

## `examples/effects/subsumption/chained_pure_callbacks.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P297-3, C2-history, 1-4): Issue #645 and 'before the fix' narration.
  - Evidence: Past behaviour.
  - Defence: Issue and before-the-fix narration. Keep that each call must instantiate its own row so the chain can end in an effectful call.
- **Second judge** (remove, net 2, risk low): Keep that each combinator has its own row variable; drop the issue and before-fix text.

## `examples/effects/subsumption/inline_lambda_still_works.kai`

### 1-5  net 3, risk low, history-comment
- **Claim** (P297-4, C2-history, 1-5): Issue #645, RFC reference and 'prior behaviour still holds' wording.
  - Evidence: History relative to a change.
  - Defence: Issue and RFC history. Keep that phantom-row elaboration applies to fn decls, not lambdas.
- **Second judge** (remove, net 3, risk low): Keep that phantom-row elaboration applies to fn decls only, not lambdas.

## `examples/effects/subsumption/pure_to_effectful_via_higher_order.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P297-5, C2-history, 1-5): Issue #645 and 'before the fix' narration.
  - Evidence: Past behaviour.
  - Defence: Before-the-fix narration. The present-tense sentence about the phantom row on signatures without '/' stays.
- **Second judge** (remove, net 2, risk low): Keep the elaboration sentence; drop the issue and before-fix text.

## `examples/effects/tco_lambda_param_in_fiber.kai`

### 1-21  net 13, risk low, history-comment
- **Claim** (P297-6, C2-history, 1-21): A long account of a past native-backend alloca bug and its fix.
  - Evidence: The durable facts (a tail-recursive fn calling a lambda param must run in constant stack inside a fiber, so the kaix_apply args buffer must not be allocated per iteration; the fiber is what makes it show) fit in about 6 lines.
  - Defence: Past-bug account, also recorded in tools/native-parity-baseline.txt around line 471. About 8 lines must stay: constant stack, no per-iteration args-buffer alloca, copy_loop as control, and the fiber being what exposes it.
- **Second judge** (remove, net 13, risk low): Keep that the apply args buffer is alloca'd in the entry block and that running in a fiber is required.

## `examples/effects/two_instances_through_call.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P297-8, C2-history, 1-6): '#820 flagship (design §6.1)' tracker and design-doc labels.
  - Evidence: Tracker id and plan wording.
  - Defence: Tracker and design-doc labels. The capability-parameter explanation stays. evidence-frame-gate.sh reads the emitted C, not the header.
- **Second judge** (remove, net 1, risk low): Drop the issue and design-section labels; keep resolution by parameter and the expected value.

## `examples/effects/unit_name_interp.kai`

### 1-11  net 7, risk low, history-comment
- **Claim** (P297-9, C2-history, 1-11): A dated bug-fix narrative (2026-06-14) about how the native backend used to diverge.
  - Evidence: The durable fact is that unit_name is compile-time reflection and must lower to a constant. The same story is already in tools/native-parity-baseline.txt around line 290.
  - Defence: Dated narrative, duplicated at tools/native-parity-baseline.txt around line 290. Keep that unit_name is compile-time reflection and must lower to a constant.
- **Second judge** (remove, net 7, risk low): Keep that unit_name is compile-time and cannot lower to a runtime call.

## `examples/ffi/extern_c_user_symbol.kai`

### 1-10  net 2, risk low, history-comment
- **Claim** (P298-5, C2-history, 1-10): Issue number, plus a narration of what happened before the fix (lines 9-10).
  - Evidence: 'Before #933 the v1 scalar shim minted no forward declaration, so this program only linked under the hidden implicit-declaration flag.'
  - Defence: Lines 9-10 are pre-fix narrative and line 1 has an issue number. The invariant (the emitted forward declaration is the only one cc sees) should stay.
- **Second judge** (remove, net 3, risk low): Drop the issue number and before-fix lines. Keep that the emitted declaration is the only one cc sees.

## `examples/ffi/v2_shim.c`

### 1-9  net 3, risk low, false-comment
- **Claim** (P298-2, C4-false-comment, 1-9): The header describes a struct-by-value plus opaque shim with matching struct tags and carries an issue number. The file only serves the opaque fixture.
  - Evidence: stage2/Makefile:1438-1449 (test-ffi-v2-opaque) is its only user.
  - Defence: The only user is test-ffi-v2-opaque, so the struct-by-value and struct-tag text is stale once lines 14-28 go. It also carries #417. Keep the opaque-handle ownership and standalone-link notes.
- **Second judge** (remove, net 3, risk low): Only the opaque-handle target links v2_shim.c; struct-by-value uses v2_struct_shim.c. Keep the ownership note.

## `examples/ffi/v2_struct_by_value.kai`

### 10-14  net 2, risk low, false-comment
- **Claim** (P298-3, C4-false-comment, 10-14): The comment says the fixture links v2_shim.c and that the native backend routes struct FFI through the C backend. Both are false. Line 1 also carries an issue number.
  - Evidence: stage2/Makefile:1415 links v2_struct_shim.c. test-ffi-v2-native-struct (1486-1500) compiles this fixture with --emit=native and links v2_struct_native_shim.c. emit_native_ffi.kai:85-87 rejects structs only when the platform ABI is unclassified. The Makefile comment above test-ffi-v2-struct repeats the false claim.
  - Defence: Both claims are false: stage2/Makefile:1415 links v2_struct_shim.c, and lines 1486-1500 build this fixture with --emit=native against v2_struct_native_shim.c. The comment fix does not affect the golden.
- **Second judge** (remove, net 2, risk low): The Makefile builds this fixture with v2_struct_shim.c, not v2_shim.c. Fix the name and drop the stale routing remark.

## `examples/fmt/trailing_last_line.expected.kai`

### 1-17  net 7, risk low, history-comment
- **Claim** (P301-40, C2-history, 1-17): Golden twin of the same issue narrative; must change with the input.
  - Evidence: Byte-identical to trailing_last_line.input.kai.
  - Defence: Byte-identical golden twin of P301-39; same correction to the count, and it must change together with the input.
- **Second judge** (remove, net 7, risk low): Issue narrative in the golden. Shrink identically to the input, keeping the last-line shape note.

## `examples/fmt/trailing_last_line.input.kai`

### 1-17  net 7, risk low, history-comment
- **Claim** (P301-39, C2-history, 1-17): Issue #785 narrative about how the old last-declaration bound behaved. Keep one or two present-tense lines and edit input and expected together.
  - Evidence: Lines 1-17 ('already bounded', 'round-tripped before', '#785 shape').
  - Defence: Issue narrative, but the range includes code (lines 7-12 and 18-19) whose trailing comments are the input under test, so 12 removable lines is too many. Keep a short note that Thunk must stay the last source line. Edit with the expected file.
- **Second judge** (remove, net 7, risk low): Keep one or two present-tense lines about the last-line trailing comment. Edit together with the expected file.

## `examples/fmt/trailing_simple.expected.kai`

### 1-4  net 3, risk low, history-comment
- **Claim** (P301-42, C2-history, 1-4): Golden twin of the same header.
  - Evidence: Byte-identical to trailing_simple.input.kai.
  - Defence: Byte-identical golden twin of P301-41.
- **Second judge** (remove, net 3, risk low): One line stating trailing comments stay inline. Edit together with the input.

## `examples/fmt/trailing_simple.input.kai`

### 1-4  net 3, risk low, history-comment
- **Claim** (P301-41, C2-history, 1-4): 'Issue #93 R7' and 'without the fix' narrative. Edit with the expected file.
  - Evidence: Lines 1-4.
  - Defence: Issue label and 'without the fix' narrative. Keep one present-tense line and edit with the expected file.
- **Second judge** (remove, net 3, risk low): Issue and without-the-fix narrative. Edit together with the expected file.

## `examples/holes/todo.kai`

### 1-8  net 5, risk low, false-comment
- **Claim** (P301-15, C4-false-comment, 1-8): Says test-holes can grep the todo-specific panic path, but the todo! never executes and the gate greps only 'unfilled hole:'. It also has milestone labels (m7d, M10).
  - Evidence: main calls classify(0), the non-todo branch, as line 19 says. The test-holes recipe (stage2/Makefile:3457-3482) greps 'unfilled hole:' only when the binary exits non-zero.
  - Defence: todo! never executes, so the todo panic path claim is false; examples/holes_panic/todo.kai covers it. Milestone labels are history. The --holes-json and --strict-holes statements are exercised by test-holes, so keep about three lines rather than removing six.
- **Second judge** (remove, net 5, risk low): test-holes greps for hole reports and validates JSON, not a todo panic path. Keep a short synopsis of todo!.

## `examples/imports/double_import_prelude_json.kai`

### 1-5  net 3, risk low, false-comment
- **Claim** (P301-9, C4-false-comment, 1-5): Says bin/kai also loads the JSON module as a prelude, so the import would emit its symbols twice. That is false now. The fixture is still used by tools/core-front-gate.sh, so fix the header and leave the program.
  - Evidence: encoding.json is not in core_module_files(), and stage2/Makefile:3273 says there is no --prelude flag. tools/core-front-gate.sh lists the file in PROGRAMS.
  - Defence: encoding.json is not an auto-loaded module and nothing preloads it. The program stays: test-import-prelude-dedup and tools/core-front-gate.sh use it.
- **Second judge** (remove, net 3, risk low): The preload-by-bin/kai explanation is stale. Keep that an explicit import must not duplicate symbols.

## `examples/imports/double_import_prelude_list.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P301-10, C4-false-comment, 1-4): Attributes the preload to bin/kai loading every stdlib/core file as a prelude. The compiler loads a fixed core module list, and there is no prelude. The dedup of an explicit core.list import is still a real case.
  - Evidence: core_module_files() in modules_paths.kai lists core/list.kai; stage2/Makefile:3273-3276 says the prelude was retired.
  - Defence: The compiler loads a fixed core_module_files() list (stdlib/core/kinds.kai is not in it) and there is no prelude. The dedup case is real because core/list.kai is auto-loaded, so keep a one or two line present-tense header.
- **Second judge** (remove, net 2, risk low): Stale prelude attribution. Keep that importing an already-loaded core module must deduplicate.

## `examples/imports/import_loop_basic.kai`

### 1-15  net 5, risk low, history-comment
- **Claim** (P301-11, T2-weak-oracle, 1-15): The header says it guards --path resolution in the installed (brew) layout, but the gate only runs the dev tree's bin/kai, where the old hardcoded $ROOT/stdlib also exists. Lines 7-11 also narrate the old bug.
  - Evidence: test-import-stdlib (root Makefile:106-118) runs $root/bin/kai from the checkout. A regression to --path "$ROOT/stdlib" would still pass there.
  - Defence: test-import-stdlib runs only the checkout's bin/kai. tools/test-kai-cli.sh asserts the installed-prefix KAI_STDLIB through `kai env`, and the linux-aarch64 install smoke exists, so layout resolution is guarded elsewhere, not by this gate. Lines 7-11 are old-bug narrative. Keep the note that it runs through `kai run`.
- **Second judge** (remove, net 5, risk low): Comment trim only; the test stays. The header narrates the old bug and claims installed-layout coverage, but the gate runs only the dev tree's bin/kai. Replace it with a short accurate note.

## `examples/imports/qualified_record_ambiguous/main.kai`

### 1-14  net 11, risk low, history-comment
- **Claim** (P301-13, C2-history, 1-14): Lane narrative and a note about 'today's' resolver being tracked elsewhere. The directory name says ambiguous, but Point2 and Point3 cannot collide.
  - Evidence: shapes2d.kai declares Point2 and shapes3d.kai declares Point3; the comment itself says the names differ and refers to 'this lane'.
  - Defence: Lane narrative and a status note about the resolver. modules-qualified/two_modules_same_name covers same-named functions, not types, so I did not verify whether the type-collision note is still true. It is contingent either way.
- **Second judge** (remove, net 11, risk low): Lane narrative and a note on future resolver work. Keep that two modules' records are written qualified.

## `examples/imports/qualified_record_basic/main.kai`

### 1-6  net 4, risk low, history-comment
- **Claim** (P301-12, C2-history, 1-6): Issue number and 'before this lane the construction site rejected' narrative.
  - Evidence: Only the present behaviour (mod.Type { ... } after a plain import) needs saying; the golden is program output, so line numbers do not matter.
  - Defence: Issue number and 'before this lane' narrative. The golden is program output.
- **Second judge** (remove, net 4, risk low): Issue and before-this-lane story; one synopsis line suffices.

## `examples/imports/qualified_record_with_spread/main.kai`

### 1-8  net 5, risk low, history-comment
- **Claim** (P301-14, C2-history, 1-8): Issue numbers and parser implementation narrative ('once the qualified path is accepted').
  - Evidence: Lines 1-8 describe how the feature was added rather than what the program checks.
  - Defence: Issue numbers and implementation narrative. Keep a line or two saying qualified record literals compose with spread, including nested ones.
- **Second judge** (remove, net 5, risk low): Keep that qualified literals compose with spread, including nested ones; drop the parser narrative.

## `examples/intervals/basic.kai`

### 1-6  net 2, risk low, false-comment
- **Claim** (P301-3, C4-false-comment, 1-6): The header claims the fixture pins unary minus and a no-else fall-back to T. Neither is in the file. It also carries plan labels (m12.6.x #2, sub-step 1+2+3, sub-step 4). The golden holds no line numbers.
  - Evidence: lit_neg and unop_neg are written `0 - 7` and `0 - 5` (binary subtraction). Both `if`s (lines 43, 45) have an else. No other function lacks one.
  - Defence: The file writes negatives as `0 - 7` and `0 - 5`, and both ifs have an else, so two claimed coverages are absent. Plan labels are history. The golden has no line numbers. The format legend (lines 8-12) stays.
- **Second judge** (remove, net 2, risk low): No unary minus (only 0 - n) and no no-else if was seen in the fixture. Drop those and the plan labels.

## `examples/kir/interpolation.kai`

### 1-4  net 1, risk low, history-comment
- **Claim** (P301-20, C2-history, 1-4): 'NOT string_concat_all(()), the Lane 0 gap' narrates a past lane defect.
  - Evidence: Lines 2-3; interpolation.kir.fns has no line-numbered names.
  - Defence: Past lane defect narrative. The fns list has no line-numbered names.
- **Second judge** (remove, net 1, risk low): Drop the Lane 0 gap aside; keep the lowering shape.

## `examples/kir/list_match.kai`

### 1-9  net 2, risk low, history-comment
- **Claim** (P301-21, C2-history, 1-9): 'Regression for the bug where a list arm produced an EMPTY switch' is history. The list of covered pattern shapes should stay.
  - Evidence: Lines 3-5.
  - Defence: 'Regression for the bug where' is history. 'NOT the variant tag-switch' on lines 1-3 already states the invariant, and the shape list on lines 7-9 stays.
- **Second judge** (remove, net 3, risk low): Drop the regression story; keep the decision-tree shape and covered patterns.

## `examples/kir/raw_real.kai`

### 1-10  net 4, risk low, history-comment
- **Claim** (P301-18, C2-history, 1-10): Narrates the earlier double-free and a 'byte-id is FALSE-GREEN' aside. Keep what the golden pins: a multi-use raw Real stays in f64 registers and boxes only at the border.
  - Evidence: Lines 5-10. raw_real.kir.fns names no line-numbered symbol, so shortening the header does not shift the golden names.
  - Defence: Regression and false-green narrative. Keep the invariant and one sentence on why `a` is read several times (a re-boxed value would be consumed). No golden name embeds a line.
- **Second judge** (remove, net 4, risk low): Keep that a multi-use raw Real stays in f64 and boxes only at the border, otherwise it is double-freed.

## `examples/literals/binary_basic.kai`

### 1-2  net 1, risk low, history-comment
- **Claim** (P301-34, C2-history, 1-2): 'Closes #156 (Phase 1 ships binary alongside hex)'.
  - Evidence: Line 2; the golden is program output.
  - Defence: 'Closes #156' tracker note; the golden is program output.
- **Second judge** (remove, net 1, risk low): Tracker and phase note.

## `examples/literals/binary_malformed.kai`

### 2-2  net 1, risk low, history-comment
- **Claim** (P301-35, C2-history, 2-2): 'Closes #156.' tracker note.
  - Evidence: The golden is a message substring with no position.
  - Defence: 'Closes #156.' tracker note; line 1 already says what the fixture is.
- **Second judge** (remove, net 1, risk low): Tracker note.

## `examples/literals/escape_regression_1720.kai`

### 1-11  net 8, risk low, history-comment
- **Claim** (P301-33, T2-weak-oracle, 1-11): The header describes a native-versus-C disagreement, but the directory runs on C only, so a native escape regression is not caught here. The long history also needs condensing (issue number, 'before the fix').
  - Evidence: examples/literals/FIXTURES says `backends: c`; examples/literals is not in KAI_CORPUS_DEFAULT_DIRS (tools/lib/corpus.sh).
  - Defence: examples/literals/FIXTURES says `backends: c` and the directory is not in the parity corpus dirs, so the native half described is not guarded by this file. The history needs condensing. The file itself stays.
- **Second judge** (remove, net 8, risk low): Comment condense only; the test stays. The header is issue history, including a native-versus-C disagreement that this C-only directory does not check. Keep about 3 lines on what it guards.

## `examples/literals/hex_basic.kai`

### 2-2  net 1, risk low, history-comment
- **Claim** (P304-17, C2-history, 2-2): Tracker reference.
  - Evidence: '# Closes #156.'
  - Defence: Pure tracker reference.
- **Second judge** (remove, net 1, risk low): 'Closes #156' is only a tracker reference.

## `examples/literals/hex_malformed.kai`

### 2-2  net 1, risk low, history-comment
- **Claim** (P304-18, C2-history, 2-2): Tracker reference.
  - Evidence: '# Closes #156.'
  - Defence: Pure tracker reference. The .err.expected pins no line number.
- **Second judge** (remove, net 1, risk low): Tracker reference. The .err.expected holds only the message text, with no line number.

## `examples/literals/triple_quote_basic.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P304-15, C2-history, 1-4): Issue number and pre-fix codegen narrative.
  - Evidence: '(issue #311). Pre-fix, codegen printed the raw source span'.
  - Defence: Issue number and pre-fix narrative. Keep that the body is emitted as one escaped C string literal.
- **Second judge** (remove, net 2, risk low): Keep lines 1-2 without the issue number (emitter must escape into one C string literal). The pre-fix story goes.

## `examples/literals/triple_quote_with_quotes.kai`

### 4-4  net 1, risk low, history-comment
- **Claim** (P304-16, C2-history, 4-4): Tracker reference.
  - Evidence: '# Closes the second half of issue #311.'
  - Defence: Pure tracker reference.
- **Second judge** (remove, net 1, risk low): 'Closes the second half of issue #311' is tracker only. The escaping rules above it stay.

## `examples/llvm/as_binding_list_destructure.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P304-11, C2-history, 1-6): Narrates how the native lowering used to route the arm.
  - Evidence: 'The native KIR lowering used to route the arm through the whole-binder catch-all path'.
  - Defence: Past routing narration. Keep the rule that the inner list cells must be lowered and the whole binder bound.
- **Second judge** (remove, net 3, risk low): Keep the trap in about 3 lines: the inner PList must lower its cells, with `whole` bound to the scrutinee on top. The 'used to route' narration goes.

## `examples/llvm/cancel_raise_in_fiber_under_mailbox.kai`

### 1-8  net 6, risk low, history-comment
- **Claim** (P304-9, C2-history, 1-8): Issue #582 crash and fix narrative. Only the expected deadlock behaviour in lines 9-16 is durable.
  - Evidence: 'segfaulted ... The fix installs'. kaix_evidence_lookup_handler, which it names, is not found in stage0 or stage2 sources.
  - Defence: Issue and fix history. kaix_evidence_lookup_handler not found in stage0 or stage2. The invariant about deadlock banner and ordering below line 8 stays. run-mn-deadlock-banner.sh uses the file but not these comment lines.
- **Second judge** (remove, net 6, risk low): Lines 1-8 are crash and fix history. Keep one or two lines saying a Cancel.raise from a spawned fiber needs the default Cancel handler; lines 9-15 stay.

## `examples/llvm/link_in_spawned_fiber.kai`

### 1-16  net 11, risk low, false-comment
- **Claim** (P304-6, C4-false-comment, 1-16): The header cites tools/test-llvm-driver.sh and stage2/compiler.kai, which do not exist. The rest is crash history.
  - Evidence: ls tools/test-llvm-driver.sh and ls stage2/compiler.kai both fail. The fixture is actually run by the corpus.sh walk.
  - Defence: tools/test-llvm-driver.sh and stage2/compiler.kai do not exist. Keep a short line: Link from a spawned fiber needs the default Link handler.
- **Second judge** (remove, net 13, risk low): Cites a missing script and source file, plus crash history. Two or three lines on the default Link handler in a spawned mailbox fiber are enough.

## `examples/llvm/m3b.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P304-5, C4-false-comment, 1-4): The header is milestone narration (M3b) and claims bool literals are exercised.
  - Evidence: The file contains no true or false literal. 'M3b milestone' is a plan label.
  - Defence: m3b.kai contains no true or false literal, and M3b is a milestone label.
- **Second judge** (remove, net 3, risk low): Milestone narration, and it claims bool literals although the file has no true/false. One line or none is enough.

## `examples/llvm/monitor_in_spawned_fiber.kai`

### 1-8  net 5, risk low, history-comment
- **Claim** (P304-10, C2-history, 1-8): Issue #587 crash and fix history.
  - Evidence: 'segfaulted ... because the default Monitor handler was never installed ... Fix installs'.
  - Defence: Issue number and fix narrative. A short line about covering the default Monitor handler slot is enough.
- **Second judge** (remove, net 6, risk low): Keep one or two lines: Monitor variant of link_in_spawned_fiber, needs the default Monitor handler.

## `examples/llvm/nested_lambda_with_mailbox.kai`

### 1-15  net 11, risk low, false-comment
- **Claim** (P304-8, C4-false-comment, 1-15): The header says tools/test-llvm-driver.sh asserts the stdout traces match and that the fix is in stage2/compiler.kai. The rest is issue #571 history.
  - Evidence: Neither file exists.
  - Defence: Cites nonexistent files. The durable fact is that a nested lambda inside with_mailbox must be lifted with the full lambda table visible.
- **Second judge** (remove, net 12, risk low): Cites nonexistent files and narrates an old bug. Keep a short note that a nested lambda opening a handler must still find its lambda info.

## `examples/llvm/spawn_actor_in_mailbox.kai`

### 1-16  net 12, risk low, false-comment
- **Claim** (P304-7, C4-false-comment, 1-16): The header cites the nonexistent tools/test-llvm-driver.sh and stage2/compiler.kai, plus issue #570 crash narrative.
  - Evidence: Neither path exists in the tree.
  - Defence: Cites the two nonexistent paths and is crash history. The only durable fact is that the default Spawn handler must be installed.
- **Second judge** (remove, net 13, risk low): Cites nonexistent files and crash history. Keep two or three lines: spawn_actor inside with_mailbox needs the default Spawn handler.

## `examples/llvm/variant_list_slot_sibling_bind.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P304-12, C2-history, 1-6): Ends with history about the compiler failing to compile itself.
  - Evidence: 'the shape ... that kept the native backend from compiling itself'.
  - Defence: The trailing self-compile history adds nothing to the stated invariant about the sibling binder KLet.
- **Second judge** (remove, net 2, risk low): Lines 1-4 state the invariant and stay. The self-compile history goes.

## `examples/match/multi_arg_basic.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P304-33, C4-false-comment, 1-4): Says multi-arg match is parser-only sugar lowering to nested single-scrutinee match.
  - Evidence: parse_control.kai:318 builds ESurface(SfMultiMatch), and surface_lower.kai lowers it later with desugar_multi_match. It is not parser-only. Also carries issue #129.
  - Defence: parse_control.kai:318 builds SfMultiMatch and surface_lower.kai lowers it, so it is not parser-only. The interleave invariant below must stay.
- **Second judge** (remove, net 2, risk low): Issue number, 'v1' and a 'parser-only' claim that is loose, since a surface node is desugared later. Keep the list of shapes and the interleaving trap.

## `examples/match/range_pattern_match.kai`

### 1-3  net 1, risk low, false-comment
- **Claim** (P304-34, C4-false-comment, 1-3): Says each range block is paired with its when-guard equivalent.
  - Evidence: Only classify has a twin (classify_guard, using `if`). sign and grade have none. Also carries issue #1137.
  - Defence: Only classify has a guard twin; sign and grade have none. Also carries an issue number.
- **Second judge** (remove, net 1, risk low): 'Each range block is paired' is false: only classify has a guard twin, sign and grade do not. Drop the issue number too.

## `examples/match/record_guard_and_total.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P304-37, C2-history, 1-5): Issue number and regression narrative.
  - Evidence: 'instead of the KAI_VARIANT test that produced the regression'.
  - Defence: Issue number and regression narrative.
- **Second judge** (remove, net 3, risk low): Keep two lines: a guarded record arm must still route through the PRecord test, not a variant tag test.

## `examples/match/record_literal_and_wildcard.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P304-36, C2-history, 1-6): Issue number and fix narrative.
  - Evidence: 'Issue #325 ... once the outer pattern is rewritten'.
  - Defence: Issue number and rewrite narrative. Keep that literal fields are still tested inside a record pattern.
- **Second judge** (remove, net 3, risk low): Keep the nested-pattern point: the rewrite replaces only PVariantRecord that names a record alias, and literal fields still test.

## `examples/match/record_total_single_arm.kai`

### 1-11  net 7, risk low, history-comment
- **Claim** (P304-35, C2-history, 1-11): Pre-fix parser and emitter narrative.
  - Evidence: 'Pre-fix the parser produced PVariantRecord ... The fix rewrites the pattern'.
  - Defence: Pre-fix narrative and issue number. Keep that a record arm must test KAI_RECORD, not a variant tag.
- **Second judge** (remove, net 8, risk low): Keep the invariant in about 3 lines: a record-alias pattern parses as PVariantRecord and must be rewritten to PRecord, or it panics as non-exhaustive.

## `examples/migrate/collections_from.input.kai`

### 1-6  net 1, risk medium, history-comment
- **Claim** (P304-47, C2-history, 1-6): Proving-fixture and issue narrative. The expected file must change together with it.
  - Evidence: 'Hanga Roa -> Orongo proving fixture: the #1015 uniform-construction rename'.
  - Defence: Issue number and lane-style framing. Keep the stack.from_list discriminant and change input and expected together.
- **Second judge** (remove, net 1, risk medium): Only the plan label and issue number go. Keep the stack.from_list discriminant, and edit the .expected.kai header identically.

## `examples/minimal/encode_decode_user_fn.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P304-13, C2-history, 1-6): Narrates a past mis-routing of decode.
  - Evidence: 'the native emit once mis-routed `decode` to a non-existent `kaix_core_decode`'.
  - Defence: Past mis-routing narration. The invariant (call the user symbol, never a kaix_core_* forwarder) is stated without it.
- **Second judge** (remove, net 2, risk low): Keep that user encode/decode must lower to the user symbol on both backends, under the parity harness. The mis-routing story goes.

## `examples/modules-qualified/interp_const_scope/beta.kai`

### 1-3  net 1, risk low, false-comment
- **Claim** (P304-50, C4-false-comment, 1-3): Says the interp bodies read this module's consts bare and qualified, uppercase and lowercase.
  - Evidence: The only two bodies are "#{MAX}" and "#{RATE}": bare and uppercase only.
  - Defence: beta.kai interpolates only bare uppercase MAX and RATE, and lowercase const names are rejected by the compiler.
- **Second judge** (remove, net 1, risk low): beta only reads bare uppercase consts, with no qualified or lowercase reads.

## `examples/modules-qualified/protocol_dispatch_home/gamma.kai`

### 1-3  net 1, risk low, history-comment
- **Claim** (P304-57, C2-history, 1-3): Past-bug narration.
  - Evidence: 'With a name-keyed impl table this shape corrupted the rewrite'.
  - Defence: Past narration. Keep the reason arity and return type differ: a name-keyed impl table would misdispatch.
- **Second judge** (remove, net 1, risk low): Keep the shape (shared op differs in arity and return, so impls must not be keyed by name). The past corruption goes.

## `examples/modules-qualified/protocol_home_scope/gauge.kai`

### 1-4  net 1, risk low, history-comment
- **Claim** (P304-56, C2-history, 1-4): Narrates how name-only keying used to reject this impl.
  - Evidence: 'under name-only keying this impl was validated against canvas.Draw and rejected'.
  - Defence: Past-tense history, but it also says what name-only keying would break. Keep that in present tense.
- **Second judge** (remove, net 1, risk low): Keep that the same-named protocol with an incompatible signature must validate against its own home. Drop the 'used to reject' wording.

## `examples/modules-qualified/qualified_constructor_disambig/auth.kai`

### 6-11  net 6, risk low, false-comment
- **Claim** (P304-51, C4-false-comment, 6-11): Says two modules exporting a type of the same name is blocked because nominal types merge by bare name, plus lane narrative.
  - Evidence: qualified_record_variant_pattern imports geo.Point and grid.Point, and protocol_dispatch_home has two pub `Vec` types; both are run by test-modules-qualified or listed in QUALIFIED_DIRS (protocol_dispatch_home). 'out of scope for this lane' is plan narration.
  - Defence: Ran a two-module program where both export a sum type Status, using qualified types, constructors and patterns: it compiled and printed a, d on kai 0.210.2. The claimed blocker is false, and the note is lane narrative.
- **Second judge** (remove, net 7, risk low): The claim that same-named types are blocked is outdated (homonym-type fixtures exist), and it carries lane and issue narrative.

## `examples/modules-qualified/qualified_constructor_disambig/main.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P304-52, C2-history, 1-6): Issue numbers #234 and #187 in the header.
  - Evidence: 'Issue #234: ...' and 'auto-declared globally per #187'.
  - Defence: Issue numbers; keep the description of the qualified-constructor rewrite.
- **Second judge** (remove, net 2, risk low): Drop the issue numbers and the auto-declaration history. Keep the qualified-constructor description and how the parser folds it.

## `examples/modules-qualified/record_projection/main.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P304-54, C2-history, 1-4): Plan label and before/after narration.
  - Evidence: 'still works after rqc lands ... exactly as before m6.2'.
  - Defence: Plan label and before/after narration. Keep that with no imports every EField stays an EField.
- **Second judge** (remove, net 2, risk low): Keep: with no imports, every EField stays field projection. The plan label and before/after wording go.

## `examples/modules-qualified/selective/main.kai`

### 1-9  net 3, risk low, false-comment
- **Claim** (P307-24, C4-false-comment, 1-9): Points to docs/m6.2-design.md, which does not exist, and uses v1 and M6 milestone narration.
  - Evidence: ls docs/m6.2-design.md: No such file or directory.
  - Defence: docs/m6.2-design.md does not exist. Keep that non-selected names stay reachable qualified.
- **Second judge** (remove, net 5, risk low): Cites a missing design doc and milestones. Keep that selective import leaves every export reachable as arith.<fn>, including unlisted square.

## `examples/modules-qualified/two_modules/main.kai`

### 1-6  net 4, risk low, false-comment
- **Claim** (P307-23, C4-false-comment, 1-6): Says modules cannot yet be told apart when they export the same name and that 'v2 will diagnose' it. Same-named exports work today.
  - Evidence: examples/modules-qualified/two_modules_same_name runs in QUALIFIED_DIRS with two `wrap` exports.
  - Defence: two_modules_same_name runs in QUALIFIED_DIRS with two wrap exports, so 'v2 will diagnose' is false. Keep one line on independent names round-tripping.
- **Claim** (X-comments-history-58, C4-false-comment, 2-6): 'v1 does not yet enforce that two modules cannot export the same name; v2 will'
  - Evidence: driver_solve.kai: a bare name two modules export is an error
  - Defence: driver_solve.kai:431 states a bare name two modules export is an error; keep the first sentence.
- **Second judge** (remove, net 4, risk low): 'v1 does not yet enforce... v2 will' is outdated, since same-named exports work. One or two lines suffice.

## `examples/modules-qualified/two_modules_same_name/box_b.kai`

### 1-3  net 2, risk low, history-comment
- **Claim** (P307-26, C2-history, 1-3): 'm6.2 v2 regression' and 'no longer rejects them' narration with old symbol names.
  - Evidence: Comment text; symbols are now kaiu_-prefixed. box_a.kai:1 has the same milestone label.
  - Defence: Milestone narration and stale symbol names. One line suffices.
- **Second judge** (remove, net 2, risk low): Milestone narration with old symbol names. One line saying it has the same bare name as box_a's wrap is enough.

## `examples/modules-qualified/two_modules_same_name/main.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P307-25, C2-history, 1-6): Pre-v2 and Post-v2 narration, with stale kai_box_a__wrap symbol spellings (now kaiu_).
  - Evidence: 'Pre-v2 this failed at link time'. stage2/compiler/fn_index.kai:280 prefixes user symbols with kaiu_.
  - Defence: History with old kai_ symbol spellings. Keep one or two lines: two modules export the same name and must mint distinct symbols.
- **Second judge** (remove, net 4, risk low): Pre/post-v2 story with stale symbol spellings. Keep that two modules exporting wrap must mint distinct symbols.

## `examples/modules/transitive_import_privacy/main.kai`

### 1-5  net 3, risk low, history-comment
- **Claim** (P307-27, C2-history, 1-5): Issue number and 'Before the fix' narration. leaf.kai and mid.kai headers also carry '#565'.
  - Evidence: '# Issue #565 ... Before the fix, the privacy validator mis-attributed'.
  - Defence: Keep the invariant (leaf reached only transitively; its intra-module private call must be accepted). The issue number and before-the-fix account go. The golden is stdout only.
- **Second judge** (remove, net 3, risk low): Keep that a transitively reached module's internal private call must not be reported as a privacy violation.

## `examples/multi-module/issue-237/main.kai`

### 1-9  net 7, risk low, false-comment
- **Claim** (P307-21, C4-false-comment, 1-9): Describes regex_*/dec_* prefix overrides 'registered in module_legacy_prefix' and the diagnostic that would appear without them. That table no longer exists.
  - Evidence: grep -rn module_legacy_prefix stage2/compiler returns nothing.
  - Defence: No module_legacy_prefix or legacy_prefix in stage1, stage2 or tools. A one or two line note that it imports regexp and decimal qualified is enough. The fixture runs in test-multi-module and MODULAR_FIXTURES with stdout goldens, so no line pins.
- **Second judge** (remove, net 7, risk low): module_legacy_prefix does not exist in the compiler. A two-line description of qualified stdlib calls is enough.

## `examples/multi-module/issue-897-shadow/agg.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P307-33, C2-history, 1-6): Issue numbers and pre-fix narration.
  - Evidence: 'the exact shape that, pre-fix, stayed a runtime dispatcher'.
  - Defence: Keep the trap: empty is arity-0 with Self only in the return. Issue numbers and pre-fix text go.
- **Second judge** (remove, net 3, risk low): Keep the traps: the name-keyed rewriter must not hijack a same-named root fn, and arity-0 `empty` has Self only in its return.

## `examples/multi-module/issue-897-shadow/main.kai`

### 1-12  net 5, risk low, history-comment
- **Claim** (P307-32, C2-history, 1-12): Issue numbers and a long 'Pre-fix' account of the monomorphiser bug.
  - Evidence: 'issue #897 — ... (#748 shadowing). Pre-fix, the monomorphiser's name-keyed ... rewriter routed ...'.
  - Defence: Keep that root fns shadow imported generics and bare calls must bind to them. The pre-fix account goes. The golden is stdout only.
- **Second judge** (remove, net 6, risk low): Keep the rule: bare calls bind to the root fns and the qualified call instantiates the generic. The pre-fix account goes.

## `examples/multi-module/issue-898-qualified-generic/main.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P307-34, C2-history, 1-5): Issue number and 'Before the fix' narration.
  - Evidence: '# issue #898 — ... Before the fix the protocol op ... panicked.'
  - Defence: Keep qualified-call instantiation and the agg/prod fold collision. Issue and before-the-fix text go.
- **Second judge** (remove, net 2, risk low): Keep the qualified-generic instantiation and per-module collision points. Drop the issue number and 'before the fix'.

## `examples/multi-module/issue-962-root-fns-isolation/lib.kai`

### 1-17  net 9, risk low, history-comment
- **Claim** (P307-28, C2-history, 1-17): Lane label, fixture numbering and 'Before the root_fns cut' history.
  - Evidence: 'issue #962 Lane 1 — ... (3 of 3 imported modules)', 'Before the root_fns cut, ...'.
  - Defence: Keep the invariant: the bare tag must narrow to String and an imported module must not see the user's root fn. Lane and history text goes. The golden is stdout only.
- **Second judge** (remove, net 10, risk low): Keep the narrowing rule and that root_fns stays empty for imported modules. The lane label and before-the-cut story go.

## `examples/multi-module/issue-962-root-fns-isolation/main.kai`

### 1-18  net 8, risk low, history-comment
- **Claim** (P307-29, C2-history, 1-18): Lane 1 and Lane 3 plan labels and revert-the-cut narration.
  - Evidence: 'The byte-identical core-typecheck oracle lives in Lane 3.'
  - Defence: Lane 1/3 labels and revert narration. Keep the two facts asserted (STR:hi and ROOT).
- **Second judge** (remove, net 9, risk low): Keep the two expected facts (STR:hi and ROOT) and the directional visibility rule. Lane labels and revert narration go.

## `examples/multi-module/issue-962-root-fns-isolation/tag_int.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P307-30, C2-history, 1-6): 'issue #962 Lane 1' label and module numbering.
  - Evidence: Line 1 of the header.
  - Defence: Only the lane and numbering lines go. Lines 3-6 explain the two-candidate narrowing and stay.
- **Second judge** (remove, net 3, risk low): Lane label and numbering go. One or two lines say it is the second narrowing candidate.

## `examples/multi-module/issue-962-root-fns-isolation/tag_str.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P307-31, C2-history, 1-6): 'issue #962 Lane 1' label and module numbering.
  - Evidence: Line 1 of the header.
  - Defence: Same as P307-30.
- **Second judge** (remove, net 3, risk low): Lane label and numbering go. Keep the String-first-argument candidate note.

## `examples/multi-module/issue-990-handle-linkage/handle_box.kai`

### 1-8  net 4, risk low, history-comment
- **Claim** (P307-35, C2-history, 1-8): Narrates the old bin/kai linkage whitelist that left this shape static.
  - Evidence: 'It is the one unboxed return type the old `bin/kai` linkage whitelist ... did NOT cover'.
  - Defence: The whitelist history goes. Keep that Handle lowers to unboxed void* and the cross-module def needs external linkage. The fixture is in MODULAR_FIXTURES.
- **Second judge** (remove, net 5, risk low): Keep that the unboxed `void *` return must get external linkage. The old whitelist story goes.

## `examples/multi-module/modular_stdlib_lambdas.kai`

### 1-16  net 11, risk low, false-comment
- **Claim** (P307-22, C4-false-comment, 1-16): Says the link works only because a `static`-strip pass externalises every emitted symbol, using list.c and LamInfo mechanics. There is no strip pass; storage is chosen per function at emit time.
  - Evidence: grep -rniE 'static.?strip|externali[sz]' over stage2/compiler and stage2/Makefile finds nothing. kir_c_fn.kai kc_storage emits `static` only for non-link-visible root fns.
  - Defence: No static-strip pass found in stage2 or its Makefile. kc_storage decides static at emit time. Keep the point that it exercises closures from stdlib higher-order fns under c-modular linking (it is in MODULAR_FIXTURES).
- **Second judge** (remove, net 12, risk low): I found no static-strip pass in the compiler. Keep that lambdas inside stdlib module bodies must link under c-modular and match the single-TU golden.

## `examples/multi-module/pipe_custom_type/main.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P307-36, C2-history, 1-5): Issue number and 'without any compiler-side dispatch entry being added' change narration. mybox.kai:1-5 repeats it.
  - Evidence: '# Issue #594 consumer side.'
  - Defence: Issue number and change narration. The convention-based head-owner explanation stays. mybox.kai:1-5 needs the same edit.
- **Second judge** (remove, net 1, risk low): Drop the issue number and the 'without an entry being added' framing. Keep that the head-owner cache resolves `mb | f` to mybox.map.

## `examples/multi-module/pipe_two_types_same_pkg/mybox.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P307-37, C2-history, 1-6): Issue number and 'required by the issue body' task context. main.kai:1 and mystream.kai:1 carry the same number.
  - Evidence: 'the two heads required by the issue body live in sibling modules'.
  - Defence: Issue-body task context. Keep why the two heads live in sibling modules.
- **Second judge** (remove, net 3, risk low): Keep that the two heads live in sibling modules because a module has no name overloading. The issue-body context goes.

## `examples/namespace-collisions/diamond_reexported_apex/main.kai`

### 5-9  net 1, risk low, history-comment
- **Claim** (P310-49, C2-history, 5-9): Comment compares itself with 'the existing fixture', which is relative to when it was written.
  - Evidence: 'The existing fixture routes through a fourth module; here...'.
  - Defence: The comparison with 'the existing fixture' is relative narrative. The join invariant stays.
- **Second judge** (remove, net 2, risk low): Drop the comparison with 'the existing fixture'. Keep that the branch and apex values meet in one expression where the homes must stay apart.

## `examples/namespace-collisions/dot_module_named_like_own_effect/main.kai`

### 3-7  net 1, risk low, history-comment
- **Claim** (P310-50, C2-history, 3-7): Comment narrates coverage relative to 'the existing pair'.
  - Evidence: 'The existing pair keeps the two names apart; here one spelling serves both'.
  - Defence: Drop 'The existing pair keeps the names apart'; the rest explains position-based disambiguation and stays.
- **Second judge** (remove, net 1, risk low): Drop the 'existing pair' sentence. Keep that one spelling names both module and effect, and only position tells them apart.

## `examples/namespace-collisions/effect_qualified_row_three/main.kai`

### 5-8  net 1, risk low, history-comment
- **Claim** (P310-51, C2-history, 5-8): Comment narrates coverage relative to 'the existing pair'.
  - Evidence: 'The existing pair leaves the handler heads adjacent; interleaving them...'.
  - Defence: Keep why the heads are interleaved; drop the reference to 'the existing pair'.
- **Second judge** (remove, net 1, risk low): Drop the 'existing pair' reference. Keep that interleaving leaves an outer head open when the next home's row closes.

## `examples/namespace-collisions/emit_evidence_label_across_call/main.kai`

### 5-9  net 1, risk low, history-comment
- **Claim** (P310-52, C2-history, 5-9): Comment narrates coverage relative to 'the existing fixture'.
  - Evidence: 'The existing fixture performs both in one body; here...'.
  - Defence: Keep the trap (evidence pushed under a bare label); drop the 'existing fixture' comparison.
- **Second judge** (remove, net 1, risk low): Drop the comparison with 'the existing fixture'; keep the bare-label evidence trap.

## `examples/namespace-collisions/fiber_local_cancel_homonym/main.err.expected`

### 1-4  net 4, risk low, false-comment
- **Claim** (P310-35, C4-false-comment, 1-4): Stale golden that says the C build fails today. The fixture now passes against main.out.expected.
  - Evidence: The fixture is on axes c,modular,native and every nscol baseline is 0, so it must match main.out.expected. nscol-run reads main.err.expected only on neg axes. fmt_property consults *.err.expected only when --ast rejects a file, and these are valid programs.
  - Defence: Built on the C backend: output matches main.out.expected, so the text is false. No neg axis reads it. One side effect: tools/lib/corpus.sh skips a main.kai with main.err.expected, so removal adds this fixture to the prune-differential corpus.
- **Claim** (X-unwired-fixtures-2-10, H2-unrun-or-rerun, 1-4): Unread golden describing a C build failure the fixture no longer expects. Delete it.
  - Evidence: Axes c,native,modular never read main.err.expected; the status report takes main.out.expected first.
  - Defence: Axes c,native,modular never read it. Every .kai in the directory passes --ast, so fmt_property does not depend on it. It is not in the corpus.sh or rc-leak-gate directories. The status script comment about the fmt sweep may need trimming.
- **Second judge** (remove, net 4, risk low): Positive fixture on the c axis, which never reads this file; the 'Today ... fails' text is stale. Delete the file. tools/prune-differential.sh will then stop skipping the fixture.

## `examples/namespace-collisions/fiber_local_link_homonym/main.err.expected`

### 1-3  net 3, risk low, false-comment
- **Claim** (P310-36, C4-false-comment, 1-3): Stale golden describing a Link.link misbinding that no longer happens.
  - Evidence: Same as P310-35: main.out.expected is enforced on c,modular,native at baseline 0, and no neg axis lists the fixture.
  - Defence: Built on C: passes its out golden. Same single side effect: the fixture joins the prune-differential corpus.
- **Claim** (X-unwired-fixtures-2-11, H2-unrun-or-rerun, 1-3): Unread stale golden in a positive fixture. Delete it.
  - Evidence: Axes c,native,modular never read main.err.expected; main.out.expected is the asserted result.
  - Defence: Axes c,native,modular never read it, and every .kai in the directory passes --ast, so the fmt_property negative classification is not used.
- **Second judge** (remove, net 3, risk low): Same: stale, unread golden beside main.out.expected. Delete the file.

## `examples/namespace-collisions/fiber_local_monitor_homonym/main.err.expected`

### 1-4  net 4, risk low, false-comment
- **Claim** (P310-37, C4-false-comment, 1-4): Stale golden describing a Monitor.monitor misbinding that no longer happens.
  - Evidence: Same as P310-35: the out golden is enforced at baseline 0 and no neg axis reads this file.
  - Defence: Built on C: passes its out golden. Same prune-differential side effect; matrix status prefers .out.
- **Claim** (X-unwired-fixtures-2-12, H2-unrun-or-rerun, 1-4): Unread stale golden in a positive fixture. Delete it.
  - Evidence: Axes c,native,modular never read main.err.expected; main.out.expected is the asserted result.
  - Defence: Axes c,native,modular never read it, and every .kai in the directory passes --ast, so the fmt_property negative classification is not used.
- **Second judge** (remove, net 4, risk low): Same: stale, unread golden. Delete the file.

## `examples/namespace-collisions/generic_local_shadows_self/main.kai`

### 1-3  net 1, risk low, false-comment
- **Claim** (P310-44, C4-false-comment, 1-3): Comment names `generic_root_vs_core_mono` as the monomorphic control for this shadowing case, which it is not.
  - Evidence: generic_root_vs_core_mono is `fn count(s: String, p: Int) = string.length(s)`: a core-name collision with no local binder or self-call. The matrix files it under vs-core-generic/mono-control.
  - Defence: generic_root_vs_core_mono is `fn count` colliding with a core name, with no local binder or self-call, so it controls nothing here. The first two comment lines carry the invariant and stay.
- **Second judge** (remove, net 1, risk low): generic_root_vs_core_mono is the control for a core-name collision, not for this local shadowing. Keep the self-call retarget trap.

## `examples/namespace-collisions/green_handler_head_qualified_interp/main.kai`

### 3-5  net 1, risk low, history-comment
- **Claim** (P310-48, C2-history, 3-5): Describes the old defect in the past tense.
  - Evidence: 'the qualifier pass never saw the span, so the head reached the typer still spelled `ha.Emit`'.
  - Defence: The content is a real trap (the qualifier pass must reach interpolation spans) but is written as history. Rewrite in the present rather than delete.
- **Second judge** (remove, net 1, risk low): Restate in the present: an uncontested qualified handler head inside #{...} must still be qualified.

## `examples/namespace-collisions/handler_nested_homonym_effects/main.kai`

### 4-7  net 1, risk low, history-comment
- **Claim** (P310-53, C2-history, 4-7): Comment narrates coverage relative to 'the existing fixture'.
  - Evidence: 'The existing fixture nests one effect twice, where the innermost handler is simply the nearest'.
  - Defence: Keep that the nearest matching handler is two levels out; drop the 'existing fixture' comparison.
- **Second judge** (remove, net 1, risk low): Drop the 'existing fixture' comparison; keep that the nearest na.Deep handler sits past a homonym.

## `examples/namespace-collisions/import_beats_core_bare/main.kai`

### 3-8  net 2, risk low, history-comment
- **Claim** (P310-45, C2-history, 3-8): Narrates the past typer/codegen disagreement.
  - Evidence: 'They used to disagree: the typer picked `sa`, codegen picked `complex`...'. Keep the rule that both passes must agree.
  - Defence: The last sentences narrate a past disagreement. Keep the rule that the import wins and typer and codegen must agree.
- **Second judge** (remove, net 2, risk low): Keep the rule (import beats core; typer and codegen must agree); drop the 'used to disagree' story.

## `examples/namespace-collisions/import_beats_core_bare_arity/main.kai`

### 3-5  net 1, risk low, history-comment
- **Claim** (P310-46, C2-history, 3-5): Past-tense account of the old arity-mismatch failure.
  - Evidence: 'The disagreement was not silent here: the native backend rejected the call it emitted...'.
  - Defence: Past-tense narrative. The durable point, that a disagreement shows as an arity mismatch, can be said in the present.
- **Second judge** (remove, net 1, risk low): State that the arities differ between import and core, without the past failure.

## `examples/namespace-collisions/import_beats_core_bare_both_arity/main.kai`

### 3-6  net 2, risk low, history-comment
- **Claim** (P310-47, C2-history, 3-6): Narrates the old bug, when the typer and codegen resolved `conj` differently.
  - Evidence: 'the typer read `sc.conj` while codegen emitted `complex.conj`...'. Only the matching-arity rationale is durable.
  - Defence: Keep 'equal arity makes a typer/codegen disagreement silent'; the account of the old bug is history.
- **Second judge** (remove, net 2, risk low): Keep that both arities match, so only the typer/codegen identity can catch a mismatch; drop the old-bug account.

## `examples/namespace-collisions/neg_type_redeclares_builtin_byte/main.err.expected`

### 2-4  net 3, risk low, bloated-comment
- **Claim** (P313-6, C3-bloat, 2-4): Rationale and history essay ('the few names a hand-written list happened to carry') inside a golden file. No runner reads it.
  - Evidence: tools/nscol-run.sh needle_in reads only head -1.
  - Defence: Unread by any runner (head -1 only). The text is rationale plus history about a former hand-written list.
- **Second judge** (remove, net 3, risk low): Only line 1 is read as the needle; lines 2-4 are a rationale essay.

## `examples/namespace-collisions/neg_type_redeclares_builtin_int/main.err.expected`

### 2-4  net 3, risk low, bloated-comment
- **Claim** (P313-5, C3-bloat, 2-4): Rationale essay inside a golden file. No runner reads past line 1.
  - Evidence: tools/nscol-run.sh needle_in: needle="$(head -1 ...)". The lines are not matched against anything.
  - Defence: No runner reads past line 1 here (nscol-run, matrix status, check-parity). The one durable point, that the diagnostic never points into the stdlib, is not asserted anywhere in the fixture. Move that sentence to a comment in main.kai if it is wanted. A minority of err goldens carry trailing prose, but nothing depends on it.
- **Second judge** (remove, net 3, risk low): Only line 1 is read; lines 2-4 are unused prose.

## `examples/namespace-collisions/own_fn_call_forms_matrix/pkg.kai`

### 1-4  net 1, risk low, false-comment
- **Claim** (P314-7, C4-false-comment, 1-4): The header says the module reaches `one` through direct, point-free, test, lambda and clause forms ('All five must agree'). The file has no test form, only four.
  - Evidence: pkg.kai declares direct, point_free, in_lambda and in_clause and no `test` block. main.kai calls those four and the golden has four lines. 'already resolve' also narrates history.
  - Defence: pkg.kai has no test block, so 'test forms' and 'all five' are false for this file. Reword and keep the fact that the lambda and clause forms are emitted from side tables. symid-pipeline-gate.sh uses this fixture but greps the KIR of pkg.direct, not line numbers.
- **Second judge** (remove, net 1, risk low): There is no test form and there are four forms, not five; symid-pipeline-gate adds none. Rewrite to the four forms.

## `examples/namespace-collisions/shadow_binder_nested_pattern/main.kai`

### 3-6  net 1, risk low, history-comment
- **Claim** (P315-19, C2-history, 3-6): The comment is phrased against another, unnamed fixture ('The existing pair binds at the top level').
  - Evidence: Lines 5-6. The reader cannot tell which pair is meant; the fact about this file is that the shadow is already in scope when the nested head is read.
  - Defence: 'The existing pair' refers to an unnamed other fixture. Keep the fact that the shadow is already in scope when the nested head is read.
- **Second judge** (remove, net 1, risk low): Drop 'The existing pair'; keep that the shadow is in scope when the nested head is read.

## `examples/namespace-collisions/shadow_prelude_fn_module/sp.kai`

### 1-4  net 1, risk low, history-comment
- **Claim** (P315-18, C2-history, 1-4): The comment narrates what 'used to reach the builtin instead'. Keep only the present fact that the boxed call path (consumed parameter and heap return) is what is exercised.
  - Evidence: sp.kai lines 2-3: 'The boxed call path is the one that used to reach the builtin instead'.
  - Defence: 'used to reach the builtin' is history. Reword, keeping the present trap: a consumed parameter plus a heap return forces the boxed call path, which is why the return type is not a scalar.
- **Second judge** (remove, net 1, risk low): Drop 'used to reach the builtin'; keep why the return type is heap-allocated (Perceus release block, boxed path).

## `examples/namespace-collisions/type_effect_same_name_cross_module/main.kai`

### 4-7  net 1, risk low, history-comment
- **Claim** (P315-20, C2-history, 4-7): Same pattern: 'The existing pair declares both in one file' narrates the corpus at authoring time.
  - Evidence: Lines 4-5. The durable fact is that each qualifier picks a different name table for the same spelling.
  - Defence: 'The existing pair declares both in one file' narrates the corpus at authoring time. Keep the fact that each qualifier picks a different name table for the same spelling.
- **Second judge** (remove, net 1, risk low): Drop the 'existing pair' comparison; keep that each qualifier picks a different name table.

## `examples/namespace-collisions/type_homonym_cross_call_rejected/main.err.expected`

### 2-3  net 2, risk low, false-comment
- **Claim** (P315-4, C4-false-comment, 2-3): Trailing prose says the two types currently unify by bare name and panic at run time. The fixture is a passing rejection test. The runner reads only line 1.
  - Evidence: needle_in uses head -1. tests/namespace_matrix.tsv:107 runs it on neg,neg-native with baseline 0, so the compiler rejects it with `type mismatch`.
  - Defence: Every reader of this golden takes head -1. The installed kai rejects the program with 'error: type mismatch in function call', so 'the program panics at run time' is false.
- **Second judge** (remove, net 2, risk low): Passing rejection test, so 'Today ... panics' is false. Only line 1 is read.

## `examples/native/arith_exit.kai`

### 1-2  net 2, risk low, history-comment
- **Claim** (P316-6, C2-history, 1-2): Plan labels `KIR Lane 1.2 Parte B — native walk subset 1`.
  - Evidence: Lines 3-8 already describe the fixture.
  - Defence: Plan label only; lines 3-8 describe the fixture.
- **Second judge** (remove, net 2, risk low): Plan-label title and its blank separator; the following lines describe the fixture.

## `examples/native/branch_exit.kai`

### 1-2  net 2, risk low, history-comment
- **Claim** (P316-7, C2-history, 1-2): Same plan labels.
  - Evidence: Lines 3-7 describe the fixture.
  - Defence: Plan label only; the rest describes the fixture.
- **Second judge** (remove, net 2, risk low): Plan-label title; the following 'Exercises' lines cover it.

## `examples/native/const_capture_int.kai`

### 2-5  net 2, risk low, history-comment
- **Claim** (P316-8, C2-history, 2-5): Pre-fix narrative about the free-variable collector. Keep the invariant that a const must not enter the capture set.
  - Evidence: 'Pre-fix the free-var collector listed the const as a closure capture...'
  - Defence: Pre-fix narrative. Keep the invariant that a const is materialised inline and never enters a capture set.
- **Second judge** (remove, net 2, risk low): Drop the pre-fix narrative; keep that a const is inlined at each read and never captured.

## `examples/native/effect_console.kai`

### 5-7  net 1, risk low, history-comment
- **Claim** (P316-11, T2-weak-oracle, 5-7): Exercises the Stdout+Stderr double install, but stderr is discarded, so a broken Stderr print is not compared. The comment points to a lane's manual run.
  - Evidence: tools/test-native-parity.sh runs both binaries with `2>/dev/null`; lines 6-7 'stderr is observed at parity in the lane's manual run'.
  - Defence: The runner discards stderr (2>/dev/null); the 'lane's manual run' sentence is history. Keep the multi-handler install/teardown explanation.
- **Second judge** (remove, net 1, risk low): Comment only; the fixture stays. Drop the reference to a lane's manual run and keep the fact that only stdout is compared.

## `examples/native/list_match.kai`

### 1-9  net 3, risk low, history-comment
- **Claim** (P317-1, C2-history, 1-9): Lane label and regression narrative about an empty `KSwitch`.
  - Evidence: 'now consumes (KIR Lane: list-match lowering)', 'Regression for the bug where...'
  - Defence: Lane label and regression story. Keep the covered shapes and expected totals.
- **Second judge** (remove, net 3, risk low): Drop the lane label and regression story; keep the shapes and the exit-code oracle.

## `examples/native/literal_match.kai`

### 1-10  net 3, risk low, history-comment
- **Claim** (P317-2, C2-history, 1-10): Lane label and regression narrative; also cites `kir_lower_lit.kai`, which does not exist.
  - Evidence: find for kir_lower* lists kir_lower_litraw.kai but no kir_lower_lit.kai.
  - Defence: Cites kir_lower_lit.kai, which does not exist (only kir_lower_litraw.kai and others); history. Keep the arithmetic notes.
- **Second judge** (remove, net 3, risk low): Lane label, regression story, and a reference to kir_lower_lit.kai, which does not exist.

## `examples/native/main_returns_int.kai`

### 1-14  net 12, risk low, history-comment
- **Claim** (P317-4, C2-history, 1-14): PR and lane history. The statement that the native backend currently emits only the `main -> 42` spine is false.
  - Evidence: 'Lane 1 (PR #780) validated...'; sibling fixtures lower effects, matches and TRMC natively.
  - Defence: PR/lane history, and 'emits only the main->42 spine' is false given sibling fixtures. Keep a two-line description.
- **Second judge** (remove, net 12, risk low): PR and lane history, with a stale claim that only main -> 42 is emitted. Two lines saying it is the minimal native spine fixture are enough.

## `examples/native/nontail_raw_call.kai`

### 1-19  net 5, risk low, history-comment
- **Claim** (P317-5, T2-weak-oracle, 1-19): Claims no box/unbox per call and that the KIR shows raw registers, but only stdout and exit are compared with C. A re-boxing regression passes. The header also carries issue and pre-fix history.
  - Evidence: No Makefile, tools or CI reference names nontail_raw_call; the parity harness compares output only.
  - Defence: Only test-native-parity runs it and compares stdout and exit, so re-boxing would pass; not in FIXTURES or the shared corpus. History lines can go; the fixture stays for the raw call ABI.
- **Second judge** (remove, net 9, risk low): Comment only; the fixture stays. Trim the issue number, the pre-fix narrative and the manual KAI_TRACE_RC note. Do not claim the harness checks for boxing: it compares only stdout and exit.

## `examples/native/nontail_raw_call_mixed_args.kai`

### 1-13  net 3, risk low, history-comment
- **Claim** (P317-6, C2-history, 1-13): Issue follow-up narrative about how the bug was found and what was emitted. Keep the Bool-raw and Char-boxed invariants.
  - Evidence: 'Issue #861 follow-up ... exposed two arg shapes the back-edge never hit'.
  - Defence: Issue follow-up narrative. Keep the Bool-raw and Char-boxed marshalling invariants.
- **Second judge** (remove, net 4, risk low): Keep the invariants: a Bool param goes raw through bool.unbox and a Char param stays boxed. Drop the discovery story.

## `examples/native/opt_pipeline_o2.kai`

### 1-16  net 5, risk low, false-comment
- **Claim** (P317-7, T2-weak-oracle, 1-16): Claims the O2 pass pipeline folds, inlines and removes `dead_priv` and that the object changes, but nothing inspects the object. Disabling the pipeline passes. Also carries lane and issue labels.
  - Evidence: '`dead_priv` proves DCE runs'; the only runner compares stdout and exit.
  - Defence: No .env, FIXTURES entry or other gate inspects the object; disabling the pipeline would pass. Trim labels and DCE claims; the fixture stays as a behaviour smoke test.
- **Second judge** (remove, net 7, risk low): Comment only; the fixture stays. It says the pipeline must change the object, but nothing inspects the object. Drop that claim and the lane and issue labels.

## `examples/native/raw_scalar_divmod.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P317-9, C2-history, 1-7): P1-P4 plan narrative. The claim that literal sdiv/srem reach the object is also not inspected by any check.
  - Evidence: 'P1-P3 left Int `/` and `%` BOXED ... the P4 patch emits'.
  - Defence: P1-P4 plan narrative. Keep that divisors are runtime values so real sdiv/srem are exercised.
- **Second judge** (remove, net 3, risk low): Drop the P1-P4 narrative; keep raw sdiv/srem, the runtime-derived divisor that prevents folding, and the UB note.

## `examples/native/raw_scalar_mixed.kai`

### 1-11  net 2, risk low, history-comment
- **Claim** (P317-10, C2-history, 1-11): Plan label and narrative about what the backend returned before the TRMC back-edge fix.
  - Evidence: 'native returned garbage before the TRMC back-edge was made slot-aware'.
  - Defence: Plan label and pre-fix story. Keep the invariant that a TRMC back-edge under a partial raw mask must be slot-aware.
- **Second judge** (remove, net 3, risk low): Keep the partial raw mask under the TRMC back-edge and the slot-type trap; drop the plan label and the history.

## `examples/native/raw_scalar_sum_loop.kai`

### 1-13  net 5, risk low, false-comment
- **Claim** (P317-8, C4-false-comment, 1-13): Says `/` is kept boxed, which is false now. Claims an `i64` signature and no boxing that nothing inspects. Carries P1-P3 plan labels.
  - Evidence: raw_scalar_divmod.kai documents and exercises raw sdiv/srem; the runner compares output only.
  - Defence: '`/` kept boxed' is contradicted by raw_scalar_divmod.kai; the i64 signature is not inspected by any check; plan labels.
- **Second judge** (remove, net 7, risk low): '/ is kept boxed' is false and the P-labels are history. A short statement of raw params, raw return and raw back-edge remains.

## `examples/native/record_match.kai`

### 1-11  net 3, risk low, history-comment
- **Claim** (P317-3, C2-history, 1-11): Lane label and regression narrative; also cites `kir_lower_rec.kai`, which does not exist.
  - Evidence: find for kir_lower* lists no kir_lower_rec.kai.
  - Defence: Cites a nonexistent kir_lower_rec.kai; history. Keep the literal-test versus field-bind distinction.
- **Second judge** (remove, net 3, risk low): Lane label, regression story, and a reference to the nonexistent kir_lower_rec.kai. Keep the literal-field test and bind-field projection.

## `examples/native/trmc_list.kai`

### 1-14  net 4, risk low, false-comment
- **Claim** (P317-14, C4-false-comment, 1-14): Says a count of 4000 is well past the ~65K-frame overflow. It is far below, so this fixture would not overflow if TRMC were lost. Also carries lane labels.
  - Evidence: Lines 10-12 versus `build(4000, [])`. The dedicated TRMC gate at stage2/Makefile:2408 uses examples/perceus/trmc_list_build_large.
  - Defence: 4000 elements cannot overflow a ~65K-frame limit, so the claim is false. The fixture file stays: native-runtime-decl-gate.sh uses it.
- **Second judge** (remove, net 5, risk low): 4000 is not past a ~65K-frame overflow. Drop that claim and the lane labels; keep that map_inc is the TRMC case.

## `examples/native/two_level_alias_binder.kai`

### 1-15  net 6, risk low, history-comment
- **Claim** (P317-15, C2-history, 1-15): Issue chain and lane narrative about collapsed collectors. Keep the structural-incref invariant.
  - Evidence: 'collectors this lane collapsed', '#1027→#1035 chain', '#858 path'.
  - Defence: Issue chain and lane story. Keep the structural-incref invariant for re-embedded children.
- **Second judge** (remove, net 8, risk low): Drop the issue chain; keep that re-embedded children at any depth need a structural incref on the fresh-alloc path.

### 17-17  net 1, risk low, false-comment
- **Claim** (P317-16, C4-false-comment, 17-17): Claims C == native == golden and ASAN-clean. There is no golden and the runner has no ASAN.
  - Evidence: No two_level_alias_binder.out.expected; tools/test-native-parity.sh builds without sanitizers.
  - Defence: The claim is on line 17 (verify: grep reports 16 as the matching line, so use line 16). There is no golden, and no ASAN gate covers examples/native.
- **Second judge** (remove, net 1, risk low): The claim is on line 16, not 17: there is no golden file and the runner has no ASAN. Delete it.

## `examples/negative/diagnostic_quality/prelude_call_anchors_at_user.kai`

### 1-6  net 2, risk medium, history-comment
- **Claim** (P318-2, C2-history, 1-6): Issue numbers and the story of what motivated the fixture.
  - Evidence: 'the regression that motivated #502'.
  - Defence: History. The golden pins prelude_call_anchors_at_user.kai:9, so removing lines requires updating it, or reword at the same count. Keep the anchor-at-user-file property.
- **Second judge** (remove, net 2, risk medium): Drop the issue story, but the .diag.expected pins 'prelude_call_anchors_at_user.kai:9', so update that line number in the same edit.

## `examples/negative/doc/doc_bare_flag.kai`

### 1-3  net 1, risk low, history-comment
- **Claim** (P318-3, C2-history, 1-3): Issue number and Phase 1 / Phase 3 plan.
  - Evidence: 'land with Phase 3'.
  - Defence: Issue number and phase plan.
- **Second judge** (remove, net 1, risk low): Keep 'bare-flag #[doc(hidden)] is rejected'; drop the issue number and phase plan.

## `examples/negative/effects/collision_segfault.kai`

### 1-10  net 5, risk low, history-comment
- **Claim** (P318-7, C2-history, 1-10): Repro narrative about the earlier segfault. Keep the op-name collision rule.
  - Evidence: 'Repro 3 from #789 (verbatim)... jumping through a mismatched frame'.
  - Defence: Repro narrative. Keep the op-name collision rule and why an .err.expected keeps it out of the backend glob.
- **Second judge** (remove, net 6, risk low): Keep the op-name collision rule (get/set shared with State); drop the repro and segfault narrative.

## `examples/negative/effects/row_carrier_leak.kai`

### 1-11  net 5, risk low, history-comment
- **Claim** (P318-8, C2-history, 1-11): Issue number, before-the-fix story and selfhost note.
  - Evidence: 'Before the fix the head slot was a phantom type var', 'selfhost byte-id pass is FALSE-GREEN for this fix'.
  - Defence: Issue and before-fix story. Keep the soundness invariant and that selfhost does not exercise it.
- **Second judge** (remove, net 6, risk low): Keep that the carrier's row must reach main and that selfhost byte-id cannot detect the leak.

## `examples/negative/effects/row_carrier_unbound.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P318-9, C2-history, 1-7): Issue number and the earlier panic.
  - Evidence: 'Before the fix the scheme builder panicked in `tpbind_id_of`'.
  - Defence: Issue number and earlier panic.
- **Second judge** (remove, net 3, risk low): Keep that an undeclared row var in a ctor field is rejected; drop the issue number and the old panic.

## `examples/negative/effects_phase2/exit_helper_no_row.kai`

### 1-13  net 3, risk low, history-comment
- **Claim** (P318-15, C2-history, 1-13): Before-#537 behaviour narrative.
  - Evidence: 'before #537 the bare call silently slipped through'.
  - Defence: Before-change narrative. Keep why the check sits in a non-main helper.
- **Second judge** (remove, net 6, risk low): Keep that exit raises Process and that a non-main helper is used because main absorbs it; drop the pre-fix story.

## `examples/negative/effects_phase2/m7a_6f_resume_arg_type.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P318-19, C2-history, 1-5): Plan labels and the earlier silent-pass story.
  - Evidence: 'Before m7a #6f the clause body was not walk-typed (Doc C OQ #9)'.
  - Defence: Plan labels and silent-pass history.
- **Second judge** (remove, net 3, risk low): Keep that resume's argument is checked against the op return type; drop the plan labels and history. The diag golden pins no line numbers.

## `examples/negative/effects_phase2/m8_spawn_row_mismatch.kai`

### 1-15  net 8, risk low, history-comment
- **Claim** (P318-25, C2-history, 1-15): Pre-lane typing story and doc labels. The quoted expected type includes `/ ?e`, which the golden does not.
  - Evidence: 'Before this lane...'; golden note is `(() -> ?t1) -> Fiber[?t1]`.
  - Defence: Pre-lane story and doc labels; the quoted `/ ?e` type does not match the golden. Keep that the thunk parameter shape is checked.
- **Second judge** (remove, net 12, risk low): Pre-lane story, and the quoted expected type has a '/ ?e' that the golden lacks. A short statement of the thunk-shape check is enough.

## `examples/negative/effects_phase2/parse_row_unknown_effect.kai`

### 1-6  net 3, risk low, false-comment
- **Claim** (P318-14, C4-false-comment, 1-6): Says it is tested in test-effects (Makefile); it is run by tools/test-negative.sh. Also has an `m7a #3c` label.
  - Evidence: No Makefile or stage2/Makefile reference to parse_row_unknown.
  - Defence: No Makefile reference to parse_row_unknown exists; test-negative.sh runs it. Lines 4-6 can go and the label on line 1 be reworded.
- **Second judge** (remove, net 3, risk low): The fixture is run by test-negative.sh, not a test-effects target; the m7a label is noise. Only line 1 of the golden is matched.

## `examples/negative/effects_phase2/partial_handle_no_default.kai`

### 1-10  net 4, risk low, history-comment
- **Claim** (P318-29, C2-history, 1-10): Stage label and the pre-fix segfault story.
  - Evidence: 'Before Stage B this typechecked cleanly and the binary segfaulted'.
  - Defence: Stage label and pre-fix segfault story. Keep the per-op coverage rule.
- **Second judge** (remove, net 6, risk low): Keep that a partial handle with no default must reject the unhandled op; drop the stage label and segfault story.

## `examples/negative/ffi/extern_array_kaikai_type.kai`

### 6-7  net 1, risk low, false-comment
- **Claim** (P319-31, C4-false-comment, 6-7): States an FFI allowlist of only Int, Real, Bool, String and Unit.
  - Evidence: Sibling fixtures show extern structs, opaque handles, exact widths (I32), CPtr, Option pointers and callbacks in signatures.
  - Defence: parse_extern.kai's message also allows Char, fixed-width, struct and opaque types.
- **Second judge** (remove, net 1, risk low): The allowlist also includes Char, fixed-width types, extern structs and opaque handles. Drop the sentence.

## `examples/negative/ffi/ffi_call_no_capability.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P319-19, C4-false-comment, 1-4): Header says the program is accepted today. It is a passing rejection test.
  - Evidence: ffi_call_no_capability.err.expected is 'effect not handled: Ffi' and test-negative.sh requires a nonzero exit.
  - Defence: The header says the program is accepted today; the golden requires rejection.
- **Claim** (X-comments-history-64, C4-false-comment, 3-4): 'is accepted today'
  - Evidence: .err.expected: effect not handled: Ffi
  - Defence: .err.expected shows Ffi does propagate.
- **Second judge** (remove, net 2, risk low): 'is accepted today' is false for a passing rejection test. State that a pure main calling an Ffi function is rejected.

## `examples/negative/handle_leak/handle_clause_missing_resume.kai`

### 1-6  net 4, risk low, false-comment
- **Claim** (P319-20, C4-false-comment, 1-6): Header says stage 2 emits C that cc rejects and points to a README that does not exist here.
  - Evidence: The golden is the typer's 'wrong arity' error. handle_leak/ has no README.
  - Defence: The cc-failure narrative and 'See README' are false: the typer rejects it and handle_leak/ has no README.
- **Claim** (X-comments-history-60, C4-false-comment, 3-6): Says C compiler trips; 'typer should reject'
  - Evidence: .err.expected: handler clause has wrong arity
  - Defence: .err.expected shows the typer rejects it; no line pinned.
- **Second judge** (remove, net 4, risk low): The typer now rejects this and there is no README. Keep that clauses are op(args, resume) -> body.

## `examples/negative/handle_leak/handle_clause_wrong_arity.kai`

### 1-5  net 3, risk low, false-comment
- **Claim** (P319-21, C4-false-comment, 1-5): Header says 'today the compiler emits ill-formed C'.
  - Evidence: The golden pins the typer's arity rejection.
  - Defence: 'Today the compiler emits ill-formed C' is false. Keep the one-line statement of the arity rule.
- **Claim** (X-comments-history-59, C4-false-comment, 4-5): 'today the compiler emits ill-formed C'
  - Evidence: .err.expected shows the arity diagnostic
  - Defence: .err.expected shows the arity diagnostic and pins no line number.
- **Second judge** (remove, net 3, risk low): 'today the compiler emits ill-formed C' is false. Keep that a clause arity mismatch is rejected.

## `examples/negative/handle_leak/handle_partial_with_other_effect.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P319-22, C4-false-comment, 1-4): Header says stage 2 compiles this cleanly today and says 'See README'.
  - Evidence: The golden is 'effect not handled: Log'. There is no README in handle_leak/.
  - Defence: 'Compiles cleanly today' is false. Keep the residual-label rule.
- **Second judge** (remove, net 2, risk low): Ran kai 0.210.2: it rejects with 'effect not handled: Log', so 'stage 2 compiles cleanly' is false. Keep that only Io is handled, so Log.trace must be rejected in pure main.

## `examples/negative/handle_leak/handle_unknown_op.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P319-24, C4-false-comment, 1-4): Header says print_io is not declared on Io. It is declared (lines 6-8); the fault is the handler head `NotAnEffect`.
  - Evidence: kai check reports 'unknown effect in `with`: `NotAnEffect`' first. The golden matches the second, cascaded 'unknown op' line, so no unknown op on a real effect is tested here.
  - Defence: Ran kai check: the first error is unknown effect NotAnEffect, and Io does declare print_io, so the header is wrong.
- **Second judge** (remove, net 2, risk low): print_io is declared on Io. The errors are the undeclared effect NotAnEffect and, as a result, an unknown op on it. Rewrite to say so.

## `examples/negative/handle_leak/main_row_user_effect.kai`

### 1-8  net 4, risk low, false-comment
- **Claim** (P319-25, C4-false-comment, 1-8): Header says the compiler accepts this and the binary segfaults.
  - Evidence: The golden is '`main` declares effect `Net` but no default handler is installed for it'.
  - Defence: The accept-and-segfault claim is false. Keep the rule that a user effect in main's row has no default handler.
- **Claim** (X-comments-history-61, C4-false-comment, 5-8): 'compiler accepts; binary segfaults'
  - Evidence: .err.expected: no default handler installed
  - Defence: .err.expected rejects the program; keep the rule that main cannot carry an unhandled user effect.
- **Second judge** (remove, net 6, risk low): The compiler now rejects it ('no default handler is installed'). Keep that a user effect in main's row with no handler must be rejected.

## `examples/negative/modules/duplicate_axiom_decl.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P319-32, C2-history, 1-7): Issue number and narration of how register_one used to shadow.
  - Evidence: '`register_one` previously prepended the second axiom into the env blindly'.
  - Defence: Issue number and past register_one behaviour; the rejection rule fits in the first lines.
- **Second judge** (remove, net 5, risk low): Issue number and past register_one behaviour. Keep one or two lines: a duplicate axiom is rejected, not shadowed. The golden matches only the message's first line.

## `examples/negative/modules/duplicate_const_decl.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P319-33, C2-history, 1-6): Issue number and past register_one behaviour.
  - Evidence: 'previously prepended the second const into the env blindly'.
  - Defence: Issue number and history only.
- **Second judge** (remove, net 4, risk low): Issue number and old shadowing narrative. Keep the one-line contract.

## `examples/negative/modules/duplicate_effect_decl.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P319-34, C2-history, 1-7): Issue number and past register_one behaviour.
  - Evidence: '`register_one` previously prepended the second effect'.
  - Defence: Issue number and history only.
- **Second judge** (remove, net 5, risk low): Issue number, cross-references and past behaviour. Keep the one-line contract.

## `examples/negative/modules/duplicate_fn_decl.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P319-35, C2-history, 1-5): Issue numbers, lane name and fixture relocation history.
  - Evidence: 'Closed by the #538 lane (shapes 2 + 3); was previously a silent_contract/ fixture.'
  - Defence: Lane name and relocation history.
- **Second judge** (remove, net 3, risk low): Issue number, lane name and relocation history. Keep the contract.

## `examples/negative/modules/duplicate_type_decl.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P319-36, C2-history, 1-5): Issue numbers and fix history.
  - Evidence: 'silent for nominal `type` in #518 and got fixed; we lock the contract'.
  - Defence: Issue numbers and fix history.
- **Second judge** (remove, net 3, risk low): Issue numbers and fix history. Keep that a duplicate type is rejected, naming the earlier site.

## `examples/negative/modules/missing_import_no_use.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P319-37, C2-history, 1-7): Describes the pre-fix loader behaviour.
  - Evidence: 'Pre-#538 the loader emitted ... and exited 0'.
  - Defence: Pre-fix narrative. Keep the invariant that any import-resolution failure aborts even if the body type-checks.
- **Second judge** (remove, net 4, risk low): Pre-fix loader narrative. Keep that a failed import must exit non-zero even when nothing references it.

## `examples/negative/mutable/mutable_op_no_handler_or_row.kai`

### 1-6  net 3, risk low, false-comment
- **Claim** (P319-26, C4-false-comment, 1-6): Header says 'Stage 2 accepts. See README.'
  - Evidence: The golden is 'effect not handled: Mutable'. mutable/ has no README.
  - Defence: 'Stage 2 accepts. See README.' is false.
- **Claim** (X-comments-history-66, C4-false-comment, 5-6): 'Stage 2 accepts. See README.'
  - Evidence: .err.expected: effect not handled: Mutable
  - Defence: .err.expected rejects the program.
- **Second judge** (remove, net 4, risk low): 'Stage 2 accepts' contradicts the enforced .err.expected golden, and the audit tag is history. Keep the Mutable rule.

## `examples/negative/mutable/mutable_param_write_pure_row.kai`

### 1-5  net 3, risk low, false-comment
- **Claim** (P319-28, C4-false-comment, 1-5): Header says the pure-row write is silently accepted today (moot if the file goes as a duplicate).
  - Evidence: The golden is 'effect not handled: Mutable'.
  - Defence: 'Silently accepted today' is false.
- **Second judge** (remove, net 3, risk low): 'Silently accepted today' is stale for an enforced negative fixture. Keep that writing through a parameter Array requires Mutable.

## `examples/negative/mutable/mutable_through_field.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P319-27, C4-false-comment, 1-4): Header says 'yet the typer accepts'. It also carries issue numbers.
  - Evidence: The golden is 'effect not handled: Mutable' and the runner requires rejection.
  - Defence: 'The typer accepts' is false. Keep the field-origin mutation rule.
- **Second judge** (remove, net 2, risk low): 'The typer accepts' is stale given the golden, and it carries issue numbers. Keep the rule about arrays read from a record field.

## `examples/negative/mutable/param_hashmap_get_no_row.kai`

### 8-17  net 7, risk low, history-comment
- **Claim** (P319-38, C2-history, 8-17): Narrates the old all_demands_local hole and its fix.
  - Evidence: 'was not ... so the qualified module call fell to `_ -> true` ... The fix treats'. The durable rule is in lines 1-7.
  - Defence: History of all_demands_local; lines 1-7 carry the rule. The claimed range 9-16 would leave 'time.' dangling.
- **Second judge** (remove, net 7, risk low): Lines 1-7 already state the contract. Cut the old-bug story to a short trap: the qualified callee is an EModCall, and its Mutable demand must not be masked as local.

## `examples/negative/mutable/param_hashmap_index_no_row.kai`

### 9-21  net 10, risk low, history-comment
- **Claim** (P319-39, C2-history, 9-21): 'Before the fix' narrative about the masking pass and the segfault.
  - Evidence: Lines 1-8 already state the current invariant.
  - Defence: Before-the-fix narrative. Lines 1-8 say the dispatched Mutable demand can never be masked.
- **Second judge** (remove, net 10, risk low): 'Before the fix' narrative. Keep the trap: m[key] desugars to a qualified EModCall, and Mutable demand through effect dispatch is never masked.

## `examples/negative/mutable/param_ref_write_no_row.kai`

### 7-17  net 9, risk low, history-comment
- **Claim** (P319-40, C2-history, 7-17): 'Before the fix' narrative about is_mutable_array_write_name.
  - Evidence: Lines 1-6 already state the rule.
  - Defence: Before-the-fix narrative; lines 1-6 state the rule.
- **Second judge** (remove, net 9, risk low): 'Before the fix' narrative. Keep that Mutable.ref_set on a parameter Ref is a non-local write demand.

## `examples/negative/parser_syntax/kind_unknown_theory.kai`

### 2-3  net 1, risk low, false-comment
- **Claim** (P319-30, C4-false-comment, 2-3): Says the only assembled theory is AbelianGroup.
  - Evidence: stdlib/core/kinds.kai also assembles Module, Semilattice and Composition. kinds/module_habitant_product.kai declares `kind Fiat : Module`.
  - Defence: stdlib/core/kinds.kai also declares Semilattice and Composition theories and kinds over them.
- **Second judge** (remove, net 1, risk low): is_known_theory also accepts Module, Composition, Semilattice and builtin theories. Say only that the catalog is closed and unknown names are rejected at parse time.

## `examples/negative/parser_syntax/parse_effect_bad_no_ret.kai`

### 6-6  net 1, risk low, false-comment
- **Claim** (P319-29, C4-false-comment, 6-6): 'Tested in test-effects-parse-fail (Makefile)' names a target that does not exist.
  - Evidence: grep for test-effects-parse-fail in the Makefiles, tools and .github finds nothing. test-negative.sh runs the fixture.
  - Defence: A tree-wide grep finds test-effects-parse-fail only in this comment.
- **Claim** (X-comments-history-69, C4-false-comment, 6-6): 'Tested in test-effects-parse-fail (Makefile)'
  - Evidence: no such target; .err.expected pins line 10
  - Defence: test-effects-parse-fail does not exist; .err.expected pins line 10, so it must be updated if the line goes.
- **Second judge** (remove, net 1, risk low): No test-effects-parse-fail target was found. The golden cites line 10:1 below, but the harness matches only its first line.

## `examples/negative/parser_syntax/row_arg_leading_var.kai`

### 1-7  net 1, risk low, history-comment
- **Claim** (P319-44, C2-history, 1-7): Issue number and the old panic.
  - Evidence: '(which previously paniced with an out-of-range array index)'.
  - Defence: Issue number and past panic. The unbound-row-variable reason should stay.
- **Second judge** (remove, net 2, risk low): Drop the issue number and old panic. Keep that a row variable may only be last, so it cannot lead a compound row argument.

## `examples/negative/patterns/underscore_as_ctor_arg.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P319-42, C2-history, 1-4): Past zero-payload behaviour plus commentary about grep.
  - Evidence: 'built the value with a zero payload instead of being rejected ... this is the shape that lets a wrong `_` land'.
  - Defence: Past behaviour and grep commentary. The only rule is that `_` is not a constructor argument.
- **Second judge** (remove, net 2, risk low): Past behaviour and grep commentary. Keep that '_' as a constructor argument must be rejected, not build a zero payload.

## `examples/negative/pub_enforcement/violation_transitive/leaf.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P319-94, C2-history, 1-5): Issue number #565 and 'must not regress' narration.
  - Evidence: grep
  - Defence: Issue number and 'must not regress' narration. Keep the rule that the offending module reported is leaf, not mid.
- **Second judge** (remove, net 2, risk low): Issue number and 'must not regress' wording. Keep that the diagnostic names leaf, not mid.

## `examples/negative/silent_contract/program_name_no_row.kai`

### 1-8  net 2, risk low, history-comment
- **Claim** (P319-95, C2-history, 1-8): Issue number and a dated audit reference with reviewer names.
  - Evidence: '#520 audit, category 9' and 'noted in the 2026-05-12 Linus + Eric audit'.
  - Defence: Issue number and dated audit with reviewer names. The header's premise also contradicts stdlib/os/args.kai, which says program_name deliberately carries no row.
- **Second judge** (remove, net 6, risk low): Issue number and dated audit with reviewer names. Still compiles cleanly (checked), so keep the gap statement and the README pointer.

## `examples/negative/silent_contract/spawn_qualified_no_row.kai`

### 1-7  net 1, risk low, history-comment
- **Claim** (P319-96, C2-history, 1-7): Issue numbers (#520, #531 family) and audit category.
  - Evidence: grep
  - Defence: Issue numbers and audit category. The premise is also wrong: an unannotated root main gets the implicit entry row (see B1).
- **Second judge** (remove, net 5, risk low): Issue numbers. It also says 'a fn', but the README says only main accepts the call. Keep that corrected gap and the README pointer.

## `examples/negative/subsumption/row_mismatch_higher_order.kai`

### 1-8  net 5, risk low, history-comment
- **Claim** (P322-14, C2-history, 1-8): `m7a #2 functional test` plan label, followed by a walk through unify_row and bind_row_tails internals.
  - Evidence: Lane label plus implementation narration. The durable fact is that a `/ Fail` function cannot fill a `/ Io` slot.
  - Defence: Plan label and unify_row/bind_row_tails narration. Keep that a `/ Fail` function cannot fill a `/ Io` slot.
- **Second judge** (remove, net 6, risk low): Plan label and a walk through unifier internals. Keep one line: a Fail row where an Io row is expected is rejected.

## `examples/negative/type_name_collision/duplicate_type_decl.kai`

### 1-5  net 3, risk low, history-comment
- **Claim** (P322-11, C2-history, 1-5): #518 tag and narrative about how stage 2 used to accept the duplicate and pick a definition non-deterministically.
  - Evidence: Past behaviour. Only `declaring the same type name twice in one module is rejected at the second decl` describes the present.
  - Defence: Tag and past-behaviour narrative. Keep 'declaring the same type name twice in one module is rejected at the second decl'.
- **Second judge** (remove, net 3, risk low): Issue number and story of the old nondeterminism. Keep the contract.

## `examples/numeric/complex_div_operator.kai`

### 1-3  net 1, risk low, history-comment
- **Claim** (P322-19, C2-history, 1-3): `The Div[Real] mixed form already existed; this closes the homogeneous gap.`
  - Evidence: Change narrative, not a description of the program.
  - Defence: 'Already existed; this closes the gap' is change narrative. Keep that this covers the homogeneous Complex/Complex `impl Div`.
- **Second judge** (remove, net 1, risk low): The 'closes the homogeneous gap' sentence is change history.

## `examples/numeric/ffi_fixed_honest.kai`

### 1-8  net 1, risk low, history-comment
- **Claim** (P322-15, C2-history, 1-8): `numeric lane A` and `instead of the legacy lie where the kaikai side stayed a 64-bit Int`.
  - Evidence: Lane name and description of removed behaviour.
  - Defence: Drop 'numeric lane A' and the 'legacy lie' clause. Keep the exact C widths, why the UInt32 and UInt64 sums are chosen, and the shim link.
- **Second judge** (remove, net 2, risk low): Drop the lane label and 'legacy lie'. Keep the exact C widths, the zext and unsigned cases, and the shim link.

## `examples/oracle/lane1/adversary.kai`

### 1-12  net 6, risk low, history-comment
- **Claim** (P323-1, C2-history, 1-12): `#962 Lane 3 / Lane 1` labels, `Pre-cut` history and revert-the-cut narrative.
  - Evidence: Issue and lane ids. Only the one-atom difference from benign.kai and the leak it detects need to stay; tools/independence-oracle.sh already documents the method.
  - Defence: Issue and lane ids plus history; the method is documented in tools/independence-oracle.sh. Keep that it differs from benign.kai by exactly the fn name, and that the root `tag` must not change lib's typed-core dump.
- **Second judge** (remove, net 6, risk low): Lane labels and pre-cut story. Keep that the root `tag` must not leak into lib's typing env and that it differs from benign only by name.

## `examples/oracle/lane1/benign.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P323-2, C2-history, 1-7): `#962 Lane 3` label and `root_fns cut` narrative.
  - Evidence: Issue and lane ids in the header.
  - Defence: Lane ids. Keep that this is the reference dump and `tagx` collides with nothing.
- **Second judge** (remove, net 3, risk low): Lane label and cut narrative. Keep that this is the reference core dump and differs only by the name tagx.

## `examples/oracle/lane1/lib/lib.kai`

### 1-16  net 11, risk low, bloated-comment
- **Claim** (P323-3, C3-bloat, 1-16): A 16-line essay on a module with a one-line function, with #962, lane labels and pre-cut/reverted narrative.
  - Evidence: The durable facts: the bare tag("hi") must resolve to tag_str.tag, and a root `tag` must not affect this module.
  - Defence: The private header needs no essay; the dump compares core and imported decls, not comments. Keep that bare tag("hi") must narrow to tag_str.tag and that a root `tag` must be invisible here.
- **Second judge** (remove, net 11, risk low): Keep about five lines: bare tag("hi") must narrow to tag_str, and root_fns must stay empty for imported modules so the two dumps match.

## `examples/oracle/lane1/lib/tag_int.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P323-4, C2-history, 1-5): `#962 Lane 3, Lane 1` header tag and repeated explanation of the narrowing already given in lib.kai.
  - Evidence: Issue and lane ids.
  - Defence: Lane ids and repetition of lib.kai. Keep that this is the second narrowing candidate. The #[doc] on the pub fn stays.
- **Second judge** (remove, net 3, risk low): Lane header and a repeat of lib.kai. The #[doc] on the pub fn already says it is a narrowing candidate.

## `examples/oracle/lane1/lib/tag_str.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P323-5, C2-history, 1-6): Same `#962 Lane 3` header and repeated narrowing explanation.
  - Evidence: Issue and lane ids.
  - Defence: Same as tag_int: keep one line on the String candidate and the #[doc].
- **Second judge** (remove, net 3, risk low): Lane header and repeated narrowing explanation; the #[doc] stays.

## `examples/oracle/lane2/adversary.kai`

### 1-15  net 8, risk low, history-comment
- **Claim** (P323-6, C2-history, 1-15): `#962 Lane 3 / Lane 2` labels with `Pre-cut` and revert-the-cut narrative.
  - Evidence: Issue and lane ids plus history. The durable fact is that a user protocol op named is_space must not rewrite core's bare is_space call.
  - Defence: Ids and history. Keep that a user protocol op is_space must not rewrite core's bare is_space calls, that failure shows as an exit asymmetry, and the one-name difference from benign.
- **Second judge** (remove, net 8, risk low): Lane labels and pre-cut story. Keep that the user protocol op must not capture core's bare is_space, and the one-name difference from benign.

## `examples/oracle/lane2/benign.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P323-7, C2-history, 1-6): `#962 Lane 3` label.
  - Evidence: Issue and lane ids.
  - Defence: Lane id. Keep that is_spacey collides with nothing and gives the reference dump.
- **Second judge** (remove, net 2, risk low): Lane label and repetition. Keep that this is the contamination-free reference with op is_spacey.

## `examples/oracle/lane4/file_a.kai`

### 1-10  net 4, risk low, history-comment
- **Claim** (P323-8, C2-history, 1-10): `#962 Lane 4` label and a gate description duplicated from tools/batch-isolation.sh.
  - Evidence: Issue and lane ids; the script header is the authoritative copy.
  - Defence: Lane ids; the gate description duplicates tools/batch-isolation.sh. Keep that the two `tag` signatures are deliberately incompatible and batch .c must equal standalone .c.
- **Second judge** (remove, net 4, risk low): Lane label and duplicated gate detail. Keep the isolation invariant: batch .c is byte-identical to standalone.

## `examples/oracle/lane4/file_b.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P323-9, C2-history, 1-6): `#962 Lane 4` label.
  - Evidence: Issue and lane ids.
  - Defence: Lane id. Keep the pointer to file_a and the intentional incompatibility.
- **Second judge** (remove, net 3, risk low): Lane label. Keep that it is the incompatible sibling of file_a and point there.

## `examples/packages/git_tag_alias/check.sh`

### 2-6  net 3, risk low, history-comment
- **Claim** (P324-1, C2-history, 2-6): `It once wrote an empty lock and left the build to fail ...; git/tag are now accepted aliases`.
  - Evidence: History narrative. The durable fact is that the `{ git, tag }` form is an alias of source/ref and must resolve.
  - Defence: History narrative. Keep that { git, tag } is an alias of source/ref and must not produce a silent zero-entry lock.
- **Second judge** (remove, net 3, risk low): Story of the former empty lock. Keep that git/tag aliases source/ref and must resolve end to end.

## `examples/packages/install_completions/check.sh`

### 29-31  net 1, risk low, false-comment
- **Claim** (P324-5, C4-false-comment, 29-31): The comment says `$4 is the extra manifest text` and refers to the layout `the issue describes`; mkpkg takes the extra text as $3 and has no $4.
  - Evidence: Line 40 interpolates $3, and every call passes three arguments.
  - Defence: False comment: mkpkg takes the extra manifest text as $3, all four calls pass three arguments, and there is no $4.
- **Second judge** (remove, net 1, risk low): mkpkg takes the extra manifest text as $3, not $4, and 'the issue describes' is an external reference.

## `examples/packages/library_report_modes/check.sh`

### 2-7  net 2, risk low, history-comment
- **Claim** (P324-7, C2-history, 2-7): `The failure shape this guards: the entry was resolved before the package's modules were, so a library died ...`.
  - Evidence: Past-bug narrative. What the script asserts is that typecheck and lint work on a package with no entry.
  - Defence: Past-bug narrative. Keep that a library with no entry must resolve its modules for typecheck and lint, and why fixtures are generated in a tmpdir.
- **Second judge** (remove, net 3, risk low): Failure story. Keep that a library with no entry is checked as a whole and that fixtures are generated in a tmpdir.

## `examples/packages/library_test_discovery/check.sh`

### 2-8  net 3, risk low, history-comment
- **Claim** (P325-12, C2-history, 2-8): Header narrates the previous failure ('the entry was resolved before discovery got a chance...'); line 108 adds 'the fix widens'.
  - Evidence: Past-tense bug story; the present contract is lines 2-3 plus the tmpdir note.
  - Defence: Past-tense bug story, which CLAUDE.md bans. Keep the contract (a package with no entry still runs its tests) and the tmpdir note. Also reword 'the fix widens' near line 108.
- **Second judge** (remove, net 3, risk low): Old failure narrative. Keep the contract and why the fixtures are generated.

### 21-23  net 3, risk low, bloated-comment
- **Claim** (P325-13, C3-bloat, 21-23): Three lines justifying the style of two one-line assertion helpers.
  - Evidence: saw()/missing() are self-evident; the comment holds no constraint.
  - Defence: The comment justifies the style of saw() and missing(), whose one-line bodies show their arguments. It holds no invariant.
- **Second judge** (remove, net 3, risk low): Justifies the style of two one-line helpers and states no trap.

## `examples/packages/orphan_check_bench_discovery/check.sh`

### 2-9  net 3, risk low, history-comment
- **Claim** (P325-15, C2-history, 2-9): Header describes the old bug ('never reached its runner ... printed 0/0').
  - Evidence: Past-tense narrative; current contract is the first sentence.
  - Defence: Past-tense narrative. Keep the check/bench discovery contract and the tmpdir note.
- **Second judge** (remove, net 3, risk low): Past-tense bug story. Keep the discovery contract, the false '0/0 passed' trap and the tmpdir note.

## `examples/packages/orphan_test_discovery/check.sh`

### 2-8  net 3, risk low, history-comment
- **Claim** (P325-14, C2-history, 2-8): Header describes the old silent-skip bug in past tense.
  - Evidence: 'The failure shape this guards: a test file ... was silently skipped'.
  - Defence: Past-tense description of the old silent skip. Keep that unimported *_test.kai files must run, and why fixtures are generated in a tmpdir.
- **Second judge** (remove, net 3, risk low): Past-tense silent-skip story. Keep the contract and the tmpdir note.

## `examples/packages/stale_cache_detect/check.sh`

### 2-12  net 3, risk low, history-comment
- **Claim** (P325-16, C2-history, 2-12): Header tells how a BSD awk regex once made the check fail open.
  - Evidence: Lines 7-10 are past tense; the durable fact is that exit status alone proves nothing and both assertions matter.
  - Defence: The awk story is history, and the lock walk now lives in cli_pkg.kai (needs_auto_install). Keep that this covers the stale-lock arm and that exit status alone proves nothing, so both assertions matter.
- **Second judge** (remove, net 3, risk low): Compress the story but keep the trap: an awk failure reads as 'cache fresh' and the build still succeeds, so both assertions are needed.

## `examples/packages/transitive_privacy/consumer/kai.toml`

### 7-10  net 2, risk low, history-comment
- **Claim** (P325-11, C2-history, 7-10): Comment carries plan wording and a pointer to an issue body ('Remove once ... see issue body §coverage'). Keep only the live limitation that kai-pkg does not walk transitive local-path deps.
  - Evidence: tools/kai-pkg/main.kai:904 still skips DepLocal in resolve_loop, so the limitation is true; the issue reference is unreadable from the file.
  - Defence: The limitation is live: in a scratch copy without the leaf line, `kai run .` fails with 'cannot open module leaf'. So the leaf dep and a short note stay. Only the 'Remove once ... see issue body' wording goes.
- **Second judge** (remove, net 2, risk low): Drop the issue-body pointer and plan wording. Keep that kai-pkg does not walk transitive local-path deps, so leaf is listed here.

## `examples/packages/unknown_dep_form/check.sh`

### 2-5  net 2, risk low, history-comment
- **Claim** (P325-17, C2-history, 2-5): History sentence about the former silent no-op.
  - Evidence: 'The silent no-op was what turned a manifest typo into a confusing failure'.
  - Defence: The sentence about the former silent no-op is history. Lines 2-3 already state the rule.
- **Second judge** (remove, net 2, risk low): History sentence about the former silent no-op. Keep that an unknown dep form fails loudly and never locks zero entries.

## `examples/perceus/array_borrow_read_1120.kai`

### 1-22  net 16, risk low, history-comment
- **Claim** (P325-25, C2-history, 1-22): Long header narrating the pre-fix RC tax, issue number and 'the lane retro'.
  - Evidence: 'used to pay', 'The fix marks', 'pinned in the lane retro'. Durable: array_get/array_length borrow the container; the gate bounds incref_total.
  - Defence: Pre-fix narrative and lane retro reference. Keep that array_get/array_length borrow the container and that the gate bounds incref_total.
- **Second judge** (remove, net 17, risk low): Keep about 5 lines: array_get/array_length borrow arg0; element escapes owned; output asserts the sum, RC gate checks container traffic.

## `examples/perceus/array_borrow_record_1120.kai`

### 1-12  net 6, risk low, history-comment
- **Claim** (P325-26, C2-history, 1-12): Issue number and narration of what the access 'no longer' does.
  - Evidence: 'no longer dups/decrefs the array per access', 'the issue leaves in place'.
  - Defence: Issue number and 'no longer' narration. Keep that a[i] borrows the container while the record element escapes with +1 and is dropped after the field read.
- **Second judge** (remove, net 7, risk low): Keep the container-borrowed, element-owned rule and the asserted sum (about 4 lines).

## `examples/perceus/array_read_loop_drop_1126.kai`

### 1-19  net 11, risk low, history-comment
- **Claim** (P325-27, C2-history, 1-19): Header narrates the pre-fix leak and 'The fix suppresses that dup'.
  - Evidence: Past-tense history plus issue numbers #1126/#1120.
  - Defence: History and issue numbers. Keep that the re-threaded array must be dropped at the base arm, and that workload binds the result with let so exit-liveness cannot mask a leak.
- **Second judge** (remove, net 12, risk low): Keep the trap: re-threaded container gets no dup and keeps the base-arm drop; the let in workload stops exit liveness masking the result; leaked is independent of N.

## `examples/perceus/array_read_loop_drop_int_1126.kai`

### 1-8  net 3, risk low, history-comment
- **Claim** (P325-28, C2-history, 1-8): 'the leak was the ARRAY itself ... the fix reclaims' history with issue number.
  - Evidence: Past-tense narrative.
  - Defence: Past-tense leak story. Keep that this is the unboxed Int variant and the gate checks the array itself is freed.
- **Second judge** (remove, net 4, risk low): Keep: Int variant, only the array itself can leak (bounded); Makefile checks it is freed.

## `examples/perceus/balance_token_donation_1104.kai`

### 1-15  net 7, risk low, history-comment
- **Claim** (P325-24, C2-history, 1-15): Header with issue number, 'Lane 1' and before/after alloc history.
  - Evidence: The Makefile gate comment already records the thresholds; the durable fact is that the arm token is donated across balance_left/right and sequential keys force rotations.
  - Defence: Issue number, lane name and alloc history. Keep that the arm token is donated across balance_left/right and that sequential keys force rotations.
- **Second judge** (remove, net 8, risk low): Keep the donation mechanism, why keys are sequential and the gate threshold (<=1.5 allocs per insert, no freed tokens).

## `examples/perceus/bang_operand_use_scan_2032.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P325-29, C2-history, 1-6): Narrates the former emitter bug in past tense.
  - Evidence: 'had no arm for the propagation node ... was freed ... came back corrupted'.
  - Defence: Narrates the old emitter bug. Keep the trap: a let binder read only inside the operand of `!` must not be treated as unused.
- **Second judge** (remove, net 3, risk low): State as invariant: the use scan must see a read inside '!', else the cell is freed and recycled while in use.

## `examples/perceus/binder_raw_call_arg_1160.kai`

### 1-8  net 2, risk low, history-comment
- **Claim** (P328-11, C2-history, 1-8): Plan and issue narration: "De-opaque stage 4 increment", #1160, #1156 permit, "now takes the raw verdict". Line 23 repeats "the new permit shape ... #1156 border".
  - Evidence: Repo rule bans issue numbers and narrative. The durable fact is which arm shapes and even keys are exercised.
  - Defence: Stage label and issue numbers, banned by CLAUDE.md:130; line 23 repeats them. Keep the arm shapes, the boxed sibling arm and the reason keys are EVEN.
- **Second judge** (remove, net 3, risk low): Drop stage and issue narration; keep the shape, the sibling boxed arm and why keys are even.

## `examples/perceus/block_let_move_last_1902.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P328-12, C2-history, 1-6): Past-bug narration ("never entered the move set", "was orphaned", "now covers block lets").
  - Evidence: Only the invariant is durable: a block-let read in a consuming slot moves the ref.
  - Defence: Past-bug narration. Keep the invariant: a block-let (not a pattern binder) read once in a consuming slot moves its ref, so the loop stays flat.
- **Second judge** (remove, net 3, risk low): Keep: a block let consumed once must be in the move set or it leaks each iteration.

## `examples/perceus/block_let_unused_alias.kai`

### 1-4  net 1, risk low, false-comment
- **Claim** (P328-10, C4-false-comment, 1-4): It describes the fixed leak as current behaviour ("neither side pays and the aliased structure leaks"); lines 16-18 repeat "the list is never freed". The companion block_let_unused_value header says perceus pays at block exit.
  - Evidence: The fixture is gated by test-perceus-block-let-unused-alias (stage2/Makefile:7236-7246) and the rc-leak pins, which hold it leak-free.
  - Defence: The leak wording is in present tense, but the fixture is pinned 0:0 in rc-leak and gated by Makefile:7236 and gate-variants:173/175. Reword lines 1-6 and 16-18 as the invariant: an alias rhs needs exactly one payer. Keep the description of the three cases.
- **Second judge** (remove, net 1, risk low): The header presents a fixed leak as current; gate variants pin it as leak-free. Rewrite as the invariant, keeping the guard-case sentence.

## `examples/perceus/bootstrap_no_builtin_nullary_seed_1219.kai`

### 1-7  net 1, risk low, history-comment
- **Claim** (P328-13, C2-history, 1-7): "Pre-fix the C bootstrap minted 6 immortal singletons..." narration.
  - Evidence: Lines 1-5 already state the current contract.
  - Defence: Only the 'Pre-fix ... 6 immortal singletons' sentence on lines 6-7 is history. The rest states the current contract.
- **Second judge** (remove, net 2, risk low): Drop the pre-fix sentence; the zero-variant-bootstrap invariant stays.

## `examples/perceus/borrow_descent_1127.kai`

### 1-15  net 7, risk low, history-comment
- **Claim** (P328-14, C2-history, 1-15): Issue number and comparison with the old conservative rule and "owned convention" costs.
  - Evidence: The durable facts are that `t` is inferred borrowed through self-calls and that the gate bounds incref_total.
  - Defence: Issue number and old-rule comparison. Keep: non-pub lookup infers `t` borrowed through self-calls with no annotation, and the gate bounds incref_total.
- **Second judge** (remove, net 8, risk low): Keep: non-pub lookup infers borrow via borrow-through; gate bounds incref_total.

## `examples/perceus/borrow_modular_escape_1131.kai`

### 1-17  net 10, risk low, false-comment
- **Claim** (P328-8, C4-false-comment, 1-17): It says the modular compiler compiles this fixture in `test-modular-selfhost`. That target compiles portfolio.kai; the one that compiles this file is test-perceus-1131-modular-escape. The rest is a history essay with an issue number.
  - Evidence: stage2/Makefile:11170 (test-modular-selfhost) uses ../examples/portfolio/portfolio.kai; line 7043 (test-perceus-1131-modular-escape) uses this fixture.
  - Defence: test-modular-selfhost (Makefile:11170) compiles portfolio.kai; this file is compiled by test-perceus-1131-modular-escape (7043). Keep the trigger: derive(Show) over a unit-typed field hits inspect-then-escape, visible only under the modular compiler.
- **Second judge** (remove, net 11, risk low): Names the wrong target. Keep the trap (escaping child of a borrowed scrutinee refuses the borrow; derive Show plus unit field triggers it).

## `examples/perceus/borrow_move_match_scrutinee_tail_1681.kai`

### 1-16  net 8, risk low, history-comment
- **Claim** (P328-15, C2-history, 1-16): Issue number and a bug post-mortem ("tail-scan ... skipped its SCRUTINEE ... went unseen").
  - Evidence: The durable rule is that a borrow-move param consumed in a base tail's match scrutinee keeps its dup.
  - Defence: Issue number and post-mortem. Keep the rule (a borrow-move param consumed in a base tail's scrutinee keeps its dup) and that the recycled cell makes it visible without a sanitizer.
- **Second judge** (remove, net 9, risk low): Keep: the tail scan must include the match scrutinee or the ref is released twice; the recycled cell makes it visible and the golden pins both results.

## `examples/perceus/borrow_slot_nested_arg_1295.kai`

### 1-14  net 8, risk low, false-comment
- **Claim** (P328-9, C4-false-comment, 1-14): It says `keep_by_mo` mirrors the compiler's `decls_of_origin_loop`, which does not exist. The block is also crash history with an issue number.
  - Evidence: git grep -w decls_of_origin_loop matches only this fixture.
  - Defence: git grep -w decls_of_origin_loop matches only this comment. Keep the invariant (the slot-0 discount is sound only for a bare var) and why the payloads are heap strings (so ASAN sees the over-free).
- **Second judge** (remove, net 8, risk low): Cites a nonexistent function. Keep: the borrowed-slot discount applies only to a bare var; the string payload makes over-free visible under ASAN.

## `examples/perceus/borrow_stdlib_hof_1127.kai`

### 1-11  net 6, risk low, false-comment
- **Claim** (P328-7, C4-false-comment, 1-11): False claim that `list.map` and `list.filter` annotate their closure with `^` and delegate to an owned private loop. Only foldl does; map and filter are owned runtime externs. The block also narrates history ("now ACTIVE", issue number).
  - Evidence: stdlib/core/list.kai:456,459 declare map and filter as extern "kai" with no `^`; line 467 foldl has `^f`. kai_core_map and kai_core_filter decref the closure.
  - Defence: list.kai:456 and 459 declare map and filter as runtime externs with no `^` and no private loop; only foldl (line 467) has `^f`. The header also carries an issue number. No pin or baseline references line numbers or lam_* symbols of this file.
- **Second judge** (remove, net 7, risk low): Only foldl takes ^f; map and filter are runtime externs. Keep a short accurate description.

## `examples/perceus/borrowed_match_str_payload_1315.kai`

### 1-7  net 1, risk low, history-comment
- **Claim** (P328-16, C2-history, 1-7): "Before the fix each was missing: the whole chain leaked linearly." The list_payload twin similarly says "the gate must fail on a str-only fix" (lines 3-4).
  - Evidence: Narrates a past fix.
  - Defence: Only the 'Before the fix' sentence is history. Keep the fresh non-interned string requirement. The list twin's 'must fail on a str-only fix' line explains why both payload types exist and should stay.
- **Second judge** (remove, net 1, risk low): Drop the 'Before the fix' sentence; keep the two required releases and why payloads are not interned.

## `examples/perceus/branch_aware_dup.kai`

### 1-18  net 12, risk low, history-comment
- **Claim** (P329-5, C2-history, 1-18): Issue number, before/after-fix narration and a "Phase 3" plan label.
  - Evidence: The durable fact fits in a few lines: uses in mutually exclusive arms count as max, not sum.
  - Defence: Issue number, before/after narration and a phase label. Keep: exclusive arms count as max, not sum, and heap args are required.
- **Second judge** (remove, net 13, risk low): Keep: use counts take the max over exclusive arms, so one read per path needs no dup.

## `examples/perceus/builtin_value_borrowed_arg.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P329-2, C4-false-comment, 1-4): Claims builtins passed by value become fresh closures in borrowed slots, so each round would keep one closure per argument. They are immortal static closures, and map and flat_map consume their function. Only max_by borrows.
  - Evidence: Emitted round() uses kaix_static_closure for list_reverse, int_to_string and string_length (rc=INT32_MAX). kai_core_map decrefs f. list.kai:312 max_by has `^key`; map and flat_map are externs without `^`.
  - Defence: Partly false. The builtins are static closures, not fresh ones, and kai_core_map/flat_map consume their function. The max_by borrow and its caller KD are real. Rewrite to match.
- **Second judge** (remove, net 2, risk low): Builtin values are not fresh closures that need a caller release; only max_by borrows. Replace with a short accurate note.

## `examples/perceus/closure_lifecycle_298.kai`

### 1-37  net 30, risk low, false-comment
- **Claim** (P329-1, C4-false-comment, 1-37): A 37-line history essay that names runtime helpers that no longer exist (kai_prelude_map, _filter, _flat_map and others) and their incref/decref behaviour, plus stage0 emit details and self-compile leak percentages.
  - Evidence: git grep for kai_prelude_map and kai_prelude_flat_map finds nothing in stage0 or stage2; only docs and two examples mention them. map is now kai_core_map.
  - Defence: git grep finds no kai_prelude_map/_filter/_flat_map in stage0-2, and the block is pre/post-fix history with leak percentages. The fixture itself is needed (Makefile:10439, gate-variants:490, named in fnreg.kai:188), and its four cases are already labelled inline.
- **Second judge** (remove, net 30, risk low): Names runtime helpers that are gone. Keep one invariant (apply consumes the closure) and the four shapes in brief.

## `examples/perceus/closure_temp_borrowed_hof_1355.kai`

### 1-6  net 2, risk low, false-comment
- **Claim** (P329-3, C4-false-comment, 1-6): Says the map pipe puts the closure in the HOF's borrowed slot and the caller must drop it. map is a runtime extern that consumes it, and the caller emits no drop. The test still catches a runtime closure leak but not the caller-drop path.
  - Evidence: Emitted wave(): `t3 = kaix_closure(...); t4 = kaix_core_map(t2, t3)` with no KD(t3). kai_core_map ends with `kai_decref(f)` (core_collections.h:859).
  - Defence: Emitted wave() has kaix_closure then kaix_core_map with no caller drop, and kai_core_map decrefs f. The non-capturing twin also does not specialise away: it is a static closure passed to kaix_core_map. Comment only; keep the fixture, which allocates a real closure per wave (Makefile:8283, gate-variants:333/337). Makefile comment repeats the claim.
- **Second judge** (remove, net 2, risk low): map consumes its closure, so the caller-drop claim is wrong. Keep: captured lambda temp must not leak; non-capturing twin specialises.

## `examples/perceus/collect_ground_1208.kai`

### 1-8  net 3, risk low, history-comment
- **Claim** (P329-7, C2-history, 1-8): Issue number and before/after wording around return-only tparam grounding.
  - Evidence: The gate description is durable; "now" and "is gone" are not.
  - Defence: Issue number and now/is-gone wording. Keep the return-only tparam grounding and the call_ind/value gates. The greps at Makefile:6490 match symbol names, not line numbers.
- **Second judge** (remove, net 3, risk low): Keep: return-only tparam grounded from the call site; structural gate wants zero call_ind and value gate checks the sum.

## `examples/perceus/collect_multiread_1208.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P329-6, C2-history, 1-7): Issue number and "Relaxing the closure-spec return-only gate lets..." change narration. collect_ground_1208.kai:1-8 has the same kind ("now grounds b", "is gone").
  - Evidence: Describes how the code changed. The bind-once requirement is the durable part.
  - Defence: Issue number and change narration. Keep: a multi-read parameter is bound once, else it is dropped per read, and every field must round-trip. The recipe at Makefile:6517 has no line-dependent pattern.
- **Second judge** (remove, net 3, risk low): Keep the trap: a multiply-read boxed param must be let-bound in the beta-reducer or it is dropped once per read.

## `examples/perceus/cons_reuse_embed_unique_1025.kai`

### 1-19  net 11, risk low, history-comment
- **Claim** (P329-9, C2-history, 1-19): Issue number and crash post-mortem (old single-body reuse, "crashed pre-fix", self-host error).
  - Evidence: Durable: the unique branch borrows the direct slots and the shared branch dups them.
  - Defence: Issue number and crash post-mortem. Keep: f may reuse d in place, the unique branch borrows the direct slots, the shared branch dups them, and the result must be read.
- **Second judge** (remove, net 12, risk low): Keep the dual-branch ownership rule (unique borrows and stores raw; shared dups and allocates) and that the result must be read afterwards.

## `examples/perceus/cons_reuse_shared_donor_1025.kai`

### 1-21  net 13, risk low, history-comment
- **Claim** (P329-10, C2-history, 1-21): Issue number and post-mortem of the missing cons increfs.
  - Evidence: Durable: a shared donor must incref borrowed children, and the three trigger conditions.
  - Defence: Issue number and post-mortem. Keep the three trigger conditions and that a shared donor must incref borrowed children.
- **Second judge** (remove, net 13, risk low): Keep: shared cons reuse must incref kept children; the three trigger conditions; native matches C.

## `examples/perceus/double_match_same_variant.kai`

### 1-25  net 18, risk low, history-comment
- **Claim** (P330-4, C2-history, 1-25): Issue numbers (#703, #304, #297), root cause, fix description and backend history.
  - Evidence: Durable: two matches on a boxed local inside a raw-signature fn need dups, and the payload must be non-immortal.
  - Defence: Issue numbers, root cause and backend history. Keep the non-immortal payload and non-tail `let _` requirements. Line numbers are not pinned anywhere I checked (rc-detector-corpus uses the name only).
- **Second judge** (remove, net 18, risk low): Keep: UFn bodies still need dups for boxed locals; payload must be non-immortal and reads non-tail.

## `examples/perceus/enum_slot_repr.kai`

### 1-17  net 5, risk low, history-comment
- **Claim** (P330-3, C2-history, 1-17): Issue follow-up label and "the soundness gate asu called for" (a review conversation).
  - Evidence: The representation and the extract-path hazard are the durable content.
  - Defence: Issue label and review-conversation reference. Keep the slot representation, the extract-path re-intern hazard and the ASAN note.
- **Second judge** (remove, net 5, risk low): Drop the issue follow-up and review-conversation wording; keep the slot representation and the UAF hazard on extraction.

### 51-52  net 1, risk low, false-comment
- **Claim** (P330-2, C4-false-comment, 51-52): Claims same_color exercises kai_op_eq on the i64 slot comparison path. It only uses nested matches and never `==`.
  - Evidence: Lines 53-63 are two nested match expressions; no == on Color appears in the file.
  - Defence: No `==` on Color anywhere; same_color is nested matches, so the kai_op_eq claim is false. A one-line description of comparing extracted enum values can stay.
- **Second judge** (remove, net 2, risk low): same_color uses nested matches and never ==; the function needs no comment.

## `examples/perceus/filter_heap_bounded_817.kai`

### 1-25  net 17, risk low, false-comment
- **Claim** (P330-1, C4-false-comment, 1-25): Attributes the protection to the `filter_loop` arm-binder move in perceus and to lambda-param work deferred to another lane. filter_loop no longer exists and `|?` calls the runtime kai_core_filter, so the fixture now guards only the runtime filter's leak behaviour. Also an issue number and a lane doc reference.
  - Evidence: grep filter_loop finds nothing in stdlib/core/list.kai. Emitted count_words is string__split, then kaix_core_filter with a static closure, then list length.
  - Defence: list.filter_loop is gone (vec.kai has an unrelated one), and `|?` emits kaix_core_filter. The lane-doc reference and the lambda-param deferral are stale. Keep that heap elements over 5000 iterations must leave leaked bounded (Makefile:6177).
- **Second judge** (remove, net 18, risk low): filter_loop no longer exists. Keep: filtering heap elements must keep leaked bounded, built without KAI_TRACE_RC by the named gate.

## `examples/perceus/gap3_balance_minimal.kai`

### 1-12  net 7, risk low, false-comment
- **Claim** (P330-6, C4-false-comment, 1-12): Says the outer arm extracts four fields (ll, lk, lv, lr), but Node has three fields and there is no `lv`. The rest is issue and pre/post-fix narration.
  - Evidence: Line 14 `type T = Leaf | Node(T, Int, T)`; the pattern is Node(ll, lk, lr).
  - Defence: Node has three fields and there is no `lv`. The rest is issue and pre/post-fix narration. Keep that it is the LL rotation shape where nested rebuilds must balance.
- **Second judge** (remove, net 8, risk low): Node has three fields, not four. Keep: LL rotation with multi-read arm binders must not leak; live_peak bounded.

## `examples/perceus/gap3_tail_rebuild_record.kai`

### 1-6  net 3, risk low, false-comment
- **Claim** (P330-5, C4-false-comment, 1-6): Says it is a record-style payload variant of the variant fixture. `Pair = P(Int, Int)` is a positional variant, not a record. The extracted Ints are unboxed, so the described incref leak does not arise here. Also issue and pre/post-fix narration.
  - Evidence: Line 8 `type Pair = P(Int, Int)`; no record type or record pattern in the file.
  - Defence: `P(Int, Int)` is a positional variant with unboxed Ints, not a record, and `p` is read once, so no multi-use heap binder exists. Keep the fixture (issue350 group); fix the header.
- **Second judge** (remove, net 4, risk low): Payload is positional, not a record. Reduce to a short line on multi-use binders in a tail rebuild.

## `examples/perceus/gap3_tail_rebuild_variant.kai`

### 1-22  net 16, risk low, history-comment
- **Claim** (P330-7, C2-history, 1-22): Issue numbers, pre-fix and post-fix descriptions of the implementation, and benchmark hit counts.
  - Evidence: Durable: a multi-read arm binder needs an exit drop.
  - Defence: Issue numbers, implementation history and benchmark counts. Keep: a multi-read arm binder needs an exit drop.
- **Second judge** (remove, net 16, risk low): Keep: a multi-use arm binder gets an exit drop (not on self-tail-call bodies); strict report must show variant live=0.

## `examples/perceus/goto_move_name_collision_1635.kai`

### 1-9  net 2, risk low, history-comment
- **Claim** (P330-8, C2-history, 1-9): Past-bug narration ("both uses in the second arm were emitted raw: one birth ref spent twice").
  - Evidence: Durable: the name-keyed move set must not leak across arms sharing a binder name.
  - Defence: Only the 'were emitted raw' post-mortem wording is history. Keep the name-keyed move-set hazard and the two arm shapes.
- **Second judge** (remove, net 3, risk low): Keep the trap, restated timelessly: the move set is keyed by name, so it must not carry across arms with different use counts.

## `examples/perceus/heap_limit_runaway_878.kai`

### 1-19  net 10, risk low, bloated-comment
- **Claim** (P331-2, C3-bloat, 1-19): 19-line header with issue number and rationale essay.
  - Evidence: The durable facts fit in about 6 lines: doubling to 256 MB, low cap aborts, high or unset completes, string.repeat is avoided for stack depth.
  - Defence: Issue numbers break CLAUDE.md. Keep the durable facts: doubling to 256 MB, low cap aborts, high or unset completes, string.repeat avoided for stack depth.
- **Second judge** (remove, net 10, risk low): Keep the two outcomes, the bounded target with cap and timeout, and why string.repeat is avoided.

## `examples/perceus/int_cache_reuse_bump.kai`

### 1-22  net 15, risk low, history-comment
- **Claim** (P331-4, C2-history, 1-22): Header narrates phase, lane, date, pre- and post-widening behaviour and the lane retro.
  - Evidence: 'Phase 1.A (perceus-int-cache, 2026-05-29)', 'Pre-widening', 'Post-widening', 'lane retro'. The repo bans dates, lane names and narrative.
  - Defence: Phase, date and lane narrative. Keep the shape under test (unique list rebuilt in place, in-cache ints) and why N is 10_000. Searched for header directives that tools parse and found none.
- **Second judge** (remove, net 15, risk low): Keep: cache range covers h+1 so int allocs are 0 with cons reused; N stays 10_000 because bump is not tail recursive.

## `examples/perceus/int_field_inline.kai`

### 107-132  net 6, risk low, history-comment
- **Claim** (P331-7, C2-history, 107-132): Sections 8a and 8b narrate which earlier attempt and battery missed the bug.
  - Evidence: 'the class the selfhost caught but the route battery missed', 'The earlier global break showed up here'. Lines 1-4, 29-31 and 43-44 have the same 'per-route attempts', 'intent-1' and 'intent-3' narration.
  - Defence: The history narration can go. Keep the invariants: both slot orders because the mask is positional, and bignum must round-trip through the Int slot.
- **Second judge** (remove, net 7, risk low): Drop which battery missed it; keep that the slot mask is positional (both orders) and that bignums are heap values in kind-1 slots.

### 139-143  net 5, risk low, false-comment
- **Claim** (P331-8, C4-false-comment, 139-143): Section 9 (Exited/Signaled runtime ctors) has no code under it and points to a runtime fixture 'below' that is not in the file.
  - Evidence: Line 143 is followed directly by the section 10 header at 145. main() has no Exited or Signaled call.
  - Defence: No code under section 9 and no runtime fixture below. int_field_closure_capture, the sibling in the same gate, has no Exited or Signaled either.
- **Second judge** (remove, net 6, risk low): Section 9 has no code and points to a fixture not in the file.

## `examples/perceus/interp_intern_leak_1783.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P331-10, C2-history, 1-5): Header describes the old leaking behaviour ('used to pin one immortal cell').
  - Evidence: Only the invariant (unique-value interpolations keep the RC ledger bounded) is current.
  - Defence: Past-tense narration, but the trap (number-to-string buffers must not go through the never-freeing intern table) is durable and should be kept in present tense.
- **Second judge** (remove, net 2, risk low): Rewrite as: number-to-string conversions must not intern transient buffers, so 2000 unique interpolations keep a bounded ledger.

## `examples/perceus/issue_779_block_raw_tail.kai`

### 1-13  net 6, risk low, history-comment
- **Claim** (P331-11, C2-history, 1-13): Before-the-fix narrative with issue number.
  - Evidence: 'Before the fix emit_kind_raw's EBlock arm only handled the empty-stmts case'.
  - Defence: Issue number and before-fix text. Keep the invariant: a block with a raw tail must not box, or a raw Handle gets corrupted and the exit drop is skipped or misapplied.
- **Second judge** (remove, net 8, risk low): Keep: a block with a raw tail emits it raw; a skipped drop leaks and a drop on the raw scalar is a UAF.

## `examples/perceus/issue_82_leak_audit.kai`

### 1-36  net 24, risk low, history-comment
- **Claim** (P331-13, C2-history, 1-36): 36-line leak-audit history with issue number, date, milestone and pre-fix behaviour.
  - Evidence: 'survived the m5.x runtime flip (2026-04-28)', 'pre-fix the scrutinee leaked'.
  - Defence: Issue, date and milestone history. A short list of the four RC disciplines under test is enough (about 8 to 12 lines).
- **Second judge** (remove, net 26, risk low): Keep a brief list of the four RC disciplines the blocks exercise.

## `examples/perceus/let_bound_big_int_multiuse.kai`

### 1-24  net 14, risk low, history-comment
- **Claim** (P331-15, C2-history, 1-24): Root-cause and lane narrative header.
  - Evidence: 'closed by the native-sha512-hang lane', 'SHA-512 hung on it', 'Fix:'.
  - Defence: Lane narrative. Keep the trap (an out-of-cache Int literal let binder is raw and must be reboxed fresh per read, or consuming prims double-free) and the three coverage cases.
- **Second judge** (remove, net 16, risk low): Keep: raw Int binder is re-boxed fresh per read because consuming prims decref; values beyond 65535 are refcounted; the gate is native equal to C.

## `examples/perceus/let_shadow_outer_register.kai`

### 1-15  net 6, risk low, history-comment
- **Claim** (P331-16, C2-history, 1-15): Issue number and fix narration in header.
  - Evidence: 'Issue #846', 'The fix alpha-renames'.
  - Defence: Issue number and fix narration. Keep the invariant that the KIR register table is keyed by name, so a shadow needs a fresh register.
- **Second judge** (remove, net 8, risk low): Keep: KIR registers are keyed by name, so shadowing binders are renamed, with two sibling blocks needing distinct registers.

## `examples/perceus/let_shadow_self_reference.kai`

### 1-12  net 5, risk low, history-comment
- **Claim** (P331-17, C2-history, 1-12): Describes the old broken C emission in past tense with an issue reference.
  - Evidence: 'Companion to #846', 'the result was 0 / garbage', 'so the fix breaks the C self-scope'.
  - Defence: History with issue reference. Keep the C declarator scope trap: let x = f(x) must evaluate into a temp first.
- **Second judge** (remove, net 6, risk low): Keep the C declarator-scope trap: the RHS goes to a temp before the shadowing declaration; raw and boxed paths.

## `examples/perceus/llvm_arm_top_reuse_shared.kai`

### 1-16  net 8, risk low, bloated-comment
- **Claim** (P331-18, C3-bloat, 1-16): Long header with lane name and references to other fixtures.
  - Evidence: '(llvm-c-parity lane)'. The durable facts are that base is kept alive to force shared reuse tokens and both sums must be right.
  - Defence: Lane name and references to other fixtures. Keep that base stays alive to force shared reuse tokens. The ASAN-clean claim has no runner.
- **Second judge** (remove, net 9, risk low): Keep: retaining base forces shared reuse tokens, which must dup kept children; C and LLVM agree under ASAN.

## `examples/perceus/llvm_mixed_int_real_slot.kai`

### 1-8  net 2, risk low, history-comment
- **Claim** (P331-19, C2-history, 1-8): Issue number and account of the gate before it was tightened.
  - Evidence: 'Before the gate was tightened, a k != 0 predicate would have packed the Real slot raw'.
  - Defence: Issue number and pre-tightening account. The k == 1 gate invariant (only Int slots packed raw) must stay.
- **Second judge** (remove, net 3, risk low): Keep: only kind-1 Int slots are packed raw (k == 1); drop the account of the earlier predicate.

## `examples/perceus/llvm_rc_nested_match.kai`

### 1-21  net 10, risk low, history-comment
- **Claim** (P331-20, C2-history, 1-21): Narrates the #747 port and the pre-fix 3.7 GB leak.
  - Evidence: 'Before #747 the LLVM backend never implemented...', 'The fix ported the C backend's protocol'.
  - Defence: The #747 port story and the 3.7 GB figure can go. The borrow/incref/drop protocol bullets describe current invariants and are worth keeping in short form.
- **Second judge** (remove, net 12, risk low): Keep the match RC rules (borrowed slot reads, two-pass patterns, scrutinee drop) and the zero-leak ASan expectation; drop the port story.

## `examples/perceus/map_pipe_record_leak_1117.kai`

### 1-18  net 9, risk low, history-comment
- **Claim** (P331-22, C2-history, 1-18): Issue narrative with fix history and references to other issues.
  - Evidence: 'Issue #1117', '#817', '#298', 'The fix drops each closure param'.
  - Defence: Issue numbers and before/after text. Keep the mechanism (closure params are dropped at the end of the lifted thunk) and the bounded-leaked expectation.
- **Second judge** (remove, net 9, risk low): Issue and fix narrative. Keep the shape (map closure projects a field, so the lifted thunk must drop its param; every use dups) and the leak bound.

## `examples/perceus/match_backtrack_unify.kai`

### 1-17  net 3, risk low, history-comment
- **Claim** (P331-23, C2-history, 1-17): Header cites the investigation it was written during and a LOC count.
  - Evidence: 'authored during the Front A investigation', '77k-LOC selfhost'.
  - Defence: Only the investigation reference and LOC count are contingent. The bullets saying what inference paths are exercised are durable, so 11 removable lines overstates it.
- **Second judge** (remove, net 3, risk low): Drop the investigation and doc reference and the LOC count. The bullets naming the typer paths stay.

## `examples/perceus/match_hoist_smaller_ctor_1073.kai`

### 1-11  net 1, risk low, history-comment
- **Claim** (P331-26, C2-history, 1-11): Includes where the bug surfaced (self-compile).
  - Evidence: 'Slim mirrors the 7-slot/64-byte geometry that surfaced the bug at self-compile scale'.
  - Defence: Only the self-compile provenance can go. The arity-sized block out-of-bounds trap and the cell-pool masking note are needed.
- **Second judge** (remove, net 1, risk low): Only the 'surfaced at self-compile' sentence goes. The out-of-bounds trap and the cell-pool blind spot must stay.

## `examples/perceus/match_pbind_catchall_raw.kai`

### 1-13  net 6, risk low, history-comment
- **Claim** (P331-27, C2-history, 1-13): Issue and milestone labels with a pasted expected-output transcript that duplicates the golden.
  - Evidence: 'Issue #91 — M5 fast path'. The .out.expected file holds the output.
  - Defence: Issue and milestone labels plus a transcript duplicating .out.expected, which is also wrong. Keep the raw catch-all binder description.
- **Second judge** (remove, net 7, risk low): Issue and milestone labels, plus a transcript that duplicates the golden. Keep the PBind raw catch-all description.

## `examples/perceus/match_shared_tag_subdiscrimination.kai`

### 1-8  net 2, risk low, history-comment
- **Claim** (P331-29, C2-history, 1-8): Burn-down label and pre-fix behaviour.
  - Evidence: 'burn-down 3', 'Before the shared-tag sub-discrimination fix'.
  - Defence: Burn-down label and pre-fix account. Keep that arms sharing a tag must discriminate on the payload and not emit a duplicate switch case.
- **Second judge** (remove, net 3, risk low): Burn-down label and pre-fix error text. Keep the shared-tag sub-discrimination shape and native-vs-C parity.

## `examples/perceus/modcall_linear_1153.kai`

### 1-12  net 4, risk low, history-comment
- **Claim** (P331-30, C2-history, 1-12): Describes the old classification ('used to be classified a non-linear consumer').
  - Evidence: Lines 3-7 are about past behaviour. The invariant is that the module callee moves the vec and vec_cow=0.
  - Defence: Old classification narrative. Keep the move/vec_cow=0 invariant and why step is deliberately not a trivial forwarder.
- **Second judge** (remove, net 4, risk low): Old-behaviour narrative. Keep that the module call is a linear consumer (vec_cow=0) and that step is deliberately not a forwarder.

## `examples/perceus/move_gate_field_lastuse_1768.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P331-31, C2-history, 1-4): Describes a fixed bug as current behaviour.
  - Evidence: 'Gap 3 shape', 'The last-use gate leaves EField unconstrained'. pcs_consuming_slots_kind now has an EField arm that rejects a bare leaf (perceus_borrow.kai).
  - Defence: Confirmed: the EField arm of pcs_consuming_slots_kind now rejects a bare leaf, so the present-tense text is stale. Keep a two-line statement of the shape.
- **Second judge** (remove, net 2, risk low): The consuming-slots walker now has an EField case that rejects a bare base, so 'leaves EField unconstrained' is false. Keep the shape in 2 lines.

## `examples/perceus/move_gate_handle_clause_1768.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P331-32, C4-false-comment, 1-4): Says the consuming-slots walker does not look inside EHandle.
  - Evidence: pcs_consuming_slots_kind falls through to xp_positions_kind, and its EHandle arm (expr_positions.kai) includes init, body, clauses and return.
  - Defence: Confirmed: there is no EHandle arm in the walker; it falls to xp_positions_kind, whose EHandle arm includes init, body, clauses and return.
- **Second judge** (remove, net 2, risk low): EHandle falls through to xp_positions_kind, which lists the body and clauses, so the walker does look inside. Keep the shape.

## `examples/perceus/move_gate_interp_read_1768.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P331-33, C2-history, 1-5): Present-tense account of the old bug and a 'Gap 4' plan label.
  - Evidence: 'counts paths with an engine blind to interpolations (EStr -> 0), so the param enters the skip set' is the pre-fix behaviour this gate guards against.
  - Defence: Describes the old bug as current with a plan label. The hazard (interpolation read plus consuming call must not both move) stays as a short line.
- **Second judge** (remove, net 3, risk low): 'Gap 4' label and the old bug told in the present tense. Keep that interpolation reads must count against moving the param.

## `examples/perceus/native_arm_int_binder_walker_1229.kai`

### 1-11  net 4, risk low, history-comment
- **Claim** (P331-34, C2-history, 1-11): Desync history with issue numbers.
  - Evidence: '#1110', 'the KSlot used to re-derive rawness', 'The fix keys the verdict'.
  - Defence: Issue numbers and history. Keep that the rawness verdict is keyed on PBind position so unbox, perceus and KIR agree.
- **Second judge** (remove, net 4, risk low): Desync history and issue numbers. Keep the one-rawness-verdict invariant keyed on PBind position and the two sub-binder uses.

## `examples/perceus/native_cons_selftail_leak_860.kai`

### 1-28  net 17, risk low, history-comment
- **Claim** (P331-35, C2-history, 1-28): 28-line fix narrative.
  - Evidence: 'Issue #860', 'Before the fix the native backend left free_total=0', '#856 trap'.
  - Defence: Fix narrative with issue numbers. Keep a short list of the three self-tail leak shapes and the leaked bound.
- **Second judge** (remove, net 17, risk low): Long fix narrative. Keep the three self-tail shapes (accumulator, consuming, TRMC, without double free) and the leak bound.

### 45-47  net 1, risk low, false-comment
- **Claim** (P331-36, C4-false-comment, 45-47): Says the test runs two rep counts and asserts the leak does not grow.
  - Evidence: main has one call, run(50, 20, 0), and gate-variants.txt:360 is a single run with bound=free-eq-alloc.
  - Defence: main calls run(50, 20, 0) once, and gate-variants.txt:360 is a single run with bound=free-eq-alloc.
- **Second judge** (remove, net 1, risk low): There is a single run(50, 20, 0) and the gate bound is free-eq-alloc, not two rep counts. Keep that a per-cell leak scales with reps.

## `examples/perceus/native_discard_decref_1112.kai`

### 1-22  net 11, risk low, history-comment
- **Claim** (P331-37, C2-history, 1-22): Pre-fix narrative and the RSS figure from the issue.
  - Evidence: 'Issue #1112', 'a 7 GB RSS leak in the issue's churn workload'.
  - Defence: Issue number, RSS figure and before-fix text. Keep the two discard shapes and the statement-position decref rule.
- **Second judge** (remove, net 13, risk low): Pre-fix narrative and RSS figure. Keep that statement-position owned results must be decref'd, the two shapes, and the gate bound.

## `examples/perceus/native_eq_dispatch_uaf_858.kai`

### 1-16  net 7, risk low, history-comment
- **Claim** (P331-38, C2-history, 1-16): Regression narrative with issue number.
  - Evidence: 'Before the fix the KIR emitter bound head/tail as pure borrows'.
  - Defence: Regression narrative. Keep that head and tail alias binds must incref because xs is shared across calls, and why a [String] case is there.
- **Second judge** (remove, net 8, risk low): Regression story. Keep the alias-bind incref invariant, the three traversals for sharing, and why the String variant exists.

## `examples/perceus/native_field_read.kai`

### 1-15  net 6, risk low, bloated-comment
- **Claim** (P331-39, C3-bloat, 1-15): Header longer than needed, with issue numbers and rationale.
  - Evidence: '(#1083)', '(both are #747 borrows)'. The invariant is native/C parity and bounded alloc_total.
  - Defence: Issue numbers break CLAUDE.md. Keep native/C parity, the pointer-borrow shape and the balance check.
- **Second judge** (remove, net 6, risk low): Issue numbers and repeated rationale. Keep the pointer-borrow shape, the tree rebuilt per iteration for the RC balance, and native only.

## `examples/perceus/native_int_unbox_arith.kai`

### 1-16  net 1, risk low, history-comment
- **Claim** (P331-40, C2-history, 1-16): Plan and agent labels in the header.
  - Evidence: 'P1 (native Int unboxing)', 'all three asu correctness guards'.
  - Defence: Only the 'P1' and 'asu' labels are contingent. The three guards (wrapping, boxed div/mod, raw condbr) are durable invariants; 9 removable lines is too many.
- **Second judge** (remove, net 1, risk low): Only the plan and agent labels go. The three guards and the multi-use note are real invariants.

## `examples/perceus/native_nested_match_scr_drop.kai`

### 1-23  net 13, risk low, history-comment
- **Claim** (P331-42, C2-history, 1-23): Crash diagnosis narrative.
  - Evidence: 'exactly explained the diagnosis', 'Before the fix this fixture crashed at the first max'.
  - Defence: Crash diagnosis narrative. Keep that nested owned matches need distinct exit-drop binders (native dedupes registers by name) and that max exposes it.
- **Second judge** (remove, net 15, risk low): Crash diagnosis. Keep that nested owned matches need fresh exit-drop binders (native dedupes allocas by name) and that max over lists exercises it.

## `examples/perceus/native_record_scope_leak_1048.kai`

### 1-21  net 11, risk low, history-comment
- **Claim** (P331-43, C2-history, 1-21): Issue number and pre-fix narrative.
  - Evidence: 'Issue #1048', 'Before the fix the native KIR lowering left free_total near zero'.
  - Defence: Issue number and pre-fix text. Keep the two leak sites (dead let binding, field read base) and the bound.
- **Second judge** (remove, net 12, risk low): Pre-fix narrative. Keep the dead-binding and field-read drop sites, the list-of-records shape, and the gate bound.

## `examples/perceus/native_reuse_int_slot_rebuild_1110.kai`

### 1-11  net 3, risk low, history-comment
- **Claim** (P331-44, C2-history, 1-11): Issue-numbered failure narrative.
  - Evidence: 'Issue #1110 — native reuse-in-place / TRMC writes a RAW untagged i64' describes the bug as current.
  - Defence: Issue number and bug stated as current. Keep the rebuild-into-Int-slot hazard and why Real weights are present.
- **Second judge** (remove, net 4, risk low): Issue-numbered failure account. Keep that a raw Int binder rebuilt into a reused slot must stay correct and match C.

## `examples/perceus/native_reuse_mscr_stale_1229.kai`

### 1-12  net 5, risk low, history-comment
- **Claim** (P331-45, C2-history, 1-12): Before-the-fix account.
  - Evidence: '(the write-side of #1229)', 'Before the fix, the nested match's <join>$sd exit-drop register leaked'.
  - Defence: Before-fix account. Keep that a nested match's exit-drop register must not leak into sibling reuse arms.
- **Second judge** (remove, net 5, risk low): Before-the-fix account. Keep that a nested match's exit-drop register must not leak into sibling reuse arms, and which arms are which.

## `examples/perceus/native_shared_reuse_corruption_995.kai`

### 1-15  net 9, risk low, history-comment
- **Claim** (P331-46, C2-history, 1-15): Issue and root-cause narrative.
  - Evidence: 'Root cause was in the KIR reuse lowering', 'native printed orig=5'.
  - Defence: Issue and root-cause narrative. Keep that a shared donor must incref kept children before the recursive call.
- **Second judge** (remove, net 9, risk low): Root-cause narrative. Keep that a shared donor's children must be increffed before the recursive call and that orig must stay 3.

## `examples/perceus/native_static_slot_read.kai`

### 1-12  net 3, risk low, history-comment
- **Claim** (P331-47, C2-history, 1-12): Plan label and 'now reads' wording.
  - Evidence: '(Eje 1)', 'The native backend now reads each slot inline ... instead of the kaix_variant_arg* shim'.
  - Defence: Plan label and 'now' wording. The inline slot read and RC balance description is durable.
- **Second judge** (remove, net 3, risk low): Plan label and 'now reads' wording. Keep the three slot kinds, that the fixture only reads, and RC parity.

## `examples/perceus/native_unop_locals_shadow.kai`

### 1-17  net 8, risk low, history-comment
- **Claim** (P331-48, C2-history, 1-17): Burn-down lane narrative.
  - Evidence: 'Native-parity burn-down 2', 'the two KIR-lowering root causes the lane closed'.
  - Defence: Burn-down lane narrative. Keep the two shapes guarded: unary minus, and locals shadowing stdlib pub names.
- **Second judge** (remove, net 8, risk low): Burn-down narrative. Keep the two cases: unary minus and locals shadowing stdlib names under native.

### 28-30  net 1, risk low, false-comment
- **Claim** (P331-49, C4-false-comment, 28-30): Says fold_sum is a generic fn with a higher-order callback and an effect row.
  - Evidence: 'fn fold_sum(xs: [Int], init: Int) : Int' is monomorphic, has no callback and no effect row.
  - Defence: fold_sum is monomorphic with no callback or effect row. The parenthetical narrates the original bug; the init/list.init collision sentence should stay.
- **Second judge** (remove, net 1, risk low): fold_sum is monomorphic with no callback or effect row. Keep the init/list.init collision.

## `examples/perceus/native_variant_real_slot_uaf_747.kai`

### 1-17  net 8, risk low, false-comment
- **Claim** (P331-51, C2-history, 1-17): Issue numbers and old exclusion behaviour.
  - Evidence: 'Issue #747 / #1054', 'pat_alias_binders used to EXCLUDE Real slots'.
  - Defence: Issue numbers and old exclusion behaviour. Keep why Real slots need a dup on native (boxed borrow, not a fresh box).
- **Second judge** (remove, net 9, risk low): Native now builds variants with variant_slot_mask, not mask 0, and the text is history. Keep that a consumed Real binder must be safe and that ASAN detects it.

## `examples/perceus/native_variant_reuse_leak_872.kai`

### 1-15  net 6, risk low, history-comment
- **Claim** (P331-52, C2-history, 1-15): Issue and before-the-fix narrative.
  - Evidence: '(#872)', 'Before the fix the native backend leaked nearly every node here (~4x over-alloc)'.
  - Defence: Issue and before-fix text. Keep the list of reuse paths covered.
- **Second judge** (remove, net 6, risk low): Issue and before-the-fix text. Keep the list of reuse paths covered and the constant-leak bound.

## `examples/perceus/nested_pattern_reuse_balance.kai`

### 1-22  net 9, risk low, history-comment
- **Claim** (P331-53, C2-history, 1-22): Lane narrative header.
  - Evidence: 'Pins the lane that taught the 1:1 variant reuse to fire', 'the corruption caught during the lane', 'now admits'.
  - Defence: Lane narrative. Keep the guarded double-use token bug (size comes out short) and why Color is retained.
- **Second judge** (remove, net 10, risk low): Lane narrative. Keep the nested-pattern rotation shape, the double-use token symptom (short size), and why Color is kept.

## `examples/perceus/nested_record_pattern.kai`

### 1-9  net 6, risk low, history-comment
- **Claim** (P334-1, C4-false-comment, 1-9): Header narrates an LLVM-backend fix naming llvm_emit_let_record and emit_c.kai recursion (issue number, 'Pre-fix'). Lines 19 and 25 ('already worked on LLVM') are the same history.
  - Evidence: grep over stage2/compiler finds no llvm_emit_let_record. One sentence (nested record sub-pattern binds against the inner record) carries the fact.
  - Defence: llvm_emit_let_record appears only in this comment (tree-wide grep), so the fix history points at nothing. Keep one sentence (a nested record sub-pattern binds against the inner record) and the two run lines, which sit outside the cited range.
- **Second judge** (remove, net 6, risk low): LLVM-backend fix story naming a function no longer in the compiler. Keep nested record sub-pattern destructuring and backend agreement; also trim lines 19 and 25.

## `examples/perceus/next_tier_rc_fix.kai`

### 1-26  net 19, risk low, history-comment
- **Claim** (P334-2, C2-history, 1-26): Issue numbers, leak measurements (9.27M live, 33%, 88%) and Pre-fix/post-fix narrative.
  - Evidence: Durable facts are only: variants with all-immortal payload are cached immortal singletons, and the fixture builds Some(true)/Some(false) in a loop.
  - Defence: Issue numbers, measurements and pre/post-fix narrative. Keep only the all-immortal-payload singleton fact and what the loop builds. rc-leak-gate pins the counts and comments do not affect them.
- **Second judge** (remove, net 19, risk low): Issue numbers, measurements and pre/post narrative. Keep that variants with all-immortal payloads are cached singletons and this loop exercises it.

## `examples/perceus/nullary_variant_singleton.kai`

### 1-21  net 15, risk low, history-comment
- **Claim** (P334-3, C2-history, 1-21): Issue number, '#m5_7' tag, pre-fix/post-fix narrative and a long argument about how the fixture proves the property.
  - Evidence: Durable facts: a nullary variant is one shared immortal cell; a regression shows up as a use-after-free or a changed allocation count.
  - Defence: History and proof argument. The shared immortal cell invariant fits in a few lines, and the fixture is run by test-perceus-issue118 and rc-leak-gate without reading the header.
- **Second judge** (remove, net 15, risk low): Tags and pre/post essay. Keep that nullary variants are immortal singletons and that a broken path shows as a crash.

## `examples/perceus/passthrough_let_dup_drop.kai`

### 1-16  net 8, risk low, history-comment
- **Claim** (P334-4, C2-history, 1-16): 'Issue #297 (partial)' with Pre-fix/Post-fix narrative naming the rule as 'new'.
  - Evidence: Current behaviour is one sentence (a let binder with two or more non-lambda reads gets an exit drop) plus why the payload must be non-immortal (lines 11-16).
  - Defence: Lines 1-9 are pre/post-fix history. Lines 11-16 are a real trap (the payload must be non-immortal or the rc lifecycle is masked) and must stay, so about 8 net lines go rather than 10.
- **Second judge** (remove, net 9, risk low): Pre/post narrative. Keep the block-let exit-drop rule, the 2-match shape, and that the payload must be non-immortal.

## `examples/perceus/passthrough_record_let.kai`

### 1-16  net 10, risk low, history-comment
- **Claim** (P334-5, C2-history, 1-16): Same pre-fix/post-fix essay as passthrough_let_dup_drop, naming pcs_prepend_unused_drops.
  - Evidence: grep finds pcs_prepend_unused_drops only in stage1/compiler.kai, not in stage2/compiler.
  - Defence: Essay on a fixed leak. pcs_prepend_unused_drops exists only in stage1/compiler.kai (and lane docs). pcs_collect_block_let_exit_drops does exist in stage2/compiler/perceus_exit_drops.kai. Keep the current rule and the expected record live=0.
- **Second judge** (remove, net 10, risk low): Same pre/post essay. Keep that a let with two or more reads needs an exit drop and the expected strict-report line.

## `examples/perceus/phase3/euler4_bench.kai`

### 6-7  net 1, risk low, history-comment
- **Claim** (P334-7, C2-history, 6-7): 'Pre-Phase-3 every call pays a box + unbox; Phase 3 collapses...'.
  - Evidence: Phase labels are plan narration; only 'calls are primitive-only and hot' is current.
  - Defence: Phase labels narrate a plan. 'Each called millions of times' is the only current fact.
- **Second judge** (remove, net 1, risk low): Pre-Phase-3 narration. Keep 'called millions of times' and the companion line.

## `examples/perceus/phase3/fib35_bench.kai`

### 8-14  net 5, risk low, history-comment
- **Claim** (P334-6, C2-history, 8-14): Pre-Phase-3 versus Post-Phase-3 narrative and a performance target.
  - Evidence: Describes earlier codegen, not the benchmark; docs/benchmarks/compute_2026-05-09.md holds the measurements.
  - Defence: Describes earlier codegen and a phase target. No gate or script reads it, and the companion C file line is outside the range.
- **Second judge** (remove, net 5, risk low): Pre/Post-Phase-3 narrative. Keep at most one line saying recursion passes raw int64 (target relative to C), plus the companion.

## `examples/perceus/phase3/unbox_signature_bool.kai`

### 3-7  net 2, risk low, false-comment
- **Claim** (P334-9, C4-false-comment, 3-7): Claims the emitted signature is 'static int kai_is_even(int64_t kair_n)'. The name is stale and nothing checks the signature.
  - Evidence: Emitted symbols are kaiu_<module>__<fn>; test-unbox-phase3 diffs stdout only, so a boxed regression passes.
  - Defence: Built and captured the C: 'int32_t kaiu_unbox_signature_bool__is_even(int64_t p0)', not 'static int kai_is_even'. The gate diffs stdout only.
- **Second judge** (remove, net 3, risk low): The quoted kai_is_even signature is stale (raw functions are kaiu_<module>__name). Keep that Int and Bool are unboxed.

## `examples/perceus/phase3/unbox_signature_char.kai`

### 3-7  net 2, risk low, false-comment
- **Claim** (P334-10, C4-false-comment, 3-7): Claims signature 'int kai_is_vowel(uint32_t kair_c)' and a raw fast path; stale name, unverified, plus 'Phase 2 legacy' narration.
  - Evidence: Same gate as above: stdout diff only; names are kaiu_-prefixed.
  - Defence: Emitted C is 'int32_t kaiu_unbox_signature_char__is_vowel(int32_t p0)', so both the name and uint32_t are wrong, and 'Phase 2 legacy' is narration.
- **Second judge** (remove, net 3, risk low): Stale kai_is_vowel signature and Phase 2 narration. Keep that Char and Bool are unboxed and the scrutinee stays raw.

## `examples/perceus/phase3/unbox_signature_generic_kept.kai`

### 6-7  net 1, risk low, false-comment
- **Claim** (P334-12, C4-false-comment, 6-7): Shows the boxed shape as 'kai_pick(...)', a name the emitter no longer produces; nothing greps it.
  - Evidence: Emitted symbols are kaiu_<module>__<fn>; gate diffs stdout only.
  - Defence: The boxed shape is correct but the symbol is kaiu_unbox_signature_generic_kept__pick (checked by building). Nothing greps kai_pick.
- **Second judge** (remove, net 1, risk low): The illustrative kai_pick signature uses an outdated naming scheme and nothing checks it. Keep that the generic keeps the boxed shape.

## `examples/perceus/phase3/unbox_signature_int.kai`

### 3-12  net 8, risk low, false-comment
- **Claim** (P334-8, T2-weak-oracle, 3-12): Header says the fixture asserts the raw C calling convention and expects 'static int64_t kai_double(int64_t kair_n)', but the gate only compares stdout. The symbol name is also stale.
  - Evidence: stage2/Makefile test-unbox-phase3 compiles, runs and diffs .out.expected only, and its comment says 'Behavioural goldens only'. A fully boxed 'double' still prints 42. Emitted names are kaiu_<module>__<fn> (see test-unbox-phase2 greps).
  - Defence: The fixture itself stays, but the header claim is false. test-unbox-phase3 only compiles, runs and diffs stdout. I built with the installed kai 0.210.2, capturing the C: the symbol is 'int64_t kaiu_unbox_signature_int__double(int64_t p0)', so the documented grep for kai_double finds nothing. The weak oracle is real; raw signatures are grepped only by other gates on other fixtures.
- **Second judge** (remove, net 8, risk low): The unbox-phase3 gate only compiles, runs and diffs stdout. The header's C-signature assertion is never checked and names a stale symbol. Keep the fixture and shorten the header.

## `examples/perceus/phase3/unbox_signature_mixed.kai`

### 3-6  net 2, risk low, false-comment
- **Claim** (P334-11, C4-false-comment, 3-6): Claims 'static double kai_clamp_or(...)' is emitted; stale name and lane wording, unverified.
  - Evidence: Stdout-only gate (stage2/Makefile test-unbox-phase3).
  - Defence: The raw shape is right (checked by building: double return, int64_t/int32_t/double params), but the name kai_clamp_or is stale and 'the lane' is work context. Keep one line saying the signature is all primitive.
- **Second judge** (remove, net 2, risk low): Stale kai_clamp_or signature and lane wording. Keep that all arguments and the return are unboxable.

## `examples/perceus/phase4_payload_rc.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P334-44, C2-history, 1-7): 'Issue #440 Phase 2' labels, and says the cells live with slot_mask set.
  - Evidence: stage0/runtime.h line 398 says slot_mask moved to per-tag tables.
  - Defence: Phase labels, and 'cells live with slot_mask set' is stale: stage0/runtime.h moved slot_mask to per-tag tables. Keep that an all-primitive payload never cascades decref at free.
- **Second judge** (remove, net 3, risk low): Issue and phase labels, and per-cell slot_mask wording (the mask is now looked up per tag). Keep that an all-primitive payload has no child decref at free.

## `examples/perceus/pipe_fusion_lambda_1143.kai`

### 1-11  net 4, risk low, history-comment
- **Claim** (P334-13, C2-history, 1-11): Issue number, '2.4x silent gap this fixture pins' and before/after narrative.
  - Evidence: Durable facts: each inline lambda stage fuses, the alloc gate is < 100, per-element path allocates nothing.
  - Defence: Issue number and before/after figure. Keep that each inline lambda stage fuses and the alloc gate is < 100.
- **Second judge** (remove, net 4, risk low): Issue number and 'silent gap' narrative. Keep that lambda stages must not allocate per element and the alloc bound under 100.

## `examples/perceus/pipe_fusion_purity_1134.kai`

### 1-17  net 10, risk low, bloated-comment
- **Claim** (P334-14, C2-history, 1-17): Issue number and a pasted 'Acceptance shape' checklist including selfhost byte-identity, which this fixture cannot check.
  - Evidence: The gate in stage2/Makefile checks this program only; the selfhost bullet is work-item text.
  - Defence: Pasted acceptance checklist; selfhost byte-identity cannot be checked by this program. Keep the fusion law and the single-map cons budget.
- **Second judge** (remove, net 10, risk low): Pasted acceptance checklist, including selfhost identity the fixture cannot check. Keep that pure map stages fuse into one, with the alloc expectation.

## `examples/perceus/pipe_fusion_ring_1143.kai`

### 1-13  net 0, risk low, history-comment
- **Claim** (P334-15, C2-history, 1-13): Issue number and 'as before' wording around the list of fused shapes.
  - Evidence: The list of shapes is durable; the tracker id and historical phrasing are not.
  - Defence: Only the issue id and 'as before' are history. The list of shapes (lines 5-13) is durable, so the net saving is about one line, not 3.
- **Second judge** (remove, net 0, risk low): Only the issue number and 'as before' need rewording. The fused-shape list and alloc bound stay.

## `examples/perceus/pipe_fusion_terminal_1134.kai`

### 1-18  net 9, risk low, bloated-comment
- **Claim** (P334-16, C2-history, 1-18): 'Issue #1134 ... range addendum' acceptance checklist pasted into the fixture.
  - Evidence: Selfhost byte-identity and checklist items are work-item text; the fold result and zero-list property are the facts.
  - Defence: Acceptance checklist from a work item. Keep the zero-list-cells property, the O(1) stack property and the expected fold result.
- **Second judge** (remove, net 9, risk low): Acceptance checklist pasted into the fixture. Keep that range, map and fold fuse with zero list cells and O(1) stack.

## `examples/perceus/pipe_fusion_terminal_field_1186.kai`

### 1-15  net 8, risk low, history-comment
- **Claim** (P334-17, C2-history, 1-15): Issue number and narrative of how the typer bug was fixed.
  - Evidence: One rule survives: the purity probe must roll back its deferred fields.
  - Defence: Fix narrative. The trap to keep is that the purity probe must roll back its deferred fields, with a short reason.
- **Second judge** (remove, net 8, risk low): Issue number and how the typer bug was fixed. Keep the trap that probe deferred fields must be rolled back and the fused path must type-check.

## `examples/perceus/r12_zero_arg_recursive.kai`

### 1-21  net 14, risk low, history-comment
- **Claim** (P334-20, C2-history, 1-21): Essay on a fixed bug: trailing '|' from tcrec_make_sentinel, the old C error text, 'M2 rewrite'.
  - Evidence: grep finds tcrec_make_sentinel only in stage1/compiler.kai and a Makefile comment, while the gate test-tco-zero-arg compiles with KAIC2.
  - Defence: Essay on a fixed encoder bug; tcrec_make_sentinel survives only in stage1 and a Makefile comment, while test-tco-zero-arg compiles with KAIC2. Keep the shape constraint: zero-arg self tail call, bounded via State so the signature stays zero-arg.
- **Second judge** (remove, net 15, risk low): Essay on a fixed bug with old C errors. Keep that a zero-arg self-tail call must compile and that State bounds termination.

## `examples/perceus/range_lazy_1180.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P334-18, C2-history, 1-6): Issue number and 'exactly as it did when the range was built eagerly'.
  - Evidence: Compares with a removed implementation.
  - Defence: Issue id and comparison with the removed eager build. The lazy representation and the list of consumers must stay, so the saving is about one line.
- **Second judge** (remove, net 1, risk low): Drop the issue number and the eager-build comparison. Keep the lazy-representation and correctness-half statement.

## `examples/perceus/range_lazy_sum_1180.kai`

### 1-6  net 2, risk low, bloated-comment
- **Claim** (P334-19, C3-bloat, 1-6): Tracker id and 'PERF half' plan framing around a simple allocation gate statement.
  - Evidence: Fact to keep: sum/reduce over a range allocate O(1), gate alloc_total < 100.
  - Defence: Plan framing ('the PERF half') and tracker id around a one-statement allocation gate.
- **Second judge** (remove, net 2, risk low): Drop the tracker id and PERF-half framing. Keep the O(1) allocation invariant and the alloc_total < 100 at N = 1M bound.

## `examples/perceus/rb_tree.kai`

### 6-12  net 3, risk low, history-comment
- **Claim** (P334-43, C2-history, 6-12): Issue #210 and 'Hanga Roa Definition-of-Done #4' milestone references.
  - Evidence: Tracker and plan labels; the Perceus paper reference stays.
  - Defence: Issue number and milestone label. Keep the paper reference, the reuse-in-place shape and the benchmark user.
- **Second judge** (remove, net 3, risk low): Issue number and milestone references. One line naming the bench user is enough.

### 38-38  net 1, risk low, restating-comment
- **Claim** (P334-42, C1-restates, 38-38): 'Is the root of t a red node?' above is_red(t).
  - Evidence: Repeats the identifier and signature.
  - Defence: Private comment restating is_red's name and signature; no doc requirement applies.
- **Second judge** (remove, net 1, risk low): Restates is_red.

## `examples/perceus/rb_tree_bench.kai`

### 7-19  net 2, risk low, false-comment
- **Claim** (P334-38, C4-false-comment, 7-19): Says the wrapper script diffs the output shape and that docs/benchmarks/rb_tree.md cites the table.
  - Evidence: rb_tree_bench.sh never diffs output (it greps only 'elapsed:'). docs/benchmarks holds rb_tree_2026-06-02.md and rb_tree_2026-09-11.md, no rb_tree.md.
  - Defence: rb_tree_bench.sh greps only '^elapsed:' and diffs nothing, and docs/benchmarks/rb_tree.md does not exist. Keep the driver steps and run instructions; rb_tree_bench.kai is used by several gates and scripts.
- **Second judge** (remove, net 2, risk low): docs/benchmarks/rb_tree.md does not exist (only dated variants), and the wrapper has no diff or expected-output step. Keep the steps and run command.

## `examples/perceus/rb_tree_bench.sh`

### 13-13  net 1, risk low, false-comment
- **Claim** (P334-39, C4-false-comment, 13-13): Points to docs/benchmarks/rb_tree.md, which does not exist.
  - Evidence: ls docs/benchmarks shows only dated rb_tree_*.md files.
  - Defence: docs/benchmarks holds only the dated rb_tree_2026-06-02.md and rb_tree_2026-09-11.md, so the reference is dead.
- **Second judge** (remove, net 1, risk low): Cites a nonexistent doc. If the header is printed by --help, the line can still go without harm.

## `examples/perceus/rc_counters_nonzero.kai`

### 1-15  net 7, risk low, history-comment
- **Claim** (P334-21, C2-history, 1-15): 'Issue #812 Finding B' and the history of the #ifdef that hid the counters.
  - Evidence: Durable rule: incref_total/decref_total must be non-zero in a build without -DKAI_TRACE_RC, else balance gates pass vacuously.
  - Defence: History of the ifdef. Keep the rule that incref/decref totals must be non-zero without -DKAI_TRACE_RC, otherwise balance gates pass vacuously.
- **Second judge** (remove, net 8, risk low): Keep the invariant: incref and decref totals must count without -DKAI_TRACE_RC, otherwise balance gates pass vacuously at 0 == 0. Drop the history.

## `examples/perceus/rc_discipline_discards.kai`

### 1-18  net 9, risk low, history-comment
- **Claim** (P334-24, C2-history, 1-18): '#293 Phase 2' plan labels, pre-fix narrative and manual run instructions for a gated fixture.
  - Evidence: rc-leak-gate walks this file; only the list of four discard shapes is durable.
  - Defence: Plan labels, pre-fix narrative and manual run steps for a fixture rc-leak-gate already runs. Keep the list of four discard shapes.
- **Second judge** (remove, net 10, risk low): Keep the list of four discard shapes. Drop the plan labels, pre-fix story and manual run steps (the fixture is pinned by the rc-leak gate).

## `examples/perceus/rc_discipline_record_variant.kai`

### 1-22  net 16, risk low, false-comment
- **Claim** (P334-22, C4-false-comment, 1-22): Header says 'manual, not gated by tier1', points to stage{1,2}/compiler.kai and narrates leak percentages.
  - Evidence: tools/rc-leak-gate.sh runs every examples/perceus/*.kai, diffs stdout and pins allocation counts. stage2/compiler.kai does not exist.
  - Defence: 'Not gated' is false: tools/rc-leak-gate.sh walks examples/perceus, this file is not in rc-leak-skips, and it has a pinned baseline (1:1). stage2/compiler.kai does not exist.
- **Second judge** (remove, net 16, risk low): 'Not gated' is false, since tools/baselines/rc-leak pins this fixture. Keep a short list of shapes and the rule that no record or variant may leak.

### 55-57  net 1, risk low, false-comment
- **Claim** (P334-23, C4-false-comment, 55-57): Says variants without args still allocate a KaiValue and are not pooled.
  - Evidence: nullary_variant_singleton.kai and nullary_static_cells.kai state and pin that a nullary constructor is a shared immortal cell.
  - Defence: nullary_static_cells.kai states a nullary constructor is a constant immortal cell, so 'No is also fresh, not pooled' is false. Keep one line on construct and destructure.
- **Second judge** (remove, net 1, risk low): Nullary variants are interned singletons in stage0/runtime.h, so 'not pooled' is false.

## `examples/perceus/region_arena.c`

### 3-4  net 0, risk low, false-comment
- **Claim** (P334-28, C4-false-comment, 3-4): Says there is no region { } surface yet (P0 stage).
  - Evidence: region_scratch.kai, region_nested.kai and others in the same directory use region { } and are run by rc-leak-gate.
  - Defence: region { } exists and is used by other fixtures. The point to keep is that this C fixture exercises the arena primitive directly (run by tools/run-arena-c-fixture.sh).
- **Second judge** (remove, net 0, risk low): The region surface exists (region fixtures use it). Delete only the parenthetical.

## `examples/perceus/region_bench_escape_aux_heap.kai`

### 1-12  net 8, risk low, bloated-comment
- **Claim** (P334-30, C3-bloat, 1-12): Repeats the same verdict and ratios from the control side.
  - Evidence: Same doc; only 'heap control for region_bench_escape_aux_with' is needed.
  - Defence: Repeats the doc's ratios and verdict. Keep the line naming it the heap control of the _with variant.
- **Second judge** (remove, net 8, risk low): Keep the control pairing (same program with region block replaced by a bare block). Verdict and ratios live in the benchmark doc.

## `examples/perceus/region_bench_escape_aux_with.kai`

### 1-18  net 12, risk low, bloated-comment
- **Claim** (P334-29, C3-bloat, 1-18): Benchmark verdict essay with timing ratios duplicated from the benchmark doc.
  - Evidence: docs/benchmarks/region-120-2026-05-31.md is the authoritative copy. Keep: the helper-built list is not arena-routed but is still deep-copied out.
  - Defence: docs/benchmarks/region-120-2026-05-31.md holds the figures and the aux-case analysis. Keep that the helper-built list is not arena-routed yet is still deep-copied out.
- **Second judge** (remove, net 12, risk low): Keep the trap: only constructors lexically inside region are arena-routed, so helper-built lists are deep-copied for nothing. Drop the essay and ratios.

## `examples/perceus/region_bench_escape_heap.kai`

### 1-11  net 7, risk low, bloated-comment
- **Claim** (P334-32, C3-bloat, 1-11): Same verdict repeated for the control.
  - Evidence: Same doc.
  - Defence: Same verdict restated for the control; the doc carries it.
- **Second judge** (remove, net 7, risk low): Keep the control pairing and doc pointer. Drop the repeated verdict.

## `examples/perceus/region_bench_escape_with.kai`

### 1-17  net 11, risk low, bloated-comment
- **Claim** (P334-31, C3-bloat, 1-17): Verdict essay on whether to use regions in the compiler.
  - Evidence: docs/benchmarks/region-120-2026-05-31.md carries it.
  - Defence: The verdict essay is in the benchmark doc. Keep that the list is built in the region and deep-copied out.
- **Second judge** (remove, net 11, risk low): Keep that an escaping value is built in the arena and then deep-copied out. Drop the verdict essay and timings.

## `examples/perceus/region_bench_scratch_heap.kai`

### 1-13  net 8, risk low, bloated-comment
- **Claim** (P334-33, C3-bloat, 1-13): Pasted benchmark numbers (~94% allocs, ~1.7x).
  - Evidence: Same doc.
  - Defence: Pasted numbers that the doc holds (94% fewer allocs, 1.72x). Keep the control role and the note that N is small on purpose.
- **Second judge** (remove, net 8, risk low): Keep the control pairing and that N is kept small. Pasted numbers duplicate the doc.

## `examples/perceus/region_bench_scratch_with.kai`

### 1-15  net 9, risk low, bloated-comment
- **Claim** (P334-34, C3-bloat, 1-15): Long rationale duplicating the control header and the doc.
  - Evidence: Same doc and region_bench_scratch_heap.kai header.
  - Defence: Duplicates the control header and the doc. Keep the scalar-crosses-the-brace point and the pairing.
- **Second judge** (remove, net 9, risk low): Keep that a scalar result means no deep-copy-out, plus the pairing. The rest duplicates the control header and doc.

## `examples/perceus/region_tree_escape_1123.kai`

### 8-10  net 1, risk low, history-comment
- **Claim** (P334-37, C2-history, 8-10): Narrates the earlier deep-copy bug and its segfault.
  - Evidence: Durable rule: deep-copy-out must honour the per-slot kind.
  - Defence: Bug history. Keep one line: deep-copy-out must honour the per-slot kind (the raw Int slot is not a pointer).
- **Second judge** (remove, net 1, risk low): Reword to the invariant: variant deep-copy-out must read per-slot kind, since a raw Int slot is not a pointer.

## `examples/perceus/region_with_lambda.kai`

### 13-17  net 3, risk low, history-comment
- **Claim** (P334-35, C2-history, 13-17): 'Unrelated pre-existing codegen gap — see issue notes' explains a workaround by pointing at notes that are not in the file.
  - Evidence: Work-context reference; the only durable fact is that the closure returns the captured value directly.
  - Defence: The cited codegen gap no longer reproduces: a region closure returning base + 1 prints 43 on both c and native with the installed kai. The comment is stale and points at notes that are not there.
- **Second judge** (remove, net 3, risk low): 'See issue notes' dangles. Keep one or two lines saying the body returns the capture so only the region carve-out is under test.

## `examples/perceus/reuse_alias_aborts.kai`

### 31-35  net 5, risk low, bloated-comment
- **Claim** (P334-26, C3-bloat, 31-35): Comment in main repeats the header explanation of the RC=2 fallback and ASAN detection.
  - Evidence: Header lines 11-17 say the same; that copy is the authoritative one.
  - Defence: Restates header lines 11-17 (dup to RC=2, fallback to kai_cons, ASAN catches a missed guard). Trailing comments on lines 37-38 are separate.
- **Second judge** (remove, net 5, risk low): Repeats the header's explanation of the RC=2 fallback and ASAN detection.

## `examples/perceus/reuse_cons_basic.kai`

### 12-33  net 18, risk low, false-comment
- **Claim** (P334-25, C4-false-comment, 12-33): Claims a v1 limit: match emit increfs head and tail so only the outermost cell is reused and inner cells allocate. It also cites stage2/compiler.kai.
  - Evidence: Lines 49-52 of the same file say the pattern hits reuse on every cell, and reuse_diagonal_guard.kai lines 1-6 say arms move children without incref. stage2/compiler.kai does not exist.
  - Defence: The v1-limit text is false, but the claim's counter-evidence (lines 49-52, every cell reused) is false too. Built and ran with KAI_TRACE_RC on both backends: cons allocs=20 for a 10-element build plus map, no reuse_in_place line, and the emitted map_inc calls kaix_cons with a NULL reuse token. So fix lines 49-52 and the stage2/Makefile issue118 comment as well, and do not restate a reuse claim. The missing cons reuse may deserve its own look.
- **Second judge** (remove, net 22, risk low): The v1 outermost-only limit contradicts the comment in main (reuse on every cell) and move semantics. Lines 1-11 already give the purpose.

## `examples/perceus/reuse_diagonal_guard.kai`

### 19-20  net 1, risk low, false-comment
- **Claim** (P334-27, C4-false-comment, 19-20): Says wrap 'must NOT reuse (would orphan l)', contradicting the file header.
  - Evidence: Header lines 3-7 say that with a uniquely owned donor a rebuild may move children to any slot or wrap them in fresh nodes without orphaning, and names wrap as that shape.
  - Defence: The rationale 'would orphan l' contradicts the header and perceus_reuse.kai:219-224 (non-diagonal rebuilds are sound for a uniquely owned donor). The emitted wrap does not reuse today (only bump calls kaix_variant_reuse_move_k), so drop the 'must NOT' rule rather than claim wrap reuses. Keep the note on _c. Comment only, so risk is low, not medium.
- **Second judge** (remove, net 1, risk low): 'Must NOT reuse' contradicts the header. Replace with one line: non-diagonal, fresh node in a pointer slot and binders moved cross-slot.

## `examples/perceus/reuse_pass_ordering.kai`

### 1-20  net 4, risk low, false-comment
- **Claim** (P337-1, C4-false-comment, 1-20): The header says double_all is invoked many times in a tight loop, but main makes three chained calls on one list. It also carries an issue number and an 'Expected: tier1-asan green' plan line (C2).
  - Evidence: Lines 13-14 against lines 42-45: build(5, []), then r1, r2 and r3. No loop exists. Lines 1 and 20 hold 'Issue #118' and the tier expectation.
  - Defence: Read the file. main makes three chained calls and there is no loop, so lines 13-14 are false. Lines 1 and 20 are an issue label and tier expectation. Keep the incref vs match-exit decref use-after-free invariant (lines 14-16), rewritten; lines 16-18 repeat it.
- **Second judge** (remove, net 14, risk low): There is no tight loop, only three chained calls. Keep a few lines on reuse RC safety under ASAN.

## `examples/perceus/reuse_record_basic.kai`

### 1-14  net 4, risk low, false-comment
- **Claim** (P337-2, C4-false-comment, 1-14): The header cites docs/perceus-hanga-roa-phase0-audit.md, which does not exist, with a stale site count, and narrates issue #210 (C2).
  - Evidence: ls of that path fails. docs/ holds perceus-anga-roa-phase0-audit.md. Lines 1 and 5 cite the issue number.
  - Defence: ls shows docs/perceus-hanga-roa-phase0-audit.md does not exist (only anga-roa), so lines 12-14 are a dead pointer with a stale count. Keep the shape-predicate and uniqueness-fallback explanation, without the issue number.
- **Second judge** (remove, net 4, risk low): Cites a nonexistent audit doc and issue numbers. Keep the same-type predicate and unique-refcount condition.

## `examples/perceus/reuse_variant_basic.kai`

### 1-13  net 3, risk low, false-comment
- **Claim** (P337-3, C4-false-comment, 1-13): The header cites the nonexistent docs/perceus-hanga-roa-phase0-audit.md and carries issue #210 (C2).
  - Evidence: docs/ has only perceus-anga-roa-phase0-audit.md. Issue numbers are on lines 1 and 6.
  - Defence: Same dead doc path (lines 11-13). The rest of the header is a current contract apart from the issue numbers.
- **Second judge** (remove, net 3, risk low): Cites a nonexistent audit doc. Keep the reuse mechanism without issue numbers.

## `examples/perceus/reuse_variant_no_misfire.kai`

### 1-15  net 7, risk low, false-comment
- **Claim** (P337-4, C4-false-comment, 1-15): The header says the shape predicate compares mangle_ty strings (Maybe_O_Int_C vs Maybe_O_Bool_C) over a Maybe type. The code compares types structurally and the fixture uses Option. It also narrates the pre-#210 predicate (C2).
  - Evidence: stage2/compiler/perceus_reuse.kai pcs_shape_matches calls prc_same_ty(a, b), not mangle_ty. Lines 17 and 22 are Option[Int].
  - Defence: pcs_shape_matches in perceus_reuse.kai compares types with prc_same_ty, not mangle_ty strings, and the fixture uses Option, not Maybe. Keep the invariant: a same-arity but different-type rebuild is not reused, while bump's arm is.
- **Second judge** (remove, net 9, risk low): Describes mangle_ty string comparison and Maybe, which do not match the code and fixture. Keep that a same-arity, different-type rebuild must not reuse, while bump's arm does.

## `examples/perceus/scalar_fn_sig_deep_recursion.kai`

### 1-17  net 12, risk low, history-comment
- **Claim** (P337-9, C2-history, 1-17): The header is issue numbers and before/after narrative about the old LLVM backend signatures.
  - Evidence: Lines 1, 5 and 8-13 cite #718 and #706 and describe what LLVM emitted 'Before #718'. Only the backend-parity reason and the non-tail recursion note need to stay.
  - Defence: Lines 8-13 narrate the pre-change LLVM signatures and lines 1 and 5 carry issue numbers. Keep: UFn scalar signature, deliberately non-tail recursion, backend parity.
- **Second judge** (remove, net 12, risk low): Keep the trap (recursion is deliberately non-tail so every frame is real) and backend agreement. Drop the old LLVM story.

## `examples/perceus/selftail_borrowed_local_1328.kai`

### 5-7  net 1, risk low, history-comment
- **Claim** (P337-10, C2-history, 5-7): Narrates the old leak ('was fully orphaned ... until the per-path drop').
  - Evidence: Past-tense description of the pre-fix behaviour. The current rule is that the per-path drop releases the birth ref before the goto.
  - Defence: Past-tense narrative, but the invariant (only the per-path drop releases the birth ref before the goto) is not visible in the code and must stay in present tense, so only about 1 line net goes.
- **Second judge** (remove, net 1, risk low): Keep why the collectors decline and that the per-path drop must release the birth ref before the goto. Drop the past-leak narration.

## `examples/perceus/selftail_nested_variant_binder_1025.kai`

### 1-33  net 13, risk low, history-comment
- **Claim** (P337-11, C2-history, 1-33): A long bug chronicle with issue numbers and Pre-fix/post-fix narrative, repeated at lines 32-33.
  - Evidence: Lines 1-21 cite #1025, #858 and #860 and 'the residual UAF hit'. Line 33 says the native miscompile 'returned a constant'. The durable facts are the three trigger conditions.
  - Defence: Issue numbers and pre-fix/post-fix chronicle are banned. Keep the three trigger conditions and why there are a single-level and a 6-field nested binder case.
- **Second judge** (remove, net 14, risk low): Keep the three trigger conditions and the two nesting shapes. Drop issue numbers, the chronicle and the repeat at lines 32-33.

## `examples/perceus/single_use_param_branch_leak_1303.kai`

### 1-8  net 4, risk low, false-comment
- **Claim** (P338-1, C4-false-comment, 1-8): The header says tag_of mirrors variant_head_tag_for and that the named make target asserts leaked=0. Also issue number and Pre-fix narrative (C2).
  - Evidence: variant_head_tag_for appears nowhere in stage0 or stage2 compiler and runtime sources. The test-perceus-1303-single-use-branch-leak recipe asserts leaked < 100.
  - Defence: variant_head_tag_for no longer exists in compiler sources (only in lane docs and this file), and the recipe asserts leaked < 100, not leaked=0. Keep the release-on-every-path invariant and the branch shape.
- **Second judge** (remove, net 5, risk low): The gate asserts leaked < 100, not 0, and no variant_head_tag_for function was found. Keep the release-on-every-skip-path invariant.

## `examples/perceus/tco_accumulator_no_leak.kai`

### 1-29  net 22, risk low, false-comment
- **Claim** (P338-4, C4-false-comment, 1-29): The header names a test-tco-llvm-709 target and emit_llvm.kai that do not exist, and describes an LLVM text backend with every param boxed. It is also an issue and lane chronicle (C2).
  - Evidence: grep finds no test-tco-llvm-709 and no stage2/compiler/emit_llvm*. llvm_emit_tcrec_goto survives only in a comment at driver_mono.kai:361. The sibling scalar_fn_sig fixture states scalar signatures for UFns. The leak is actually pinned by tools/baselines/rc-leak (0:0).
  - Defence: grep finds test-tco-llvm-709 and emit_llvm.kai only in this header and lane docs; no such target or file exists. The retention check is the rc-leak pin (0:0). Keep the purpose and why acc must leave the small-int cache.
- **Second judge** (remove, net 22, risk low): The named make target and emit_llvm.kai do not exist. Keep that leaked must not depend on N, and why acc + n leaves the small-int cache.

## `examples/perceus/tco_double_incref_repro.kai`

### 1-18  net 12, risk low, history-comment
- **Claim** (P338-5, C2-history, 1-18): Before-and-after narrative of the double-incref fix, with pasted emitted C.
  - Evidence: 'Before the fix ... After the fix' with issue #212. The durable fact is that a spread of an already dup'd accumulator takes no extra incref.
  - Defence: Before/after narrative with pasted C. Keep: a spread of an already dup'd accumulator takes no extra incref, and the fixture also runs under ASan.
- **Second judge** (remove, net 13, risk low): Keep the invariant that spreading the accumulator in a TCO cons adds exactly one reference.

## `examples/perceus/tco_mixed_param_boxed_acc.kai`

### 1-14  net 9, risk low, history-comment
- **Claim** (P338-6, C2-history, 1-14): Narrates the former all-raw i64 lowering and the fix, with an issue number.
  - Evidence: Lines 3-13: 'used to treat every param', 'The fix threads'. It names the retired LLVM backend path.
  - Defence: History of the former all-raw lowering. Keep: mixed raw scalar and boxed params must round-trip on both backends.
- **Second judge** (remove, net 10, risk low): Keep the invariant: in a mixed raw/boxed self-tail signature, the boxed accumulator must stay boxed at every lowering site.

## `examples/perceus/tco_self_recursion_constant_space.kai`

### 1-9  net 6, risk low, history-comment
- **Claim** (P338-7, C2-history, 1-9): Issue number and 'used to overflow the LLVM stack' narrative about the old LLVM emitter.
  - Evidence: Lines 1-9. Only 'constant stack on both backends at 5M iterations' is current.
  - Defence: Issue number and old emitter narrative. Keep: constant stack on both backends at 5M iterations.
- **Second judge** (remove, net 6, risk low): Keep constant-stack TCO on both backends and that 5M iterations exceed any stack budget.

## `examples/perceus/tcrec_goto_owned_binder_1302.kai`

### 4-7  net 1, risk low, history-comment
- **Claim** (P338-8, C2-history, 4-7): 'before the fix; leaked stays flat ... after' and the reference to what an earlier pre-inject could not cover.
  - Evidence: Lines 4-7 describe the pre-fix state, not current behaviour beyond the release obligation.
  - Defence: 'Before the fix' and 'could not cover' are history. The goto path's duty to release scrutinees and bind-increfs, and the guarded-arm shape, must stay.
- **Second judge** (remove, net 1, risk low): State that leaked stays flat in list length. Drop the before/after and pre-inject history.

## `examples/perceus/trap_var_captured_take.kai`

### 3-4  net 1, risk low, false-comment
- **Claim** (P339-9, C4-false-comment, 3-4): Says the growth baseline pins what each trapped worker keeps on C, but there is no growth pin and nothing grows per worker.
  - Evidence: tools/baselines/rc-growth/trap_var_captured_take does not exist (growth must be 0), and the rc-leak pin is 4:4, equal on both backends.
  - Defence: There is no rc-growth file, so growth is pinned at 0, and the leak pin 4:4 is equal on both backends. 'What each trapped worker keeps on C' implies retention that does not exist.
- **Second judge** (remove, net 1, risk low): tools/baselines/rc-growth has no pin for this fixture (only rc-leak 4:4), so the growth-baseline sentence is false.

## `examples/perceus/trmc_list_build_large.kai`

### 20-22  net 3, risk low, bloated-comment
- **Claim** (P339-11, C3-bloat, 20-22): Repeats the header's explanation that last consumes one cell at a time in constant stack.
  - Evidence: Header lines 4-5 say the same.
  - Defence: Header lines 4-5 already say last consumes one cell at a time in constant stack. The move-tail-drop-head detail adds no trap.
- **Second judge** (remove, net 3, risk low): The header already says last consumes cell by cell in constant stack.

## `examples/perceus/trmc_real_slot_donor_elision.kai`

### 9-11  net 1, risk low, false-comment
- **Claim** (P339-12, C4-false-comment, 9-11): Says 20,001 cells plus their Reals are live at exit and count as leaked. The structure is consumed and the pinned leak is 1.
  - Evidence: tools/baselines/rc-leak/trmc_real_slot_donor_elision is 1:1. c's last use is sum_keys at line 45.
  - Defence: c is consumed by sum_keys and the pin is 1:1, so '20,001 cells plus Reals live at exit' is false. Keep the note that the keys fold detects a lost slot.
- **Second judge** (remove, net 1, risk low): The rc-leak pin is 1:1, so 20,001 cells are not counted as leaked at exit. Keep that an orphan per node shows in leaked and that the keys fold detects lost slots.

## `examples/perceus/unbox_bench.kai`

### 1-16  net 8, risk low, history-comment
- **Claim** (P340-13, C2-history, 1-16): Phase/M3 history and design-doc narration. 'Not a hard tier1 gate' is also false, since test-tco-perceus-wrap compiles, greps and diffs this file.
  - Evidence: 'Pre-Phase-2 ... post-M3'. stage2/Makefile 6107-6119 gates on this fixture and its .out.expected.
  - Defence: Phase history. 'Not a hard tier1 gate' is false: test-tco-perceus-wrap compiles, probes and diffs this file. Keep the purpose and the c.ref pointer.
- **Second judge** (remove, net 8, risk low): Drop phase history and the false 'not a gate' line (test-tco-perceus-wrap uses the file). Keep the C reference pairing and timing commands.

### 66-80  net 12, risk low, history-comment
- **Claim** (P340-14, C2-history, 66-80): 15-line bug history (issue #89/#42/#102, tracker doc, pre-fix behaviour) where 2-3 lines state the invariant: 1M self-tail calls through a perceus-wrapped body must stay in constant stack.
  - Evidence: The Makefile comment above test-tco-perceus-wrap carries the same account.
  - Defence: Bug history. The invariant (1M self-tail calls through a perceus-wrapped body stay in constant stack) fits in 2-3 lines, and the Makefile comment above the gate carries the account.
- **Second judge** (remove, net 12, risk low): Two or three lines suffice: 1M self-tail calls through a perceus-wrapped body must stay in constant stack.

## `examples/perceus/unbox_bench_real.kai`

### 1-19  net 8, risk low, history-comment
- **Claim** (P340-15, C2-history, 1-19): Lane name (Tongariki), phase labels and pre-extension performance figures in the header.
  - Evidence: '(Tongariki Real-unboxing extension)', 'The pre-extension gap ... was ~50-100x'.
  - Defence: Lane name and pre-extension performance figures. No stage2/Makefile reference to this file was found, so its 'not a hard gate' line is true and may stay.
- **Second judge** (remove, net 9, risk low): Lane name, phases and old performance figures. Keep the C reference pairing and timing commands.

### 74-83  net 8, risk low, history-comment
- **Claim** (P340-16, C2-history, 74-83): Issue numbers and pre-fix overflow narration repeated from unbox_bench.kai.
  - Evidence: 'Issue #89 ... Pre-fix the loop overflowed ... issues #42 / #102'.
  - Defence: Issue numbers and pre-fix narration repeated from unbox_bench.kai. Two lines state why N is 1M.
- **Second judge** (remove, net 8, risk low): Repeats unbox_bench's history. Keep a one- or two-line invariant for the Real accumulator.

## `examples/perceus/unbox_phase2_arith.kai`

### 1-13  net 4, risk low, false-comment
- **Claim** (P340-7, C4-false-comment, 1-13): Header states the output is 30 (it is 42) and that the structural grep forbids `kai_int(` wrappers (the gate has no such check). It also narrates M3 phase history.
  - Evidence: Built and run with installed kai: 42 (3, 21, 18, 42 % 100). Makefile 5810-5819 checks only raw a/s and op_add/op_mul. There is no .out.expected.
  - Defence: Built and ran: prints 42, not 30. The gate has no kai_int( grep. No .out.expected pins the header.
- **Second judge** (remove, net 7, risk low): The gate greps op_add and op_mul, not kai_int(, and the stated output 30 is wrong. Keep the raw-int64 purpose.

## `examples/perceus/unbox_phase2_cond.kai`

### 1-10  net 3, risk low, false-comment
- **Claim** (P340-8, C4-false-comment, 1-10): States the output is 30 (it is 42) and that the grep forbids `kai_op_eq_v(`. The integer-cond gate never greps eq_v, only the real variant does.
  - Evidence: Built and run: 42. Makefile 5825-5834 greps raw big/neq, op_lt and truthy only.
  - Defence: Built and ran: prints 42, not 30. The integer cond gate greps only op_lt and truthy, not eq_v.
- **Second judge** (remove, net 4, risk low): The integer gate does not grep eq_v and the output is not 30. Keep what collapses to native operators.

## `examples/perceus/unbox_phase2_match_scalar.kai`

### 9-13  net 3, risk low, false-comment
- **Claim** (P340-10, C4-false-comment, 9-13): Claims the self-hosted compiler source has no match producing a scalar, so this fixture is the only thing exercising the path. The same claim is in the Makefile comment.
  - Evidence: stage2/compiler/closure_spec.kai `first_fn_param_idx(...) : Int = match ps {...}` and effect_instance.kai `frame_slot_index(...) : Int = match ...` are matches with Int results.
  - Defence: The claim is false: closure_spec.kai first_fn_param_idx and effect_instance.kai frame_slot_index are match expressions returning Int. The Makefile comment repeats it. The structural greps on this fixture are live and stay.
- **Second judge** (remove, net 3, risk low): The claim that the compiler has no scalar-producing match and this is the only exercise is not credible (a sibling match fixture is also gated). Keep that arms must be unboxed and agree with the C oracle. Fix the same claim in the Makefile.

## `examples/perceus/unbox_phase2_pow_idiv.kai`

### 1-21  net 10, risk low, history-comment
- **Claim** (P340-12, C2-history, 1-21): Issue #90/#315 narration and 'Phase 2 v1 routed...' history. Only the current lowering rules (lines 11-17) need to stay.
  - Evidence: Past-tense account of removed boxed helpers and the removed `//` operator. CLAUDE.md bans issue numbers and narrative.
  - Defence: Issue numbers and past-design narration, banned by CLAUDE.md. The lowering rules in roughly lines 11-21 are a real invariant and should stay, so the net saving is smaller than claimed.
- **Second judge** (remove, net 10, risk low): Drop the #90/#315 and v1 history. Keep the raw Int / rule, the ^ literal exponent 0..64 unroll with its boxed fallback, and what the structural grep asserts.

## `examples/perceus/unbox_phase2_r8_let_in_interp.kai`

### 1-20  net 15, risk low, false-comment
- **Claim** (P340-11, C4-false-comment, 1-20): Describes the removed demote-to-MBoxed fix and says the grep requires `KaiValue *kai_n` and forbids `int64_t kair_n`. The gate requires the opposite (n raw). The run command also names a file that does not exist.
  - Evidence: Makefile 5893-5915 says the demote is gone and greps `r_n_N = 42LL` plus a raw int64_t n. The header cites r8_let_int_in_interp.kai.
  - Defence: The header describes a demote-to-MBoxed that the gate says is gone and now asserts the opposite (raw n). The run path it cites does not match the file name. Keep a short synopsis.
- **Second judge** (remove, net 15, risk low): Describes a demote-to-boxed fix, but the Makefile gate requires n to stay raw, and the named run file does not exist. Keep one short line: an interpolated let stays unboxed and must still compile.

## `examples/perceus/variant_int_payload_no_immortal.kai`

### 1-27  net 18, risk low, bloated-comment
- **Claim** (P340-19, C2-history, 1-27): Root-cause essay with issue number, benchmark timings and fix history. The invariant (a variant with a tagged-Int slot is never immortalised, so rebuilt trees are freed) fits in a few lines.
  - Evidence: 'Issue #855', 'Root cause', 'N=80K -> >70 s', 'Fix (stage2/runtime.h)'.
  - Defence: Root-cause essay with issue number and timings. The invariant (a variant with a tagged-Int slot is never immortalised) compresses to a few lines.
- **Second judge** (remove, net 19, risk low): Root-cause essay with benchmark timings. Keep the invariant that a tagged-Int slot disqualifies immortalisation, and that the parity harness gates native == C.

## `examples/perceus/variant_nested_discriminant_dup_1025.kai`

### 1-14  net 8, risk low, history-comment
- **Claim** (P340-20, C2-history, 1-14): Issue number and pre-fix narration around a short invariant: alias binders at every depth are dup'd.
  - Evidence: 'Issue #1025', 'read-after-free pre-fix', 'The dup set is now the recursive alias-binder collector'.
  - Defence: Issue number and pre-fix narration. Keep the invariant that alias binders at every depth are dup'd and that lookup runs twice on purpose.
- **Second judge** (remove, net 8, risk low): Keep: alias binders at every nesting depth are dup'd, and lookup runs twice to expose a use-after-free.

## `examples/perceus/variant_projkind_read_1160.kai`

### 1-20  net 1, risk low, false-comment
- **Claim** (P340-27, C4-false-comment, 1-20): Says every binder k, r and c is forced boxed by landing in a list. Only k does: r is added to a Real accumulator and c is matched on. The header also carries a stage/issue label.
  - Evidence: collect_keys binds only k. sum_reals does `acc + r` and count_reds does `match c`.
  - Defence: Comment is false: only k is collected into a list; r is added to a Real accumulator and c is matched on. It also carries a stage and issue label.
- **Second judge** (remove, net 3, risk low): Only k goes into a list; r is summed and c is matched. Correct that and drop the stage and issue label, keeping the KProjKind description and the big-key purpose.

## `examples/phase4/euler1.kai`

### 4-4  net 1, risk low, history-comment
- **Claim** (P340-49, C2-history, 4-4): 'Ported from demos/euler1.kai' history note that cites a missing path.
  - Evidence: demos/euler1.kai is now demos/euler1/main.kai.
  - Defence: Porting note citing a path that no longer exists.
- **Second judge** (remove, net 1, risk low): Porting note citing demos/euler1.kai.

## `examples/pipes/leading_pipe_map.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P340-32, C2-history, 1-6): Issue and milestone labels (#130, m7b #9, #422) and a stylistic parity rationale.
  - Evidence: 'issue #130', '(m7b #9)', 'per issue #422 the arrow form ... would chain correctly too'.
  - Defence: Issue and milestone labels plus a style rationale. A one or two line synopsis is enough.
- **Second judge** (remove, net 4, risk low): Keep only that a leading | continues the chain.

## `examples/pipes/leading_pipe_mixed.kai`

### 4-5  net 2, risk low, false-comment
- **Claim** (P340-31, C4-false-comment, 4-5): Says `(x) => body` greedily absorbs the next pipe, so a lambda block is needed. Arrow bodies now stop at pipe operators.
  - Evidence: Commit da18bae36 'terminate arrow-lambda body at pipe operators'. leading_pipe_map.kai lines 5-6 and lambda_body_spans_pipes.kai line 18 say the opposite.
  - Defence: Ran an arrow-lambda pipe chain with the installed kai: it prints 3, 5, 7, so arrow bodies stop at the next pipe.
- **Second judge** (remove, net 2, risk low): Arrow lambda bodies now stop at the next pipe, so the stated reason is wrong.

## `examples/pipes/pipe_list_map_baseline.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P340-42, C2-history, 1-4): Narrates the removed hardcoded head_module_for table and issue #594.
  - Evidence: 'The historical hardcoded `head_module_for("List")` table is gone ... pre-#594 path'.
  - Defence: Narrates a removed table and an issue number. Keep one line: `|` on a list resolves to core.list.map.
- **Second judge** (remove, net 2, risk low): Keep one line or two: list | f resolves to core.list.map by head-owner convention.

## `examples/pipes/pipe_with_effect.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P340-43, C2-history, 1-6): Issue number and pre-#594 hardcoded-entry history.
  - Evidence: 'Pre-#594 this worked through the hardcoded `List` entry'.
  - Defence: History. The effect-row propagation invariant in lines 2-4 stays.
- **Second judge** (remove, net 3, risk low): Keep that the lambda effect row must propagate through the pipe rewrite.

## `examples/portfolio/portfolio.kai`

### 1-15  net 8, risk low, false-comment
- **Claim** (P340-47, C4-false-comment, 1-15): Says it is an aspirational POST-PHASE-4 target that needs future lane work to compile, citing docs/m12.8-followup.md. It compiles today and is a build smoke test; the doc does not exist.
  - Evidence: stage2/Makefile 320-325 compiles it and diffs portfolio.out.expected (also 343 and 11177). docs/m12.8* is absent.
  - Defence: The file is compiled and its output diffed in stage2/Makefile (kaic2-fast smoke), so it is not aspirational, and docs/m12.8* does not exist. Keep a short description.
- **Second judge** (remove, net 8, risk low): It compiles today and is a build smoke test, and the cited doc is absent. Keep a short title and feature list without bug labels or postfix-syntax claim.

## `examples/protocols/bare_narrow_in_assert.kai`

### 2-12  net 5, risk low, history-comment
- **Claim** (P343-30, C2-history, 2-12): Issue numbers and a before-the-fix narrative (also '#235 now' on line 19).
  - Evidence: 'Issue #758', 'Before the fix, `test` / `bench` / `check` bodies were never run through HM inference'.
  - Defence: Issue numbers and before-the-fix story. Keep that test bodies are inferred so bare calls narrow, and the --test note; line 1 mark stays.
- **Second judge** (remove, net 6, risk low): Keep the narrowing-by-first-argument rule inside test bodies and the --test compile note.

## `examples/protocols/boundary_tagging_597.kai`

### 1-18  net 4, risk low, history-comment
- **Claim** (P343-20, T2-weak-oracle, 1-18): Claims to verify that synthesised decls inherit module_origin, which runtime output cannot observe. Lines 15-18 also narrate a past refactor and gate.
  - Evidence: Golden '7 / pos / non-pos' is the same whatever module_origin the synthesised decls carry.
  - Defence: Runtime output cannot see module_origin, and partition_decls_by_origin no longer exists in stage2. Lines 15-18 are narrative. Keep the test itself: docs/lane-experience-issue-758.md records it catching a regression in zero-Self return dispatch of op().
- **Second judge** (remove, net 4, risk low): Only the narration in lines 15-18 (past refactor and tier0 gate) is removable. The fixture stays as a compile-and-run check of both synthesis sites.

## `examples/protocols/default_polymorphic.kai`

### 1-14  net 2, risk low, history-comment
- **Claim** (P343-32, C2-history, 1-14): Issue and PR numbers and an anecdote about breaking main.
  - Evidence: 'Issue #258 / PR #736', '(that mistake red-ed main once)', 'whose arity-0 boxed shim PR #736 added'.
  - Defence: Issue/PR numbers and anecdote. Keep the trap: redefining the stdlib protocol or impls is a duplicate impl error.
- **Second judge** (remove, net 4, risk low): Drop issue numbers and the anecdote. Keep the duplicate-impl trap, the return-position Self resolution and how the chosen impl is observed.

## `examples/protocols/derive_ord_no_impl.kai`

### 1-11  net 6, risk low, false-comment
- **Claim** (P343-9, C4-false-comment, 1-11): Header says the synthesised cmp expands to cmp(a.tag, b.tag) and the typer rejects that call with no matching (Tag, Tag) impl; also carries the m12.8.z label.
  - Evidence: The golden is the derive validator's refusal: 'cannot `#[derive(Ord)]` for `Tagged`' / 'no `Ord` impl for field `tag`', not a typer call error.
  - Defence: Ran it: the error is the derive validator's 'cannot #[derive(Ord)] for Tagged: no Ord impl for field tag', not a typer call mismatch. Keep the intent that every field type needs Ord. No golden pins a line number.
- **Second judge** (remove, net 7, risk low): The expected diagnostic comes from the derive check ('no Ord impl for field'), not from a rejected cmp call. Keep a two or three line statement.

## `examples/protocols/eq_in_interpolation.kai`

### 1-12  net 6, risk low, history-comment
- **Claim** (P343-38, C2-history, 1-12): Issue number and pre-fix account of the rename pass.
  - Evidence: 'Issue #443', 'Pre-fix, `lower_protocols`'s rename pass only saw ...'
  - Defence: Issue number and pre-fix account. Keep that the rename pass re-runs after interpolation desugar and that Show is needed for the desugar to fire.
- **Second judge** (remove, net 7, risk low): Keep that protocol ops inside interpolation need the post-interp rename, and that Show is required for the desugar to fire.

## `examples/protocols/eq_ord_sugar_custom.kai`

### 14-15  net 2, risk low, false-comment
- **Claim** (P343-8, C4-false-comment, 14-15): Says nested record fields are a follow-up because records get no dispatchable head tag at construction.
  - Evidence: Records are stamped with head tags (stage2/compiler/rec_stamp.kai:29, kir.kai:279), and eq_nested_field_impl.kai pins nested record impl Eq dispatch.
  - Defence: Stale: eq_nested_field_impl.kai pins == dispatching a nested record field's impl Eq, and rec_stamp.kai stamps record head tags.
- **Second judge** (remove, net 2, risk low): A probe with installed kai 0.210.2 showed a custom record Eq firing when nested inside a variant, so the follow-up note is stale.

## `examples/protocols/free_fn_bound_unenforced_callsite.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P343-42, C2-history, 1-5): Issue number and past-behaviour sentence.
  - Evidence: 'pre-#1099 this compiled with `Q`'
  - Defence: Issue number and past behaviour; golden pins no line number, so trimming is safe.
- **Second judge** (remove, net 1, risk low): Drop the issue number and pre-fix sentence; keep the call-site bound rule.

## `examples/protocols/from_string_in_return.kai`

### 1-12  net 2, risk low, history-comment
- **Claim** (P343-49, C2-history, 1-12): Issue number, 'Form 1' label and before-the-fix panic.
  - Evidence: 'Issue #341 Form 1', 'Before the fix, `from_string` stayed on the runtime dispatcher'.
  - Defence: Issue number, plan label and before-the-fix panic.
- **Second judge** (remove, net 3, risk low): Drop the issue, Form 1 label and before-the-fix panic; keep the return-position rule and both examples.

## `examples/protocols/hash_derive_real_field.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P343-50, C2-history, 1-6): Issue number and change narrative.
  - Evidence: 'Issue #373 ... now type-checks — `Real` was added ... no longer collide'.
  - Defence: Issue number and change narrative; keep the field-sensitivity property.
- **Second judge** (remove, net 4, risk low): Keep that derived Hash over Real and String fields is field-sensitive.

## `examples/protocols/hash_real_and_result.kai`

### 1-15  net 2, risk low, history-comment
- **Claim** (P343-51, C2-history, 1-15): Issue numbers and description of the old additive hash offsets.
  - Evidence: 'issue #373/#374 §4', 'the old additive offsets', 'used to both hash to 3'.
  - Defence: Issue numbers and old offsets; keep the truncation and variant-collision properties.
- **Second judge** (remove, net 3, risk low): Keep that Real hashes by bits, not truncation, and that variant tags must separate equal payloads.

## `examples/protocols/hash_string_distribution.kai`

### 1-11  net 2, risk low, history-comment
- **Claim** (P343-52, C2-history, 1-11): Issue number and old length-only hash narrative.
  - Evidence: 'Issue #373', 'The old `string_length` body hashed ...'
  - Defence: Issue number and old implementation; keep why the golden prints comparisons, not digests.
- **Second judge** (remove, net 4, risk low): Keep the no-collision property and why comparisons are printed rather than digests.

## `examples/protocols/m12_8_compiler_shapes.kai`

### 1-8  net 4, risk low, false-comment
- **Claim** (P343-10, C4-false-comment, 1-8): Says the compiler's selfhost pipeline cannot use these protocols because its bootstrap does not load stdlib/protocols.kai; also milestone labels.
  - Evidence: stage2/compiler/ast.kai:17,27,206 use #[derive(BinSerialize)], and BinSerialize is declared at stdlib/protocols.kai:595.
  - Defence: The stated reason is false: the compiler uses #[derive(BinSerialize)] 97 times, declared in stdlib/protocols.kai. It is true that no compiler decl derives Show/Eq/Hash/Ord, but not because the file is not loaded. docs/stage2-design.md cites the fixture, not this text.
- **Second judge** (remove, net 4, risk low): The compiler itself uses #[derive] on its types, so the claim that it cannot use these protocols is stale. Keep what shapes are exercised.

## `examples/protocols/m12_8_local_param_shadows_op.kai`

### 1-15  net 3, risk low, history-comment
- **Claim** (P343-53, C2-history, 1-15): Milestone label and pre-fix narrative.
  - Evidence: 'm12.8.x', 'Pre-fix the rename pass unconditionally swapped ...'
  - Defence: Milestone label and pre-fix narrative.
- **Second judge** (remove, net 8, risk low): Keep that a parameter shadows a protocol op in value, call and passthrough positions.

## `examples/protocols/m12_8_phase2_show_real_bare_and_unit.kai`

### 1-9  net 6, risk low, false-comment
- **Claim** (P343-1, C4-false-comment, 1-9): Header says the impl body is bare real_to_string(__strip_unit(x)) and prints a bare number for Real<USD>; it also narrates the retired Phase 3 workaround.
  - Evidence: stdlib/protocols.kai:110-119 'impl[u: Measure] Show for Real<u>' appends ' ' plus unit_name(x). The golden reads 'with unit:    42.5 USD'. The file declares no impl.
  - Defence: False: stdlib/protocols.kai impl Show for Real<u> appends the unit name and the golden reads '42.5 USD'; the file declares no impl. Keep a two-line header saying unit-bearing values get the suffix and bare ones do not.
- **Second judge** (remove, net 6, risk low): The expected output is '42.5 USD', contradicting the claim of a bare numeric. Keep one or two lines on the single impl covering unit and bare Real.

## `examples/protocols/m12_8_phase2_show_real_compound.kai`

### 1-8  net 6, risk low, false-comment
- **Claim** (P343-2, C4-false-comment, 1-8): Header says this impl's body omits the unit suffix so the output is the bare numeric, plus Phase 3 history.
  - Evidence: No impl in the file. The stdlib impl appends the unit and the golden is 'rate = 0.92 EUR/USD'.
  - Defence: False: there is no impl in the file and the golden is 'rate = 0.92 EUR/USD'. Keep only that compound units render with their suffix.
- **Second judge** (remove, net 6, risk low): The output is '0.92 EUR/USD' and there is no user impl in the file. Keep a compound-unit Show line.

## `examples/protocols/m12_8_y_lambda_dispatch.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P343-60, C2-history, 1-5): Phase/bug labels and previous panic.
  - Evidence: 'phase 2 (Bug 2)', 'Previously panicked at runtime'.
  - Defence: Labels and previous panic; keep that lambda parameter types must be substituted before the rewrite.
- **Second judge** (remove, net 3, risk low): Keep: protocol calls inside higher-order lambdas resolve by concrete type.

## `examples/protocols/m12_8_y_nested_derive.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P343-61, C2-history, 1-6): Phase/bug labels and previous panic.
  - Evidence: 'phase 2 (Bug 1)', 'Previously panicked at ... added in phase 2'.
  - Defence: Labels and previous panic.
- **Second judge** (remove, net 4, risk low): Keep: nested derived Show dispatches to the inner impl.

## `examples/protocols/m12_8_y_postfix_method_call.kai`

### 1-6  net 4, risk low, false-comment
- **Claim** (P343-11, C4-false-comment, 1-6): Header and file name claim postfix `x.show()` method-call sugar, but the code only uses `x |> show()`.
  - Evidence: Lines 14, 19 and 22 are all '|> show()'; no '.show()' appears in code. Phase/Bug labels are also history.
  - Defence: Ran w.show() on installed kai 0.210.2: 'error: kaikai has no methods: write w |> show()'. The header describes a feature that does not exist; the code uses the pipe.
- **Second judge** (remove, net 4, risk low): The code uses x |> show(), not x.show(). Replace with a short accurate line.

## `examples/protocols/m12_8_y_postfix_no_impl.kai`

### 1-6  net 4, risk low, false-comment
- **Claim** (P343-12, C4-false-comment, 1-6): Header claims it rejects postfix `.show()` sugar and describes a dispatcher-panic path; the code uses `b |> show()`.
  - Evidence: Line 17 is 'print(b |> show())'; golden is 'no impl of `Show` for type `Bare`'.
  - Defence: Method-call syntax is rejected by the language and the code uses b |> show(). The dispatcher-panic desugar story is stale; the run gives a plain 'no impl of Show for type Bare'.
- **Second judge** (remove, net 4, risk low): The code uses b |> show(), not .show(). Keep that a missing impl is a type error.

## `examples/protocols/m12_8_y_show_real_unit.kai`

### 1-7  net 4, risk low, false-comment
- **Claim** (P343-3, C4-false-comment, 1-7): Header says it runs the user's impl 'below', which omits the suffix so the bare numeric appears, plus Phase 3 history.
  - Evidence: There is no impl below. The golden is 'a = 100 USD' / 'b = 50.5 EUR', produced by stdlib/protocols.kai:110-119.
  - Defence: False: there is no 'impl below' and the golden shows the suffix. The unit_name remark is the only true part.
- **Second judge** (remove, net 4, risk low): There is no user impl below and the output carries units. Keep interpolation of Real<u> and the unit_name check.

## `examples/protocols/multi_proto_op_pair_add.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P343-64, C2-history, 1-7): Issue number and pre-fix segfault account.
  - Evidence: 'Before the per-module shadow fix ... segfaulted'.
  - Defence: Issue number and pre-fix segfault; keep that a free prelude helper must not shadow the op.
- **Second judge** (remove, net 3, risk low): Keep that a free prelude helper such as complex add must not mask the protocol op in a bounded generic.

## `examples/protocols/poly_impl_multi_bound.kai`

### 1-12  net 2, risk low, bloated-comment
- **Claim** (P343-67, C2-history, 1-12): Issue numbers, 'Family 2' label and reference to the original fixture.
  - Evidence: 'Issue #174 ... Family 2', 'the original Issue #174 fixture made the same choice'.
  - Defence: Issue numbers and plan label. Keep that this is the only multi-bound syntax fixture and that the Eq bound is deliberately unused.
- **Second judge** (remove, net 8, risk low): Keep that this is a parse and typecheck only test of multi-bound impl constraints.

## `examples/protocols/poly_scalar_dispatch.kai`

### 2-21  net 12, risk low, history-comment
- **Claim** (P343-6, C2-history, 2-21): Long pre-fix crash narrative with branch label 'fix-proto-eq-abi' and a named stdlib test that used to crash. Keep only that builtin scalar impls are reached boxed through the impl table.
  - Evidence: Lines 2, 14-22 narrate 'Pre-fix ... SIGSEGV ... The fix registers'.
  - Defence: Pre-fix crash narrative with a branch label. Keep the invariant: unboxed builtin scalar impls need a boxed shim in the impl table because kai_op_eq calls them boxed (emit_shared_proto.kai registers __boxed).
- **Second judge** (remove, net 14, risk low): Keep the '# fixture: test' directive and the invariant that builtin scalar impls are reached boxed through the impl table.

### 22-23  net 1, risk low, false-comment
- **Claim** (P343-5, C4-false-comment, 22-23): Says the fixture is run by a 'test-proto-scalar-dispatch' make target.
  - Evidence: grep over Makefile, stage2/Makefile, tools and .github finds no such target; it runs through examples/protocols/FIXTURES.
  - Defence: No test-proto-scalar-dispatch target exists in any Makefile, script or workflow (only old lane docs). The fixture runs through FIXTURES with the '# fixture: test' mark on line 1, which must stay.
- **Second judge** (remove, net 1, risk low): No test-proto-scalar-dispatch target exists in the Makefiles. Drop that sentence.

## `examples/protocols/pow_operator.kai`

### 9-10  net 1, risk low, false-comment
- **Claim** (P343-7, C4-false-comment, 9-10): Names a companion negative fixture 'pow_operator_dim_nonliteral.err.expected' that does not exist.
  - Evidence: The only occurrence of that name in the repo is this comment; the companion is pow_operator_neg.kai.
  - Defence: pow_operator_dim_nonliteral does not exist. The real companion is pow_operator_neg.kai, which tests exactly that case; rename the reference.
- **Second judge** (remove, net 1, risk low): The named negative fixture does not exist.

## `examples/protocols/resolver_arity_overload.kai`

### 1-20  net 3, risk low, history-comment
- **Claim** (P343-71, C2-history, 1-20): Lane name and before-the-fix failure description.
  - Evidence: '(lane: resolver-arity)', 'Before the resolver-arity fix the rewrite would turn ...' (lines 18-20).
  - Defence: Lane name and before-the-fix failure; the arity rule stays.
- **Second judge** (remove, net 6, risk low): Keep the rule that the rewrite applies only when the arity matches; drop the lane name and before-fix text.

## `examples/protocols/resolver_local_shadow.kai`

### 1-21  net 3, risk low, history-comment
- **Claim** (P343-72, C2-history, 1-21): Lane name and before-the-fix narrative.
  - Evidence: '(lane: resolver-local-shadow)', 'Before the post-typer shadow fix ...'
  - Defence: Lane name and before-the-fix narrative; the shadow rule in both rewrites stays.
- **Second judge** (remove, net 8, risk low): Keep the same-arity local-function shadow rule, the qualified Show.show escape and the expected compact output.

## `examples/protocols/shared_op_name_546.kai`

### 1-9  net 3, risk low, history-comment
- **Claim** (P343-73, C2-history, 1-9): Issue number and before-the-fix misdispatch.
  - Evidence: 'Issue #546', 'Before the fix, the static rewrite fixed the protocol ...'
  - Defence: Issue number and previous misdispatch.
- **Second judge** (remove, net 4, risk low): Keep that shared op names are disambiguated by receiver type.

## `examples/protocols/user_proto_op_no_contaminate_core.kai`

### 1-17  net 5, risk low, history-comment
- **Claim** (P343-74, C2-history, 1-17): Issue, lane and route labels plus pre-cut behaviour.
  - Evidence: '(#962 Lane 2 — Route-1 cut)', 'Pre-cut, `lower_protocols` rewrote ...', 'liveness witness for the cut'.
  - Defence: Issue, lane and route labels and pre-cut story. Keep that core bodies are rewritten only against core-origin ops.
- **Second judge** (remove, net 9, risk low): Keep the invariant that user protocol ops never rewrite core bodies, with the is_space example.

## `examples/refinements/alias_arithmetic.kai`

### 1-11  net 4, risk low, history-comment
- **Claim** (P343-75, C2-history, 1-11): Issue numbers and before-the-fix account.
  - Evidence: 'Issues #449 + #505', 'Before #449/#505: the alias was kept as a fresh nominal `TyCon`'.
  - Defence: Issue numbers and before-the-fix account; keep the alias-behaves-as-inline rule.
- **Second judge** (remove, net 6, risk low): Keep that a refinement alias behaves as its inline form in arithmetic.

## `examples/refinements/contracts_passing.kai`

### 1-3  net 1, risk low, false-comment
- **Claim** (P343-14, C4-false-comment, 1-3): Calls itself the companion to 'the four runtime-panic fixtures in this directory'; also carries 'Issue #86 v2'.
  - Evidence: examples/refinements holds dozens of *.run.err.expected fixtures.
  - Defence: The directory holds 45 .run.err.expected fixtures, not four; also carries an issue number.
- **Second judge** (remove, net 1, risk low): There are far more than four runtime-panic fixtures, and the issue label is history. tools/test-check-parity.sh only references the file path.

## `examples/refinements/requires_complex_predicate.kai`

### 1-4  net 2, risk medium, history-comment
- **Claim** (P346-11, C2-history, 1-4): Issue numbers, 'v2' and a tracked follow-up plan. The durable fact is that the whole predicate is rendered, not the failing conjunct.
  - Evidence: 'Issue #86 v2' and 'part of the runtime-value follow-up tracked under #86'; the repo CLAUDE.md bans issue numbers and narrative in comments.
  - Defence: Issue numbers, 'v2' and a follow-up plan, banned by the repo CLAUDE.md. Keep that the whole predicate is rendered and the failing conjunct is not isolated. Update `declared at line 7` in the golden.
- **Second judge** (remove, net 2, risk medium): Keep that the whole predicate is rendered, not the failing conjunct. The .run.err.expected pins 'line 7', so it must be updated with the shorter header.

## `examples/refinements/requires_named_binding.kai`

### 1-4  net 2, risk medium, false-comment
- **Claim** (P346-7, C4-false-comment, 1-4): Says 'we do not yet print the runtime value', which is false. The header also carries an issue number.
  - Evidence: requires_named_binding.run.err.expected contains 'argument count was: -5'.
  - Defence: 'We do not yet print the runtime value' is contradicted by the golden (`argument count was: -5`), and the header carries an issue number. Keep one or two lines saying the binding name is rendered verbatim. Update `declared at line 7` in the golden.
- **Second judge** (remove, net 2, risk medium): The expected output prints 'argument count was: -5'. The .run.err.expected pins 'line 7', so update it too.

## `examples/refinements/requires_value_boxed_real.kai`

### 1-15  net 10, risk medium, bloated-comment
- **Claim** (P346-12, C2-history, 1-15): Fifteen-line essay with 'Issue #86 piece 2', 'piece-1' and 'piece-2' plan labels. Only the boxed-representation point (the value must be read from the boxed local) and its raw-unboxed companion need to stay.
  - Evidence: Lines 1-2 and 13-14 narrate delivery pieces; the expected output already shows which lines the panic carries.
  - Defence: The piece-1/piece-2 and issue narrative can go. Keep the non-obvious trap: `b` is boxed here, so the value comes from kai_b and not kair_b (refinements.kai documents the same repr rule), with requires_violation_real covering the raw path. Update `declared at line 18` in the golden.
- **Second judge** (remove, net 10, risk medium): Keep the boxed-local read trap and its raw companion fixture. The .run.err.expected pins 'line 18', so update it.

## `examples/refinements/requires_value_reused_binding.kai`

### 1-13  net 6, risk medium, bloated-comment
- **Claim** (P346-13, C2-history, 1-13): Issue and piece labels plus a long explanation. The fact to keep is that a Perceus dup around the predicate's read of `b` must be unwrapped to forward its value.
  - Evidence: 'Issue #86 piece 2' and references to the other piece's fixtures; contract_single_ident_node and expr_pred_ident_node exist in refinements.kai, so that rationale stays.
  - Defence: Issue and piece labels can go. Keep the invariant: a Perceus dup wraps the predicate's read of `b` and expr_pred_ident_node (refinements.kai, MkDup arm) must look through it, on the raw-unboxed repr. Update `declared at line 16` in the golden.
- **Second judge** (remove, net 8, risk medium): Keep that the Perceus dup around the predicate's read of b must be unwrapped to forward the value. The .run.err.expected pins 'line 16', so update it.

## `examples/refinements/requires_violation_char.kai`

### 1-6  net 5, risk low, false-comment
- **Claim** (P346-9, C4-false-comment, 1-6): Credits the Char rendering to an EChar arm in `expr_show_pred`, which no longer exists. The rest is 'Pre-v3 / v3 added' history with an issue number.
  - Evidence: grep -rn expr_show_pred stage2 --include='*.kai' returns nothing; commit 4dba6530d replaced the hand-written printer with fmt_expr_text.
  - Defence: Names an EChar arm of expr_show_pred, which no longer exists, plus Pre-v3/v3 history and an issue number. One line on Char literal rendering suffices. Update `declared at line 9` in the golden.
- **Second judge** (remove, net 5, risk low): expr_show_pred/EChar no longer exist and the text is version history; one line about the quoted Char literal suffices.

## `examples/refinements/requires_violation_diagnostic.kai`

### 9-12  net 4, risk low, false-comment
- **Claim** (P346-6, C4-false-comment, 9-12): Says the offending runtime value is not yet threaded through and points to a 'v2 sidebar' follow-up plan. The value is printed today.
  - Evidence: requires_violation_diagnostic.run.err.expected ends with 'argument b was: 0'.
  - Defence: The value is now printed (`argument b was: 0`). The call-site span is indeed still missing, but docs/refinements-and-contracts.md already records that, and it has no 'v2 sidebar' (the note there is 'v3 status'). Removing lines shifts the `declared at line 15` golden, so update the .run.err.expected in the same change.
- **Second judge** (remove, net 4, risk low): The offending value is printed today (checked: 'argument c was: _').

## `examples/refinements/requires_violation_string.kai`

### 1-7  net 6, risk low, false-comment
- **Claim** (P346-10, C4-false-comment, 1-7): Describes an `expr_show_pred` EStr arm that no longer exists, inside version history with an issue number.
  - Evidence: No expr_show_pred in stage2; commit 4dba6530d prints predicates with the formatter's expression printer.
  - Defence: Same as above for an EStr arm of the removed expr_show_pred. Keep one line saying a String literal is rendered with its quotes. Update `declared at line 10` in the golden.
- **Second judge** (remove, net 6, risk low): Describes an expr_show_pred arm that no longer exists, plus issue history.

## `examples/sequence/pipe_map_basic.kai`

### 2-7  net 6, risk low, false-comment
- **Claim** (P415-2, C4-false-comment, 2-7): History narration (pre-#201 / post-#201 parser desugaring) that names symbols which do not exist: head_module_for and kai_prelude_map.
  - Evidence: grep for head_module_for in stage1 and stage2, and for kai_prelude_map in stage0, stage1, stage2 and tools, returns nothing. The claim 'codegen still routes through kai_prelude_map' is false. Line 1 already states what the fixture covers.
  - Defence: head_module_for appears nowhere in the compiler, only in example comments. kai_prelude_map appears only in this comment and in another example's comment (closure_lifecycle_298.kai). A search for a concatenated "kai_prelude_" name or ## pasting producing it found nothing. The block is pre/post-refactor history naming symbols that no longer exist, and line 1 already says what is covered. This is a run fixture with no golden that depends on line numbers.
- **Second judge** (remove, net 6, risk low): Parser history naming head_module_for and kai_prelude_map, which do not exist.

## `examples/shadowing/export_ambiguous_constructor.kai`

### 1-17  net 12, risk low, history-comment
- **Claim** (P415-6, C2-history, 1-17): Essay about the former rejection (PR #507, 'Plan B', 'this fixture's old shape'). Only the present contract needs to stay: the declaration compiles, annotation picks Respuesta.Ok, and the prelude Ok is unaffected.
  - Evidence: 'would previously be rejected up front by the m12.8.x diagnostic (PR #507)', 'Plan B (issue #644 / closing this fixture's old shape)'.
  - Defence: This is history (PR numbers, 'Plan B', 'would previously be rejected'). The mechanism it describes is also stale: add_variants_loop (infer_env_schemes.kai) binds constructors by SymId through env_bind_ctor, with no 'qualified-only when bare Ok is occupied' path, and no 'qualified-only' text exists in stage2/compiler. Keep about 5 lines with the current contract: the declaration compiles, annotation picks Respuesta.Ok, and the prelude Ok still resolves. Run fixture, so line numbers do not matter.
- **Second judge** (remove, net 12, risk low): Keep only the present contract: the declaration compiles, the annotation picks Respuesta.Ok, and the prelude Ok still resolves.

## `examples/shadowing/user_redeclares_same_arity_private_nbfragr.kai`

### 1-14  net 10, risk low, false-comment
- **Claim** (P418-7, C4-false-comment, 1-14): Header places NB_FragR in stdlib/regexp.kai under `regexp::NB_FragR` and narrates the pre-fix behaviour.
  - Evidence: The type is at stdlib/regexp/engine.kai:123 (module regexp.engine), imported by regexp.kai:31.
  - Defence: NB_FragR is declared at stdlib/regexp/engine.kai:123, not in regexp.kai. Keep a short rule: redeclaring the name must not break stdlib exhaustiveness.
- **Second judge** (remove, net 10, risk low): Pre-fix narrative. Keep a short note that a user NB_FragR must not collide with regexp's private type.

### 30-36  net 6, risk low, history-comment
- **Claim** (P418-8, C2-history, 30-36): Body comment narrates the pre-#647 failure and names a compile_nfa call chain.
  - Evidence: 'Pre-#647 the exhaustiveness check on those matches failed'. The repo rules ban issue numbers and history in comments.
  - Defence: Lines 30-36 narrate the pre-fix failure and a call chain. One line saying that compiling a regex exercises the stdlib-side matches on NB_Frag is enough.
- **Second judge** (remove, net 6, risk low): One line saying regexp.compile exercises the prelude's NB_FragR matches is enough.

## `examples/shadowing/user_response_with_ok.kai`

### 1-10  net 6, risk low, history-comment
- **Claim** (P418-10, C2-history, 1-10): Header narrates the old diagnostic, PR #507 and 'Plan B'.
  - Evidence: 'Before Plan B, the m12.8.x diagnostic (introduced by PR #507) refused the declaration'.
  - Defence: PR and plan history. Keep that the declaration is accepted, match arms resolve by scrutinee type, and if-branches resolve by the return annotation.
- **Second judge** (remove, net 7, risk low): Keep that user Ok resolves via scrutinee and return annotation; drop the PR and plan history.

## `examples/shadowing/user_shadows_and_qualified_coexist.kai`

### 1-9  net 1, risk low, history-comment
- **Claim** (P418-13, C2-history, 1-9): Issue number and over-long restatement in the header.
  - Evidence: '# Issue #748 — the user shadow and the qualified stdlib call coexist'.
  - Defence: Issue number and restatement. Keep that the bare name resolves to the user fn and `list.sum` still reaches stdlib. The file is in MODULAR_FIXTURES, and a comment edit does not affect its output.
- **Second judge** (remove, net 5, risk low): Restated at length; keep the shadow-versus-qualified rule and the distinct symbols.

## `examples/shadowing/user_shadows_stdlib_list_fns.kai`

### 1-27  net 19, risk low, history-comment
- **Claim** (P418-14, C2-history, 1-27): 27-line narrative of the pre-fix miscompile and the fix internals. Only the rule that the user shadow wins, including the same-signature `length` case, needs to stay.
  - Evidence: 'Before the fix, BOTH lowered to the bare C symbol `kai_sum`', references to #748 and #466.
  - Defence: Mostly pre-fix narrative. The invariant to keep is that the user shadow wins even for the same-signature `length`, and that stdlib self-calls stay on the stdlib symbol.
- **Second judge** (remove, net 21, risk low): Keep the rule that the user shadow wins, including the same-signature length case; drop the fix internals.

## `examples/shadowing/user_show_shadows_protocol_op.kai`

### 1-14  net 9, risk low, history-comment
- **Claim** (P418-15, C2-history, 1-14): Header narrates closed issues and the old runtime panic.
  - Evidence: 'Issue #466 (closed as a side effect of #748)... Before the fix this panicked'.
  - Defence: Closed-issue history. Keep that a user `show` wins over the protocol op, including in its own recursive call, on both backends.
- **Second judge** (remove, net 11, risk low): Closed-issue narrative; keep that a user show wins over the protocol op, including in recursion.

## `examples/shadowing/user_thread_does_not_collide_with_private_regexp_thread.kai`

### 1-20  net 15, risk low, false-comment
- **Claim** (P418-6, C4-false-comment, 1-20): The header describes a mechanism that is gone (arity discriminator, rec_find_with_field, 'PR closing this lane') and cites stdlib/regexp.kai:982.
  - Evidence: Thread is declared at stdlib/regexp.kai:63 and the file has 602 lines. rec_find_with_field does not exist in stage2/compiler; rec_find takes a SymId.
  - Defence: Stale: Thread is at stdlib/regexp.kai:63, rec_find_with_field does not exist, and rec_find takes a SymId. Keep a short invariant: a user record sharing a name with a private record of an imported stdlib module must keep its own fields.
- **Second judge** (remove, net 15, risk low): The mechanism and line citation are stale (rec_find_with_field is gone). Keep the invariant that user Thread and regexp's private Thread coexist.

## `examples/stdlib/aggregate_numeric_ring.kai`

### 5-8  net 4, risk low, false-comment
- **Claim** (P418-17, C4-false-comment, 5-8): Says instantiating one [T:Numeric] fn at two types inside `#{...}` trips a call-site collision bug; that no longer appears true.
  - Evidence: eq_ord_dispatch.kai:11-12 calls bounded `same`/`lower` at several types inside one `#{...}` string and is a passing golden fixture. The claim also cites #895 and #891. Not re-run by me.
  - Defence: Ran installed kai 0.210.2 on both native and C backends: sum and product at Int and Real inside one `#{...}` string print correctly. The collision rationale is stale.
- **Second judge** (remove, net 4, risk low): Verified that calling sum at two types inside interpolation now works.

## `examples/stdlib/aggregate_ord_eq.kai`

### 6-11  net 6, risk low, false-comment
- **Claim** (P418-18, C4-false-comment, 6-11): Same stale interpolation-collision rationale (#895) in lines 7-11.
  - Evidence: eq_ord_dispatch.kai interpolates bounded generics at two or more types and passes.
  - Defence: Same run: max, sort, uniq and show at Int and String inside one interpolated string work on both backends. eq_ord_dispatch.kai also pins this.
- **Second judge** (remove, net 6, risk low): Same stale interpolation-collision rationale.

## `examples/stdlib/aggregate_qualified_call.kai`

### 1-9  net 3, risk low, history-comment
- **Claim** (P418-20, C2-history, 1-9): Narrates the pre-fix panic of the monomorphiser.
  - Evidence: 'Before the fix the qualified callee `EModCall` was left pointing at the un-instantiated generic'.
  - Defence: Pre-fix narrative. Keep that the qualified call must be rewritten to the mono spec, covering the nullary-op and comparator paths.
- **Second judge** (remove, net 4, risk low): Keep that qualified calls must be monomorphised like bare ones; drop the pre-fix panic story.

## `examples/stdlib/aggregate_uniq_wrapper_eq.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P418-21, C2-history, 1-6): Issue numbers #891, #877 and #174 in the header.
  - Evidence: 'monomorphisation-order risk from #877'.
  - Defence: Issue numbers only. The ordering invariant (witness collapse before the polymorphic-impl validator) is real content and must stay.
- **Second judge** (remove, net 2, risk low): Drop issue numbers but keep the ordering trap: witness collapse runs before the polymorphic-impl validator.

## `examples/stdlib/bench_median_mad.kai`

### 1-18  net 1, risk low, history-comment
- **Claim** (P418-23, C2-history, 1-18): Issue number and comparison with the old 'bench v1' mean.
  - Evidence: 'bench v1.x (issue #437)' and 'in a way that mean ns/iter (bench v1) was not'.
  - Defence: Issue number and 'bench v1' comparison. Keep that median and MAD are robust to jitter spikes.
- **Second judge** (remove, net 1, risk low): Only the issue number and bench v1 comparison go; invocations and output format are useful.

## `examples/stdlib/binserialize_derive_list.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P419-2, C2-history, 1-7): Narrates that the derive used to be rejected before the combinator extension.
  - Evidence: 'Before the combinator extension ... this derive would have been rejected by the validator'.
  - Defence: History. Keep that list fields route through bin_list_to_bytes/from_bytes because there is no impl for List.
- **Second judge** (remove, net 4, risk low): Keep how list fields route through the bin_list combinators; drop the former rejection.

## `examples/stdlib/binserialize_list.kai`

### 1-9  net 1, risk low, history-comment
- **Claim** (P419-3, C2-history, 1-9): Issue and refactor numbers and 'in v1' / 'Until ... lands' plan wording.
  - Evidence: '# Issue #459 (#487 Array[Byte] refactor)'.
  - Defence: Issue and plan wording. Keep why there is no `impl BinSerialize for [T]` (head-type dispatch) and why the fixture composes its own pair.
- **Second judge** (remove, net 3, risk low): Drop issue numbers and plan wording; keep why there is no impl for [T] (head-type dispatch).

## `examples/stdlib/binserialize_nested.kai`

### 1-7  net 2, risk low, false-comment
- **Claim** (P419-4, C4-false-comment, 1-7): States that parametric `Option[T]` is out of scope for derive.
  - Evidence: binserialize_derive_option.kai derives BinSerialize over `Option[Int]` and `Option[String]` fields and passes. The header also carries issue #459.
  - Defence: binserialize_derive_option.kai derives over Option fields and has a golden, so 'Option is out of scope' is false. Keep that the fixture decodes a derived sum nested in another.
- **Second judge** (remove, net 5, risk low): A derived sum with an Option[Int] payload compiled in a probe, so the out-of-scope statement is stale.

## `examples/stdlib/binserialize_string_escapes.kai`

### 5-11  net 7, risk low, false-comment
- **Claim** (P419-9, C4-false-comment, 5-11): The 'Limitation (v1)' block says the decoder mangles bytes outside [32,126] and needs an int_to_byte_string primitive.
  - Evidence: int_to_byte_string exists (used in stdlib/regexp.kai:525, core/string.kai:261), and binserialize_decode_edges round-trips NUL, 0xFF and non-ASCII bytes. It also points at a lane retro document.
  - Defence: binserialize_decode_edges golden shows bytes 255, 0 and 195 round-tripping, and int_to_byte_string exists. The limitation block is false.
- **Second judge** (remove, net 7, risk low): Non-ASCII and control bytes round-tripped intact in a probe, so the limitation no longer exists.

## `examples/stdlib/check_basic.kai`

### 19-25  net 5, risk low, false-comment
- **Claim** (P419-14, C4-false-comment, 19-25): Justifies grepping by int64 overflow in an abs(n) property that is not in the file.
  - Evidence: No block uses abs, and the stated [-50, 50] generator range cannot overflow int64.
  - Defence: No block in the file uses abs. Keep a short note that test-check greps the format instead of diffing a golden.
- **Second judge** (remove, net 5, risk low): There is no abs(n) property; keep only that test-check greps the output format.

### 56-67  net 7, risk low, history-comment
- **Claim** (P419-15, C2-history, 56-67): Narrates how the use-after-free went uncaught (#697). Only the borrow rule for check params needs to stay.
  - Evidence: 'The earlier four blocks never read a String param ... so the use-after-free ... went uncaught'.
  - Defence: Keep the borrow rule: the loop owns the generated param, the body must borrow it, and a SIGTRAP means a regression. The history around it can go.
- **Second judge** (remove, net 8, risk low): Keep the rule that check bodies borrow generated params because the loop owns and drops them.

## `examples/stdlib/complex_mandelbrot.kai`

### 6-7  net 2, risk low, false-comment
- **Claim** (P420-2, C4-false-comment, 6-7): Says the stdlib has no real square root yet.
  - Evidence: stdlib/math/real.kai:12-14 documents the global `real_sqrt` binding.
  - Defence: stdlib/math/real.kai documents the global real_sqrt, so 'no real-sqrt yet' is false.
- **Second judge** (remove, net 2, risk low): real_sqrt exists, so the rationale is false.

## `examples/stdlib/fs_exists.kai`

### 1-2  net 1, risk low, false-comment
- **Claim** (P421-16, C4-false-comment, 1-2): Says it smoke-tests the prelude file_exists builtin per a 'v1 surface' spec, with an issue number; the code tests the qualified file.exists wrapper.
  - Evidence: Line 13 `import fs.file`; lines 25, 36 and 43 call file.exists. The builtin file_exists is never called.
  - Defence: Code calls file.exists, not the file_exists builtin, and the header carries an issue number.
- **Second judge** (remove, net 1, risk low): Tests file.exists, not the builtin; drop the issue and spec lines and keep the Covers list.

## `examples/stdlib/fs_file_bytes_qualified.kai`

### 1-12  net 8, risk low, history-comment
- **Claim** (P421-14, C2-history, 1-12): Narrates the pre-fix emitter behaviour and issue number.
  - Evidence: 'Before the fix, the LLVM emitter's EModCall arm checked...'. The durable fact is that qualified read_bytes must not resolve to the prelude stdin builtin.
  - Defence: Pre-fix narration. Keep the trap: qualified file.read_bytes must not resolve to the prelude stdin builtin read_bytes(n).
- **Second judge** (remove, net 8, risk low): Keep the trap: qualified file.read_bytes must not resolve to the Stdin prelude read_bytes.

## `examples/stdlib/fs_file_bytes_roundtrip.kai`

### 1-14  net 8, risk low, history-comment
- **Claim** (P421-15, C2-history, 1-14): Header narrates issue numbers, a refactor, a prerequisite and past pipe problems, and names flat builtins although the code calls file.*.
  - Evidence: 'Issue #482 (follow-up to #345) + Array[Byte] refactor (prereq for #452)', 'has caused issues ... historically'; lines 58 and 63 use file.write_bytes and file.read_bytes.
  - Defence: Issue and refactor history, and flat builtin names the code does not call. Keep why the bytes are 0x00, 0xFF and 0x0A.
- **Second judge** (remove, net 9, risk low): Issue and refactor history; keep that arbitrary bytes including 0x00, 0xFF and newline must round-trip.

## `examples/stdlib/fs_rename.kai`

### 1-2  net 1, risk low, false-comment
- **Claim** (P421-17, C4-false-comment, 1-2): Says it smoke-tests the prelude file_rename builtin, with an issue number; the code calls file.rename.
  - Evidence: Lines 29 and 57 call file.rename; file_rename never appears in the code.
  - Defence: Code calls file.rename, not the file_rename builtin, and the header carries an issue number.
- **Second judge** (remove, net 1, risk low): Tests file.rename, not the builtin; drop the issue reference.

## `examples/stdlib/hex_escape_literal.kai`

### 1-9  net 6, risk low, history-comment
- **Claim** (P421-21, C2-history, 1-9): Issue and lane label plus a description of the removed decode_kai_escape behaviour.
  - Evidence: '# Regression fixture for issue #618 / llvm-parity-A.' and 'used to call decode_kai_escape'.
  - Defence: Issue, lane label and removed-function history. Keep that \xNN must decode byte-exact on both backends because C passes it through and the native path decodes it.
- **Second judge** (remove, net 6, risk low): decode_kai_escape is gone; keep that \xNN must decode byte-exactly on both backends.

## `examples/stdlib/http_client_basic.kai`

### 16-23  net 7, risk low, history-comment
- **Claim** (P421-9, C2-history, 16-23): Reactor codename, issue number and date narrating how NetTcp changed, followed by a section banner stranded above the imports.
  - Evidence: Lines 17-21: 'The Hanga Roa R2 reactor (#630, 2026-05-16) flipped NetTcp to fiber-parking...'. Line 23 '# ---- pure: parse_url' heads only the imports.
  - Defence: Dated reactor history, a demo pointer and a stranded banner. The reason for the single fiber is already stated on lines 12-15, which stay.
- **Second judge** (remove, net 7, risk low): Reactor history with a date, plus a section banner stranded above the imports.

## `examples/stdlib/http_redirect_follow_basic.kai`

### 1-18  net 13, risk low, false-comment
- **Claim** (P421-3, C4-false-comment, 1-18): The header claims behavioural assertions on the Location shapes that http_resolve_redirect_url handles; there are none. It also says NetTcp is blocking-only and a sibling-fiber server would deadlock. Line 18 is a banner stranded above the imports.
  - Evidence: No Location string appears in the file. http_client_basic.kai:17-19 says the reactor made sibling-fiber servers correct, and http_body_roundtrip.kai:35-40 runs a server fiber with http.post. No .kai file found calls follow or get_follow over a socket, so 'covered transitively' means only by delegation.
  - Defence: Header is false: no Location assertions exist and NetTcp is not blocking-only. One correction to the evidence: tests/stdlib/http_loopback_test.kai does drive follow and all *_follow wrappers over sockets. Replace with a short synopsis (default policy shape) that points there.
- **Second judge** (remove, net 13, risk low): No assertion on Location shapes exists and NetTcp parks fibers, so most of the header is false.

## `examples/stdlib/http_server_basic.kai`

### 14-27  net 11, risk low, false-comment
- **Claim** (P421-6, C4-false-comment, 14-27): Says NetTcp is blocking-only, so a server fiber would deadlock and http.read_request cannot be exercised. Line 27 is a banner stranded above the imports.
  - Evidence: http_body_roundtrip.kai:18-41 spawns a server fiber that calls NetTcp.accept and http.read_request and round-trips successfully. http_client_basic.kai:17-19 states the reactor parks fibers.
  - Defence: http_body_roundtrip.kai runs a server fiber with http.read_request, and http_loopback_test.kai covers read_request, so both blocking-only claims are false. Keep one line saying this fixture drives a single-fiber loopback.
- **Second judge** (remove, net 11, risk low): The blocking-only NetTcp rationale is stale (the runtime parks fibers); the banner is stranded.

### 307-309  net 1, risk low, false-comment
- **Claim** (P421-7, C4-false-comment, 307-309): Claims round-trip pinning of parse_request composed with serialize_response. Only parse_response of serialize_response is done.
  - Evidence: Lines 310-340 call http.serialize_response then http.parse_response; parse_request never receives serialized response bytes.
  - Defence: The block only does parse_response of serialize_response; parse_request is never given serialized response bytes.
- **Second judge** (remove, net 1, risk low): Only parse_response of serialize_response is checked; correct and shorten.

## `examples/stdlib/http_server_book_ch17.kai`

### 3-11  net 4, risk low, false-comment
- **Claim** (P421-8, C4-false-comment, 3-11): Justifies the socket-free design by a reactor gap that would force a parallel server fiber and is described as missing; also carries issue narration ('Issue #605 makes the chapter honest').
  - Evidence: http_body_roundtrip.kai already runs a parallel server fiber in the same suite.
  - Defence: Issue narration plus a reactor gap that no longer exists (http_body_roundtrip.kai). Keep that the fixture mirrors the chapter 17 route flow without a socket, with TCP covered by http_server_basic.
- **Second judge** (remove, net 5, risk low): The reactor gap is gone and the issue narration goes; keep the socket-free design and where the TCP layer is covered.

## `examples/stdlib/issue_219_typer_modcall.kai`

### 1-12  net 5, risk low, history-comment
- **Claim** (P421-23, C2-history, 1-12): Issue narration and a note about which gate and tier it was wired into.
  - Evidence: 'Regression for issue #219' and 'Wired into `test-issue-219-modcall` (stage2/Makefile) so the fixture runs in tier 1'.
  - Defence: Issue and tier narration. Keep the qualifier-collision explanation; a short note that the file runs through test-issue-219-modcall is defensible because it is filtered out of test-stdlib.
- **Second judge** (remove, net 6, risk low): Keep that EModCall lookup must honour the qualifier; drop the issue and gate wiring.

## `examples/stdlib/issue_219_typer_modcall_lib.kai`

### 1-14  net 7, risk low, history-comment
- **Claim** (P421-24, C2-history, 1-14): Before/after-the-fix narrative repeating the sibling fixture's header.
  - Evidence: Lines 8-13 'Before issue #219 fix ... After the fix'; the same explanation is in issue_219_typer_modcall.kai:1-8.
  - Defence: Lines 8-13 are before/after history. Keep the module-collision purpose and lines 15-17 (avoid bare-name self-recursion, which would mask the bug).
- **Second judge** (remove, net 9, risk low): Before/after narrative; keep the helper's purpose. The later note on avoiding self-recursion stays.

## `examples/stdlib/issue_318_kai_test_prelude_scope.kai`

### 1-12  net 8, risk low, false-comment
- **Claim** (P421-25, C4-false-comment, 1-12): Describes an opt-in --include-prelude-tests flag and a test-issue-318-include target that no longer exist.
  - Evidence: CHANGELOG.md:4242 'drop --include-prelude-tests'; only frozen stage1 still parses it; stage2/Makefile has test-issue-318 only and says core test blocks are always dropped.
  - Defence: Grep of stage2 finds no include-prelude-tests, and there is no test-issue-318-include target. Keep that kai test reports only the file's own test blocks.
- **Second judge** (remove, net 8, risk low): The flag and the include target no longer exist; keep that only the file's own tests run.

## `examples/stdlib/issue_746_tuple_spread.kai`

### 1-10  net 6, risk low, false-comment
- **Claim** (P421-26, C4-false-comment, 1-10): Says the fixture must type-check under --include-prelude-tests and is compiled that way by make test-issue-746. The flag was removed and the target passes only --test.
  - Evidence: stage2/Makefile test-issue-746 runs `$(KAIC2) ... --test ../examples/stdlib/issue_746_tuple_spread.kai`; CHANGELOG.md:4242 records the flag's removal. The test name at line 25 repeats the claim.
  - Defence: The recipe at stage2/Makefile:2364 passes only --test. Keep the shape trap (a test block plus [] base case and a tuple in a list spread) and the pointer to test-issue-746.
- **Second judge** (remove, net 6, risk low): The flag was removed and the target passes only --test; keep the compile-time trap.

## `examples/stdlib/json_derive_deep_tree.kai`

### 3-4  net 1, risk low, false-comment
- **Claim** (P421-28, C4-false-comment, 3-4): Says decode stops at 3000 because the threaded JSON path string grows with depth; a successful decode no longer builds such a path.
  - Evidence: stdlib/encoding/json_bind.kai:67 json_path_child: 'a success never builds a string that grows with depth'; json_derive_deep_nesting.kai:1 says the same.
  - Defence: json_derive.kai:436-453 emits json_path_child for nested decodes, so a successful decode builds no growing path. Drop the stated cause.
- **Second judge** (remove, net 1, risk low): json_path_child keeps a successful decode from building a growing path.

## `examples/stdlib/list_pipeline.kai`

### 1-11  net 4, risk low, history-comment
- **Claim** (P421-34, C2-history, 1-11): Issue number and wiring narration.
  - Evidence: '# Issue #106 — pipeline acceptance fixture.' and 'Wired into `make tier1` via stage2's `test-stdlib` glob'.
  - Defence: Issue number and wiring narration. Keep the sentence about effects flowing through list.map's row variable.
- **Second judge** (remove, net 6, risk low): Keep one or two lines on row-polymorphic callbacks under |>; drop the issue and wiring.

### 40-40  net 1, risk low, false-comment
- **Claim** (P421-32, C4-false-comment, 40-40): Says `|>` does not continue across newlines directly above a pipeline that continues across four lines.
  - Evidence: Lines 41-44 are a multi-line `|>` chain.
  - Defence: Lines 41-44 are a multi-line |> chain in a passing fixture.
- **Second judge** (remove, net 1, risk low): The pipeline directly below continues across lines.

## `examples/stdlib/m12_5_uom_decimal_field_access.kai`

### 1-6  net 1, risk low, history-comment
- **Claim** (P421-38, C2-history, 1-6): Issue number and 'no longer rejects' narration.
  - Evidence: 'issue #162' and 'the typer no longer rejects it as a record-shape mismatch'.
  - Defence: Issue number and 'no longer rejects' narration. The fact about the field type carrying the unit stays.
- **Second judge** (remove, net 3, risk low): Keep that a Decimal<USD> field reads back into an annotated let; drop the issue narration.

## `examples/stdlib/m12_5_uom_decimal_literal.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P421-39, C2-history, 1-5): Issue numbers in the header.
  - Evidence: 'issue #162' and '(which closes #158)'.
  - Defence: Issue numbers. Lines 7-8 about preserved scale stay.
- **Second judge** (remove, net 2, risk low): Drop issue numbers; the literal-lowering and scale note stay.

## `examples/stdlib/m12_5_uom_decimal_record_construct.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P421-40, C2-history, 1-5): Issue number and the story of how the gap surfaced.
  - Evidence: 'the mini_ledger shape that originally surfaced the gap'.
  - Defence: Issue number and how the gap surfaced.
- **Second judge** (remove, net 3, risk low): Drop the issue number and discovery story; keep what the record-field literal lowers to.

## `examples/stdlib/map_assign_error.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P421-44, C2-history, 1-6): Issue number and future-lane plan narration.
  - Evidence: 'issue #128 ... in v1 ... needs a separate design pass (the v2 lane that lands alongside HAMT)'.
  - Defence: Issue number and future-lane plan. Keep that Map indexed write is rejected and points to map.put.
- **Second judge** (remove, net 3, risk low): Drop issue number and lane plan. Keep: Map has no indexed write (use map.put), and the .err.expected substring must stay in sync.

## `examples/stdlib/money_product_err.kai`

### 1-3  net 1, risk low, history-comment
- **Claim** (P421-46, C2-history, 1-3): Refers to a removed guard.
  - Evidence: 'with or without the removed name-list guard'.
  - Defence: Refers to a removed guard. The structural-inexpressibility sentence stays.
- **Second judge** (remove, net 2, risk low): Refers to a removed guard. One line saying distinct currencies have no product in the Module theory is enough.

## `examples/stdlib/os_basic.kai`

### 1-10  net 4, risk low, false-comment
- **Claim** (P421-47, C4-false-comment, 1-10): Says env set/unset/all, args.program_name and process.* are gated on open issues and unexercised. Also says the output is stable whether PATH is Some or None.
  - Evidence: os_env_mutate.kai, os_program_name.kai and os_process_basic.kai exercise them. os_basic.out.expected requires 'env.get PATH: some', so None fails.
  - Defence: os_env_mutate, os_program_name and os_process_basic exercise the 'gated' surface, and the golden requires PATH to be some. Keep the argc and effect-row notes.
- **Second judge** (remove, net 7, risk low): The 'gated and not exercised' claim is stale (os_env_mutate, os_process_basic and os_program_name exist). Keep two lines: no extra args so argv is empty, and PATH is reported by shape only.

## `examples/stdlib/os_process_basic.kai`

### 1-27  net 20, risk low, bloated-comment
- **Claim** (P421-49, C3-bloat, 1-27): 27-line header for a start/wait smoke: issue numbers, coverage elsewhere, and a claim that Stdout.print is unbuffered.
  - Evidence: stage0/runtime.h:5767 sets stdout to _IOLBF, so 'unbuffered today' is false. The durable facts fit in about 6 lines.
  - Defence: Issue numbers and coverage narration, and 'unbuffered' is false (runtime.h:5767 sets _IOLBF). Keep that the child inherits stdout, so 'hello' is in the golden and nothing should print before wait.
- **Second judge** (remove, net 21, risk low): Shrink to about 5 lines: public-wrapper smoke, child 'hello' inherits stdout and is in the golden, no parent print before wait, kill and exit are covered in effects/process_basic.

## `examples/stdlib/os_program_name.kai`

### 1-8  net 2, risk low, history-comment
- **Claim** (P421-50, C2-history, 1-8): Issue number and the story of a past self-call loop.
  - Evidence: 'Issue #127 acceptance fixture' and 'calling only the builtin left the wrapper's self-call loop invisible'; keep only that the wrapper must be exercised.
  - Defence: Issue number and past-bug story. Keep the trap in present tense: the args. wrapper must be called, since a self-recursive wrapper is invisible through the builtin alone.
- **Second judge** (remove, net 6, risk low): Keep two lines: assert only non-emptiness because the value depends on invocation, and also call the args. wrapper, since calling only the builtin hides a wrapper self-call loop.

## `examples/stdlib/poly_hash_containers.kai`

### 4-10  net 4, risk low, false-comment
- **Claim** (P424-30, C4-false-comment, 4-10): Says 'never the raw digest', yet line 31 pins hash(None) == 0. The rest is history of the old offsets.
  - Evidence: Lines 6-10 'It used to pin ... those exact values are gone'; line 31 `let none_zero: Bool = hn == 0`.
  - Defence: Lines 6-10 are history and 'never the raw digest' conflicts with the hn == 0 pin. Keep the invariants-only sentence, worded to allow None == 0.
- **Second judge** (remove, net 5, risk low): 'Never the raw digest' is contradicted by the hash(None) == 0 check, and the rest is offset history. Keep the determinism and variant-distinctness sentence.

### 25-28  net 2, risk low, history-comment
- **Claim** (P424-68, C2-history, 25-28): History of the old additive hash mix.
  - Evidence: 'switched the variant mix from additive offsets ... old buggy mix'.
  - Defence: History of the old mix. Keep 'None hashes to 0; Some(0) must differ'.
- **Second judge** (remove, net 3, risk low): Keep one line: None hashes to 0 and Some(0) must differ. The mix history goes.

### 36-45  net 3, risk low, history-comment
- **Claim** (P424-69, C2-history, 36-45): Narrates collisions of the removed mix.
  - Evidence: 'Under the old additive offsets', 'The historical collision'.
  - Defence: History of a removed mix. Keep one line saying Ok(1)/Err(0) is chosen because additive per-variant offsets collide there.
- **Second judge** (remove, net 3, risk low): Keep one line saying Ok and Err with equal-hashing payloads must not collide, for example Ok(1) and Err(0).

## `examples/stdlib/poly_show_derive_record.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P424-70, C2-history, 1-6): Describes the deriver failing without the new impls.
  - Evidence: 'Without the new stdlib polymorphic Show impls, the deriver bails out'.
  - Defence: Pre-fix failure narration; the header's subject line is enough.
- **Second judge** (remove, net 4, risk low): Only needed: derive(Show) on records composes the stdlib Show impls for list, Option and Result.

## `examples/stdlib/qualified_call_in_interpolation.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P424-71, C2-history, 1-6): Issue number and pre-fix narration.
  - Evidence: 'Before the fix, the expression ... was rejected'.
  - Defence: Issue number and pre-fix story. Keep that interpolation segments need the qualified-call rewrite.
- **Second judge** (remove, net 4, risk low): Keep the invariant that qualified calls resolve inside #{...} interpolation segments.

## `examples/stdlib/qualified_call_in_prelude.kai`

### 1-5  net 2, risk low, false-comment
- **Claim** (P424-29, C4-false-comment, 1-5): Says the sibling lib is resolved via the `--path ../stdlib` search path; it lives in examples/stdlib, not stdlib. The header also narrates issue #216.
  - Evidence: qualified_call_in_prelude_lib.kai is beside this file and there is no such module under stdlib/.
  - Defence: The lib sits beside the file in examples/stdlib, not under stdlib/. Keep the note that the dedicated target runs it (it is filtered out of the glob).
- **Second judge** (remove, net 2, risk low): The sibling lib is in examples/stdlib, not found through ../stdlib. Drop the issue narration and keep the note that the test-prelude-qualified-call target runs it.

## `examples/stdlib/qualified_call_in_prelude_lib.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P424-72, C2-history, 1-5): Issue number and pre-fix narration.
  - Evidence: 'Before the fix the EField->EModCall rewrite skipped imported-module parse trees'.
  - Defence: Pre-fix narration. Keep that this is an imported non-root module and the glob skips *_lib.
- **Second judge** (remove, net 5, risk low): Keep that it is imported by the sibling fixture to cover qualified calls in a non-root module, and that the glob skips *_lib.kai.

## `examples/stdlib/random_secure_basic.kai`

### 10-13  net 2, risk low, false-comment
- **Claim** (P424-21, C4-false-comment, 10-13): Says a `--prelude` flag in EXTRA_PRELUDE_FLAGS wires the module in.
  - Evidence: EXTRA_PRELUDE_FLAGS has zero hits in stage2/Makefile, `--prelude` is retired, and line 15 does `import random_secure`.
  - Defence: EXTRA_PRELUDE_FLAGS has no hit and the file imports the module. Keep the 'not statistical tests' sentence, so net 2.
- **Second judge** (remove, net 2, risk low): stage2/Makefile no longer mentions random_secure; the module comes in by import. Keep the no-distribution-claims sentence.

## `examples/stdlib/real_libm_basic.kai`

### 29-29  net 0, risk low, false-comment
- **Claim** (P424-23, C4-false-comment, 29-29): Labelled 'cbrt 27' but computes sqrt(sqrt(81)). cbrt is already tested at lines 30-31.
  - Evidence: `close("cbrt 27", real_sqrt(real_sqrt(81.0)), 3.0)  # 81^(1/4)`. A broken cbrt(27) passes under this label. Drop it with its golden line or call real_cbrt(27.0).
  - Defence: Labelled cbrt but computes sqrt(sqrt(81)); cbrt is covered at lines 30-31. Drop the matching golden line.
- **Second judge** (remove, net 0, risk low): The label 'cbrt 27' is wrong for sqrt(sqrt(81)). Relabel it and update the matching line in the .out.expected golden.

## `examples/stdlib/regex_predicate_basic.kai`

### 7-23  net 2, risk low, false-comment
- **Claim** (P424-32, C4-false-comment, 7-23): Claims the fixture checks that the lexer rejects every other tilde sequence, which nothing here does. Line 23 carries a 'deferred' plan label.
  - Evidence: The file contains only accepted `~r/.../` literals.
  - Defence: The file has only accepted literals, so the 'rejects every other tilde' claim is not checked here. 'deferred' is a banned plan label. The rest of the explanation can stay.
- **Second judge** (remove, net 3, risk low): Nothing here tests rejection of other tilde sequences, and the 'm12.6.x deferred' label is plan text. Keep the parser and runtime integration points and the per-arm guard note.

## `examples/stdlib/regex_predicate_hash.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P424-73, C2-history, 1-6): Milestone label and follow-up tracker reference.
  - Evidence: 'm12.6.x #7 ... Tracked under the m12.6.x #7 follow-up issue'.
  - Defence: Milestone and follow-up reference. The `#` versus interpolation reason is durable and stays.
- **Second judge** (remove, net 3, risk low): Keep why '#' is forbidden (it collides with #{} interpolation) and the regexp.compile workaround. Drop milestone and tracker text.

## `examples/stdlib/set_scale.kai`

### 1-3  net 1, risk low, history-comment
- **Claim** (P424-76, C2-history, 1-3): Describes the removed list carrier.
  - Evidence: 'The list carrier OOMed a 4 GiB heap at 15k'.
  - Defence: History of the list carrier. Keep that the size is chosen so a non-log-linear carrier would exhaust memory.
- **Second judge** (remove, net 1, risk low): Drop the list-carrier story. Keep the scale requirement (50k elements, log-linear) and that insertion order is asserted.

## `examples/stdlib/time_clock_default.kai`

### 34-35  net 2, risk low, false-comment
- **Claim** (P424-24, C4-false-comment, 34-35): Says duration_lt is the only Duration comparison.
  - Evidence: protocol_impls_pin.kai:45-46 uses `<` and `>=` on Durations.
  - Defence: protocol_impls_pin uses `<` and `>=` on Durations, so 'only comparison' is false.
- **Second judge** (remove, net 2, risk low): duration_eq also exists in stdlib/time.kai, and the rest restates the code.

## `examples/string/case_fold_multibyte.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P424-85, C2-history, 1-4): Narrates the old rebuild-path bug.
  - Evidence: 'Regression for the rebuild path that rendered non-ASCII chars through Show[Char]'.
  - Defence: Old-bug narration; lines 1-2 state the invariant.
- **Second judge** (remove, net 2, risk low): Keep the contract: ASCII is folded and other codepoints pass through byte-exact.

## `examples/string/concat_no_collision.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P424-86, C2-history, 1-7): Issue numbers and resolver-fix narration.
  - Evidence: 'Issue #336', '#335's resolver fix'.
  - Defence: Issue numbers and resolver history. Keep the qualified-disambiguation sentence.
- **Second judge** (remove, net 4, risk low): Keep that string.concat and list.concat share a bare name and the qualified form disambiguates them.

## `examples/string/reverse_multibyte.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P424-87, C2-history, 1-6): Narrates the old truncation bug with an issue number.
  - Evidence: 'Regression for the Char->UTF-8 encode that truncated ... (#926)'.
  - Defence: Old truncation story and issue number; the width-coverage sentence stays.
- **Second judge** (remove, net 3, risk low): Keep that reverse is by codepoint and byte-exact across UTF-8 widths. Drop the truncation story.

## `examples/string/string_build_linear.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P424-88, C2-history, 1-6): Describes the old quadratic builders and OOM.
  - Evidence: 'Each used to rebuild ... previously OOM'd'; line 49 repeats it.
  - Defence: History of quadratic builders. Keep that builders must be linear, which is why the 50000 input exists.
- **Second judge** (remove, net 3, risk low): Keep that the builders must stay linear and byte-identical over ASCII, UTF-8, empty and large inputs.

## `examples/string/string_concat_basic.kai`

### 1-3  net 2, risk low, history-comment
- **Claim** (P424-89, C2-history, 1-3): Issue tracker history.
  - Evidence: 'Closes #336 (deferred from #332/#334; unblocked by the resolver fix in #335)'.
  - Defence: Tracker history only.
- **Second judge** (remove, net 2, risk low): Issue history only; the wrapper line stays.

## `examples/string/string_length_basic.kai`

### 1-2  net 1, risk low, history-comment
- **Claim** (P424-90, C2-history, 1-2): Issue and milestone history.
  - Evidence: 'Closes #332 (the m14 phase 2 gap from #203)'.
  - Defence: Issue and milestone history only.
- **Second judge** (remove, net 1, risk low): Issue and milestone history only.

## `examples/sugars/array_index_basic.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P424-37, C4-false-comment, 1-4): Says the signature 'should grow / Mutable' once a retrofit lands; plan narration.
  - Evidence: The fixture compiles with `/ Console` on a local array and passes under the current compiler.
  - Defence: Mutable effect already exists (stdlib/effects.kai) and array_index_field_path declares it; this fixture passes with `/ Console`. Keep the desugaring sentence.
- **Second judge** (remove, net 2, risk low): Drop the future-retrofit plan. Keep that a[i] and a[i] := v desugar to Array ops.

## `examples/sugars/case_block_multi_arg.kai`

### 1-7  net 3, risk low, false-comment
- **Claim** (P424-35, C4-false-comment, 1-7): Says kaikai surface syntax has no tuple expression; also issue-number narration.
  - Evidence: examples/stdlib/tuple_eq_derive.kai writes `(1, "x")`.
  - Defence: Tuple expressions exist (tuple_eq_derive). Keep the N-comma-patterns sentence.
- **Second judge** (remove, net 4, risk low): Tuple syntax exists (docs/syntax-sugars.md section 6). Keep that N-arg clauses take N comma-separated patterns per arm.

## `examples/sugars/case_block_recursive_list.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P424-36, C4-false-comment, 1-4): Says records are used because there is no tuple expression.
  - Evidence: examples/stdlib/tuple_eq_derive.kai and tuple_hash_key.kai use tuple expressions.
  - Defence: Same false tuple claim; the use of records needs no justification.
- **Second judge** (remove, net 2, risk low): The 'no tuple expression' justification is false. Keep one or two lines on list-spread patterns with a when guard.

## `examples/sugars/complex_literal_full.kai`

### 1-8  net 5, risk low, history-comment
- **Claim** (P424-60, C2-history, 1-8): Phase narration and what failed before #180.
  - Evidence: 'Without #180 the binop typed as ... rejected it'.
  - Defence: Phase narration; keep that Real + Complex comes from the Add[Real] impl in math.complex.
- **Second judge** (remove, net 6, risk low): Keep that Real + Complex resolves through the Add[Real] for Complex impl. Phase narration goes.

## `examples/sugars/complex_literal_with_complex.kai`

### 1-4  net 1, risk low, false-comment
- **Claim** (P424-34, C4-false-comment, 1-4): Says `Real + Complex` still requires #180.
  - Evidence: complex_literal_full.kai compiles and runs `2.0 + 3.0i`.
  - Defence: complex_literal_full runs `2.0 + 3.0i`, so 'still requires' is false. Only the last sentence goes.
- **Second judge** (remove, net 1, risk low): 'Real + Complex still requires #180' is obsolete, as complex_literal_full exercises it.

## `examples/sugars/if_cond_variant_block.kai`

### 1-3  net 1, risk low, history-comment
- **Claim** (P424-47, C2-history, 1-3): 'Without the block-vs-record fix this misparsed'.
  - Evidence: Narrates a past bug.
  - Defence: Past-bug framing. Reword as 'must not parse `Forest {..}` as a record'.
- **Second judge** (remove, net 1, risk low): Keep the parsing rule about the brace after a nullary variant in an if condition. Drop the 'without the fix' sentence.

## `examples/sugars/if_no_else_then_next.kai`

### 1-11  net 7, risk low, history-comment
- **Claim** (P424-44, C2-history, 1-11): Review-fix narration with a stale 'parse_if line 2365' and a description of the old bug.
  - Evidence: parse_if is now at stage2/compiler/parse_control.kai:223.
  - Defence: Narration with a stale line reference. Keep a short invariant: an else-less `if` must leave the parser past the then-block.
- **Second judge** (remove, net 8, risk low): Keep that the statement after an else-less if must parse and run. The stale line number and bug story go.

## `examples/sugars/issue_996_var_name_runtime_collision.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P424-45, C2-history, 1-6): Issue number and narration of the old C emission and its fix.
  - Evidence: Only 'var cells named x, state or log must not collide with emitted names' is durable.
  - Defence: Issue number and fix history. Keep the trap (cells named x, state, log once collided with emitted names; get and set are both needed).
- **Second judge** (remove, net 4, risk low): Keep the trap in two lines: var cells named x, state or log must not collide with handle-block C names.

## `examples/sugars/kind_contextual_ident.kai`

### 3-6  net 2, risk low, history-comment
- **Claim** (P424-46, C2-history, 3-6): Mentions a removed lexical reservation and a count of internal `.kind` uses.
  - Evidence: 'their earlier lexical reservation was removed'; '~1055 internal .kind field uses'.
  - Defence: Removed-reservation history and a drifting count. The contextual-keyword rule in lines 1-2 stays.
- **Second judge** (remove, net 3, risk low): Drop the removed reservation and the use count. 'kind' is contextual, which the first lines already say.

## `examples/sugars/lambda_typed_param.kai`

### 1-5  net 2, risk low, history-comment
- **Claim** (P427-57, C2-history, 1-5): Regression story about `ptype: None`; only the 'annotation is the only type source' fact needs to stay.
  - Evidence: 'Regression for the bug where a parenthesised lambda discarded'.
  - Defence: Regression story goes; keep 'the annotation is the only type source for x'.
- **Second judge** (remove, net 3, risk low): Keep that the parameter annotation is the only type source for x, so a parenthesised lambda must not drop it.

## `examples/sugars/loop/issue_285_ref_in_until.kai`

### 1-15  net 11, risk low, history-comment
- **Claim** (P427-43, C2-history, 1-15): Fixed-bug narrative naming internals (`LamCollect.local_scope`). One present-tense sentence about a param shadowing a global is enough.
  - Evidence: L1-15 'was silently re-resolved', 'The fix tracks'.
  - Defence: Issue number and fix narrative, banned by CLAUDE.md. Keep the invariant: a param shadowing a stdlib fn name (`count`) must be captured by the trailing lambda, not resolved as the global.
- **Second judge** (remove, net 12, risk low): Keep that a parameter shadowing a global (count vs list.count) must be captured by the trailing lambda.

## `examples/sugars/loop/issue_285_ref_in_while.kai`

### 1-7  net 5, risk low, history-comment
- **Claim** (P427-44, C2-history, 1-7): Issue and fix narration.
  - Evidence: 'The bug surfaced identically ... the fix covers both'.
  - Defence: Issue and fix narration. Keep two lines: the `while` mirror of the until-capture fixture.
- **Second judge** (remove, net 5, risk low): One or two lines: the loop.while mirror of the shadowed-parameter capture case.

## `examples/sugars/loop/issue_802_lambda_yield_var_state.kai`

### 1-9  net 6, risk low, history-comment
- **Claim** (P427-45, C2-history, 1-9): Narrates the pre-fix unification failure.
  - Evidence: 'Before the fix the disjoint ... cells cross-unified'.
  - Defence: Pre-fix account. Keep what it pins: two distinct State cells in a shared row must not cross-unify with `yield`.
- **Second judge** (remove, net 6, risk low): Keep the invariant: disjoint State[Int] and State[Bool] cells must not cross-unify in the shared while row, so yield keeps its declared type.

## `examples/sugars/loop/issue_802_stream_alias_var_state.kai`

### 1-7  net 3, risk low, history-comment
- **Claim** (P427-46, C2-history, 1-7): Issue label and pre-fix narration.
  - Evidence: 'Before the fix the condition/body thunk rows failed to merge.'
  - Defence: Only the label and the 'Before the fix' sentence go; the aliased-signature description (L2-6) is what distinguishes this from Form A.
- **Second judge** (remove, net 4, risk low): Keep that the same case goes through the row-parametric alias with Stdout before the loop.

## `examples/sugars/loop/issue_802_while_disjoint_state_cells.kai`

### 1-13  net 8, risk low, history-comment
- **Claim** (P427-47, C2-history, 1-13): Long account of the old row-partition bug.
  - Evidence: L8-13 'Before the fix ... The fix tags'.
  - Defence: Old-bug account. Keep the invariant: distinct State[T] instantiations are distinct row labels and coexist in a shared row variable.
- **Second judge** (remove, net 9, risk low): Keep the invariant: State cells of different types stay distinct row labels within one shared row variable.

## `examples/sugars/loop/m7b_5_repeat_basic.kai`

### 1-8  net 5, risk low, history-comment
- **Claim** (P427-48, C2-history, 1-8): Issue narration around one durable fact (`repeat` has several auto-loaded candidates).
  - Evidence: 'that issue #248 originally broke. Without the fix'.
  - Defence: Keep the durable fact that `repeat` has auto-loaded candidates in list and string, so this pins the multi-candidate pick.
- **Second judge** (remove, net 5, risk low): Keep that repeat has several auto-loaded candidates and a discarded probe must not leak substitutions.

## `examples/sugars/loop/m7b_5_until_basic.kai`

### 1-14  net 10, risk low, false-comment
- **Claim** (P427-13, C4-false-comment, 1-14): The header cites `var i = 5` and `@i` reads, which are no longer the syntax used (`var i := 5`, naked `i`). The rest narrates a fixed typer bug.
  - Evidence: L19-22 code. `var x = ...` is rejected (var_eq_rejected) and `@` on a var is an error.
  - Defence: `var x =` and `@` on a var are both rejected (run). L8-14 is fixed-bug narrative. Keep the double-trailing-lambda sentence and one line about the multi-candidate `repeat` if wanted.
- **Second judge** (remove, net 11, risk low): The var and @i syntax cited is outdated. Keep that the fixture covers the double-trailing-lambda until and multi-candidate resolution of repeat.

## `examples/sugars/loop/m7b_5_while_var.kai`

### 1-6  net 2, risk low, false-comment
- **Claim** (P427-14, C4-false-comment, 1-6): Describes `var cap = 3` with `@cap` reads; the code is `var cap := 3` with naked reads.
  - Evidence: L11-14.
  - Defence: Code is `var cap := 3` with naked reads; L5-6 describe `=` and `@cap`. The predicate-first ordering sentence stays.
- **Second judge** (remove, net 3, risk low): 'var cap = 3' and '@cap' are obsolete. Keep that the predicate runs before the body.

## `examples/sugars/m12_5_uom_record_field.kai`

### 1-14  net 6, risk low, history-comment
- **Claim** (P427-54, C2-history, 1-14): Issue narrative, parser-fix history and a follow-up-issue note.
  - Evidence: 'the parser branches the fix touches', 'see follow-up issue'.
  - Defence: Issue and follow-up narration goes. Keep the three record shapes and the trap that Decimal<USD> is a parse-only assertion in this fixture.
- **Second judge** (remove, net 8, risk low): Keep that record fields accept UoM annotations including where-refined ones, and that Decimal<USD> is a parse-only assertion.

## `examples/sugars/m12_6_const_basic.kai`

### 1-11  net 9, risk low, false-comment
- **Claim** (P427-16, C4-false-comment, 1-11): States that consts inside `#{...}` are not rewritten and need `MAX_PORT()`, and that consts are wrapped in `[<refinement_pure>]`. Both are obsolete.
  - Evidence: m12_6_const_interp.kai prints `max=#{int_to_string(MAX_PORT)}` against a golden; m12_6_pure_attr_ok.kai:4-5 says the attribute was removed.
  - Defence: docs/lane-experience-const-as-value.md records that the thunk, reference rewrite and purity wrapper were removed; m12_6_const_interp reads `#{...MAX_PORT}` without parens. Only the first sentence (top-level const, literal) is still true.
- **Second judge** (remove, net 9, risk low): Interpolations are lifted before the const rewrite, and no refinement_pure wrapping of consts was found. Two lines on top-level const lowering to paren-free references are enough.

## `examples/sugars/m12_6_contract_basic.kai`

### 1-8  net 6, risk low, false-comment
- **Claim** (P427-17, C4-false-comment, 1-8): Says `result` is not yet bound in `ensures` and will follow later.
  - Evidence: m12_6_contract_result.kai uses `ensures result > x`, and m12_6_contract_const_fold.kai uses it too.
  - Defence: m12_6_contract_result and contract_const_fold use `result` in `ensures`. The 'both lists before the body' claim is also false per the desugar shown in contract_result. Keep one or two lines.
- **Second judge** (remove, net 6, risk low): refinements.kai binds 'result' in ensures, so the comment is obsolete. One or two lines on requires and ensures desugaring to asserts remain.

## `examples/sugars/m12_6_match_arm_alias.kai`

### 1-5  net 2, risk low, false-comment
- **Claim** (P427-19, C4-false-comment, 1-5): Says the parser synthesises a `__ref_pred_Port` fn marked `[<refinement_pure>]`; that attribute no longer exists.
  - Evidence: m12_6_pure_attr_inline.kai:5 says the old attribute is gone.
  - Defence: `__ref_pred_X` is still synthesised (desugar_refine_pred.kai), so keep that; only the `[<refinement_pure>]` mark is false (the attribute is rejected by reject_fn_attribute).
- **Second judge** (remove, net 4, risk low): Header carries a version label, narrative and the removed attribute. One line saying `p : Port` narrows through a refinement alias in a match arm is enough.

## `examples/sugars/m12_6_match_arm_narrow.kai`

### 6-8  net 3, risk low, false-comment
- **Claim** (P427-18, C4-false-comment, 6-8): Says refinement aliases such as `p : Port` are not resolved in match arms.
  - Evidence: m12_6_match_arm_alias.kai does exactly that with a golden.
  - Defence: m12_6_match_arm_alias resolves `p : Port` and has a golden. L1-4 stay.
- **Second judge** (remove, net 4, risk low): The claim that aliases are unresolved is contradicted by the sibling alias fixture. Delete lines 6-8 and the '#' separator on line 5.

## `examples/sugars/m12_6_pred_pure_user_fn.kai`

### 1-5  net 3, risk low, history-comment
- **Claim** (P427-55, C2-history, 1-5): Narrates the replaced fixture and the old name list.
  - Evidence: 'This replaces the old `pred_impure_neg` fixture'.
  - Defence: L3-5 narrate a replaced fixture and old name list; L1-2 carry the rule.
- **Second judge** (remove, net 3, risk low): The old-fixture narrative goes. Keep that user pure fns are admitted in requires/ensures because purity is read off the effect row.

## `examples/sugars/m12_6_pure_attr_inline.kai`

### 4-5  net 1, risk low, history-comment
- **Claim** (P427-56, C2-history, 4-5): Tombstone for the removed attribute.
  - Evidence: 'the old `[<refinement_pure>]` attribute is gone'.
  - Defence: The attribute is gone and rejected by the parser; the tombstone adds nothing to the transitive-purity sentence.
- **Second judge** (remove, net 1, risk low): Tombstone for a removed attribute. Trim lines 4-5 to the end of the transitive-purity sentence.

## `examples/sugars/m12_6_refinement_basic.kai`

### 1-9  net 3, risk low, false-comment
- **Claim** (P427-20, C4-false-comment, 1-9): Says the refinement predicate is inspected by no pass and is a parse-only marker. Refinements are now checked.
  - Evidence: stage2/compiler/infer_refine_coerce.kai refine_coerce; a scratch program with a refuted refined value panics with 'refinement violated'.
  - Defence: Refinements are checked: scratch run panics 'refinement violated' for `id_nn(z(1))`. L2-4 are false; L6-9 (walkers, leading-comparator desugar) are still useful.
- **Second judge** (remove, net 6, risk low): Parse-only claim is obsolete. Keep about 3 lines: shapes exercise the TyKind walkers, and `where >= 0` means `where self >= 0`.

## `examples/sugars/m12_6_refinement_record_field.kai`

### 1-3  net 1, risk low, false-comment
- **Claim** (P427-21, C4-false-comment, 1-3): Says a record-field refinement is parsed and stored but never checked.
  - Evidence: A scratch `Account { balance: z(1) }` with `balance: Int where >= 0` panics 'refinement violated ... self >= 0' on kai 0.210.2.
  - Defence: Scratch run: a negative record field panics 'refinement violated'. Only the 'never checked' sentence goes; the alias-expansion sentence stays.
- **Second judge** (remove, net 2, risk low): A run with the installed kai panics on a violated record-field refinement, so 'never checked' is false. One line remains.

## `examples/sugars/m12_6_uom_undeclared_unit.kai`

### 7-11  net 5, risk medium, false-comment
- **Claim** (P427-22, C4-false-comment, 7-11): Says the compiler currently accepts undeclared units silently and the fixture is parked waiting for a fix. The fix has landed.
  - Evidence: m12_6_uom_undeclared_unit.err.expected pins `error: unknown unit `USD``.
  - Defence: The fix landed. Trap: m12_6_uom_undeclared_unit.err.expected pins `.kai:14` and `.kai:17`, so trimming header lines requires updating those numbers, or the negative fixture fails.
- **Claim** (X-comments-history-68, C4-false-comment, 7-10): 'compiler currently accepts undeclared units silently'
  - Evidence: .err.expected rejects with unknown unit; expected pins lines 14,17 so keep line count or update
  - Defence: False comment, but .err.expected pins lines 14 and 17, so deleting lines requires updating it in the same change.
- **Second judge** (remove, net 5, risk medium): The .err.expected shows the unknown-unit error, so lines 7-10 are false. Removing them shifts the golden's line numbers (:14 and :17), which must be updated in the same change.

## `examples/sugars/m7b_13_apply.kai`

### 1-8  net 5, risk low, false-comment
- **Claim** (P427-24, C4-false-comment, 1-8): Claims effect-row lambdas hit a gap and that naming a function `apply` clashes with the runtime's `kai_apply`.
  - Evidence: lambda_body_next_line.kai:1 defines `fn apply(...)` and passes with a golden. The rest is roadmap narration.
  - Defence: lambda_body_next_line.kai defines `fn apply` and has a golden, so the clash claim is false. The rest is roadmap narration. Keep lines 1-3 rewritten.
- **Second judge** (remove, net 6, risk low): A function named `apply` compiles and runs with the installed kai, and the lambda-gap narrative is milestone history. Two lines remain.

## `examples/sugars/m7b_13_id.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P427-53, C2-history, 1-4): Explains how type parameters used to fail.
  - Evidence: 'a lowercase identifier in type position used to be a nominal TyCon'.
  - Defence: Keep the first sentence about fn-level type parameters; the rest explains past behaviour.
- **Second judge** (remove, net 3, risk low): Only 'polymorphic identity function' is timeless; the rest tells how it used to fail.

## `examples/sugars/m7b_16_var_escape_falls_back.kai`

### 1-9  net 4, risk low, false-comment
- **Claim** (P427-11, C4-false-comment, 1-9): Says a var captured by a closure falls back to the canonical State handler and that the lambda reads `@counter`. A var captured by a closure now lowers to a Ref cell, and the code reads `counter`.
  - Evidence: loop/issue_1179_each_closure_state.kai:1-2 and the Makefile grep for `kaix_core_ref_make` with no State clause.
  - Defence: desugar_var.kai module doc: a var captured by a closure becomes a Ref cell, not a State handler. The code reads `counter`, not `@counter`. Keep the capture-escape intent in about four lines.
- **Second judge** (remove, net 6, risk low): The `@counter` and handler-fallback text is stale: desugar_var documents that a captured var becomes a Ref cell. Keep about 3 lines saying so.

## `examples/sugars/m7b_17_let_shadow_alias.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P427-52, C2-history, 1-6): Describes pre- and post-change rewriter behaviour.
  - Evidence: 'Pre-#17 the rewriter would still ... Post-#17'.
  - Defence: Pre/post narration. Keep: an inner `let cap` shadows the handler alias, so `cap.value` is a field access.
- **Second judge** (remove, net 4, risk low): Keep that an inner `let cap` shadows the `with ... as cap` alias, so `cap.value` is a field access. Drop the pre/post narrative.

## `examples/sugars/m7b_17_var_shadow_alias.kai`

### 1-6  net 1, risk low, false-comment
- **Claim** (P427-12, C4-false-comment, 1-6): Says `cap := v` and `@cap` must resolve to the inner binding; the body has no `@cap`.
  - Evidence: L13 reads `cap` naked; `@` on a var is rejected.
  - Defence: No `@cap` in the body and `@` on a var is rejected (run). The shadowing invariant in L1-4 stays.
- **Second judge** (remove, net 4, risk low): There is no `@cap` in the body. Keep two lines: an inner `var cap` shadows the Reader alias and reads and writes resolve to the var.

## `examples/sugars/m7b_18_lambda_let_capture.kai`

### 1-7  net 5, risk low, history-comment
- **Claim** (P427-49, C2-history, 1-7): Pre-fix and post-fix codegen story.
  - Evidence: 'Pre-fix, the codegen treated `n` ... Post-fix'.
  - Defence: Pre/post-fix codegen story. Keep: an inner `let` in a lambda body is bound, not captured.
- **Second judge** (remove, net 5, risk low): Keep one or two lines: an inner `let` in a lambda body is bound, not captured.

## `examples/sugars/m7b_18_lambda_match_capture.kai`

### 1-6  net 4, risk low, history-comment
- **Claim** (P427-50, C2-history, 1-6): Pre-fix narration and `fv_arms` fix reference.
  - Evidence: 'pre-fix the free-var collector treated them as captures'.
  - Defence: Keep: match-arm pattern bindings inside a lambda body are not captures.
- **Second judge** (remove, net 5, risk low): Keep one line: match-arm bindings in a lambda body are not captures.

## `examples/sugars/m7b_18_lambda_var_capture.kai`

### 1-6  net 3, risk low, history-comment
- **Claim** (P427-51, C2-history, 1-6): Pre-fix narration.
  - Evidence: 'Pre-fix the desugared `let cap = ...` shadowed nothing'.
  - Defence: Keep: a `var` name inside a lambda body is bound, not captured. The `.get/.set` fixture itself stays.
- **Second judge** (remove, net 4, risk low): Keep the invariant that a `var` declared inside a lambda is bound, not captured. Drop the pre-fix story.

## `examples/sugars/m7b_4_at_reader.kai`

### 1-4  net 2, risk low, false-comment
- **Claim** (P427-10, C4-false-comment, 1-4): The header says `@cap` on a Reader alias desugars to `cap.get()`, but the body reads `env` naked and contains no `@`.
  - Evidence: L8 `env + 1`. kai rejects `@` on a var/State/Reader cell.
  - Defence: L8 reads `env` naked and there is no `@`. Keep a two-line header saying a naked read of a Reader alias dispatches to `ask`; the fixture itself is needed.
- **Second judge** (remove, net 2, risk low): The body reads `env` bare and has no `@`. Rewrite to two lines about a bare Reader-alias read dispatching to `ask`.

## `examples/sugars/m7b_5b_var_landed.kai`

### 1-8  net 4, risk low, false-comment
- **Claim** (P427-15, C4-false-comment, 1-8): The header shows `var counter = 0` and `var typed_counter: Int = 0`, which are now rejected. It also narrates a removed placeholder fixture.
  - Evidence: L11 and L16 use `:=`; var_eq_rejected.err.expected says a cell is declared with `:=`, not `=`.
  - Defence: L1-4 show `var x = 0`, which is now rejected (run). Keep the block-wrapping rationale if wanted; note L7 points to m7b_5b_var_nested, which P427-31 removes, so drop that pointer.
- **Second judge** (remove, net 6, risk low): The `=` initialiser forms shown are stale and the placeholder history is narrative. Keep that annotated and unannotated `var` work with get/set.

## `examples/sugars/m7d_1_todo_basic.kai`

### 7-10  net 1, risk low, false-comment
- **Claim** (P427-23, C4-false-comment, 7-10): Points to `m7d_1_todo_strict.err` for the negative side; no such file exists.
  - Evidence: find over the repo for m7d_1_todo_strict* returns nothing.
  - Defence: The referenced m7d_1_todo_strict.err is not in the tree. The 'positive path, todo never entered' sentence stays.
- **Second judge** (remove, net 1, risk low): Drop the pointer to the nonexistent m7d_1_todo_strict.err and keep the positive-path sentence.

## `examples/tco/issue_309_countdown.kai`

### 1-17  net 11, risk low, history-comment
- **Claim** (P430-6, C2-history, 1-17): Header narrates issue #309, a lane name, a date and the coordination patch.
  - Evidence: Lines 8-13 name 'lane perceus-tcrec-coordination, 2026-05-06'. The durable fact is that a match-arm tail self-call must not leak or double-drop.
  - Defence: Lane name, date and issue number. Keep a short note that the arm-exit drop must not wrap a tail-call sentinel, plus the RC expectation.
- **Second judge** (remove, net 11, risk low): Drop issue, lane and date. Keep the match-arm-tail shape, the invariant that arm-exit drops skip a tcrec sentinel tail, and the RC-constant pass criterion.

## `examples/tco/issue_680_polymorphic_fold.kai`

### 1-27  net 22, risk low, history-comment
- **Claim** (P430-5, C2-history, 1-27): A 27-line bug post-mortem (issue numbers, version, pre-fix symptom, root cause, fix). Only the covered shape and depths need to stay.
  - Evidence: Lines 4-22 narrate the fixed bug; the same text is in the stage2/Makefile target comment and docs/lane-experience-issue-680-poly-fold-rc-bug.md.
  - Defence: Post-mortem with issue numbers. Only the shape (closure-typed param passed through the tail call, depths of 4 or more) is durable. The narrative is also in the Makefile and the lane doc.
- **Second judge** (remove, net 22, risk low): Post-mortem. Keep about 5 lines: polymorphic fold passing a closure param through the tail call (double-decref trap), with depths past the third iteration.

## `examples/tco/list_nth_shape.kai`

### 1-28  net 25, risk low, false-comment
- **Claim** (P430-4, C4-false-comment, 1-28): The header describes a 'rules 1 + 2 only' dropmask that leaks a cons cell per iteration and says rule 3 is not in main, with issue and PR history.
  - Evidence: emit_c_dropmask.kai tcrec_compute_site_dropmask now decides by payer (pcs_pays ... PyExit); rule3_basic's gate says the scrutinee leak is closed by the early decref. The test-tco-regression comment in stage2/Makefile repeats the stale text.
  - Defence: The header says the goto block does not drop and leaks a cell per iteration. Emitted nth_loop has KD(r_$2et0$24sd) before goto L_entry. The text is stale history.
- **Second judge** (remove, net 25, risk low): The rule-3-not-in-main story contradicts the rule3 gate. A 3-line note on the list.nth recursion shape suffices.

## `examples/tco/mutual_even_odd.kai`

### 8-10  net 2, risk low, history-comment
- **Claim** (P430-7, C2-history, 8-10): Comment narrates behaviour before the fusion pass existed.
  - Evidence: 'Before the fusion the native backend overflowed the fiber stack here while the C backend survived on clang's sibling-call'.
  - Defence: 'Before the fusion' is history. Keep the one-line pass criterion for both backends.
- **Second judge** (remove, net 2, risk low): Keep the pass criterion (both backends at N=10_000_000) and drop the before-fusion narrative.

## `examples/tco/rule3_basic.kai`

### 1-15  net 11, risk low, false-comment
- **Claim** (P430-3, C4-false-comment, 1-15): The header says rule 3 makes the goto block drop xs explicitly. The gate that runs this file asserts that no drop of xs is emitted.
  - Evidence: stage2/Makefile test-tco-rule3-basic fails if the walk body has KD(r_xs_N) or kaix_decref(r_xs_N), with the message 'rule 3 misfired on match scrutinee xs; would double-free'. The header also carries the issue number and lane PR.
  - Defence: The header says the goto block drops xs explicitly. The emitted walk drops the scrutinee temporary r_$2et0$24sd and never r_xs, and the gate rejects KD(r_xs_N). The comment above test-tco-rule3-basic repeats the stale claim.
- **Second judge** (remove, net 11, risk low): The Makefile gate fails if a drop of xs is emitted in `walk`, the opposite of the header. Keep about 4 lines stating the shape and that no xs drop may be emitted.

## `examples/types/alias_composite_list.kai`

### 1-6  net 4, risk low, history-comment
- **Claim** (P431-7, C2-history, 1-6): Issue number, pre-fix narrative and a book-chapter aside.
  - Evidence: 'Pre-#376 the binding ... rejected the empty-list literal'
  - Defence: Pre-fix narrative and a book aside. The durable fact is that a composite RHS is a transparent alias.
- **Second judge** (remove, net 5, risk low): One line: a composite RHS such as `[T]` is a transparent alias.

## `examples/types/alias_primitive_int.kai`

### 1-5  net 3, risk low, false-comment
- **Claim** (P431-9, C4-false-comment, 1-5): Cites docs/kaikai-minimal.md lines 194-195 for the alias contract, which are elsewhere, plus pre-fix history.
  - Evidence: The `type Age = Int` / `type Name = String` examples are at docs/kaikai-minimal.md:219-220.
  - Defence: The cited docs lines 194-195 are wrong; the alias examples are at 219-220. The rest is history. The test-aliases Makefile comment carries the same stale citation.
- **Second judge** (remove, net 4, risk low): The doc line citation is stale and the rest is pre-fix history. One line: `type Foo = Int` is a transparent alias.

## `examples/types/alias_primitive_string.kai`

### 1-4  net 3, risk low, false-comment
- **Claim** (P431-10, C4-false-comment, 1-4): Cites docs/kaikai-minimal.md line 195, which is stale, plus pre-#376 history.
  - Evidence: `type Name = String` is at docs/kaikai-minimal.md:220.
  - Defence: Stale docs line number (the example is at line 220) and pre-fix history.
- **Second judge** (remove, net 3, risk low): Stale line citation and history. One line about a String alias flowing through signatures.

## `examples/types/alias_used_as_param.kai`

### 1-4  net 2, risk low, history-comment
- **Claim** (P431-11, C2-history, 1-4): Issue number and pre-fix narrative.
  - Evidence: 'pre-#376 the typer treated `Counter` as nominal'
  - Defence: Issue number and pre-fix narrative.
- **Second judge** (remove, net 2, risk low): Keep two lines: the alias is structural across params, return and let.

## `examples/unions/dual_rep_no_shadow.kai`

### 1-9  net 6, risk low, history-comment
- **Claim** (P432-10, C2-history, 1-9): Issue number and before/after-fix narrative.
  - Evidence: 'Before #197 the typer registered `Color` a second time'
  - Defence: Before/after-fix narrative. Keep that pre-declared components are not re-registered as constructors.
- **Second judge** (remove, net 6, risk low): Keep the invariant: a pre-declared component type is not re-registered as a zero-arg ctor of the composed union.

## `examples/unions/issue_379_match_first_arm_wider_then_narrower.kai`

### 1-7  net 5, risk low, history-comment
- **Claim** (P432-3, C2-history, 1-7): Issue and pre/post-fix narrative.
  - Evidence: 'Pre-fix this case worked by accident'
  - Defence: Pre-fix/post-fix narrative.
- **Second judge** (remove, net 5, risk low): Keep two lines: arm order must not matter, since the annotated return type drives the upcast.

## `examples/unions/issue_379_match_no_annotation_negative.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P432-11, C2-history, 1-6): Issue and fix narrative.
  - Evidence: 'confirms that the fix did not silently widen'
  - Defence: Issue and fix narrative. Keep that incompatible arms are rejected without an annotation.
- **Second judge** (remove, net 4, risk low): Keep two lines: without an expected type, incompatible match arms are still rejected.

## `examples/unions/issue_379_match_synth_unannotated.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P432-12, C2-history, 1-6): Issue and wiring narrative.
  - Evidence: '# issue #379 ... the wiring accidentally drives'
  - Defence: Issue and wiring narrative. Keep the synthesis-mode intent.
- **Second judge** (remove, net 3, risk low): Keep that unannotated match stays on synth_match and is not driven through check_match with a fresh var.

## `examples/unions/issue_379_match_upcast_first_arm_narrower.kai`

### 1-14  net 11, risk low, history-comment
- **Claim** (P432-13, C2-history, 1-14): Pre/post-fix history and a stale note that the fixture runs without the stdlib.
  - Evidence: 'kaic2 in test-unions runs without bin/kai's auto-loaded stdlib pair'; fixture-dir.sh now passes --path ../stdlib.
  - Defence: History, and the 'runs without stdlib' note is false: fixture-dir.sh passes --path ../stdlib.
- **Second judge** (remove, net 11, risk low): Keep about 3 lines: the annotated return type reaches match arms so a narrower first arm upcasts.

## `examples/unions/issue_379_match_upcast_let_annotation.kai`

### 1-7  net 4, risk low, history-comment
- **Claim** (P432-14, C2-history, 1-7): Issue number and pre-fix narrative.
  - Evidence: '# issue #379 — second propagation site'
  - Defence: Issue number and pre-fix narrative.
- **Second judge** (remove, net 5, risk low): Keep two lines: a let annotation drives check_match so arms upcast to the declared union.

## `examples/unions/issue_382_if_no_annotation_negative.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P432-15, C2-history, 1-6): Issue and fix narrative.
  - Evidence: '# issue #382'
  - Defence: Issue and fix narrative.
- **Second judge** (remove, net 4, risk low): Keep two lines: without an expected type, incompatible if/else branches are still rejected.

## `examples/unions/issue_382_if_synth_unannotated.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P432-16, C2-history, 1-6): Issue and wiring narrative.
  - Evidence: '# issue #382'
  - Defence: Issue and wiring narrative.
- **Second judge** (remove, net 3, risk low): Keep that unannotated if stays on synth_if and is not driven through check_if with a fresh var.

## `examples/unions/issue_382_if_upcast_else_narrower.kai`

### 1-8  net 6, risk low, history-comment
- **Claim** (P432-17, C2-history, 1-8): Pre/post-fix narrative.
  - Evidence: 'Pre-fix this case worked by accident'
  - Defence: Pre/post-fix narrative.
- **Second judge** (remove, net 6, risk low): Keep two lines: the narrow branch may be either one, because the annotated type wins.

## `examples/unions/issue_382_if_upcast_let_annotation.kai`

### 1-8  net 5, risk low, history-comment
- **Claim** (P432-18, C2-history, 1-8): Issue number and pre-fix narrative.
  - Evidence: '# issue #382 — second propagation site'
  - Defence: Issue number and pre-fix narrative.
- **Second judge** (remove, net 6, risk low): Keep two lines: a let annotation drives check_if so branches upcast.

## `examples/unions/issue_382_if_upcast_then_narrower.kai`

### 1-12  net 9, risk low, history-comment
- **Claim** (P432-19, C2-history, 1-12): Pre/post-fix narrative and references to other fixtures and issues.
  - Evidence: 'Pre-fix the typer used the synthesised `then`-branch type'
  - Defence: History and cross-references to other fixtures and issues.
- **Second judge** (remove, net 10, risk low): Keep two lines: a narrower then-branch upcasts to the annotated return type.

## `examples/unions/issue_430_multiclause_single_arg.kai`

### 1-5  net 3, risk low, history-comment
- **Claim** (P432-20, C2-history, 1-5): Issue number, pre-fix narrative and 'the wider rewrite'.
  - Evidence: 'the new `check_arms` walker must keep this path green too'
  - Defence: Issue and rewrite narrative. Keep that a single-argument multi-clause body desugars to a bare match.
- **Second judge** (remove, net 3, risk low): Keep two lines: a single-arg multi-clause body is a bare match and goes through check_match.

## `examples/unions/issue_430_multiclause_upcast_first_arm_narrower.kai`

### 1-18  net 14, risk low, history-comment
- **Claim** (P432-21, C2-history, 1-18): 18-line post-mortem with three issue numbers.
  - Evidence: 'Pre-fix the typer routed the outer match through `check_match`...'
  - Defence: Post-mortem. The only durable fact is that nested match arms must receive the expected return type.
- **Second judge** (remove, net 14, risk low): Keep about 4 lines: nested match arms from multi-clause desugaring must receive the expected return type at every leaf.

## `examples/unions/issue_436_variant_enumeration.kai`

### 1-6  net 2, risk low, history-comment
- **Claim** (P432-24, C2-history, 1-6): Issue number and before-fix narrative.
  - Evidence: 'Before the fix the typer counted coverage at the component level'
  - Defence: Before-fix narrative.
- **Second judge** (remove, net 4, risk low): Keep two lines: listing every variant of every component is exhaustive over a union.

## `examples/unions/match_narrowing_basic.kai`

### 13-17  net 5, risk low, false-comment
- **Claim** (P432-4, C4-false-comment, 13-17): Says component values cannot yet flow into the union until Phase 4.
  - Evidence: narrow_canonical.kai and upcast_construction.kai construct component values and pass them as QueryErr today.
  - Defence: Phase 4 construction upcast is live (narrow_canonical), so the 'until then' text is obsolete.
- **Second judge** (remove, net 6, risk low): The Phase 4 limitation is obsolete, as narrow_canonical already constructs component values. Delete lines 13-17 and the '#' separator.

### 31-37  net 6, risk low, false-comment
- **Claim** (P432-5, C4-false-comment, 31-37): Repeats the obsolete 'Until Phase 4 wires runtime construction' explanation.
  - Evidence: The D3 upcast at construction is live (upcast_construction.out.expected passes).
  - Defence: 'Until Phase 4' is obsolete. The program does still build classify(IdentityError), using the component name as a value (I ran it: identity/auth), so keep one line saying that.
- **Second judge** (remove, net 6, risk low): The Phase 4 text is obsolete. Keep one line noting that `IdentityError` and `AuthError` here are the union's own zero-arg ctors.

## `examples/unions/narrow_canonical.kai`

### 1-12  net 8, risk low, history-comment
- **Claim** (P432-26, C2-history, 1-12): Phase narrative about what earlier phases could not do.
  - Evidence: 'This is the shape Phase 3 could not exercise'
  - Defence: Phase narrative. Keep the narrowing-to-component-helper description.
- **Second judge** (remove, net 9, risk low): Keep about 3 lines: component values upcast to the union, and narrowing rebinds them at the component type.

## `examples/unions/simple_union.kai`

### 1-9  net 7, risk low, history-comment
- **Claim** (P432-27, C2-history, 1-9): Phase plan narrative (Phase 2 stops at construction, option A coexistence).
  - Evidence: 'Phase 2 stops at construction — phase 3 wires the union view'
  - Defence: Phase plan narrative, outdated now that phase 3 has landed.
- **Second judge** (remove, net 7, risk low): Phase-plan narrative. One or two lines describing union declaration and variant matching suffice.

## `examples/unions/upcast_question_propagation.kai`

### 1-7  net 2, risk low, history-comment
- **Claim** (P432-29, C2-history, 1-7): Phase 3 failure and phase 4 fix narrative.
  - Evidence: 'Phase 3 left this case failing because the unifier rejected...'
  - Defence: Phase failure/fix narrative.
- **Second judge** (remove, net 2, risk low): Drop the Phase 3/4 and issue narrative. Keep what the fixture tests: `!` propagates IdentityError and AuthError into the union QueryErr.

## `examples/units/m12_5_unit_kind_renamed.kai`

### 1-5  net 1, risk low, history-comment
- **Claim** (P432-40, C2-history, 1-5): Issue number and rename narrative.
  - Evidence: '# Issue #253: ... was renamed from `Unit` to `Measure`'
  - Defence: Issue and rename narrative. The golden does not pin line numbers.
- **Second judge** (remove, net 2, risk low): Shrink to the test intent: `Unit` in kind position fails with a diagnostic naming `Measure`. The .err.expected matches a substring, not a line.

## `examples/units/m12_5_unitless_unavailable.kai`

### 1-4  net 1, risk low, history-comment
- **Claim** (P432-41, C2-history, 1-4): Bug label and removal narrative.
  - Evidence: '# Bug 8: `unitless` was removed from the user-visible prelude.'
  - Defence: Bug label and removal narrative. Keep that unitless is not user-visible.
- **Second judge** (remove, net 2, risk low): Keep that `unitless` is not user-callable and fails at name resolution. The bug label and removal story go.

## `examples/usd_to_eur/usd_to_eur.kai`

### 1-4  net 3, risk low, false-comment
- **Claim** (P432-42, C4-false-comment, 1-4): The header says the demo is aspirational and needs future lane and bug fixes to compile. It compiles and runs in CI.
  - Evidence: stage2/Makefile DEMOS_CORE includes usd_to_eur; test-demos-core builds it and diffs usd_to_eur.out.expected.
  - Defence: usd_to_eur is in DEMOS_CORE, and test-demos-core builds it and diffs its golden, so 'aspirational' is false.
- **Second judge** (remove, net 3, risk low): The demo is built and diffed by test-demos-core, so 'aspirational' is false. Keep a one-line title.

## `examples/writer/main.kai`

### 5-8  net 3, risk low, bloated-comment
- **Claim** (P433-7, C3-bloat, 5-8): Wire-up explanation of --path stdlib and unqualified import names, repeated from the reader example.
  - Evidence: examples/reader/main.kai has the same paragraph; the stage2/Makefile test-writer recipe already shows the --path.
  - Defence: Same paragraph as examples/reader/main.kai, and the --path invocation is in the stage2/Makefile test-writer recipe. It is a private comment, and the recipe diffs program output only.
- **Second judge** (remove, net 3, risk low): Reduce to one line saying it needs `--path stdlib`. The import semantics explanation repeats the reader example.
