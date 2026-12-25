# Do NOT remove: claims that a judge rejected

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Someone will propose these again. Read the reason first.

## `.github/workflows/daily.yml`

- **235-246** claimed 7: The create-label, find-open-issue, comment-or-create block is copied across workflows. A shared script or composite action would replace it (jobs without a checkout would need one).
  - Why it stays: The blocks differ in title prefix, comment text, create body and, across workflows, labels. A helper would need label, color, description, prefix, comment and body parameters, and would save almost nothing for the cited pair.

## `.github/workflows/tier1-mn-corpus.yml`

- **93-131** claimed 28: build-native repeats the toolchain fingerprint, release-boot resolution, cache paths and key, build and mtime-touch steps of tier1-native.yml build-native, and they have already diverged. A composite action would hold one copy.
  - Why it stays: The mn-corpus build-native has diverged: no modular boot, no boot-object cache, no P2 assert and different logging. The copies do not behave the same, so sharing them needs flags or a behaviour change.

## `benchmarks/vec-layout/run.sh`

- **14-34** claimed 10: Same harness as filter-acc/run.sh: backend probe loop, cpu(), median loop and RC ledger. It differs only in binary name, the N argument and the ledger keys.
  - Why it stays: These are two standalone benchmark scripts that differ in binary, argument and ledger keys. A shared harness would need parameters for all three and would save very little.

## `demos/9d9l/vectores/main.kai`

- **36-39** claimed 2: parse_period only forwards to string.to_int and has one caller.
  - Why it stays: parse_period names the domain step, and its comment documents that None and Some(0) are both treated as zero. A wrapper that names a concept is kept.

## `demos/poker/main.kai`

- **100-121** claimed 20: pinta_eq hand-writes structural equality that == or derive(Eq) already provides.
  - Why it stays: The comment says the equality is spelled out on purpose to keep the demo independent of protocol machinery. It is a deliberate choice in example code.

## `docs/info/syntax.md`

- **208-210** claimed 1: The info page says os.process.exit terminates via _exit(2) and drops anything still buffered. Stdout is flushed first.
  - Why it stays: The runtime handler calls _exit with no fflush, and the stdlib doc says the same. stdout is line-buffered, so complete lines get out, but 'drops anything still buffered' is not false.

## `examples/cache/typedc_cut_bare_call_hits.sh`

- **51-69** claimed 10: The build(), blob_count() and same() helpers are rewritten across the typedc_cut_* scripts.
  - Why it stays: The copies differ. The cited keep copy adds a stderr panic check, and other typedc_cut scripts use different signatures, find or an entry directory. The keep copy is not a sourceable library either, so a shared helper would need options.

## `examples/effects/net_dns_resolve.kai`

- **109-144** claimed 36: Three `test` blocks and their fixed_addrs helper never run: no gate builds this fixture with --test. Either wire it into a --test run or delete them.
  - Why it stays: The blocks never run. However, the pass-through of a non-empty list from a with_dns handler has no other coverage found, and the comments show they were meant to run under kai test. Wiring them in or deleting them is the owner's choice.

## `examples/effects/r10_repro.kai`

- **1-58** claimed 58: r10_repro is r11_repro with the effect, op and wrapper function renamed. Both run in the same TRACE_FIXTURES list and in test-trace-asan.
  - Why it stays: Not a pure rename in effect: r10 declares its own 'effect Reader[t]', which shares its name with stdlib's pub effect Reader (stdlib/effects/concurrent.kai:22), a name-collision path that r11's Carrier does not take. Both files and the Makefile also state that keeping both arms is deliberate.

## `examples/modules/pub_enforced_constructor/lib.kai`

- **1-7** claimed 7: Library of the unrun constructor fixture (P307-5).
  - Why it stays: Library of the constructor fixture; see K2379. Wire it in rather than delete it.

## `examples/modules/pub_enforced_constructor/main.kai`

- **1-7** claimed 7: Negative fixture (private sum type and its constructors) that no runner executes. privacy_matrix_types covers private type and constructor references.
  - Why it stays: Unrun, but no gated fixture covers a private nullary constructor in expression position: privacy_matrix_types only uses Tok(n). It still produces the expected diagnostic with the installed kai, so it should be added to a runner such as PRIVM_NEG_DIRS.

## `examples/namespace-collisions/diag_const_candidates/ca.kai`

- **1-1** claimed 1: Module of the duplicated const fixture.
  - Why it stays: diag_const_candidates has a stronger oracle than neg_ambiguous_const_bare: its DIAG.expected pins the symbol 'CAP' and the candidate list 'ca, cb', and the neg golden checks only the generic phrase. The module cannot go while that fixture stays.

## `examples/namespace-collisions/diag_const_candidates/cb.kai`

- **1-1** claimed 1: Module of the duplicated const fixture.
  - Why it stays: Same as K2310: this module belongs to the diagnostic-quality fixture, which the neg fixture does not subsume.

## `examples/namespace-collisions/diag_type_position_owner/pa.kai`

- **1-1** claimed 1: Module of the duplicate diag_type_position_owner fixture.
  - Why it stays: DIAG.expected requires the diagnostic to name dp.kai as the owning file. The survivor type_bare_contested_in_imported_module runs only neg and neg-native and checks just the first line of main.err.expected, not the file, so a wrong position would pass it.

## `examples/namespace-collisions/diag_type_position_owner/pb.kai`

- **1-1** claimed 1: Module of the duplicate diag_type_position_owner fixture.
  - Why it stays: Part of diag_type_position_owner, the diag-axis fixture that pins dp.kai as the owner. The claimed survivor does not assert that.

## `examples/namespace-collisions/diag_type_position_owner_return/dp.kai`

- **1-7** claimed 7: Module of the duplicate diag_type_position_owner_return fixture.
  - Why it stays: Part of diag_type_position_owner_return. Its DIAG.expected pins dp.kai for the return-type position, and the neg twin does not check the file.

## `examples/namespace-collisions/diag_type_position_owner_return/main.kai`

- **1-3** claimed 3: One program split into a neg fixture and a diag fixture (return position).
  - Why it stays: The programs match, but the assertions do not: only the diag fixture checks that the diagnostic names dp.kai. The neg fixture checks only the ambiguity message.

## `examples/namespace-collisions/diag_type_position_owner_return/pa.kai`

- **1-1** claimed 1: Module of the duplicate diag_type_position_owner_return fixture.
  - Why it stays: Module of the retained diag_type_position_owner_return fixture, which pins the owning file.

## `examples/namespace-collisions/diag_type_position_owner_return/pb.kai`

- **1-1** claimed 1: Module of the duplicate diag_type_position_owner_return fixture.
  - Why it stays: Module of the retained diag_type_position_owner_return fixture, which pins the owning file.

## `examples/negative/handle_leak/handle_residual_effect.kai`

- **1-26** claimed 26: A foreign effect performed under `with Io` is also covered by handle_partial_with_other_effect.
  - Why it stays: Its body never performs the handled effect Io, so it covers stripping a label absent from the row. handle_partial_with_other_effect performs both effects. Header lines 4-7 (compiles and segfaults) are false and should be rewritten, but the file stays.

## `examples/negative/parser_syntax/nest_chain.kai`

- **1-1** claimed 1: A 300-term + chain is covered by the boundary fixture nest_edge_binop (one past the limit).
  - Why it stays: Nesting-limit stress fixture whose size is the test; could be generated.

## `examples/negative/parser_syntax/nest_lambda.kai`

- **1-3** claimed 3: A 300-lambda chain is covered by nest_edge_lamval, which has the same let-bound `(x) =>` chain at the limit.
  - Why it stays: Nesting-limit stress fixture whose size is the test; could be generated.

## `examples/negative/parser_syntax/nest_paren.kai`

- **1-1** claimed 1: 300 nested `1 + (` is covered by nest_edge_paren, which has the same shape at the limit.
  - Why it stays: Nesting-limit stress fixture whose size is the test; could be generated.

## `examples/negative/parser_syntax/nest_pipe.kai`

- **1-2** claimed 2: 300 `|> id` stages are covered by nest_edge_pipe.
  - Why it stays: A nesting-limit stress fixture, which this review keeps by rule. nest_edge_pipe does pin the same diagnostic one level past the limit, so it could be revisited or generated.

## `examples/packages/install_completions/check.sh`

- **146-156** claimed 7: The extraction of the kai-upgrade swap block (the awk range, the emptiness check and the wrapper assembly) is copied from upgrade_preserves_installed/check.sh.
  - Why it stays: The blocks match, but the survivor is a test script that cannot be sourced. A new sourced helper (with its own root/failure handling) plus two call sites leaves only about 4 lines saved across two independent checks.

## `examples/protocols/m12_8_x_invariant_b_smoke.kai`

- **1-23** claimed 23: Meant to catch the parameter `cmp` being rewritten to the Ord dispatcher, but the lambda passed orders Ints exactly like Ord.cmp, so -1 results either way. Delete, or replace the lambda with a distinguishable comparator.
  - Why it stays: Confirmed that the lambda equals Ord.cmp for Int, so the rewrite it guards against would still print -1. The right fix is a one-line distinguishable comparator (for example, reversed order), which keeps the only intent of the fixture, rather than deleting it.

## `examples/refinements/requires_help_narrow.kai`

- **1-31** claimed 31: Code is identical to requires_violation_real: divide(a: Real, b: Real), `requires b != 0.0`, z = 0.0, divide(10.0, z). The expected stderr differs only in the declaration line number. Delete it with its .run.err.expected.
  - Why it stays: It duplicates requires_violation_real, but only one of the two can go. Keep this one because its header is accurate, and remove the other (K2294). If K2291 and K2294 are applied, trim the header sentences here that name those fixtures.

## `examples/runtime/deep_value_let.kai`

- **1-2360** claimed 2347: X1 is only the nearest catalog fit. This checked-in fixture is one mechanical nested `let x = { ... } x + 1` / `let s = { ... } s ++ "b"` pattern, 253 levels deep, held as 2360 lines (about 1 MB, mostly indentation). Its sibling deep_value_match is generated at test time by tools/deep-match-fixture.sh. This one could be generated the same way for both test-deep-chains and test-deep-chains-native, keeping depth 253, the Int and String halves and the 254/254 expected output. The removable count is net of an estimated 25-line generator.
  - Why it stays: Nesting-depth stress fixture in DEEP_CHAIN_FIXTURES (C and native); its size is the test. Could be generated. The Int half is at another depth and position than nest_limit_256 d_let, so it stays too.

## `examples/runtime/deep_value_tuple.kai`

- **1-767** claimed 755: 767 lines of mechanical tuple nesting (mostly indentation) are checked in. The sibling deep_value_match fixture in the same gate is generated at test time by a script. A small generator would replace this file.
  - Why it stays: could be generated. The deep tuple nesting is the test itself (parser nesting limit), and it is wired into the deep-value gates by name.

## `examples/runtime/fiber_stack_many.kai`

- **1-22** claimed 19: Copy of fiber_stack_100k.kai differing only in the fiber count (20000 against 100000). The runner already derives a count variant of the 100k file with sed.
  - Why it stays: could be generated. The fiber count is the test; the 20K run executes on every platform and feeds the vma-free probe, while the 100K run only executes when guards are VMA-free.

## `examples/runtime/issue_1588_main_exit_status.kai`

- **4-6** claimed 1: The comment says os.process.exit calls _exit(2) and drops buffered stdio. The current runtime flushes stdout before _exit. Keep the flush guarantee for main's return and drop the contrast.
  - Why it stays: The claim is not borne out: the process.exit handler calls bare _exit and the stdlib doc says buffers are not flushed. Output survives in a test only because stdout is line-buffered and lines end in newline.

## `examples/runtime/nest_limit_256.kai`

- **518-1698** claimed 1181: d_let (blocks binding a block, nested to the parser's limit) repeats the Int `let n = {...}` chain of deep_value_let.kai, which also has a String chain.
  - Why it stays: d_let is the block-let form at the exact 256 parser limit. deep_value_let is shallower, so no survivor reaches that limit.

## `examples/shadowing/user_state_does_not_collide_with_private_record.kai`

- **1-30** claimed 30: Its own header says no private stdlib record is named State, so it exercises no collision. The comment also says rec_find matches by name irrespective of arity, which is stale.
  - Why it stays: No private State record exists, but core effects/concurrent.kai declares `effect State[t]`, so the user record does share a name with a core declaration. The namespace-collisions fixtures cover only a sum type named State inside a module, not a root record literal.

## `examples/stdlib/json_derive_recursive_list.kai`

- **1-33** claimed 33: Round-trips `type Tree = { kids: [Tree] }` in a fiber at depth 50, which json_derive_deep_tree does with the same type at depth 3000.
  - Why it stays: The shapes differ: each node here has two children, while json_derive_deep_tree only builds 0 or 1 element lists. No surviving fixture round-trips a recursive [T] with sibling elements.

## `stage0/check.c`

- **40-40** claimed 1: The field C.src is assigned (line 344) and never read.
  - Why it stays: True that C.src is only assigned, but this is stage0, frozen by explicit decision. A one-line cleanup does not justify touching the bare-cc bootstrap.

- **237-242** claimed 5: check_arm branches on has_guard, but both paths just check every child from index 1.
  - Why it stays: The two branches could be merged, since an unguarded arm has no third child. It is frozen stage0 code, and the branch documents the guard layout.

## `stage0/emit.c`

- **99-105** claimed 2: LocalUse.name and name_len are written by lu_add and never read (also lines 203-204 and the two parameters).
  - Why it stays: LocalUse.name and name_len are written in lu_add and lookups go by decl pointer, so the claim holds. It is frozen stage0, and removing them means changing a signature and its caller for 2 lines.

- **246-273** claimed 18: pat_register_uses repeats the pattern walk of pat_add_locals and differs only in the leaf action.
  - Why it stays: stage0 is frozen by explicit decision. Merging the two walks would also need a callback for the leaf action.

- **676-701** claimed 14: The interpolation walk (offsets, #{ scan, lex, parse, free) is written again here and in count_local_uses_in_string. emit_string_expr is a third variant.
  - Why it stays: stage0 is frozen. The interpolation walks have different per-expression actions and signatures, so sharing needs a callback with context.

- **731-733** claimed 3: The N_FIELD arm of collect_free_vars does what the default arm does.
  - Why it stays: stage0 is frozen. It is 3 lines, and the arm states that only the receiver child of a field access is walked.

- **936-944** claimed 5: emit_call writes the kai_apply argument array twice, for ident and non-ident callees.
  - Why it stays: stage0 is frozen; a small saving inside the bootstrap emitter does not justify touching it.

- **954-970** claimed 10: The piped variant construction re-implements emit_variant_construction with a prepended argument.
  - Why it stays: stage0 is frozen. The piped form also differs in argument count and tag lookup, so emit_variant_construction would need a new parameter.

- **1543-1547** claimed 4: The default arm of emit_stmt handles non-statement nodes that cannot reach it.
  - Why it stays: The default arm is a defensive fallback in a switch over node kinds, in frozen stage0.

- **1585-1607** claimed 18: TcoShadows, tcs_push and tcs_has duplicate the LocalScope name stack (ls_add, ls_has, marks).
  - Why it stays: stage0 is frozen. LocalScope lives on E and carries decls and marks, while TcoShadows is a separate temporary stack; reusing it changes state handling.

- **1621-1626** claimed 2: Shorthand record-field branch with no child.
  - Why it stays: The parser always pushes a bind child for shorthand fields, so the else branch is not reached today. It is a defensive mirror of the parser flag in frozen stage0.

- **1632-1767** claimed 60: tco_walk_* and tco_mark_* are the same traversal twice, one returning whether there is a hit and the other setting the flag.
  - Why it stays: stage0 is frozen. The two walks differ: the query stops at the first hit, while the mark must visit every tail position.

- **1880-1884** claimed 4: The N_PARAM arity count is written three times (1831-1835, 1880-1884, 1935-1939).
  - Why it stays: stage0 is frozen; the saving is a few lines of an arity loop.

## `stage0/lexer.c`

- **18-18** claimed 1: Unused #include <assert.h>.
  - Why it stays: I found no assert() use in lexer.c, but it is a single include in frozen stage0.

- **25-25** claimed 1: Lexer.file is stored and never read (assigned at 452).
  - Why it stays: Lexer.file is stored and not read, but it is frozen stage0 and mirrors the public kai_lex signature.

- **36-87** claimed 23: The error-message side array (grow_errs, kai_strdup, the storage in push_error, fields at 36-38) is written and never read.
  - Why it stays: The error array is written and never read, so the claim holds. It is frozen stage0 code from which every bare-cc bootstrap starts, and removal would rewrite push_error and the struct.

- **492-502** claimed 11: kai_lex_error_message is a stub that always returns NULL and has no caller. Its comment narrates milestones.
  - Why it stays: The stub has no caller, but it is declared in lexer.h and sits in frozen stage0. Removing it would also require header and comment edits.

## `stage0/main.c`

- **74-74** claimed 1: NULL check on the kai_lex result.
  - Why it stays: kai_lex always returns a token array (it exits on out-of-memory), but this is a one-line defensive NULL check in frozen stage0.

## `stage0/parser_expr.c`

- **464-465** claimed 1: expect(TK_LBRACKET) and its NULL check in parse_list_or_range cannot fail.
  - Why it stays: The check cannot fail (only reached on TK_LBRACKET), but removing it means replacing the parser's uniform expect() consume idiom with a raw cursor bump, for one line in a frozen stage.

- **537-538** claimed 1: expect(TK_IF) and its NULL check in parse_if cannot fail.
  - Why it stays: Only reached on TK_IF (primary switch and the else-if test), but expect() is the uniform token-consume idiom. One line saved in a frozen stage is not worth diverging from it.

- **576-577** claimed 1: expect(TK_MATCH) and its NULL check in parse_match cannot fail.
  - Why it stays: Same as K2795: only reached on TK_MATCH, and the replacement saves one line by breaking the uniform expect() idiom.

## `stage0/runtime.h`

- **285-290** claimed 5: KaiImplSlot is field-for-field identical to KaiImplEntry (lines 275-280).
  - Why it stays: stage0 runtime.h is frozen. The two types also name different roles (emitted entry table and runtime hash slot).

- **2422-2482** claimed 12: Four mailbox allocators repeat calloc, OOM check and field setup. alloc is alloc_bounded(0, UNBOUNDED) and alloc_unowned is alloc_bounded_unowned(0, UNBOUNDED).
  - Why it stays: stage0 is frozen. The allocators differ in owner stamping on the current fiber, and each variant documents why.

- **2567-2648** claimed 16: The 'dequeue head message, then wake one blocked sender' block is written three times.
  - Why it stays: stage0 runtime.h is frozen; refactoring the mailbox dequeue and wake paths there touches scheduler behaviour in the bootstrap runtime.

- **4752-4775** claimed 20: kai_string_concat_all_impl is kai_string_join_impl with no separator: the same two-pass measure, allocate and memcpy.
  - Why it stays: stage0 runtime.h is frozen. Folding concat_all into join is plausible but is a change to the frozen bootstrap runtime.

## `stage1/compiler.kai`

- **82-83** claimed 2: lex_new only calls lex_new_at(src, 1), for a single caller.
  - Why it stays: lex_new names the default line base beside lex_new_at, and it is in stage1, which is frozen by explicit decision.

- **91-91** claimed 1: lex_at_end is unused (frozen stage1).
  - Why it stays: lex_at_end is unreferenced, but stage1 is frozen; a one-line cleanup does not justify editing the bootstrap chain.

- **115-135** claimed 10: lex_peek_is, lex_peek2_is and lex_peek3_is repeat one match with offsets 0, 1 and 2.
  - Why it stays: Three small named lookahead predicates, used about 20 times, in frozen stage1. The saving is small and changing a frozen bootstrap compiler buys nothing.

- **234-248** claimed 8: lex_number encodes a boolean as Option[Bool] whose None is never produced, then converts it back to Bool through two extra matches.
  - Why it stays: The None of the Option[Bool] is indeed never produced, but this is a working refactor inside the frozen stage1 lexer.

- **634-636** claimed 3: tok_line_str and tok_col_str only wrap int_to_string on a field.
  - Why it stays: The helpers have several call sites, so inlining saves little, and stage1 is frozen.

- **673-677** claimed 4: report_errors takes a src argument it never reads and only forwards to report_errors_at with base 1.
  - Why it stays: src is unused and only forwarded to base 1, but removing it changes call sites in frozen stage1 for a few lines.

- **841-846** claimed 6: Result record types PParam, PFI, PVar, PFD, PPF and PEL are used only by the dead constructors of P457-4.
  - Why it stays: These records are used only by the unused constructors (K3046). Verified, but stage1 is frozen.

- **879-885** claimed 7: p_peek2 has no caller.
  - Why it stays: p_peek2 has no caller, but stage1 is frozen by explicit decision.

- **949-952** claimed 4: p_try_consume has no caller.
  - Why it stays: p_try_consume has no caller, but stage1 is frozen by explicit decision.

- **973-987** claimed 9: p_expect_tok has no caller. Its comment (also referenced from the p_expect comment) says it returns the token in an Option payload as an EStr, but it returns a plain Token and ignores msg.
  - Why it stays: p_expect_tok has no caller and its comment is wrong, but stage1 is frozen by explicit decision.

- **995-996** claimed 2: tok_source is the same function as tok_text.
  - Why it stays: tok_source and tok_text are identical, but merging them saves 2 lines and renames dozens of call sites in frozen stage1.

- **1001-1029** claimed 8: The negative-number handling in decode_int and the neg parameter of decode_int_loop are unreachable.
  - Why it stays: Callers pass TkInt spans, so the negative path looks unreachable. It is harmless defensive code in frozen stage1.

- **1134-1134** claimed 1: op_of_tok has TkAnd and TkOr arms that are never reached.
  - Why it stays: The callers never pass TkAnd or TkOr, but the arms complete the operator table and share a line in frozen stage1.

- **1155-1166** claimed 12: Twelve parser-result constructors are never called: ok_pm, err_pm, ok_fi, err_fi, ok_v, err_v, ok_fd, err_fd, ok_pf, err_pf, ok_el, err_el.
  - Why it stays: All twelve constructors are unreferenced, but stage1 is frozen and editing it only removes inert code.

- **1732-1736** claimed 4: parse_let matches rt.r only to rebuild the same PTy record.
  - Why it stays: The match rebuilds an equal PTy, but simplifying it is a refactor of frozen stage1, whose RC behaviour would need rechecking for 4 lines.

- **1861-1876** claimed 7: parse_arm rebuilds the guard PExpr arm by arm, then both guard_opt_r cases call parse_arm_body with the same guard value.
  - Why it stays: The rebuild is redundant, but simplifying it is a refactor of the frozen stage1 parser for a few lines.

- **1969-1981** claimed 2: The list-rest sentinel name is built twice with identical code.
  - Why it stays: The two-line sentinel construction is repeated in adjacent branches of frozen stage1. A helper would save almost nothing.

- **2146-2182** claimed 6: The function-type tail (expect `->`, parse return type, build TyFn) is written once for zero args and again for N args.
  - Why it stays: The function-type tail is duplicated and behaves the same, but a new helper would save only about 6 lines in the frozen stage1 parser.

- **2392-2411** claimed 6: parse_type_body writes the alias-parsing block twice.
  - Why it stays: The two alias branches are identical, but collapsing them means restructuring the frozen stage1 parser for about 8 lines.

- **2636-2639** claimed 4: parse_program only forwards to parse_program_at with line_base 1.
  - Why it stays: parse_program fixes the default line_base 1 as the plain entry point, used by the call at line 7053. The gain is about 3 lines in a frozen compiler.

- **2979-3015** claimed 15: prelude_names hand-copies every name in prelude_table, although the same file already derives the rprelude names from their table to avoid drift.
  - Why it stays: prelude_names is not a pure projection of prelude_table: it also has constructors and __perceus names, and its order seeds the environment. Deriving it needs an exact set and order check in frozen stage1. The label comment alone does not justify an edit there.

- **4011-4031** claimed 20: A raw-prim arm in emit_pipe_named_lookup for piping into a native prim, which nothing does.
  - Why it stays: The arm is reachable: any program kaic1 compiles that pipes into an rprelude name takes it. Without it that pipe falls to kai_apply or efn lookup and emits wrong C, unlike the direct-call path.

- **4161-4163** claimed 3: emit_list_expr forwards identical arguments to emit_list_tail.
  - Why it stays: emit_list_expr is the EList entry in the emit_*_expr/lit dispatch family, and emit_list_tail is the recursive worker. It names a concept, and the gain is trivial in frozen code.

- **6337-6365** claimed 9: Last-use position tracking (mx_line/mx_col max and the LUAt/LUBlocked/LUUnused payloads) is left over from the lexically-last-raw rule. No consumer reads a position or name.
  - Why it stays: All consumers match LUAt/LUBlocked/LUUnused with wildcards, so the payloads are unread. The max tracking also decides LUUnused, so removing it means rewriting frozen Perceus refcount logic for about 9 lines.

- **6633-6652** claimed 19: tcrec_split_pipe hand-rolls string_split(s, "|").
  - Why it stays: tcrec_split_pipe duplicates string_split, but stage1 is frozen. The builtin is byte-based while the hand loop uses char_at and string_length, and equivalence under every bootstrap runtime was not proven.

- **6653-6666** claimed 9: tcrec_parse_decimal re-implements integer parsing that the string_to_int builtin provides.
  - Why it stays: Not equivalent: the hand parser returns the leading digit prefix, while string_to_int returns an Option, rejects trailing characters, accepts signs and leading space, and caps length at 63. This is also frozen stage1.

## `stage2/Makefile`

- **1357-1373** claimed 8: test-numeric-div-by-zero-traps and test-issue-1637-div-overflow-trap are the same expected-trap loop differing in fixture names and the stderr needle.
  - Why it stays: There are two expected-trap loops with different fixtures and stderr needles. A shared define saves only about 3 lines, and fixture-gate has no C backend to move them into.

- **3031-3033** claimed 1: Claims a compiler without -fsanitize=function builds and runs the fixture plainly; the recipe passes the flag unconditionally with no fallback.
  - Why it stays: Apple clang accepts the flag, so the clause holds there, but a gcc cc would reject it and the recipe has no fallback. Only that clause is doubtful.

- **3798-3891** claimed 30: The six m7a_6a-6f targets repeat the same kaic2, cc, run boilerplate, differing only in the emitted-C greps.
  - Why it stays: The m7a targets assert different emitted-C shapes between the compile and the cc step, with different messages. A helper would need the grep chain passed in or be split in two, for little gain.

- **5042-5179** claimed 54: Four copies of the same expected-rejection loop (array_mutable_required, mask_escape_required, mutable_blame, dual_actor_missing_one). One define parameterised by fixture list and flags would serve.
  - Why it stays: The four rejection loops differ in --path, grep form (-qF vs -qF --), fixture directory and messages, so they need a parameterised helper. dual_actor_send_only lives in examples/actors, outside the goldens harness. Only the prelude_effect_via_scheme and issue_308 targets (lines 5109-5140) are provably covered by test-effects-goldens; that sub-range could be removed alone.

- **6418-6481** claimed 38: Four closure-spec targets repeat the same two-backend build, run and diff loop; only the fixture name differs (plus one KIR check).
  - Why it stays: The self-homonym KIR check has no survivor. The native arms of inner-lambda and homonym have no other run shown: pipes/collections is backends: c, and there are no gate rows. Their C arms are covered by test-dir-pipes-collections, but converting them to gate rows is a rewrite. mixed-mode-acc is pinned 0:0 by rc-leak-gate, but the union is not removable.

- **6611-6658** claimed 10: The vec-raw C and native targets repeat the fixture loop and both counter greps; a backend variable (as test-slice-bound-once does) would share them.
  - Why it stays: Only the loop and two greps are shared. The build step differs (kaic2 plus cc as the C-direct gate, against bin/kai), and native adds IR symbol and trap checks. A backend variable would need branching for little gain.

- **11669-11677** claimed 8: test-issue-1682-user-symbol-namespace: same copied recipe; c-kind row.
  - Why it stays: There is no c row kind to move it to. It is a one-off with a single-file fixture, another golden name, TEST_CORE_CACHE and no --path, so it is not a copy of the four cross-module recipes. test-effects-goldens runs the same fixture on C, but through bin/kai, which uses a different emit path (--emit=c-owner), while runtime name collision is the property under test.

## `stage2/compiler/arm_top_plan.kai`

- **120-156** claimed 26: trmc_steps_anywhere is a hand-written partial walk whose '_ -> 0' arm skips real child-bearing nodes, so the tail-position assertion cannot see a step inside them. Folding over the generic xp_positions walk would be shorter and complete.
  - Why it stays: Folding over xp_positions is not behaviour-identical: the assertion would visit more nodes and could panic where it now passes. It has not been verified that no rewrite places a step under a construct trmc_tail_steps ignores. This is a hardening change that needs a build and tests.

## `stage2/compiler/cache.kai`

- **20-21** claimed 1: CacheHdr carries back the caller's own key sha plus a constant offset, and CacheDeserialized re-threads that sha, which no real consumer reads
  - Why it stays: The sha is unread once the impossible check of K208 goes, but dropping it only narrows CHdr and CDs and edits patterns in cache, cache_delta, core_front and user_cache. No line is really saved.

## `stage2/compiler/cell_scan.kai`

- **22-148** claimed 75: cp_uses and its per-shape helpers restate the AST positions. Keep the ELocal, EOp and EIntrinsic arms, use xp_children for the rest, and keep the pub cp_opt_uses and cp_stmts_use.
  - Why it stays: The match is documented as exhaustive on purpose. xp_positions carries only child expressions, not local reads held in leaves (ELocal, EOp ViaAlias/ViaRecv), so a `_` arm would silently miss a future leaf that reads a local. InCellGet/InCellSet also skip an operand, which rules out xp_exists. xp_children would add allocation on each node.

## `stage2/compiler/chars.kai`

- **30-43** claimed 10: ch_is_digit, lower, upper, alpha and alnum are verbatim copies of stdlib core.char predicates
  - Why it stays: The bodies match core.char, but the chars.kai header records an explicit decision not to take these predicates from the stdlib. There are also about 28 call sites to rename.

## `stage2/compiler/core_cut.kai`

- **608-610** claimed 3: precut_sym only forwards to the private pc_fn_sym. Making pc_fn_sym pub(pkg) under one name removes it.
  - Why it stays: precut_sym is the exported name under the precut_ public prefix, separate from the private pc_ helpers, so it marks the module boundary. Removing it means renaming or exposing a private helper for about two lines.

## `stage2/compiler/core_reach.kai`

- **167-168** claimed 1: rc_last reimplements 'last dotted segment', which resolve_names.last_segment already provides.
  - Why it stays: Replacing a two-line private helper on the reachability path means adding a dependency from core_reach on the large resolve_names module, a net saving of about one line. The implementations also differ (split versus backward char scan).

## `stage2/compiler/diag_type_text.kai`

- **880-885** claimed 6: unit_alias_compose only returns list_append(child, parent).
  - Why it stays: It names a concept (unit-alias composition where the child shadows the parent), fixes the argument order and type, and is shared by two callers (infer_decl_check, typed_cut). It is the one place to change the shadowing rule.

- **973-978** claimed 5: tbl_is_test is the same predicate as bscope_is_block.
  - Why it stays: bscope_is_block is private, and block_scope already reaches diag_type_text through modules_segments, so importing it would create a cycle. Moving the predicate elsewhere saves almost nothing.

## `stage2/compiler/doc_attr.kai`

- **55-93** claimed 36: doc_is_ws, doc_trim_start, doc_trim_end and doc_text_normalize re-implement the stdlib trim.
  - Why it stays: Stdlib trim strips all Unicode whitespace, while doc_text_normalize strips only space, tab, LF and CR. Doc text and doc JSON would differ on edge inputs.

- **119-120** claimed 1: DocStrip.errs duplicates list_length(diags).
  - Why it stays: errs is read (driver_core_load, driver_load) and follows the errs/diags pair used by neighbouring result records. It is a derived convenience, not a speculative knob. Removal saves about 2 lines and moves list_length into the readers.

- **262-335** claimed 55: The doc_te, doc_row and doc_label renderer duplicates tt_type, tt_row and tt_label in type_text.kai, and the two have diverged.
  - Why it stays: The renderers differ on purpose or by drift: tt_type prints units and 'where <pred>' and groups refinements differently. Merging would change kai doc output or need mode flags.

## `stage2/compiler/driver_core_load.kai`

- **364-434** claimed 12: load_core_cached and load_core_files are the same accumulate loop over decls, mods, segments and rows. They differ only in the per-path loader and the hit/miss counters.
  - Why it stays: The loaders differ: the cached path reads the file for cc_lookup, writes a blob on a miss and reports hit/miss. cache_dir="" is not an uncached mode, since cc_lookup and cc_write would still use a blob path. Merging needs a loader parameter plus counters and report flags.

## `stage2/compiler/driver_enclosing.kai`

- **501-562** claimed 50: find_enc_call_expr_kind and its helpers are a partial hand-written child walk. It can descend through xp_positions, which also fixes the missed positions (see P43-B1).
  - Why it stays: Not equivalent. The hand walk stops at `_ -> acc` (lists, records, ranges, handles and others) and skips arm guards and assert statements. Folding xp_positions changes signature-help results. That is a bug fix needing its own test, not a dedupe.

## `stage2/compiler/driver_policy.kai`

- **333-337** claimed 4: Private decl_body re-implements the shared decl_bodies.decl_body, but handles only DFn and DTest and does not unwrap annotation wrappers.
  - Why it stays: Not the same behavior: decl_bodies.decl_body also returns bench, check and const bodies and unwraps annotations, so the explain output could print more notes. Whether that is wanted or reachable is not established.

## `stage2/compiler/effect_scope.kai`

- **442-443** claimed 1: list_has_sym is defined identically in two modules.
  - Why it stays: One-line helper. Exporting it with a doc and importing core_cut into effect_scope cancels the saving and couples unrelated passes.

## `stage2/compiler/emit_native_core.kai`

- **751-788** claimed 6: nmod_build repeats ncore_emit: new module, context, nemit_build_module, ok check, raw object emit, subset error. Only the module name, the error text and the Bool versus Option result differ.
  - Why it stays: The two differ in diagnostic text (nmod names the stem), return type, and where kp and env come from. Merging needs a message parameter and a Bool-to-Option adapter around an 11-argument call, for marginal savings.

- **820-826** claimed 7: nmod_dots is ncore_dots
  - Why it stays: Same pair as K286. nmod_dots is the surviving copy there and the saving is counted under K286, so deleting it too would be wrong.

## `stage2/compiler/emit_native_ffi.kai`

- **32-46** claimed 8: ffi_box_raw only forwards to ffi_ret_value, and ffi_unbox_raw only forwards to ffi_unbox_one, with the same arguments. Make the targets pub (moving the doc to them) or rename them.
  - Why it stays: ffi_box_raw and ffi_unbox_raw are the documented module boundary used by emit_native_export. The private names serve the import-side shim.

## `stage2/compiler/emit_native_ops_cons.kai`

- **572-581** claimed 8: nemit_variant_at_masked_call is a pub wrapper with one local caller that always passes a null token.
  - Why it stays: The wrapper derives arity -1, registered and the slot words from inits, so it is more than a passthrough. Inlining it at the one caller saves almost nothing.

## `stage2/compiler/emit_native_struct.kai`

- **185-205** claimed 11: Unbox arms for Real, Bool, Char and FixedVal struct fields, and the silent null fallback, cannot be reached. Int must stay because KFfiSize delegates to it.
  - Why it stays: The parser rejects Int/Real/Bool/Char extern struct fields, and by-value requires fixed widths. Unreachability of all the arms still rests on ffi_by_value_ok gating every by-value site, which I did not trace; names such as Int32 pass the parser check. The fixed-width dedupe is real, but the named survivor is in emit_native_ffi, which already imports emit_native_struct, so the helper would have to move.

- **207-212** claimed 6: nstruct_load_coerced is a single llvm_build_load with one caller.
  - Why it stays: nstruct_load_coerced is a pub(pkg) operation of the struct-marshalling module, paired with nstruct_stash_coerced, and names the ABI coerce load for emit_native_ffi.

- **255-280** claimed 13: Rebox arms for Real, Bool, Char and FixedVal fields, and the unit fallback, are unreachable for the same reason.
  - Why it stays: ffi_by_value_ok currently rejects these field types (Int is still reached through KFfiSize). But abi_kind_ok and the unbox and LLVM-type sides still handle them, and the `_` fallback has to stay. Removing the arms would silently rebox as unit if the front end widens.

- **306-320** claimed 15: nstruct_rebox_fixed_val handles Int32/UInt32/UInt64 struct fields, which the front end rejects. Its comment also wrongly describes KFfiFixed.
  - Why it stays: Int32/UInt32/UInt64 fields are rejected today, but KFfiFixedVal is still a legal field kind for the ABI, unbox and type-mapping code. Dropping only the rebox side would give silent unit. The wrong comment should be fixed instead.

## `stage2/compiler/emit_native_vec.kai`

- **441-444** claimed 4: nfixed_idx_val is nfixed_idx_i64 with an i32 constant.
  - Why it stays: The two functions build constants of different LLVM types (i32 and i64) for different call sites. Merging them needs a type or constructor parameter and saves almost nothing.

## `stage2/compiler/escapes.kai`

- **402-403** claimed 2: iscan_collect only reverses the result of iscan_collect_rev.
  - Why it stays: It is the ordered-result entry point over a reversed accumulator: it owns the list_reverse that restores source order. Inlining it saves almost nothing.

## `stage2/compiler/exhaust.kai`

- **149-153** claimed 1: x_first_absent walks need/spell exactly like x_absent_of. It is the head of that result.
  - Why it stays: The result would equal the head of x_absent_of, but rewriting it as a match on that list saves about 1 line. It also builds the whole list and gives up the early exit. A shared head-to-XSig helper with K556 saves nothing worth having.

- **219-223** claimed 1: x_absent_sibling is the first element of x_absent_siblings, written again.
  - Why it stays: The first element of x_absent_siblings gives the same XSig, but the rewrite saves about 1 line and loses the early exit. Judged the same way as K555.

## `stage2/compiler/extern_fn_types.kai`

- **91-92** claimed 2: settle_ret is a one-line map with a single caller.
  - Why it stays: settle_ret is the parallel sibling of settle_param and settle_field and names the return-type settling step.

## `stage2/compiler/file_ops.kai`

- **15-26** claimed 1: `lookup_file_op` is public and takes the pair list as a parameter, but every caller passes `file_op_pairs()`. migrate.kai can call `file_op_replacement`, and the list-taking helper can be private.
  - Why it stays: The recursive helper still needs its list parameter and stays. The change only narrows visibility, saving at most a doc line.

## `stage2/compiler/fmt_expr.kai`

- **1008-1010** claimed 3: fmt_stmts only calls fmt_stmts_loop with prev=0 and has one caller.
  - Why it stays: Ordinary entry and loop split: fmt_stmts fixes the prev=0 seed, whose meaning is documented just below.

## `stage2/compiler/fmt_shape.kai`

- **635-636** claimed 1: fmt_row_tail only forwards to tail_written_text.
  - Why it stays: fmt_row_tail names a formatter concept. fmt_form does not import compiler.type_text, so removal adds a cross-module import for about one line of gain.

## `stage2/compiler/fmt_writer.kai`

- **181-182** claimed 2: fmt_indent_str is a single-caller wrapper over spaces(s.indent * 2).
  - Why it stays: fmt_indent_str names the indent unit and is the one place in fmt_writer that sets the two-space width.

## `stage2/compiler/impl_identity.kai`

- **225-228** claimed 3: isr_among duplicates sym_list_has
  - Why it stays: sym_list_has behaves the same, but it lives in infer_arms_vec, which reaches impl_identity through infer_local_mutation and infer_head_dispatch. Importing it would create a cycle.

## `stage2/compiler/infer_arms_vec.kai`

- **335-335** claimed 1: The (AhCatchAll, AhCatchAll) arm of arm_head_eq cannot be reached.
  - Why it stays: The arm is unreachable today: the only caller, arm_head_in (561), is guarded by arm_head_classified (436), which excludes AhCatchAll as target. But arm_head_eq is a complete equality over ArmHead and ends in `_ -> false`. Dropping this one line would make eq(x,x) false for one variant, a trap for any new caller.

## `stage2/compiler/infer_call_args.kai`

- **89-118** claimed 18: synth_expecting_loop copies synth_vec_args_loop minus the decimal-literal lowering.
  - Why it stays: The vec loop additionally applies lowered_arg (decimal literal lowering), which op calls and pipe calls through synth_many_expecting do not get. Merging needs a flag or changes behaviour.

## `stage2/compiler/infer_decl_check.kai`

- **769-812** claimed 20: report_leftover_roots repeats report_partial_effects (lines 689-733): same eff_uses lookup, line/col fallback and diagnostic construction; only the note differs.
  - Why it stays: The claim is wrong that only the note differs: report_partial_effects also requires local_raw(l.cell) == 0 in the eff_uses lookup, and it computes the missing ops. A shared helper would need predicate and note parameters.

- **1025-1054** claimed 12: infer_test_body repeats the entry-case pipeline of check_fn_rows: skipped, rooted0, bad, left, rooted, report_partial_effects, report_leftover_roots, readd_skipped.
  - Why it stays: check_fn_rows' pipeline has site.entry and own_default branches, parametric_clash and different skipped-label handling. Sharing it would need a flag-laden helper.

## `stage2/compiler/infer_forms.kai`

- **54-62** claimed 9: synth_lambda only forwards to synth_lambda_pinned with empty pins and reason, and has one caller.
  - Why it stays: synth_lambda names the plain-lambda entry point and fixes the pins=[] and why="" defaults, alongside synth_lambda_expecting and synth_lambda_pinned. Inlining would leak those defaults into infer_synth.

## `stage2/compiler/infer_fuse_arith.kai`

- **667-690** claimed 9: TyUnion handling in check_narrow_pattern for a variant that nothing produces from source. The same applies to the arm at line 914.
  - Why it stays: No producer of TyUnion was found: normalize_union only rebuilds existing ones, plus cache rebuild and a test. However, the comment at 667-669 says the arm is deliberately kept for forward compatibility. TyUnion is still a variant handled across many walkers, so removal belongs to a decision on the whole variant.

- **963-1010** claimed 48: check_union_exhaustive and check_union_component are reachable only for a TyUnion scrutinee, which is never produced. Drop them with the arm at line 914.
  - Why it stays: These are reachable only from the TyUnion arm at 914. Dropping them would route a union scrutinee to `_ -> st`, silently skipping exhaustiveness if the variant kept in ast.kai is ever produced. Same deliberate forward-compatibility choice as K866.

## `stage2/compiler/infer_handle_walk.kai`

- **468-485** claimed 6: Three identical flat_map blocks in handle_tab_of differ only in which Hold field they test.
  - Why it stays: Hold is positional, so a helper needs three selector lambdas with their own matches. Helper plus calls is about as long as the current blocks.

- **775-852** claimed 70: A private type-parameter substitution over TypeExpr (mapping, lookup, walker and list walker) repeats the one in desugar_alias.kai.
  - Why it stays: Not equivalent. apply_tp_subst_te also substitutes rows in TyFn and TyRow and units in TyDim, which subst_tparams_te deliberately leaves alone. The mapping types also differ.

## `stage2/compiler/infer_head_dispatch.kai`

- **433-442** claimed 2: collect_pub_type_one lists wrapper-unwrapping arms by hand instead of using decl_transparent_inner, which spelled_head_owners in the same file uses.
  - Why it stays: Not the same arm set: decl_transparent_inner also unwraps DDoc and DAttr, which collect_pub_type_one (infer_head_dispatch.kai:433-442) drops through `_ -> acc`. I found no proof that the typer stream is doc/attr-stripped before build_head_owner_map (driver_front.kai:739), so the swap could change which pub types get pipe dispatch. Saving is about 2 lines. Needs a test with a documented pub type.

## `stage2/compiler/infer_local_mutation.kai`

- **1107-1108** claimed 2: typed_ty_or(e, fallback) is exactly 'e.ty ?? fallback'.
  - Why it stays: A named typed-type-or-fallback accessor used across several modules. Inlining means editing many files to save two lines.

## `stage2/compiler/infer_row_scc.kai`

- **63-66** claimed 3: decl_fn_sym is dm_sym_of
  - Why it stays: Identical body, but the proposed survivor dm_sym_of is private to core_cut, a later pass the typer's row-SCC module does not import. Exporting it, adding a doc and an import saves almost nothing and couples unrelated layers. About five copies exist; consolidating them in ast_decl would be a separate change.

## `stage2/compiler/kind_resolve.kai`

- **451-459** claimed 5: rs_chosen_kind recomputes the unique-or-`use kind` choice that pick_candidate (378-390) just made. Callers call pick_candidate, discard the SRok payload, then call rs_chosen_kind, with an unreachable measure_kind_name() fallback. A helper returning the chosen kind would serve both.
  - Why it stays: pick_candidate returns three outcomes and a qualified spelling, not the kind. A shared kind helper would make rs_pick_at and rs_foreign rebuild SRunknown and SRambig, so the real saving is about zero. It is a redesign rather than removal of a copy.

- **720-749** claimed 26: rk_decl_home, rk_mo_or and rk_impl_home are a partial copy of decl_home_hint_reset and impl_home_hint_reset. The stated reason ('modules sits later in the bundle') no longer holds: there is no bundle and modules_homes does not import kind_resolve.
  - Why it stays: The behaviour differs. rk_decl_home recurses through DDoc and DAttr, which decl_home_hint_reset lets fall to cur. It keeps cur for DProtocol, DKind, DUnit, DConst, DExternType, DTest, DBench and DCheck, where the shared version resets from mo. Swapping would change the home used in kind resolution. Only the 'bundle' comment is stale.

## `stage2/compiler/kir_c_fx_trmc.kai`

- **67-70** claimed 2: kfx_param_name is the same indexed parameter-name lookup as kc_param_name.
  - Why it stays: kc_param_name takes a KFn and is in kir_c_fn, which reaches kir_c_fx_trmc through kir_c_fx, so importing it would be a cycle. Moving it and changing its signature saves next to nothing.

- **126-129** claimed 2: kfx_first_label duplicates kc_first_label; they differ only in the fallback for an empty block list, which a lowered fn does not have.
  - Why it stays: The fallbacks differ (the loop label against L_entry), and the survivor in kir_c_fn cannot be imported without a cycle.

## `stage2/compiler/kir_c_ops.kai`

- **207-212** claimed 5: kc_call_direct forwards to kc_direct_call, and kc_evf_arg forwards to kc_evf_expr, with identical arguments.
  - Why it stays: kir_c_ops is the facade the fn driver imports ('for the fn driver' section). kir_c_fn does not import kir_c_ops_calls, so these forwarders form the module boundary.

## `stage2/compiler/kir_c_prog.kai`

- **21-26** claimed 6: KcFnPrinters is a record of three functions with exactly one value, threaded through kcg_proto, kcg_def, kcg_thunk_if_valued, kcg_sym_texts, kc_program and kc_program_modular.
  - Why it stays: KcFnPrinters is a deliberate injection seam: kir_c_prog assembles the program without depending on the fn printer module, and driver_backend wires them together. It is a module boundary, not an unused option.

## `stage2/compiler/kir_c_prog_proto.kai`

- **115-117** claimed 3: kcp_declared is the same body as the pub nrefs_valued.
  - Why it stays: Same one-line set membership but a different concept. kcp_declared tests the symbols the program defines (kcg_sym_index), while nrefs_valued tests symbols taken as values. Reusing it would tie the C proto printer to emit_native_def under a misleading name, to save about 2 lines.

## `stage2/compiler/kir_ffi_kinds.kai`

- **86-89** claimed 3: is_unit_kind is a third copy of the Unit-kind predicate (js_is_unit, kcf_is_unit).
  - Why it stays: The named survivor, js_is_unit, lives in the LLVM emitter and is documented for the JavaScript boundary. Making the KIR lowering module import it for a 4-line predicate with one caller inverts layering for about 3 lines.

## `stage2/compiler/kir_inline.kai`

- **513-515** claimed 3: The 'inliner disabled' branch tests two constant functions that return 16 and 128, so it is never taken. The comment at 489-490 ('Both at 0 disables the pass') documents the same unused switch.
  - Why it stays: This is a documented manual kill switch for the inliner: setting the ceilings to 0 gives the identity pass. It is a useful handle for bisecting miscompiles, and the saving is about 3 lines.

## `stage2/compiler/kir_inline_beta.kai`

- **886-889** claimed 3: kin_name_used only forwards to kir_reg_used(bs, n, false) and has one caller.
  - Why it stays: kin_name_used names the concept 'any non-RC use' and hides an opaque boolean argument (rc=false), as its comment explains.

## `stage2/compiler/kir_lin.kai`

- **300-303** claimed 3: klin_is_box is kb_boxed_slot
  - Why it stays: A 4-line variant test naming a local concept. Reusing it would make the linearity checker import the bounce pass, for about 3 net lines after the doc and import.

## `stage2/compiler/kir_lower_calls.kai`

- **541-545** claimed 4: lower_local_call only forwards to lower_reg_call with ls_reg_of(st, l), and has one caller.
  - Why it stays: It names the concept of calling a local function value through its register, as the counterpart of the direct-call path, and fixes the LocalId to register step.

## `stage2/compiler/kir_lower_ctors.kai`

- **525-595** claimed 24: lower_donate_token and lower_donate_donor are the same body (match ECall, lower_kinds_vals, KConReuse, recurse). They differ only in reuse kind and donor atom (RkTokenVariant/KVar(tokreg) vs RkDonorVariant/KUnitV) and in which flag is set to true. One helper parameterised on those would do.
  - Why it stays: The two functions differ in reuse kind, donor atom and which of two booleans is set. A shared helper would take all of these as flags and expand both one-line call sites.

## `stage2/compiler/kir_lower_exits.kai`

- **619-622** claimed 3: kir_unw_closure only calls unw_callee_of(f, n => ls_local_bound(st, n)) and has a single caller.
  - Why it stays: Not a pure forward: it binds unw_callee_of's boundness predicate to the KIR lowering scope, the one place that ties the two together.

## `stage2/compiler/kir_lower_forms.kai`

- **747-757** claimed 8: lower_vec_rec_vals is lower_vec_rec_pairs without the field-name atom.
  - Why it stays: The pairs version conses the name atom and reverses, giving a specific value/name order. Merging needs a flag to omit the name, which saves little for a ten-line function.

## `stage2/compiler/kir_lower_match.kai`

- **88-97** claimed 10: pt_lit_atom is lit_atom
  - Why it stays: This is the survivor of the pt_lit_atom / lit_atom pair; it has four call sites. K1362 removes the other copy, and both cannot be deleted.

- **399-403** claimed 3: pat_is_list is vec_pat_is_list
  - Why it stays: The bodies match, but sharing would add a dependency from KIR match lowering on the vec_surface desugar module and require exporting and documenting its private function. The net saving is about three lines, and pat_is_list mirrors its sibling pat_is_record.

## `stage2/compiler/kir_lower_raw.kai`

- **371-383** claimed 5: kir_op_is_raw_iint_arith, kir_op_is_raw_cmp and kir_op_is_raw_logical only forward to binop_is_arith, binop_is_comparison and binop_is_logical.
  - Why it stays: The three names define which ops have a raw lowering. They sit beside kir_op_is_raw_freal_arith, which deliberately differs from binop_is_arith, and they carry the trap and soundness rationale. Each is used by kir_lower_raw and kir_lower_walk.

## `stage2/compiler/kir_lower_reuse.kai`

- **791-795** claimed 2: lp_owning_kind is a private single-caller match that only tests for CkDirect.
  - Why it stays: A private predicate naming which callee kind owns its result. Inlining it nests a match inside a match arm to save about 2 lines.

## `stage2/compiler/kir_lower_stmts.kai`

- **37-38** claimed 2: lower_block only calls lower_plain_block; the latter can take the name lower_block.
  - Why it stays: lower_block is the cross-module entry point and carries the lexical scope comment. The redundant hop is lower_plain_block, whose saving is counted once under K1170.

## `stage2/compiler/kir_lower_walk.kai`

- **379-382** claimed 4: `lower_unbox_value` only forwards to `lower_unbox_owned` with `raw_border_owns(x)` and has a single caller.
  - Why it stays: It names the default release policy (`raw_border_owns(x)`), as opposed to lower_unbox_at, where the caller supplies `owned`. Saves only about 4 lines.

## `stage2/compiler/kir_sroa_flow.kai`

- **128-143** claimed 9: sr_succs rewrites the KTerm successor function klc_succ, which is already pub(pkg).
  - Why it stays: Not equivalent. sr_succs also returns the KTcrecGoto and KTrmcStep targets, which klc_succ drops, and it orders the switch default first instead of last. Using klc_succ would change reachability.

## `stage2/compiler/kir_tail_region.kai`

- **19-19** claimed 1: The block-statements accessor is defined three times (kg_block_stmts, kr_block_stmts, kt_block_stmts).
  - Why it stays: A one-line field accessor. Sharing kt_block_stmts needs an import of kir_tail_plan plus pub(pkg) and #[doc], which cancels the saving.

## `stage2/compiler/kir_tail_report.kai`

- **33-33** claimed 1: kr_print rebuilds KNames with kp_names(kp) on every miss although kt_report already receives nm.
  - Why it stays: Rebuilding KNames is a trivial record construction, only on the diagnostic path. Adding an nm parameter pushes the kr_print signature past the line width, so fmt would add lines.

## `stage2/compiler/law_checks.kai`

- **398-401** claimed 4: lc_append hand-rolls prepending a list in reverse onto an accumulator.
  - Why it stays: No existing reverse-onto helper was found to reuse, and no survivor is named. It is a small tail-recursive accumulator, and replacing it with append(reverse) would only add an intermediate list.

## `stage2/compiler/lint_idiom.kai`

- **362-365** claimed 4: dc_has_id and mem_sym (583-589) are two symbol membership scans by sym_raw.
  - Why it stays: Not identical: mem_sym rejects unresolved ids (sym_raw < 0), while dc_has_id matches them.

## `stage2/compiler/modules_paths.kai`

- **7-10** claimed 2: mods_diag_warning is mk_diag(SevWarning, ...) with one caller, justified by a clash with a kai_diag_warning that does not exist.
  - Why it stays: The wrapper fixes SevWarning and empty notes, and names a warning constructor. Inlining at its one caller saves only about 2 lines. Also, diag.kai:150 does define diag_warning, so the claim that no such symbol exists is wrong.

## `stage2/compiler/modules_segments.kai`

- **922-925** claimed 4: qualtype_decls_only only forwards to the private qualtype_sub_decls with the same arguments.
  - Why it stays: Documented pub(pkg) entry used by core_front over a private worker that has other callers; it is the module boundary.

## `stage2/compiler/monomorph.kai`

- **79-85** claimed 6: count_spec_leaks and first_spec_leak only forward to count_tyvar_in_expr(body, atv, auv, 0) and find_first_leak_in_expr.
  - Why it stays: Documented pub functions used by monomorph_pass. They name the spec-leak concept, hide the private walker and fix the initial count.

## `stage2/compiler/monomorph_mangle.kai`

- **385-388** claimed 4: is_unbounded is is_none on the Option.
  - Why it stays: A named domain predicate (type parameter is unbounded) that reads better than is_none at the call site.

## `stage2/compiler/monomorph_pass.kai`

- **260-263** claimed 1: generate_specs_iter recomputes emittable(chain1, new_ts) and ts_add_all(all_tuples, ...), which emit_spec already computed as updated_tuples.
  - Why it stays: The computation really is repeated, but removing it means widening SpecEmitOut to carry updated_tuples. generate_specs_iter still needs ok_ts for the worklist and new_ts for growth_violations, so about no lines are saved.

## `stage2/compiler/name_uses.kai`

- **34-44** claimed 3: nu_scan_picks only forwards to nu_scan_tab with st_empty(), and has a single caller.
  - Why it stays: nu_scan_picks fixes the empty SymTab, names the scan by spelling used before resolve, and carries the main contract doc that nu_scan_tab refers to. Inlining it would rewrap its caller at line 72 and move the doc, for little gain.

## `stage2/compiler/native_prims.kai`

- **446-449** claimed 2: native_prim_names_loop is a hand-written map over the table.
  - Why it stays: The formatted map with a match lambda over RP costs about as many lines as the four-line loop, so there is no real saving.

## `stage2/compiler/parse_lexical.kai`

- **40-50** claimed 9: hex_digit_value is a second copy of escapes.esc_hex_val.
  - Why it stays: The copies differ on an invalid digit (0 versus -1), and digit_in's comment relies on reading other bytes as 0. Merging needs a clamping adapter and exposing esc_hex_val.

- **975-976** claimed 2: spec_colon_at only calls spec_colon_index(toks, 0, 0) and has one caller.
  - Why it stays: spec_colon_at is the named entry point that seeds the depth and index accumulators of the recursive spec_colon_index. Inlining saves two lines and exposes those seeds at the call site.

## `stage2/compiler/parse_naming.kai`

- **55-58** claimed 3: starts_upper is byte-identical to name_starts_upper in modules_homes.
  - Why it stays: The bodies are identical, but parse_naming.kai has no imports. Reusing name_starts_upper would make this leaf lexical module depend on modules_homes (module_table, diag, etc.) to save about 3 lines. The import graph was not fully checked for a cycle.

## `stage2/compiler/parse_type_decls.kai`

- **546-563** claimed 4: js_path_literal and c_symbol_override (605-625) are the same routine: strip quotes, validate, error at the token, eat `)`, return PStr. They differ only in the predicate and two messages.
  - Why it stays: Merging needs a helper taking the predicate and two diagnostics, one with span spliced in the middle. That is a parameter-laden helper for about 4 lines.

- **607-608** claimed 1: Second copy of literal_body in c_symbol_override.
  - Why it stays: Saves one line, but literal_body is private in parse_c_type_ref, so exporting it with #[doc] cancels the saving.

## `stage2/compiler/perceus_arm.kai`

- **594-597** claimed 3: pcs_pos_in_self_call only calls pcs_pisc_kind(self_name, o, e.kind) and has a single caller.
  - Why it stays: It names the concept (read ordinal lies inside a self-call argument) over the cryptic pcs_pisc_kind, takes an Expr instead of a kind, and carries its doc comment.

## `stage2/compiler/perceus_decl.kai`

- **564-601** claimed 8: The DTest and DBench arms (and the all-raw UFn call at 535-546) repeat the same ten-argument pcs_paramless_body call. A helper taking the body would remove the copies.
  - Why it stays: Only DTest and DBench are truly identical; the UFn call passes a different me and raw_params. A helper would need about 7 parameters for a saving of only a few lines.

## `stage2/compiler/perceus_linear.kai`

- **697-699** claimed 3: pcs_consumed_on_every_path only calls pcs_consumed_b_expr with bm_empty(), for one caller.
  - Why it stays: It names the consumed-on-every-path concept, fixes the borrow-unaware map, carries the explanation of that analysis, and is referenced by name in the header comment.

## `stage2/compiler/perceus_payer.kai`

- **41-92** claimed 2: The PcsPayer variant PyNone is never constructed.
  - Why it stays: PyNone is never constructed in stage2, but docs/formal/PerceusBinders.lean models it as the 'nothing to pay' payer and treats the shipped variant set as authoritative. It may be a deliberate part of the model.

- **593-596** claimed 4: pbp_is_raw is the same predicate as prt_is_raw in perceus_read_walk.
  - Why it stays: The predicate is duplicated, but the proposed direction (payer using the read_walk copy) is a cycle: perceus_read_walk already reaches perceus_payer. Dedupe in the K1650 direction instead.

## `stage2/compiler/perceus_reads.kai`

- **305-308** claimed 3: pbr_has is list_has_int
  - Why it stays: After K1663 folds three loops into pbr_has, the remaining 4 or so lines would cost a new dependency from the perceus reads pass on kir_lin_model (KIR layer) or the typer's infer_apply.

- **355-360** claimed 3: pcs_clause_requested only forwards to pcs_seg_request_moves, which has no other caller.
  - Why it stays: Not a pure forward: the pub function adapts clause params to binders at the module boundary, and the helper names the request-move filter. The gain from merging is marginal.

## `stage2/compiler/proto_ids.kai`

- **197-205** claimed 3: pid_protos_of and pid_any_contest are private one-line forwarders, each with a single caller.
  - Why it stays: pid_protos_of and pid_any_contest name queries on ProtoIds and keep the ids.shared representation out of their callers.

## `stage2/compiler/proto_resolve.kai`

- **85-85** claimed 1: pk_home_name only renames 'home ?? root' and has one caller.
  - Why it stays: pk_home_name names a rule (a None home means the root module, the inverse of pk_home). Removing it saves at most 2 lines.

## `stage2/compiler/protos_calls.kai`

- **703-940** claimed 210: A hand-written walker family (validate_resolved_opt/exprs/arms/stmts/clauses/return/fields/list_elems/kind) repeats the ExprKind traversal that xp_positions already enumerates. Only the ECall ESym-callee skip and arms_without_narrow_copies are specific. The copy has drifted and its '_' arm skips ERegionBlk, EIntrinsic and ESurface.
  - Why it stays: Not behaviour-identical to a walk over xp_positions. The current '_' arm skips ERegionBlk, EIntrinsic and ESurface, so new diagnostics could appear. xp_positions also puts the EHandle init before the body, which changes diagnostic order (finalize_diags only reverses). EMatch must keep arms_without_narrow_copies and ECall its ESym-callee skip. It is a plausible latent gap, but converting is a behaviour change with no fixture evidence.

## `stage2/compiler/protos_check.kai`

- **726-733** claimed 4: law_reg_protocols and law_reg_axioms are one-field destructors with a single caller each.
  - Why it stays: law_reg_protocols and law_reg_axioms are named accessors for the two positional fields of LawReg. Inlining them needs a match at each site and loses the names.

## `stage2/compiler/protos_derive_binser.kai`

- **295-305** claimed 11: derive_binser_put only forwards to derive_binser_put_at with depth 0.
  - Why it stays: derive_binser_put is the entry point that fixes the initial recursion depth, part of the lambda column scheme, for its two callers. Inlining would expose that internal parameter at both sites.

## `stage2/compiler/protos_derive_check.kai`

- **85-93** claimed 5: collect_impl_reach repeats four identical wrapper-peeling arms plus a fallthrough. They can be one '_' arm over decl_transparent_inner.
  - Why it stays: The claim's vehicle, a '_' arm over decl_transparent_inner, would also peel DDoc and DAttr, which this walker currently skips. DDoc is stripped after parsing, but I did not verify that DAttr never reaches this point. It would be safe only with the narrow helper from K1537.

- **212-216** claimed 1: derive_entry_diags repeats the same wrapper-peeling arms.
  - Why it stays: The arms are one line each, so a nested match over a helper saves essentially nothing. decl_transparent_inner would also change which wrappers are peeled.

- **237-245** claimed 5: validate_derives_loop repeats the same wrapper-peeling arms.
  - Why it stays: decl_transparent_inner also peels DDoc and DAttr, unlike the current arms, and DAttr absence at this stage is unverified. It would be safe only with the narrow helper from K1537.

- **511-519** claimed 5: validate_derive_layout_loop repeats the same wrapper-peeling arms.
  - Why it stays: decl_transparent_inner also peels DDoc and DAttr, unlike the current arms, and DAttr absence at this stage is unverified. It would be safe only with the narrow helper from K1537.

- **667-671** claimed 1: json_derived_types repeats the same wrapper-peeling arms.
  - Why it stays: The arms are one line each, so the replacement saves essentially nothing. decl_transparent_inner would also change which wrappers are peeled.

- **744-752** claimed 5: validate_derive_json_loop repeats the same wrapper-peeling arms.
  - Why it stays: decl_transparent_inner also peels DDoc and DAttr, unlike the current arms, and DAttr absence at this stage is unverified. It would be safe only with the narrow helper from K1537.

## `stage2/compiler/protos_find_impl.kai`

- **531-534** claimed 3: ty_strip_dim is fixed_vec_unbrand
  - Why it stays: Same body but a different concept (dispatch-head alignment vs fixed-vec de-branding). The survivor is private in a typer arm module, so sharing needs pub, a doc and an import for about no gain.

## `stage2/compiler/protos_registry.kai`

- **303-305** claimed 3: proto_mk_dispatch_body is one mk_expr(EProtoDispatch(...)) call.
  - Why it stays: Names the construction of a protocol dispatcher body and is the registry module's one place to build it. It remains useful once make_dispatcher_body is inlined.

## `stage2/compiler/pub_access.kai`

- **142-143** claimed 2: pa_is_core_home is list_has(cores, home) with the arguments swapped.
  - Why it stays: Names the concept 'is a core home', used twice in one condition.

- **331-332** claimed 1: pa_sym_text has the same body as pa_name in pub_access_decl.kai.
  - Why it stays: A private one-liner. Sharing it needs a pub export with a mandatory doc, for about one line.

## `stage2/compiler/rec_stamp.kai`

- **147-150** claimed 3: rs_has is another private SymId membership loop.
  - Why it stays: The claimed survivor, infer_arms_vec.sym_list_has, would pull the large typer import closure (absent from rec_stamp today) into a module the emitters import, to save a four-line helper.

## `stage2/compiler/refine_pred.kai`

- **170-173** claimed 4: ival_int_max_const and ival_int_min_const only forward to int_max_value and int_min_value.
  - Why it stays: The two functions name the interval lattice's saturating +inf and -inf sentinels, explained by the comment above them.

## `stage2/compiler/refine_types.kai`

- **223-224** claimed 1: Third definition of with_kind.
  - Why it stays: A private one-liner. Reusing it adds an import of the ANF module into refine_types for about one line.

## `stage2/compiler/resolve.kai`

- **120-120** claimed 1: rk_same(e, k) is just the RKind(e, k) constructor.
  - Why it stays: rk_same names 'node kind unchanged' at more than 20 call sites; removing it churns them all to save about one line.

## `stage2/compiler/resolve_program.kai`

- **704-712** claimed 9: Self-test rst_call_reaches_decl has the same body as rst_walk_stamps, so its failure branch is unreachable
  - Why it stays: Its body is identical to rst_walk_stamps, so only one of K1727 and K1728 may be removed. K1728 is the one accepted; this gate keeps the more specific name and message.

## `stage2/compiler/resolve_state.kai`

- **228-232** claimed 4: `rs_has_prefix` re-implements `starts_with`, differing only when the name equals the prefix.
  - Why it stays: Not equivalent: rs_has_prefix requires length greater than the prefix, while starts_with accepts equality. A name exactly `__proto_`, `__pimpl_` or `__binser_put_` would change how it resolves.

## `stage2/compiler/resolve_use.kai`

- **19-29** claimed 3: `use_decl_is_root` re-lists the annotation-wrapper arms of `decl_transparent_inner`, and its copy lacks DAttr, which falls to `_ -> true`.
  - Why it stays: Behavior differs: decl_transparent_inner unwraps DAttr, but use_decl_is_root returns true for it. DAttr does reach the resolver (resolve.kai:877), so reusing the helper would change which attributed imported declarations get `use` opens. It may be a latent bug, but it is not a pure dedup.

## `stage2/compiler/resume_segment.kai`

- **307-308** claimed 2: map_opt_return is `map(r, f)` with the same arguments.
  - Why it stays: It fixes the generic map to Option[HReturn] with an HReturn->HReturn function, which the wrapper rule keeps. The saving is trivial.

## `stage2/compiler/resume_split.kai`

- **192-194** claimed 2: mk_param builds the same Param as resume_segment's param/param_of.
  - Why it stays: The named survivor cannot be imported: resume_segment imports resume_split, so the reverse import is a cycle. Reversing which copy survives would save about one line.

## `stage2/compiler/ret_slots.kai`

- **87-89** claimed 3: tail_arg_stem and tail_arg_raw_stem are one-literal functions, each with one use.
  - Why it stays: The two functions name the tail-argument slot prefixes and are the one place those spellings are defined.

## `stage2/compiler/scope_view.kai`

- **84-85** claimed 2: sv_same_pkg only forwards to pkgs_same(v.pkgs, a, b).
  - Why it stays: It names the concept of two modules sharing a package within this view.

- **619-620** claimed 2: fv_mo_home is `unwrap_or(mo, root)`.
  - Why it stays: It names a concept: a module's home, defaulting to the root.

- **790-791** claimed 2: sw_ty_opt is `o | tyf`.
  - Why it stays: It fixes the type of the generic `|` for the optional TypeExpr rewrite, alongside the sw_* family, at three call sites.

## `stage2/compiler/symtab.kai`

- **112-115** claimed 4: `st_among` is a hand-written symbol-list membership test. The same operation is written again as `list_has_sym` in core_cut.kai and effect_scope.kai, and as `roots_hold` at symtab.kai:975-979.
  - Why it stays: The named survivor is private in core_cut, which imports symtab, so reusing it creates a cycle. st_among compares raw ints, and roots_hold has an extra absent-id guard, so they are not the same function.

- **729-730** claimed 2: `ncls_same(a, b)` is only `a == b`.
  - Why it stays: It is the single definition of namespace equality, with dozens of call sites across modules.

## `stage2/compiler/tailfuse.kai`

- **105-109** claimed 3: tf_rewrites only calls tf_rewrite_groups(plans, array_make(n, None), rows).
  - Why it stays: Entry point that seeds the accumulator array for the recursive tf_rewrite_groups and carries the contract comment. Inlining moves array_make and that contract into tailfuse_decls.

- **216-226** claimed 4: The length comparison in tf_group_ok guards against tf_member_decls dropping an index, which cannot happen.
  - Why it stays: Unreachable today only because tg_collect_nodes and tf_fn_fill both keep exactly DFn. The check is the cheap guard on that cross-module agreement; without it a drift would zip member indices to the wrong rewrites in tf_place_group.

- **317-320** claimed 3: tf_decl_sym is dm_sym_of
  - Why it stays: The bodies match, but dm_sym_of is private to core_cut's demand logic. Sharing it adds a tailfuse to core_cut module edge plus pub and doc lines to save about 3 lines; the same accessor is repeated in many modules, so any shared one belongs near the AST.

## `stage2/compiler/tailfuse_ty.kai`

- **158-158** claimed 1: tfty_opt(t, f) is map(t, f).
  - Why it stays: Private alias of map, but it fixes the type to Option[TypeExpr] with a TypeExpr function across four call sites. Saving is negligible.

## `stage2/compiler/tailgraph.kai`

- **258-259** claimed 1: tg_last_segment re-implements resolve_names.last_segment.
  - Why it stays: Saving 1-2 lines would require tailgraph to import the whole resolve_names module, a heavy new dependency with possible cycle risk.

## `stage2/compiler/type_home.kai`

- **287-288** claimed 2: tsh_fn_ents is a single-caller wrapper over nt_only(nt_collect(...), NCFn).
  - Why it stays: Single caller, but it composes nt_collect with the NCFn filter and names the result as the function entries, parallel to tsh_fn_index. It is more than a forward.

## `stage2/compiler/typed_cut.kai`

- **67-69** claimed 2: tcut_cache_dir is the identity function on its String argument.
  - Why it stays: Identity function, but it is the single named place that sets the typed-cut directory policy (never derived from the entry location), used by driver_load and driver_policy and documented.

## `stage2/compiler/unbox.kai`

- **315-331** claimed 17: op_is_raw_arith, op_is_raw_cmp and op_is_raw_logical only forward to binop_is_arith, binop_is_comparison and binop_is_logical. Their comments are milestone history, and the claim that `^` stays boxed is stale.
  - Why it stays: The three functions name the unboxer's raw-eligibility sets, which are distinct from operator classification, and are the place to narrow them; kir_lower_raw has the same pattern. The history in the comments can be trimmed separately.

## `stage2/compiler/unwind_operands.kai`

- **66-68** claimed 3: uo_frame only builds a UoCx record with exits_only false, and has one caller.
  - Why it stays: uo_frame names the context of a top-level frame and sits with uo_nested and uo_fn_cx as the context constructors. It fixes exits_only=false in one place.

- **78-81** claimed 3: uo_is_handle re-implements ue_is_handle from unwind_clauses, and the two differ: ue_is_handle also counts a block holding a `var`.
  - Why it stays: The predicates differ: ue_is_handle also counts blocks declaring a var, so merging would change exits_only. The divergence may deserve a separate correctness look.

## `stage2/compiler/unwind_pend.kai`

- **118-119** claimed 2: up_keep_traps is a one-caller conditional that can be inlined in unw_blank.
  - Why it stays: Inlining needs a let or a repeated unw_frame_none call inside unw_blank, so it saves about nothing. The name states the intent.

## `stage2/compiler/vec_surface.kai`

- **329-331** claimed 3: fvm_let(nm, rhs, p) builds the same SLet as vs_let(nm, rhs, p.line, p.col).
  - Why it stays: A small adapter that takes the position from a Pattern. Inlining vs_let with p.line and p.col would wrap the long call sites and use up most of the three lines.

## `stage2/llvm/llvm_codegen.h`

- **196-198** claimed 3: kai_llvm_build_zext_i1_i32 has the same body as kai_llvm_build_zext.
  - Why it stays: The symbol must exist: it is reached by name from native_prims.kai, the shim, the stubs and frozen stage1's table. It also names the i1 to i32 widening, so delegating saves nothing.

## `stage2/runtime/core_basic.h`

- **825-848** claimed 18: kai_core_int32/uint32/uint64/int128_to_string repeat the formatting cases of kai_to_string.
  - Why it stays: Edge cases differ: on NULL or a mismatched tag these print "0", while kai_to_string renders the actual value. These symbols are also reached by name.

## `stage2/runtime/heap.h`

- **511-511** claimed 1: The oversized-allocation branch of kai_slab_alloc cannot be taken.
  - Why it stays: The only caller today is kai_var_block_take, and arity is bounded by the uint8 var_n_args, so the branch is not taken now. It is still the size guard of a general bump allocator (kai_slab_alloc(sz), external linkage). Without it an oversized request would overrun the 256 KiB slab. A one-line memory-safety guard is not worth removing.

## `stage2/runtime/mn_worker.h`

- **838-849** claimed 7: The N=1 'dequeue, or wait on the reactor, or die with deadlock' loop is written twice; a helper taking the message would serve both.
  - Why it stays: The two loops print different deadlock diagnostics with text on both sides of the count, so a helper would have to take a format string. The saving is only a few lines in context-switch code.

## `stage2/runtime/runtime_llvm_decls.h`

- **1061-1077** claimed 8: The boxed-args to slot bridge (16-slot stack buffer, heap fallback, stamp .ptr, free) is copied in kaix_reuse_or_alloc_variant, kaix_arena_variant (724-739), kaix_variant (1132-1149), kaix_variant_at (1178-1191) and kaix_variant_reuse_at (1239-1252). One helper would serve all five. Generated file, so the change belongs in stage0/runtime_llvm.c.
  - Why it stays: The five bridges call constructors with different signatures. A static helper in runtime_llvm.c would make gen-runtime-decls.py reject these bodies as inlinable (it rejects local static names), turning hot constructors into out-of-line calls in modular builds. Avoiding that needs a helper placed elsewhere, for a small saving.

## `stage2/runtime/segments.h`

- **673-689** claimed 14: kai_evidence_lookup_l, the by-name handler lookup, is used only by C tests and a bench. No emitter, shim or header calls it, so those tests exercise a path production does not use.
  - Why it stays: Reached by effect_runtime_test.c, segment_runtime_test.c and bench_perform_resume.c, with the tests wired into Make gates. Removing it means rewriting gated tests of the evidence stack.

## `stdlib/core/list.kai`

- **538-546** claimed 7: foreach and each are two pub functions with the same signature and behaviour: one is a kaikai recursion, the other a runtime extern. foreach could forward to each.
  - Why it stays: Forwarding behaves the same in a simple run and with a discarding handler. However, foreach is a ^f-borrowing kaikai tail recursion (RC elision, specializable) and each is a C iterator loop. RC, stack and hot-path parity in the compiler were not measured.

## `stdlib/core/option.kai`

- **438-449** claimed 12: "first_some with leading Some short-circuits semantically" adds nothing over "first_some returns first Some" (417-428). The list is already evaluated, so there is no short-circuit to observe.
  - Why it stays: The claimed survivor uses [None, Some(2), Some(3)] and never has a Some at index 0. A first_some that skips the head passes the survivor and fails this test, and the all-None and empty tests do not cover it either.

## `stdlib/core/tuple.kai`

- **86-99** claimed 14: The nested Pair and mixed-type tuple sugar tests exercise nothing beyond field read-back and the sugar already tested at 65-69.
  - Why it stays: The nested test reads outer.fst.fst through a nested generic record. No other executed test found in stdlib or tests/stdlib does that; the examples/lint hits are lint fixtures. The cluster is judged as a union.

## `stdlib/crypto/hash.kai`

- **40-43** claimed 4: Private sha_shr32 only forwards to bit_ushr with the same arguments.
  - Why it stays: sha_shr32 names the SHR^n operation of the SHA sigma functions and pairs with sha_rotr32. It is a wrapper that names a concept.

- **121-121** claimed 1: sha_lo32 has the same body as sha_mask32 (line 38).
  - Why it stays: The bodies are identical, but sha_lo32 names the low half of a 64-bit word, paired with sha_hi32, while sha_mask32 names modular-2^32 reduction. Merging saves one line and loses the concept.

- **192-195** claimed 4: Private sha_shr64 is a self-described thin alias of bit_ushr.
  - Why it stays: sha_shr64 names the SHA-512 SHR operation and pairs with sha_shl64 and sha_rotr64. Its comment says the alias is deliberate for naming consistency.

## `stdlib/encoding/json_lex.kai`

- **210-223** claimed 12: json_hex_char_value copies hex_char_value; the stated reason (to_int shadowing) does not apply
  - Why it stays: The copy is exact and importing hex compiles. It adds a new module edge, so every json user loads encoding.hex, and a probe showed changed unused-import warning text attributing hex to the json import. The wider namespace effect on user programs was only partly probed.

## `stdlib/protocols.kai`

- **657-659** claimed 3: bin_zero() is bin_byte(0), a runtime int_to_byte round trip for what the literal 0u8 says.
  - Why it stays: bin_zero names a documented concept (fill sentinel for array_make that is overwritten) and is used at many call sites. It is the one place to change that fill.

## `stdlib/regexp/engine.kai`

- **147-148** claimed 2: Private compile_frag only forwards to compile_run with an initial one-task list.
  - Why it stays: compile_frag names the compile-one-AST entry point and hides the work-stack seeding; the NB_FragR comment refers to it. Inlining would push the call line past the width budget, leaving little or no saving.

## `tests/fmt_fixtures.sh`

- **199-237** claimed 39: The package-check-dirty, package-check-clean and file-check-clean cases repeat contracts that fmt_package.sh and fmt_paths.sh already pin.
  - Why it stays: These cases capture 2>&1 and require silence on a clean package check, and exactly 'sibling.kai' on a dirty one. fmt_package.sh discards stderr and fmt_paths.sh does not assert it is empty, so spurious stderr output would go undetected.

## `tests/fmt_paths.sh`

- **25-42** claimed 10: run_fmt, expect and check are copied from fmt_package.sh.
  - Why it stays: Not identical: fmt_paths sends stderr to $tmp/err, which later assertions read, while fmt_package discards it and has VERBOSE branches. A shared helper would need options for little gain.

## `tests/guard_memo.sh`

- **67-88** claimed 16: scenario differs from the bin_memo one only in the noun (checks versus builds) and counter file wording.
  - Why it stays: guard_memo's scenario differs in its counter file and diagnostics (checks/checked/uncached versus builds/built/unmemoised). Sharing it would need wording parameters.

## `tests/header_digest.sh`

- **12-26** claimed 9: Variant of the same dev-layout block; it differs only in which stage2 entries are excluded and then copied (runtime.h and runtime/).
  - Why it stays: header_digest is a variant: it links the real kaic2, excludes runtime.h and runtime/, and copies them. A shared helper would need an exclusion parameter, and a mistake there could let a test edit the real header through a symlink.

## `tests/intra_pkg_cycles.sh`

- **15-35** claimed 15: The pos/neg package loops (run on C and default backends and compare expect.out; negatives must fail with every line of expect.err) are the same code as in pub_pkg.sh. A shared helper would serve both, and qualified_op_test.sh has the same negative loop.
  - Why it stays: The loops differ: pub_pkg skips packages with no expect.out and resolves consumer/ in the positive loop; intra_pkg_cycles does neither. Merging could hide a missing expectation, and qualified_op_test also differs.

## `tests/namespace_matrix.sh`

- **80-82** claimed 1: The elif test is always true once the first branch is not taken, and the [ -z "$golden" ] guard at line 107 never fires for a known label.
  - Why it stays: Turning elif into else saves no lines. The `-z $golden` guard is the intended handling of an unknown axis label, which the script reports and means to continue past. Today set -e aborts first, which is a latent bug; deleting the guard would make fixing it worse.

## `tools/decl-symid-survives-gate.sh`

- **26-34** claimed 7: Every entry of the ALLOW exemption list is stale: no file has a matching site. The exemptions would silently hide a future dropped identity in those passes. `parse` also matches only a file named exactly parse.kai, not the parse_*.kai files.
  - Why it stays: The ALLOW entries match nothing because the gate's regex expects the identity as the last argument, while DFn/DConst now carry it second. The gate is what is broken; a retargeted one needs the exemption list, so deleting the list alone is not the fix. Flag the whole gate for repair.

## `tools/kai/cli_docjson.kai`

- **31-32** claimed 2: `raw_string` is a one-line wrapper over `scan(string.chars(s), [])`.
  - Why it stays: raw_string names a concept (JSON string body, escapes left raw) and hides scan's accumulator. quoted is its sibling over the same scan.

## `tools/kai/cli_info.kai`

- **172-173** claimed 2: Section names are joined with \x1f into one string only to be split back into a list by cli_info_json.render.
  - Why it stays: The round trip is real, but a list is not equivalent. join_want drops an empty --section= when want is empty, while a list would hold [""], trigger 'no section' and the 'requires --json' error. A guard would leave little saving.

## `tools/kai/cli_install.kai`

- **140-156** claimed 7: from_git re-implements cli_fs.with_scratch: mkdtemp, empty check, defer_signals, body, remove_tree, pending signal to Err(128+sig).
  - Why it stays: Not identical to with_scratch. from_git uses a kaikai-install.XXXXXX directory, reports 'cannot create a temporary directory' with status 2, and trims TMPDIR differently; with_scratch reports another message with status 1.

## `tools/kai/cli_lto.kai`

- **27-28** claimed 2: The /dev/null Spawn record is built three times (cli_lto.quiet, cli_mutate.quiet, a local `quiet` in cli_install).
  - Why it stays: The proposed survivor is private in cli_mutate, which imports cli_compile; importing it from cli_lto would create a cycle or a wrong dependency. Moving it into cli_proc with its mandatory doc saves almost nothing.

## `tools/kai/cli_memo_book.kai`

- **50-55** claimed 5: `once` over a sorted list repeats cli_paths.dedup; `once(list.sort(x))` is cli_paths.sorted_unique.
  - Why it stays: cli_paths imports cli_compile, which reaches cli_bin_memo and then cli_memo_book, so importing dedup would be a cycle. list.uniq would be quadratic on large file listings, and stdlib list has no adjacent dedup.

## `tools/kai/cli_native.kai`

- **231-265** claimed 8: whole_link rebuilds the same link argv as modular_link: cached owner object, else runtime compiled into the link. The fallback argv is written three times.
  - Why it stays: The link lines are not the same. whole_link's fallback adds OWNER_OPT or no defs, modular_link also checks scheduler TLS, and the link tags differ. Sharing them needs a parameter-heavy helper for little gain, on a link path where flag order matters.

## `tools/kai/cli_paths.kai`

- **10-17** claimed 7: The private dedup after list.sort re-implements list.uniq. sorted_unique can be list.uniq(list.sort(xs)).
  - Why it stays: Same output, but not the same cost. dedup is a linear adjacent pass over sorted input; list.uniq is documented O(n^2) membership, and this runs over migrate's expanded file list.

## `tools/kai/cli_plan.kai`

- **95-105** claimed 7: cc_exe re-implements the PATH lookup of cli_proc.which. The body can be `cli_proc.which(w) ?? w`.
  - Why it stays: Edge cases differ. For an empty PATH entry cc_exe probes /w, while which probes w in the current directory. Empty-name handling also differs, and the result feeds the compiler identity cache key.

## `tools/kai/cli_runners.kai`

- **166-179** claimed 7: report_package collects a package's sources plus tests and dies on an empty list, which repeats cli_paths.members.
  - Why it stays: The diagnostic differs: members appends "(see 'kai <verb> --help')" to the empty-package error, and report_package has no verb parameter.

## `tools/kai/cli_sys.c`

- **529-625** claimed 40: A second C implementation of SHA-256 (round constants, compression, streaming feed and finalisation) beside the one in kdf.h.
  - Why it stays: The survivor is not importable as it stands. kdf.h depends on KaiValue and the runtime heap, while cli_sys.c compiles standalone without the runtime include path. Sharing would need a new split header in the shipped runtime.

## `tools/kai/cli_test_query.kai`

- **19-30** claimed 8: Hand-written JSON string quoting (`quote_char` and `quote`) re-implements the stdlib JSON encoder; `quote` is also pub for cli_test_coverage.
  - Why it stays: The stdlib encoder escapes control characters (\b, \f, \u00XX) that quote emits raw, so they differ on edge cases. quote also has to match byte for byte the record prefix that kaic2 and the runner emit.

## `tools/kaic-boot.sh`

- **286-299** claimed 14: Boot compat for by-name field reads applies only to boots older than 0.198, or to any KAIC_BOOT=<path>. Release and seed boots now resolve to 0.210.x. boot_needs_compat, COMPAT_DEF, the hop_a lines 315-316, cmd_compat_flags, the Makefile $(BOOT_SH) compat-flags calls and stage2/boot_compat/field_by_name.h can be retired together.
  - Why it stays: Release and seed boots now resolve to 0.210.x locally, but the compat also covers any KAIC_BOOT=<path> binary and a clone holding only old seed tags. Retiring it depends on which boots are still supported, which the tree does not state.

## `tools/pattern-shape-gen.py`

- **525-539** claimed 9: gen_match re-implements the arm-drawing loop that random_arms (lines 597-614) already provides.
  - Why it stays: Not equivalent. gen_match breaks once it has a catch-all, while random_arms keeps drawing. The RNG stream, and so the seeded programs, would change.

## `tools/rc-native-census.sh`

- **56-59** claimed 4: Forces KAI_NATIVE_CORE_OBJ=0 on the claim that the cached core object link-fails against the bitcode-less runtime. The core-object key now folds the runtime-bitcode state, so the workaround appears obsolete.
  - Why it stays: The backend tag folds bc:none, which keys the object separately but leaves the split engaged with a bitcode-less runtime. Keying does not show the link failure is gone, and verifying needs a native census run.

- **79-96** claimed 6: Bitcode hide and restore, the trap, and sanitizer_hit are written again here and in rc-selfhost-detector.sh, along with the same ASAN_CFLAGS, ASAN_OPTIONS, UBSAN_OPTIONS and JOBS detection. The JOBS line has a third copy in rc-leak-gate.sh.
  - Why it stays: Restore error handling, variable names and the JOBS env vars differ between the scripts. A shared library would need parameters and a source line in each, for almost no saving.

- **98-100** claimed 2: run_bounded and the TIMEOUT_CMD line at 61 are a second private copy of the timeout shim.
  - Why it stays: Behaviour differs. kai_timeout can return 137 after SIGKILL, but the census only treats 124 as TIMEOUT, so a nondet-exempt hang could be recorded as OK. It would also need extra exports, for about 2 lines.

## `tools/test-backend-parity.sh`

- **229-246** claimed 12: A local timeout/gtimeout resolver and run_with_timeout repeat tools/lib/timeout.sh's kai_timeout. The local copy runs unbounded when neither binary exists and never escalates to SIGKILL. tail-call-matrix-gate.sh:32 is a third copy.
  - Why it stays: Not the same behaviour: kai_timeout adds SIGKILL escalation, exit 137 and a perl fallback, and the exported subshells would need its variables. Switching would be a behaviour improvement rather than a pure deduplication.

## `tools/test-core-modules.sh`

- **19-19** claimed 1: The 'no core module listed' guard cannot fire because the list always contains text.kai. If the sed over core_module_files() matched nothing, the run would silently fall back to core/*.kai.
  - Why it stays: The guard cannot fire because text.kai is always echoed, but the real defect is that a failed sed extraction passes silently. The guard should be fixed to check the sed result, not deleted.

## `tools/test-effects-goldens.sh`

- **72-81** claimed 8: Private timeout detection and wrapper instead of sourcing tools/lib/timeout.sh (kai_timeout).
  - Why it stays: Same as K3460: the shared shim escalates to SIGKILL and bounds runs via perl where the private copy runs unbounded. It is a behaviour change, with extra exports needed.

## `tools/test-packages.sh`

- **380-390** claimed 5: A second native-backend probe (build a trivial program) although lines 153-157 already probe with tools/kaic2-native-capable.sh and set RUN_BACKEND.
  - Why it stays: The probes test different things. kaic2-native-capable.sh only emits an object with kaic2; the second probe does a full build and link through bin/kai.

## `tools/test-stage1-rejections.sh`

- **1-57** claimed 48: The same stage1_rejections fixtures are already run by tools/test-negative.sh, which routes *.kaic1.err.expected to kaic1 and checks the same substring.
  - Why it stays: test-negative does run the same four fixtures through kaic1, but in tier1 and only after kaic2 is built. test-stage1-rejections is the tier0, kaic1-only gate (KAIC2_GATES_REST, named in the tier0 summary), so the surviving check is not in the same gate. It also fails on a fixture with no golden, which test-negative ignores.

# Rejected or doubtful in the first defence

- `stage2/bench/bench_perform_resume.c:1-124` (uncertain) The bench-effects gate is run by no CI job or other target and no longer compiles. Either delete it with its Make target (stage2/Makefile:5669-5672) or repair it and wire it in.
  - No CI job, root Makefile or script runs bench-effects, and it fails to compile with the target's flags. But it is a documented manual gate (design docs), and commit e715d225b edited it on purpose. Verified repair: adding -I ../stage2 compiles and runs it, where it reports 15.80x against its 5x threshold on this machine. Delete or repair is a maintainer decision.

- `stage2/compiler/desugar_alias.kai:1119-1124` (needed) Trailing comment about settling core private sum types belongs to another module and has no code after it.
  - The text is accurate but in the wrong file. It records why core private sum types are settled before the typer (core and user homonyms must not see each other's constructors) and that only sum types are settled. A grep for 'never see' found this rationale nowhere else, and the #[doc] on mangle_core_segments does not state it. Move it to desugar_mangle.kai; do not delete it.

- `stage2/compiler/desugar_mangle.kai:75-104` (needed) mangle_core_segments_loop repeats the segment split that mangle_core_plan/plan_loop plus mangle_core_decl do in core_front.kai.
  - The two paths are not equivalent. mangle_core_decl is keyed by cf_module(d), which returns "" for everything except DFn, DImpl and DEffect, so DType, DConst, DProtocol, DAxiom and others would go unsettled. mangle_core_segments_loop works by position and covers every declaration. Also, core_front imports desugar_mangle, so calling its plan functions from here would be an import cycle.

- `stage2/compiler/desugar_brand.kai:350-354` (needed) The comment says the op list mirrors the Spawn effect in lockstep, but the list has cancel_all, which Spawn does not declare.
  - The comment carries a lockstep invariant between this list and effect Spawn that the code does not show. It is currently untrue for cancel_all, but the defect is in the list (P34-B1), not a reason to drop the comment.

- `stage2/compiler/desugar_cell_access.kai:56-58` (needed) The comment carries a plan label, '(escape vector 3)'.
  - Not a plan label. docs/effects-capability-passing-design.md section 6.2 has a numbered table of escape vectors, and vector 3 is storage in a value that outlives the handle. It is a design cross-reference, though naming the document would help.

- `stage2/compiler/core_builtins.kai:550-551` (needed) Private comment repeats the #[doc] directly below it.
  - It overlaps the #[doc] but is not identical. It states that the base name consumes argument 0 while the sibling borrows it, and that every name listed must have a _borrow entry. The doc does not state the consuming side of that ownership contract.

- `stage2/compiler/core_cut.kai:328-328` (needed) list_has_sym is defined identically in effect_scope.kai, and infer_arms_vec.kai has a pub(pkg) sym_list_has for the same test.
  - No import cycle would arise, but the proposed swap saves nothing: the one line removed is spent on a new import that couples the cut to an inference module. P28-16 also uses this function as its survivor.

- `stage2/compiler/core_refs.kai:52-52` (needed) The `_ -> Some(CmProtocols)` arm in core_fn_module swallows the range constructors and would silently assign any new CoreFn to protocols.
  - The arm is not impossible: every CfRange* constructor reaches it and gets the correct module. Listing them instead is a style choice that adds lines and removes nothing.

- `stage2/compiler/core_refs.kai:65-92` (needed) core_fn_ordinal is never called. Its doc says a new CoreFn fails to compile until placed in core_fns_all, but it only forces a match arm and nothing compares the ordinal with the list.
  - It was added with core_fns_all in 6b0943bae as a documented compile-time tripwire next to the list. An omission there would matter because reach_minted_names uses the list. Its limits are real: it has no caller, nothing compares the ordinal with the list, and the exhaustive core_fn_name already forces an edit for a new constructor.

- `stage2/compiler/core_refs.kai:252-258` (uncertain) known_fn_starts_fiber returns true for every KnownFn constructor.
  - All three arms are true today and the only caller is sym_is_spawn_boundary. However, KnownFn is documented generically as 'a stdlib function a pass singles out', so the exhaustive match would force a future non-spawning entry to be classified. Some(_) -> true would lose that.

- `stage2/Makefile:9943-9967` (needed) test-trap-pads-asan-native re-implements tools/asan-native-fixtures.sh (hide runtime bitcodes, ASAN native build, run, scan diagnostics, restore), without the script's restore trap.
  - The copies do not behave the same. tools/asan-native-fixtures.sh hardcodes detect_leaks=0, while this gate enables LeakSanitizer per fixture on Linux, which the CI step name advertises. The script also diffs <name>.out.expected, which 4 of these 5 fixtures lack. Only the bitcode hide/restore is duplicated; the missing restore trap is a real fix to make, not a reason to delete.

- `stage2/Makefile:10110-10116` (needed) Records the old failure and its leak measurement.
  - The 3103-cell reference is what calibrates the '< 100' threshold, and the orphaned-refs sentence explains the consequence (64 KiB stack never reclaimed) and why output alone cannot see it. Only tense needs rewording.

- `stage2/compiler/cache_delta_test.kai:29-30` (needed) tm_sym is test_sym with home fixed to "m"
  - Not a copy: it is a partial application that fixes home to "m" for about 15 call sites. Inlining test_sym(.., "m") adds about 7 characters per call, and on the already long table lines the formatter would wrap them, costing more lines than the 2 saved.

- `stage2/compiler/desugar_nursery.kai:139-139` (uncertain) The '# Top-level entry' comment adds nothing to the doc attribute directly below it.
  - 'in source order' is a result-order contract that the #[doc] below does not state. The code does guarantee it (list_reverse). It is redundant only if that phrase is judged obvious or moved into the doc.

- `stage2/compiler/desugar_refine_pred.kai:242-249` (needed) The description of the PNarrow lowering sits above collect_refine_alias_ids. The function it describes, lower_pattern_narrow_decls, is at line 389. Move it there.
  - The content is true and carries a pass-order invariant (runs after synthesize_refine_pred_fns) and the reason the parser emits PNarrow uniformly. It heads the section for collect_refine_alias_ids and the narrow lowering. Moving it is optional and removes nothing.

- `stage2/compiler/diag.kai:195-202` (uncertain) The field list in the comment and in the doc omits the seventh field of Diagnostic, the rule name.
  - The list omits the rule field, but it has facts the #[doc] lacks: line/col are 1-indexed, -1 means no span, and message has no prefix. I did not confirm that any emitter still uses -1. Better to correct it than delete it.

- `stage2/compiler/diag.kai:370-373` (needed) The comment describing the closest-candidate search sits above abs_int.
  - Misplaced but not disposable. The tie-break rule (first in order wins, nearest scope first) is not in closest_name's doc. Move it above closest_name_loop instead of removing it.

- `examples/ffi/extern_c_basic.kai:1-15` (uncertain) extern_c_basic (run by test-issue-260-261-extern-c-fn) only binds libc puts, which effects/ffi_extern_c_basic already covers together with abs, on the same C backend. The name-override and old-syntax fixtures in that target stay.
  - puts binding is covered by effects/ffi_extern_c_basic. However, a search for 'fn main() : Unit / Ffi {' finds only this fixture: the others run Console+Ffi or Ffi+Stdout. It is the only executed Ffi-only main row found, though the odds of a distinct breakage are low. Removal also needs the loop at 2081 and the .out.expected.

- `stage2/compiler/default_sites.kai:141-144` (uncertain) `clause_line` re-implements `hclause_line` from fmt_shape.kai.
  - The bodies are identical, and fmt_shape's imports show no direct cycle back to default_sites. The only defence is layering: reuse makes a semantic pass import a formatter module, costing one import line (net 3). Moving the accessor next to the AST would be cleaner.

- `stage2/compiler/default_wrappers.kai:329-331` (uncertain) `forward_clause` is a one-call wrapper over `forwarder_clause` with a single caller.
  - Single caller confirmed. It does adapt (cx, o) into five forwarder_clause arguments and parallels panic_clause(cx, o) in root_clause, so it is a readability helper rather than a pure passthrough. git log -S shows it arrived with the wrapper synthesis. Inlining saves about 2 lines.

- `stage2/compiler/default_wrappers.kai:1-1` (needed) The module doc says every clause body exists once, but a `#[doc]`-wrapped effect keeps its original bodies: `stripped_wrapped` (lines 512-517) only looks through `DUnstable`.
  - The module doc is required and states the intended invariant; the fault is in the code. Confirmed by reading: has_kaikai_default and context_of use decl_unwrap (which peels DDoc and DAttr), but stripped_wrapped only peels DUnstable, so a documented or attributed effect keeps its bodies. Core modules are doc-stripped first (driver_core_load doc_strip_all), so the stdlib #[doc] case is not affected there. The fix belongs in stripped_wrapped; do not rewrite the comment.

- `stage2/Makefile:8074-8076` (uncertain) The 'no dynamic-vec op' negative greps (also 7988, 8468, 8565) omit the raw dynamic reads `kaix_vec_get_i64` and `kaix_vec_get_f64`, so a fixed-vec read degraded to them is not rejected by this check.
  - It is true that the alternation omits kaix_vec_get_i64/f64, which kir_c_ops_vec.kai:149-150 emits. But degrading an inline fixed vec to a dynamic one needs materialisation through vec_reserve/push, which the grep does reject, and the positive inline-load grep also applies. The gap is narrow and theoretical; nothing to remove.

- `stage2/Makefile:8674-8683` (uncertain) Orphaned #882 native rotation-reuse gate header; the target below it is the unrelated 1160 de-opaque family.
  - It is orphaned above the 1160 target, but not false. It is the only account I found of the #882 trap (inner-cell reuse while outer arms drop their scrutinee suppressing the structural dup, seen as a hang). The gate-variants row has no comment and the gap3_balance_minimal header describes a different leak. Move a trimmed version there instead of deleting all 10 lines.

- `stage2/Makefile:3367-3372` (needed) The masked-shift check greps the source text of stage0/runtime_llvm.c for literal C expressions instead of running a shift by 64 or more through the boxed entries.
  - The proposed behavioural test would not replace it. x86-64 and arm64 mask a variable 64-bit shift count in hardware, so dropping `& 63` from the boxed entries would still produce the expected output without UBSan. examples/bits/bits_as_values.kai already shifts by 65. The source pin is what guards the defined-C property.

- `stage2/Makefile:2364-2377` (needed) test-issue-746 builds the --test binary but never runs it. The grep for 'type mismatch in list spread' runs only after kaic2 already exited 0.
  - The target is a compile-time gate by design. The same fixture is also test-stdlib-fixture-issue_746_tuple_spread, which builds, runs and diffs main (len=3 first_off=0), so a miscompiled spread does fail CI. Only the --test blocks are never executed, and the grep after a zero exit is dead weight.

- `stage2/compiler/ast_ids.kai:766-811` (needed) Column-header comments under the registry types (766, 771, 776, 803, 811, with their blank lines) restate the #[doc] field lists.
  - The premise is false for most of them. The PIR, PrOR and PKey #[doc]s list fields that do not exist, so the headers at 776, 803 and 811 are the only correct slot lists. The header at 771 names FBR slot 0, which its doc omits. Only 766 is plainly redundant. They become removable after the docs are fixed under P19-15. The range is not a contiguous deletion.

- `stage2/compiler/borrow_infer.kai:248-263` (needed) binf_arms_rebuild_ctor and binf_arms_list_deconstruct hand-roll any over arms.
  - No net saving. Arm needs a match inside the lambda, and kai fmt (run in scratch) expands each any(...) rewrite to 7 body lines, longer than the current recursive functions.

- `stage2/compiler/fmt_shape.kai:13-16` (needed) Module header narrates the file split ("The walker's recursion cycle survives the split").
  - The text states a live invariant: no query calls back into the walker, so this module stays below fmt_expr. It also says fmt_layout consumes these queries. Only 'survives the split' is historical, and rewording it removes no real lines.

- `stage2/compiler/fmt_writer.kai:209-209` (needed) Comment describing fmt_emit ('Emit chunk, prepending the current indent') sits above fmt_pub.
  - The comment is misplaced, not false. It describes fmt_emit, which has no doc of its own. Move it above fmt_emit.

- `stage2/compiler/emit_native_fn.kai:712-712` (needed) On a bad escape, nemit_decode_span returns the raw quoted span as if it were the decoded string.
  - The arm is required for match exhaustiveness. It is unreachable from source: lex.kai rejects bad escapes, and the installed kai refused "a\qb" at lex time. nemit_decode_span is a pure pub helper with no ctx or diagnostic channel, shared with the C emitter, and driver_cli uses the same fallback.

- `stage2/compiler/emit_native_trmc.kai:439-445` (uncertain) A head_vals list that is not exactly one element silently yields a null pointer as the cons head, with no diagnostic. The comment says it falls back to unit.
  - The wildcard arm is needed for exhaustiveness and looks unreachable: lower_trmc_step drops the hole from the binary cons args, leaving one head. So this is not a live defect. Still, it returns a null pointer where the comment says unit, without calling nemit_unsupported, so fixing the comment or adding the diagnostic is reasonable.

- `stage2/compiler/emit_native_vec.kai:371-374` (needed) A non-literal index on the static (non-dyn) path silently becomes index 0; nfixed_idx_val (441-444) does the same. The other malformed-shape arms at 285, 336, 368 and 399 return null without diagnosing.
  - The static MkFixedVecGet path is for compile-time literal indexes the typer proved in range (kir_lower_forms.kai comment above lower_fixed_vec_get). The wildcard is there for exhaustiveness. Lowering (fixed_vec_idx_atom) already maps any non-literal to KIntV(0), so a diagnostic in the emitter could never fire. Any guard would belong in lowering.

- `stage2/compiler/ffi_callback_check.kai:202-216` (needed) c_type is a second FfiRetKind to C type table next to emit_c_shims.ffi_v2_c_type.
  - The tables do not behave the same. c_type spells Bool as int32_t, so same_c_signature accepts Bool and Char as interchangeable; ffi_v2_c_type spells Bool 'int', so switching would newly reject such callbacks. That is a change to accepted programs, not a dedup, and would make the checker import the C shim emitter. Read, not run.

- `stage2/Makefile:6182-6183` (needed) perceus-817 checks only that stdout contains 'total=' although a golden exists.
  - The failure scenario is refuted. tools/rc-leak-gate.sh diffs stdout against the .out.expected of every examples/perceus fixture, runs in tier1 (root Makefile tier1 and shards), filter_heap_bounded_817 is not skipped and is pinned 0:0. A wrong total fails there. Only the local recipe grep is loose.

- `stage2/compiler/import_unit.kai:373-374` (uncertain) file_base re-implements the basename helper.
  - The duplication is real, but the cited survivor is not usable: ndi_basename is private in the native emitter, which import_unit should not import. modules_paths (already imported) has no public basename. Removing file_base needs a new shared helper there, so the net gain in this range is about zero. The repo-wide gain exists only if the emit_native copies go too.

- `stage2/compiler/infer_apply.kai:610-616` (uncertain) list_has_int is one of several identical copies, and its doc says it is a 'typer entry point invoked by the driver', which is false.
  - Copies behave the same and the 'invoked by the driver' doc is false. But this is the pub copy used by many infer modules, monomorph_subst, perceus_read_walk and perceus_lend (which imports it selectively). Switching to the kir_lin_model copy would add an import line to each, cancelling the saving, and would make the typer depend on a KIR module. util.list_has is String-only. A worthwhile cleanup is a shared util helper that replaces all the private copies, and fixing the doc.

- `stage2/compiler/infer_arms_vec.kai:538-541` (needed) sym_list_has re-implements SymId membership that exists several times.
  - This is the only pub(pkg) SymId membership helper, used by infer_arms_vec, infer_env_exhaust and infer_handle_walk. The cited survivor is private in core_cut, a later pass the typer should not import. The private copies (core_cut, effect_scope, infer_head_dispatch.sym_in) are the ones that could go.

- `stage2/compiler/infer_arms_vec.kai:683-684` (uncertain) unboxed_expr is identical to expr_to_unboxed.
  - The bodies are identical, but the cited survivor is private in unbox_pass, and making the typer import a later pass inverts layering. The better direction is to delete expr_to_unboxed and have unbox_pass call the pub(pkg) unboxed_expr, or move it to an AST module. The gain is about one line.

- `stage2/compiler/infer_decl_check.kai:1156-1167` (needed) The InferState construction (infer_state_new_full_aliases, then walker, home, protos, sums) is written three times.
  - A shared helper needs all 11 parameters. With the one-argument-per-line formatting used here, its signature, body and three calls of about 14 lines each exceed the 36 lines they replace. fn_initial_state takes a FnSite and does much more, so const and test bodies cannot call it.

- `stage2/compiler/infer_env.kai:320-325` (needed) Orphaned comment for a batch-prepend function, sitting on type TyEnvParts.
  - The comment is misplaced, but it holds a real invariant (batch must be a fresh local, reversed so the newest lands in front). ty_env_prepend_batch and its loop in infer_env_exhaust.kai have no comment, so it has to be moved, not deleted.

- `stage2/compiler/infer_env.kai:446-453` (needed) Comment describes building the uvar canonicalisation redirect map but sits on type IntPair.
  - Misplaced, but it documents build_uvar_canon_map's redirect contract, including when no redirect is needed. That function (infer_env_schemes.kai:36) has no comment, so this needs relocating, not deleting.

- `stage2/compiler/infer_local_mutation.kai:252-294` (needed) The '_ -> acc' arm in collect_escaped_names_kind swallows the real constructor ERegionBlk, so escapes inside a region block are never collected. Latent soundness gap in the Mutable masking; no end-to-end failing program was built.
  - The '_ -> acc' arm is required for the leaf variants of ExprKind, and nothing here can be removed. The missing ERegionBlk arm is real by reading (infer_synth.kai:1186 rebuilds the node). The fix adds an arm or folds over xp_positions. I did not build a program showing an unsound acceptance from this walker.

- `stage2/compiler/infer_local_mutation.kai:997-999` (needed) Comment about a call's type variables keeping argument refinements is attached to the RefCall type alias; the function it describes lives elsewhere.
  - The comment is misplaced but not disposable. It is the only statement of refine_call's rules (refinements joined where several meet, argument flow limited by variance); refine_call in infer_fuse_arith.kai has no header comment. Move it there instead of deleting it.

- `stage2/compiler/infer_match.kai:381-390` (needed) check_arms only forwards to check_arms_loop with [] and false, and has one caller.
  - Not a pure passthrough: it seeds the loop accumulators ([] and false) and hides them from check_match. It mirrors synth_arms/synth_arms_loop next to it, a wrapper-plus-loop idiom also used in validate_shape_refs_decls. Inlining would expose loop state at the call site.

- `stage2/compiler/infer_ops.kai:202-206` (needed) The fresh open-row setup for an expected callee type (subst_fresh_row, st_set_sub, Row with tail Some(fr.id), TyFnT) is written three times. A small helper would cover all three.
  - The repetition is real, but merging these three sites saves nothing. The helper must return both the new state and the expected type, so it needs a result type, a signature and a body of about 9 lines. Each site saves about 3, so the net is about zero. grep found no existing helper beyond subst_fresh_row. The same sequence also appears in infer_calls.kai (60, 653, 841, 891), so only a wider refactor outside this claim might pay.

- `stage2/compiler/emit_shared_fv.kai:213-475` (uncertain) The fv_* walkers declare a / Console effect row that no callee appears to need. The collect_* walkers in emit_shared_lams.kai carry the same row.
  - A signature scan of callees of the fv_*/collect_* walkers found no Console-declaring function outside the groups themselves. The scan is textual and nothing was compile-checked, so the rows may still be required. No lines are saved either way.

- `stage2/compiler/kir_c_prog.kai:451-458` (needed) The program-wide tail (defaults hooks, proto section, runner driver, exports) is written twice, in kc_program and in kc_program_modular.
  - The repeat is four calls. A shared helper needs about eight inputs (base, kp, decls, nvariants, nfns, declared, defaults, bmode), so its signature, body and two call sites cost about as many lines as they save. No net gain.

- `stage2/compiler/kir_inline_beta.kai:49-79` (uncertain) kir_used_rc and kir_used_op repeat the exhaustive KRCOp and KOp atom walks of klc_rc_reads and klc_op_atoms. Each could be a list_has over the shared atom list.
  - Compared arm by arm: the same operands are read, and there is no import cycle (kir_lin_model does not import the inliner). klc_op_reads is already pub(pkg), so only klc_rc_reads needs exporting. The cost is that the current walk allocates nothing and exits early, while the list form allocates per op, and kir_reg_used is called inside any() loops in kir_sroa and kir_box_fold. It would also make the inliner depend on the linearity checker's model. Both matches are exhaustive, so a new constructor cannot drift silently. kir_inits and kir_fields would become dead too.

- `stage2/compiler/kir_lin_model.kai:310-312` (uncertain) Another copy of list_has_int. The tree also has one in infer_apply.kai (pub) and private ones in cover.kai, unwind_clauses.kai and site_ids.kai.
  - The duplication is real, but the proposed survivor in infer_apply would make the KIR checker import a type-inference module. The function is used in two places (kir_lin.kai:133, kir_lin_model.kai:301). It is worth doing only if all the copies move to compiler.util or the two calls use `any` inline; util's list_has is String-only.

- `stage2/compiler/infer_handle_walk.kai:387-390` (uncertain) is_fiber_producer_helper is is_some(known_fn_of(f)) spelled as a match, with one caller.
  - The body is is_some(known_fn_of(f)) with one caller (line 269). Against removal: the name gives the exemption its meaning, and docs/fibers-impl.md and examples/effects/m8x_6_fiber_in_result.kai refer to it by name. Neither is a functional dependency. Shortening it to a one-line body is the safer change.

- `stage2/compiler/home_dup.kai:273-288` (uncertain) A 16-line essay over a five-line function whose #[doc] already states that it is the single source of the codegen partition.
  - Most of it carries traps the one-line doc does not: not the logical module identity (reusing it brings back the shadow bug), root pub fns get Some(file), and mapping bodyless decls to a module creates empty TUs and shifts the partition. It can be tightened, but not reduced to the doc.

- `stage2/compiler/infer_unify_rows.kai:891-906` (uncertain) unify_params, unify_list (828-842) and unify_join_list (702-716) are one pairwise substitution-threading walk with different element unifiers.
  - The recursion is the same, but the three are specializations with different element unifiers (flow, core, join), and unify_list is exported. Merging means a function value in the hot unification path, unmeasured, for a small net gain.

- `stage2/compiler/infer_env_exhaust.kai:1011-1027` (needed) take_entries is a TyEntry-specific copy of stdlib `take`; take_op_eff_arities (diag_type_text.kai:908) is a third copy.
  - take_entries is an accumulator loop, and the sibling take_op_eff_arities comment says this is deliberate because these lists scale with the program. stdlib take recurses under a cons; the compiler has TRMC, but a grep of stage1/compiler.kai found no lowering of it for the bootstrap C path (only a native op name). Swapping in take could add one stack frame per env entry. A new shared generic would save next to nothing inside this range.

- `stage2/compiler/infer_env_schemes.kai:611-620` (needed) The comment describes a TyAny short-circuit 'at the top of unify, before the var-binding branches'. This unify is a one-line forward to unify_flow and contains no such logic.
  - The rationale is live: unify reaches unify_core, which short-circuits ty_is_any before the TyVarT branches (infer_unify_rows.kai:773), and no comment there says why. It is misplaced and names the wrong function, so move it to unify_core and reword rather than delete.

- `stage2/compiler/infer_env_schemes.kai:412-423` (needed) The DProtoLaws, DImplAxiom and DConstructor arms of add_decls_loop have identical bodies.
  - The arms are identical, but the three constructors have different arities and need separate patterns. The three arms total 12 lines; a helper taking env, arities, inner, cl, cc, rk_table and homes plus three calls formats to about the same or more, so there is no net saving.

- `stage2/compiler/kir_lower_ctors.kai:1-1` (needed) The module doc says it is mutually recursive with kir_lower_stmts and kir_lower_calls, but the module uses nothing from either.
  - tools/stage2-graph-sccs.txt puts walk, stmts, calls, forms, ctors and slot_args in one strongly connected component. ctors is mutually recursive with stmts and calls indirectly, through walk, even with no direct symbol use, so the doc is not false. It also serves as the module #[doc].

- `stage2/compiler/kir_lower_ctors.kai:641-653` (needed) The lower_reuse_dual comment argues against the replaced single-body `kai_reuse_or_alloc_*` shim. Keep the borrow/store-raw vs dup/fresh pairing invariant.
  - The kai_reuse_or_alloc_* shim still exists (stage0/runtime_llvm.c:924-998), so this explains a live why-not: why the dual fork cannot use it. It also states the pairing invariant (borrow with raw store, dup with fresh alloc), whose violation leaks or double-frees.

- `stage2/compiler/kir_lower_exits.kai:217-221` (needed) lower_let_pbind only reorders arguments into ls_let(st, b, slot, KLitOp(v), KAt(pat.line, pat.col)). Keep the scoping note if inlining.
  - It has two callers (lines 210 and 230), so it is not a single-use passthrough. It holds the KLitOp/KAt wrapping once and documents the trap that the binder enters scope after the RHS is lowered. Inlining would save about nothing.

- `stage2/compiler/kir_c_fx.kai:11-37` (uncertain) Apart from kc_fx_passes_frame, every function here forwards to a kcx_* function in a sibling module. kc_clause_sig and kc_clause_seed ignore their cx argument, and kc_term_fx drops its ret argument.
  - The pass-through is real and kir_c_fn is the only importer. However, kir_c_fx is the one declared interface of the effects part, which kir_c_fn's module doc treats as a sibling. Removing it makes the driver import four internal modules and use the kcx_ names. Net is about 18 after those imports, keeping kc_fx_passes_frame. Whether that boundary is wanted is a design choice. Importing fx_locals next to ops_util does not break on the duplicate pub name kc_fn_has_armru while kir_c_fn leaves it unused (checked with a small kai program).

- `stage2/compiler/kir_c_fx_locals.kai:43-57` (uncertain) Two pub functions named kc_fn_has_armru use different predicates: this one tests for a TRMC step or a KArmTopReuse capture, the one in kir_c_ops_util.kai only for a step. One decides whether _arm_ru is declared, the other whether it is donated.
  - The arm-top clause looks redundant: arm_top_reuse_plan requires a TRMC step, the inliner never admits KArmTopReuse, and the native backend declares _arm_ru only when there is a step. It is still what guarantees the C declaration whenever kcx_rc writes _arm_ru. I did not prove that lowering emits a KTrmcStep for every AST-level step the plan counted. The name clash with the ops_util predicate is real. The 5 lines are the arm-top clause only; the step helpers are counted in P121-12.

- `stage2/compiler/kir_c_fx_stmt.kai:12-12` (needed) kfx_label is defined identically in two modules.
  - The bodies are identical, but kir_c_fx_stmt does not import kir_c_fx_ops and the survivor is private. Sharing it costs an import plus a #[doc] line for pub, which cancels the one-line function and its blank. There is no net saving.

- `stage2/compiler/kir_c_fx_trmc.kai:75-124` (uncertain) kfx_temps, kfx_drops and kfx_stores repeat the loop back-edge rebinding of kc_asg_temps, kc_asg_drops and kc_asg_stores (temporaries, drops, stores).
  - The shape repeats, and KD expands to kaix_internal_drop. But the slot comes from the register table here (which can widen to boxed) and from p.slot in kir_c_fn, and that also drives the drop predicate. The printed layout differs too. A shared helper must move below both modules and take the slot lookup as a parameter. I did not establish that the two slot sources always agree.

- `stage2/compiler/kir_c_ops_calls.kai:29-29` (needed) kc_is_void_arena_op is a copy of nis_void_arena_op.
  - The duplicate is identical, but nis_void_arena_op is private in emit_native_term, which kir_c_ops_calls does not import. Sharing costs an import of a large native module plus a #[doc] line, so nothing is saved.

- `stage2/compiler/infer_root_defaults.kai:240-240` (needed) `larger` is another integer max helper.
  - The only survivor, ival_int_max, lives in intervals, which infer_root_defaults does not import. Consolidating trades one line for a new import on the interval-lattice module, whose comment says these helpers are local on purpose. No net saving.

- `stage2/compiler/kir_sroa_flow.kai:31-32` (needed) Comment above sr_defs_dominate repeats the #[doc] on line 33.
  - The comment says a store into a register also counts as the point where it takes the record. The #[doc] says only 'single binding', which would mislead: sr_def_stmts counts KStore as a def. Deleting it loses that definition unless the doc is reworded.

- `stage2/compiler/kir_sroa.kai:43-49` (needed) sr_is_handler_stmt is a near copy of nl_is_handler.
  - The predicates differ: nl_is_handler also matches KBindEvState and KBindSelfState. Sharing one would change which functions scalar replacement skips. The claim itself removes no lines.

- `stage2/compiler/law_checks.kai:305-307` (needed) Comment says a cons constructor has exactly two slots, but lc_is_cons does not enforce it.
  - The comment states the invariant that lc_apply_cons depends on (exactly two slots, order taken from the element position). lc_is_cons failing to enforce it is the P145-B1 bug, to be fixed in code rather than by removing the comment.

- `stage2/compiler/kir_lower_slot_args.kai:86-89` (needed) `move_kept` is a one-line forward to `pat_kept_slots`, used only by `move_kind`, yet declared pub(pkg).
  - It is a single-caller forward, but inlining pat_kept_slots into line 80 makes a line of about 120 columns that the formatter wraps into roughly the four lines it replaces, so nothing is saved. The name also states intent. Only the pub(pkg) visibility is wider than required: a tree-wide grep finds uses only in this file.

- `stage2/compiler/kir_lower_stmts.kai:531-708` (uncertain) The list, literal, record and guard match drivers repeat the same scaffold: match_preamble, fresh lcont, pend0, lower the arms, match_finish on reopen(lcont).
  - The scaffold really is repeated in the four drivers. Sharing it needs a helper taking an effectful closure with join, sd, lcont, pend0 and state, and the literal driver also threads lit_raw_scrut through that closure. The saving is small and the result may read worse. No hard reason to keep the copies.

- `stage2/compiler/kir_lower_walk.kai:43-330` (uncertain) The unwind-pad wrapper (unw_pad_of, lower_pad_begin, inner lowering, lower_pad_end) is written four times, for lower_expr, lower_expr_boxed, lower_expr_raw and lower_expr_raw_at.
  - The four pad wrappers are alike (43-50, 66-73, 301-308, 321-330; lines 310-316 are not duplicated). One helper would need a function or closure argument on every lowered expression node, adding indirection and stack frames to a deep recursion, and the raw_at copy must capture slot. I did not measure that cost and found no precedent either way.

- `stage2/compiler/kir_lower_stmts.kai:222-222` (needed) `_ -> st` in `lower_stmt` silently drops every other Stmt constructor (SIndexAssign, SUse and the rest). List them, or trap. This is latent: they are expected to be desugared earlier, and no reaching input was shown.
  - Stmt has seven constructors (ast.kai) and lower_stmt handles three, so a catch-all or explicit arms are required for exhaustiveness. SIndexAssign, SAssign, SVar and SUse are desugared before the checker. Nothing is removable; trapping instead is a hardening suggestion. The line is 222, not 223.

- `stage2/compiler/kir_lower_sig.kai:69-69` (needed) Private ls_callee only renames fnx_callee(st.fx, fid), itself an alias of fnx_of_sym.
  - It is not a single-use passthrough. ls_callee has six callers in the module (lines 78, 85, 95, 126, 145, 181) and is the LowerSt accessor like its ls_* siblings. Inlining saves about one line and repeats st.fx six times.

- `stage2/compiler/marks.kai:7-9` (needed) Module doc narrates the earlier string-name design ('Spelling that agreement as a name made it a string comparison, so a typo compiled...').
  - Although in the past tense, it holds the trap the closed set prevents: with name spellings a typo compiles, and a user function of the same name is indistinguishable from the mark. Lines 11-14 do not state the collision. Reword in the present tense rather than delete.

- `stage2/compiler/migrate.kai:732-734` (needed) Claims the flip counter mirrors the rewrite walk's descent. It has no EHandle arm, while mig_expr rewrites inside handle expressions.
  - The comment states the intended contract (the counter must mirror the rewrite walk). The code breaks it through the missing EHandle arm (P151-B1). Fix the code; deleting the comment would lose the invariant.

- `stage2/compiler/infer_head_dispatch.kai:308-311` (needed) The 'type rule for * and /' comment sits on the DimSplit record; the rule is not here.
  - It explains what DimSplit's two fields hold (a bare Real becomes unit 1, TyDimT(b,u) becomes (b,u)) and how the halves are recombined. ty_split_dim (infer_tparam_escape.kai:994) has no comment, so this is the only statement of it. At most it could be moved or trimmed.

- `stage2/compiler/infer_head_dispatch.kai:315-317` (needed) Comment on how 'x |> f(y, z)' lowers sits on the PipeRes record, away from the code that does it.
  - It explains why PipeRes carries 'call', and states that no pass after the typer sees EPipe and that the pipe keeps its own unify chain for spans. A grep of the compiler for that invariant finds no other statement of it, including around synth_pipe_plain and synth_pipe_args.

- `stage2/compiler/monomorph_subst.kai:411-430` (needed) The `_ -> 0` arm of count_tyvar_in_ty swallows TyShapeApp(sv, arg), so a leftover shape variable or a tvar inside its argument is not counted. The fix is to list the arms explicitly.
  - Nothing to remove: the wildcard arm covers the leaf Ty variants. The gap the claim describes is real by reading: subst_ty can leave TyShapeApp(sv, arg) when there is no witness, and this function counts neither sv nor arg. That is a correctness change, not slop removal. No run was made to reach it.

- `stage2/compiler/parse_type_decls.kai:47-61` (needed) tuple_lit_expr and tuple_pat_of turn an out-of-range arity into EUnit or PWild without a diagnostic. No current caller can reach it, so it should abort loudly.
  - Nothing is removable: tuple_type_for_arity returns an Option, so the match needs its None arm. Turning it into a panic is a hardening change, not slop removal. The observation itself holds: tuple_lit_expr and tuple_pat_of are called only from infer_calls.kai:685 and resume_segment.kai with two elements.

- `stage2/compiler/perceus.kai:502-507` (uncertain) The `[] -> stmts` special case in pcs_append_drops is redundant. The drops list is also reversed twice across the collector and this function.
  - The result is the same, but the guard is not free to drop. kai_core_list_append (stage0/runtime.h:5313-5325) rebuilds every cons cell of xs even when ys is empty, so the `[]` arm avoids copying each block's statement list in the common no-drop case. The cost is small and was not measured. The only caller is line 135.

- `stage2/compiler/kir_lower_fns.kai:622-629` (uncertain) A capture missing from the handle union only prints with eprint, then lowering continues and builds PEnvCapture(-1).
  - The claim of swallowing is accurate: after eprint, lowering builds PEnvCapture(-1) despite 'fail loud'. Nothing can be removed, because this is the only diagnostic. It needs a fix (abort), not a deletion. Not reproduced.

- `stage2/compiler/kir_lower_litraw.kai:1-1` (needed) Apparently unused import compiler.ast_ids.
  - The claim's evidence is false: BoEq is a BinOp constructor defined in ast_ids.kai:571 and used at kir_lower_litraw.kai:61 (KpRawBin(rw, BoEq)).

- `stage2/compiler/perceus_arm.kai:24-41` (needed) The doc on type PcsArmCx mostly describes the arm-drop pass, not the type (runs after pcs_rewrite_expr, before reuse recognition, when a drop is planted). Move it to pcs_arm_drop_pass and keep only the field notes on the type.
  - Nothing in the text was shown to be false. It states ordering invariants (after pcs_rewrite_expr, before reuse recognition) and the meaning of the moved, forced, boxed_bpos, borrow_only fields. PcsArmCx is pub and needs a #[doc]. The claim removes 0 lines. Moving the pass narrative to pcs_arm_drop_pass (perceus_decl.kai:681, undocumented) is reasonable but optional.

- `stage2/compiler/perceus_arm.kai:777-868` (uncertain) The pcs_collect_safe_arm_binders / pcs_sab_kind / sab_arms / sab_arm / sab_stmts walker repeats the pcs_gtm_* walker at lines 647-775. Only the per-arm 'here' computation differs, plus the borrowed-scrutinee inhibition that sab lacks. One walker parameterised by the arm rule would serve both.
  - The duplication is structural, but the walkers do not behave the same. gtm stops at borrowed scrutinees (pcs_scrut_is_borrowed) and sab does not. sab feeds the move_last_set intersection at perceus_decl.kai:306-308, so a naive merge could change which binders move. A parameterised walker has to preserve that difference, which lowers the saving. This is ownership code.

- `stage2/compiler/symtab.kai:943-944` (needed) `is_entry(entry, f)` has the same body as `is_main(main, f)` at line 938.
  - is_main and is_entry are separate domain predicates. entry_id may be the @runner id and not a main, and each has its own doc. is_entry has about 12 callers (evidence, fnreg, lowering, exports), so merging saves 2 lines and loses that distinction.

- `stage2/compiler/symtab_test.kai:81-86` (needed) `stt_distinct_scoped` claims both ids are owned by module `home` but only checks `a`.
  - This gate does check only a, against its comment. A wrong owner on b still fails the suite: stt_ids_are_derived looks up every fixture entry, including effect Log in logging, by st_module(home) then st_lookup, and checks its home. The breakage cannot pass, so only the comment or oracle is locally imprecise.

- `stage2/compiler/tail_rewrite.kai:363-1018` (uncertain) `tcrec_rewrite_kind`, `tcrec_rewrite_body` and `tcrec_rewrite_arms` re-walk tail position (if, match, block tail), which `tail_map` in tail_pos.kai already does.
  - Not a proven drop-in. tail_map also removes a trailing let alias (let r = rhs; r), so it would change the tree, or newly rewrite a call, if such a shape survives tailnorm and perceus. It also does not peel ret-slot reads the way tail_leaves does. tcrec_make_step_site (948-975) sits inside the cited range and must stay. Equivalence was not shown by running.

- `stage2/compiler/protos_registry.kai:402-409` (uncertain) `impl Show for Int` is called the 'legacy un-parametrised form' here and again at line 677, but it is the ordinary current syntax.
  - The technical content is correct and needed. 'legacy un-parametrised' is a project-wide term (ast_decl.kai, ast_ids.kai, a docs/lane note) for omitting protocol type arguments. It is misleading for Show, which has none, so at most this is a one-word edit and not a false comment.

- `stage2/compiler/pub_access_decl.kai:452-454` (needed) pa_scope only constructs PaScope { bound, refs }.
  - This is a positional constructor used by the seven arms of par_stmt, not a single-use forwarder. Inlining the `PaScope { bound:, refs: }` literal lengthens and re-wraps those arms, so there is little or no net gain.

- `stage2/compiler/tailgraph.kai:246-247` (needed) tg_text renames written_text. Its comment describes an 'early cut' that the function does not perform.
  - tg_text is the single listed reader of written_text in this file (tools/baselines/symid-written-readers/tailgraph.kai__tg_text, R=1), added by commit 6cd3d30d3 'one reader of written text'. The test-symid-names-static gate requires every written_text call to sit in a listed function, so inlining it would create unlisted readers in tg_index_names and tg_callee_name. The comment about the early cut records why reading text is legal here (before resolution).

- `stage2/compiler/trmc_self_call.kai:82-89` (uncertain) is_self_callee and tcrec_callee_is_self answer the same question with the same signature in one file.
  - The two are not equivalent. callee_fnid also accepts an EModCall callee, resolved through callee_id, while is_self_callee matches only ESym. For ESym they agree, since fnid_eq already checks sym_raw >= 0. I did not show that EModCall cannot reach perceus, borrow_infer or closure_spec, where a wider match would change RC decisions.

- `stage2/compiler/protos_impls.kai:304-309` (uncertain) VdvCx {ps, from} and HeadScope(ps, from) (lines 332-336) are two types holding the same scope-and-home pair.
  - The two types hold the same data and I found no reason for both. But HeadScope is a positional variant, so having protos_check use it would replace about 19 cx.ps/cx.from accesses with matches and cost more than it saves. The viable merge goes the other way (keep the record, drop HeadScope), which touches many signatures in the binser and derive modules for little gain.

- `stage2/compiler/refine_types.kai:42-46` (needed) row_labels is one more private copy of the RowExpr-to-labels accessor.
  - The bodies are identical, but the cited survivor cannot be reached: infer_row_scc imports infer_unify_rows, resolve_names, refine_types, so exporting it makes a cycle. parse_extern also reaches refine_types (via parse_types and resolve_env). No reachable pub version exists today. Consolidating would need a new pub(pkg) fn in a leaf module such as ast or ast_build, a refactor across all five copies.

- `stage2/compiler/refine_types.kai:93-103` (needed) The '_' arm of with_kids swallows TyParam, a constructor that kids() does return children for. Rebuilt children are dropped.
  - Nothing here can be removed: the '_' arm serves TyList, TyDim and TyRefine. The missing TyParam arm looks like a real gap, since with_kid returns k unchanged for TyParam and drops the rebuilt args. It needs an added arm, not deletion. I did not build a program that reaches it.

- `stage2/compiler/resolve_env.kai:213-218` (needed) The 'expression walker' section header heads only result types. The walker is in resolve.kai.
  - These types are the walker's results, and the text records why they carry both env and tree: resolved uses become ELocal/ESym so no later pass re-reads the spelling. That invariant is not in the #[doc] lines. At most the heading could be reworded.

- `stage2/compiler/native_prims.kai:5-6` (needed) The header says the C forwarders are in stage2/runtime.h under #ifdef KAI_LLVM.
  - The claim is refuted. runtime.h:102-103 includes llvm/llvm_bridge.h, which under #ifdef KAI_LLVM includes llvm_ctx.h and llvm_codegen.h. llvm_ctx.h calls itself a fragment of runtime.h. The grep for kai_llvm_ in runtime.h missed the include.

- `stage2/compiler/slot_take.kai:36-37` (needed) skt_opt is a one-line wrapper over map with a single caller.
  - Inlining at line 34 pushes that already near-100-column line well past the limit, so the formatter would wrap it into about four lines. There is no net saving, and the helper keeps the line readable.

- `stage2/compiler/spawn_capture.kai:40-40` (needed) The doc of check_thunk_captures says it 'Returns the diagnostics it rendered', but it only builds Diagnostic values; nothing is rendered.
  - The pub doc is mandatory. 'Returns the diagnostics it rendered' is loose wording: the function returns them without printing, and their message text is composed here (carrier_display, concat_all). It makes no false behavioural claim worth a change; 'built' would be a cosmetic rewording.

- `stage2/compiler/symid_dump.kai:169-171` (uncertain) sd_efns is a single-caller wrapper around one concat(map(...)).
  - Single caller, but the wrapper binds the FnIndex once as a parameter. Writing fnx_build(fns) inside the map lambda, as the claim's wording suggests, would rebuild it per element. Inlining is only safe with a `let fx` and a block body, which saves about two lines.

- `stage2/compiler/perceus_exit_drops.kai:666-685` (uncertain) ptd_wrap rebuilds by hand the bind-result, drop, read-result block that ppd_bind_then already builds. pcs_fed_kind (52-66) does it a third time with RsOpaque.
  - Not a drop-in: ppd_bind_then returns a nested block Expr, while ptd_wrap splices into the existing flat statement list, so the caller must destructure the result to keep the same AST. pcs_fed_kind uses the distinct RsOpaque slot and cannot share it. Much of the saving overlaps P178-10 (with_kind at 672-679).

- `stage2/compiler/perceus_linear.kai:177-179` (needed) Describes a removed pre-pass ('That pre-pass re-walked every arg at every call level').
  - It explains why the bare-callee path skips the mention pre-pass that _via performs, and warns that adding it re-walks every arg at every call level. That is a performance trap the code does not show; at most the tense of the last sentence changes.

- `stage2/compiler/perceus_linear.kai:1043-1043` (needed) contains_local is another copy of a LocalId membership test that exists many times in the compiler.
  - It is a one-liner. Reusing locals_have saves one line but costs an import of emit_shared_fv, an emit-layer module, into the perceus pass (no cycle, but net zero and worse layering). No neutral shared helper is among the listed copies.

- `stage2/compiler/pipe_fusion.kai:261-262` (needed) pipe_fusion_hoist_lambdas only forwards to hoist_lambdas_acc with empty accumulators.
  - It has two callers (lines 251 and 355), not just the recursion. It is the accumulator-seeding entry point; removing it pushes two empty lists into both sites for no real gain.

- `stage2/compiler/typed_cut.kai:300-350` (needed) TCFold, tcf_step and tcf_finish restate the accumulation that typecheck_program_loop does with nine separate parameters, so two folds must be kept in step.
  - The cited code is live and nothing in it can go: TCFold is the accumulator used by TCLoop, TcB, tcf_keep_toplevel, tcf_with_errors and the cut fold. typed_cut imports infer_program, so infer_program cannot call the cited keep_copy without a cycle. The duplication is real, but removing it means moving TCFold into infer_program or a third module and rewriting the nine-parameter loop.

- `stage2/gate-variants.txt:638-642` (needed) Three declared gates are invoked by no runner: test-perceus-borrowed-descent-pairs-native (638), test-string-inline-asan (641) and test-string-inline-native (642).
  - The observation is true: these three names are absent from test-registry.txt, the Makefiles and CI, and fixture-gate.sh is only invoked per target from the Makefile rule. The rows are real gates (inline-string cross-fiber, borrowed-descent RC bound, added deliberately in 1e989afbe and 64367673d), so the fix is to register them, not delete them.

- `stage2/gate-variants.txt:616-616` (needed) The test-trace-asan row hand-copies the TRACE_FIXTURES list, although its comment claims the whole trace suite comes along.
  - gate-variants.txt is plain data parsed by shell and cannot reference the make variable TRACE_FIXTURES, and the two lists match today. The drift risk is real, but there is nothing to remove without changing fixture-gate.sh; only the 'free at no extra maintenance cost' wording is wrong.

- `stage2/runtime/effects.h:350-351` (needed) NULL check on environ[i] for indices already counted as non-NULL.
  - The count and the reads are not atomic. Env handlers run on scheduler threads under M:N, so a concurrent unsetenv in another fiber can move the NULL terminator below `count`. This check then prevents strchr(NULL). From reading; the race was not reproduced.

- `stage2/runtime/effects.h:327-330` (uncertain) The String-to-env-name truncating copy is written three times (env_get, set_var, unset_var). One helper would also fix the truncation in one place (see P238-B2).
  - The three copies are identical and in one file, but each is only four lines. A helper returning nlen plus three calls costs about as much as it saves, so net removal is zero. It is only worth doing as part of the P238-B2 fix.

- `stage2/compiler/resolve_program.kai:114-121` (uncertain) `resolve_program_with` only calls `resolve_run` with `rs_on(tab, target)` and empty ops, for one caller, the selftest.
  - The only caller is rst_run (tree-wide grep). It is a small adapter rather than a pure forward: it uses tab twice and fixes ops to []. Inlining needs a let binding in the selftest, so the net saving is about 4 lines, not 8, and the gain is marginal.

- `stage2/runtime/sched_base.h:302-305` (needed) The comment about kai_main's stack budget sits above kai_stack_map_flags. The function it describes, kai_main_fiber_stack_size, is at line 498. Move it there.
  - The content is needed: it documents KAI_MAIN_STACK_SIZE and the build or env override, so nothing should be deleted. The claim that it is misplaced is correct: it sits above kai_stack_map_flags and should move to kai_main_fiber_stack_size.

- `stage2/compiler/parse_naming.kai:55-58` (uncertain) starts_upper is one of several identical copies of 'the name starts with an ASCII uppercase letter'.
  - The duplication is real, but the named survivor is a poor target. parse_naming has no imports at all and is imported by AST and inference modules. modules_homes pulls diag, module_table and more, so importing it would invert layering and may cycle (not checked transitively). It only works by first moving a shared helper into the leaf chars module, then importing that.

- `stage2/compiler/unbox.kai:524-675` (uncertain) nrab_expr and its helpers hand-write an expression walk that xp_positions/xp_stmt_positions already provide, and the copy has drifted from the unbox walk. Only EMatch arms and SLet patterns need special handling.
  - The walk is partly needed: SLet needs the rest/tail scope (let_scope), which per-statement positions do not give, and EMatch patterns need special handling. pub(pkg) let_scope (607-615) sits inside the range and unbox_pass.kai:414 uses it, so it must stay. The copies do not behave the same: xp_positions also visits ERegionBlk, SAssign and guards, which changes which binders are seeded raw under native codegen. I found no reason for the omissions, but the change needs fixture verification.

- `stage2/runtime/core_fileio.h:805-807` (needed) The comment says the shared stdin buffer serves every consumer before the fd is touched. The flat read_line (kai_core_read_line) bypasses it and reads through stdio.
  - The comment states the intended shared-buffer contract, and it names the handler's read_line and read_bytes. The flat read_line breaking it is a code defect (B1). Rewording the comment would record the bug as intended.

- `stage2/runtime/kdf.h:247-247` (needed) kai_kdf_none is byte for byte kai_ffi_none, and kai_kdf_some builds Some with the same expression as kai_ffi_some.
  - The expression is identical, but runtime.h includes kdf.h (line 82) well before ffi_marshal.h (line 97). Reaching kai_ffi_none needs a forward declaration or a move to an earlier fragment, which costs about what the one line saves. The same expression is also written inline in core_parse.h, core_ops_io.h and net_handlers.h. kai_kdf_some takes bytes and wipes them, so it is not a duplicate of kai_ffi_some.

- `stage2/compiler/unwind_pend.kai:474-479` (needed) unw_call_at and unw_pad_at only forward to unw_names_of with a constant kind, and each has one caller.
  - These name the magic kind numbers 0 and 3, in the same family as unw_exit_at, unw_assert_at and unw_handle_at. Inlining would put bare constants in callers far from the us_kind table.

- `stage2/compiler/util.kai:43-47` (needed) join_with and concat_all are pure renames of string_join and string_concat_all.
  - The header records these as deliberate terse aliases. concat_all matches about 1361 lines and join_with 93, so removal is a mass rename for 5 lines.

- `stage2/compiler/util.kai:119-125` (uncertain) list_is_empty duplicates stdlib core is_empty.
  - is_empty exists in both core.list and core.string. The installed kai resolves both by argument type, but inside the compiler package across about 145 call sites it was not built. Lane docs 203/227 record list_is_empty surviving because of a resolver gap.

- `stage2/compiler/refine_entail.kai:13-19` (needed) The ParamPred comment ends in a broken sentence: 'and lets / The alpha + operator + interval entailment rewrite self'.
  - The consumer named is right: pred_entailed_by_params is called at refinements.kai:101, inside preds_to_asserts (starting at line 79). The sentence is readable apart from a stray capital 'The', and it is true since the code rewrites self to the parameter name. It only needs a typo fix.

- `stage2/compiler/monomorph.kai:332-351` (uncertain) inst_loc_for is a one-call wrapper with one caller. inst_loc_loop is the same search as monomorph_growth.call_loc_loop without the substitution and with a 0:0 fallback.
  - Inlining the one-caller inst_loc_for wrapper is safe. The proposed merge with call_loc_loop is not equivalent as stated: subst_ty with an empty map is not the identity (monomorph_subst.kai:308-312 erases a UVar habitant on a Vec and re-collapses other dims), and the fallbacks differ. A shared loop would need care or an identity function parameter.

- `stage2/compiler/monomorph_discover.kai:809-814` (needed) The doc says 'rewrite_callsites_decl with an explicit SubstMap', but no rewrite_callsites_decl exists.
  - Only the function name in the first sentence is stale (should be a reword). The rest states which SubstMap pre-mono and per-spec callers pass and why, and pub(pkg) symbols carry #[doc].

- `stage2/compiler/monomorph_polys.kai:249-262` (needed) ty_to_typeexpr spells out the scalar type names that scalar_ty.scalar_ty_name already maps.
  - ty_to_typeexpr matches every Ty variant with no wildcard, so a new constructor is flagged here. Using scalar_ty_name (which returns Option) forces a wildcard or nested catch-all and loses that exhaustiveness check, for a saving of a few lines. Any and Nothing would need their own arms anyway.

- `stage2/test-registry.txt:104-104` (needed) The 'light' row for test-issue-1426-cross-module-derive-show-native is either a SKIP stub or a second run: the same target is already in native-gates-1.
  - 'make -C stage2 test' runs test-light-parallel, built from the light rows. The native-gates-1 pool runs only through test-native-gates-1, which 'test' does not call. On a machine with llvm-config this row is what runs the target under 'make test'. In an LLVM-free CI it is only a cheap SKIP. (test-fast lists it separately.)

- `stage2/test-registry.txt:238-238` (needed) The 'light' row for test-native-modular is either a SKIP stub or a second run: the same target is already in native-gates-1.
  - Same as P262-12: the light row is how 'make test' and tier1 run test-native-modular on an LLVM machine; native-gates-1 is not part of them.

- `stage2/test-registry.txt:55-55` (needed) test-effects-goldens-native is registered only in 'light', where a cc-only kaic2 makes it exit 0 with SKIP. The real run happens because tier1-native calls the script directly, so the row verifies nothing in CI.
  - It skips on a cc-only kaic2, but this light row is the only route by which local 'make test' runs the native effects goldens on an LLVM machine. CI calls the script directly, which does not cover local runs.

- `stage2/runtime/net_handlers.h:766-768` (needed) The Ok variant construction exists as _kai_net_ok, again inside _kai_unix_ok, and inline at 186, 263, 295, 345, 935, 1037, 1096 and 1141.
  - _kai_unix_ok is live (three callers) and also resumes the continuation, so it is not a copy of _kai_net_ok. It sits outside the DECL_ONLY guard where _kai_net_ok is not defined. The inline Ok constructions elsewhere do repeat, but nothing in this range can go.

- `stage2/runtime/types.h:251-258` (needed) A duplicate impl registration is overwritten silently, although the comment calls it a codegen bug.
  - Overwriting is the stated policy, and emit_shared_proto.kai (the PimplRow comment) says heterogeneous impls of one type collapse to the same (P,T) dispatch key, so duplicate keys can be emitted on purpose. Crashing or diagnosing here could break valid programs; the 'codegen bug' wording is what is imprecise. Checked by reading, not by running a program that registers a duplicate.

- `stage2/runtime/types.h:276-285` (uncertain) Both calloc results in kai_register_impls are used unchecked.
  - Nothing can be removed. The missing NULL check is real and other runtime allocations print 'out of memory' (mn_boot.h). It only matters on OOM at startup for a tiny table, so it is a small hardening item, not slop.

- `examples/effects/m8_5_nursery_join.kai:1-30` (needed) Same program as m8x_8_nursery_cap.kai (cap-form nursery, tasks returning 11 and 22, sum of two awaits printing 33). Only let-binding versus inline differs. Remove it together with its Make target.
  - Not the same program for the compiler. It writes `n.await(n.spawn(task1))`, a cap op nested in another cap op's argument, so the nursery cap rewrite must recurse into args. m8x_8_nursery_cap only uses let-bound spawns and would not fail on that breakage. A grep for `await(x.spawn(` in all .kai files finds no other cap-form nested use. The inline form also changes spawn/await ordering.

- `examples/effects/mn_reactor_io_cpu_mix.kai:1-78` (uncertain) CPU workers plus timer-wheel sleepers summed in one nursery. mn_park_resume_steal.kai runs the same shape with more of each (8 CPU and 12 I/O fibers parking 4 times, against 4, 4 and 3).
  - The shape is the same as mn_park_resume_steal (identical helpers, fewer fibers), and no assertion is unique to it. It is still the REPRO in tools/mn-debug.sh, sits in the wasm parity baseline and FIXTURES, and was the F2 reactor handback guard. With 4 sleepers against 4 threads it hits different interleavings, so I cannot show the other fixture fails under the same race. Removal needs mn-debug.sh repointed.

- `examples/effects/mn_fiber_free_race.kai:40-44` (needed) The description of wave() is stranded above sleeper(), fused with sleeper's own comment. Move it to wave or drop it.
  - The comment is misplaced, not false: it describes wave(), including release by the nursery join walk. Move it above wave rather than delete.

- `examples/cache/wrapper_backend_hit_stats.sh:66-77` (needed) Inline native-capability probe that re-implements tools/kaic2-native-capable.sh.
  - The copies behave differently. The inline probe skips only on the C-only sentinel (still emitted by llvm_stubs.h), so a broken native emit on a capable kaic2 runs the assertion and fails. tools/kaic2-native-capable.sh returns false on any failure, so swapping it in would turn that breakage into a silent SKIP, the same masking as P284-4. Sibling nmodular_* scripts use this same stricter form.

- `examples/cache/typedc_real_literal_exact.sh:23-30` (needed) The same inline native-capability probe again.
  - Same as P284-3: the shared script would skip the native leg on any emit failure, while the inline sentinel check fails loudly. Not a behaviour-preserving replacement.

- `examples/editions/edition_tongariki_pipe/main.kai:1-18` (needed) Claims the user-type pipe walk is gated off under tongariki, but the program only pipes over a list.
  - The fixture is the positive half its header states: list pipes keep working under tongariki, and it fails if they do not. The gating-off half is covered by edition_cache_invalidation/check.sh lines 106-113.

- `demos/tcp_concurrent/main.kai:53-87` (uncertain) Server and client discard the received bytes, so the payload the comments promise (send P, expect K) is never checked.
  - The bytes are indeed discarded. The demo's stated oracle is progress without deadlock, and payload content is checked by demos/net_tcp_localhost (check_payload on length and first byte) and examples/effects/net_tcp_bytes. Nothing to remove.

- `demos/vs/Makefile:34-79` (uncertain) The verify recipe and summary table are a drifted copy of demos/Makefile, without its edition flag, run time bound, empty stdin redirect or main.env handling.
  - It is a drifted copy, but the copies do not behave the same (edition flag, time bound, stdin, main.env). demos/Makefile cannot currently run vs/ targets because it only creates build/, not build/vs/. demos/vs/README.md documents 'make -C demos/vs verify' as a standalone Makefile. Consolidating needs a refactor, not a deletion.

- `demos/vs/python/main.kai:50-50` (uncertain) Trailing comment '# impl Show for Int' on an interpolation adds nothing about the demo.
  - It points at an implicit dispatch that the code does not show, added by the rewrite to demonstrate protocols (d1e909c1e). It is terse and of little value, but not a plain restatement.

- `Makefile:347-348` (needed) Root test-prune-differential is a second copy of the registered stage2 target.
  - docs/build-system.md:343 tells users `make test-prune-differential` runs the subset, and the comment at line 343 names it. It is run from the repo root, and the root Makefile has no rule forwarding to stage2, so removing it breaks the documented command.

- `.github/workflows/linux-aarch64.yml:309-321` (uncertain) Another copy of the daily-failure issue filing block.
  - The duplication is real, but the notify job has no checkout and its job-level `permissions` grant only issues: write. Calling a shared script needs a checkout plus contents: read, and adds a failure point to the failure notifier. The net saving is small.

- `.github/workflows/main-full-notify.yml:37-48` (uncertain) Another copy of the daily-failure issue filing block.
  - The workflow has `permissions: {}`, job-level issues: write only and no checkout, and its header says it watches the run from outside. Sharing the block means adding contents: read and a checkout. It already differs by passing the prefix through env.

- `.github/workflows/tier1-native.yml:670-671` (uncertain) The native reference-count budget step never compares anything: it always takes the no-baseline path and exits 0. Commit tools/rc-budget-baseline-native.txt, or drop the step.
  - The missing comparison is real: tools/rc-budget-baseline-native.txt has no history. The step still fails if a shape does not build natively or prints no counters. Commit 7b1f0b5a5 added it on purpose so CI prints the counts that seed the baseline. Seeding the baseline is the right fix; dropping the step is not justified.

- `.github/workflows/tier1-native.yml:785-844` (uncertain) pkg-cost-ab-base rebuilds the native chain with the same toolchain, fingerprint, boot, cache, restore, build and touch steps as build-native. The base-commit pick at 785-795 is also repeated at 884-894.
  - The job detaches to the base commit before the chain steps, so a local composite action would be read from the base tree: absent on the PR that introduces it, then one revision behind. The steps also differ from build-native (object key uses the base sha, no save, no log filter, no P2 assert, other cache id). Only the base-pick script, which runs before the detach and repeats at 884-894, is cleanly shareable.

- `.github/workflows/tier1-native.yml:118-182` (uncertain) Four path-scope steps repeat the same preamble (non-PR shortcut, git diff of base and head, grep -qE, echo run=). One tools script taking the regex would replace it.
  - The preambles do repeat, but tools/audit-golden-wiring.py (workflow_filters) finds the path filters by matching inline grep -E '...' text in .github/workflows and fails when an alternative matches no tracked file. Moving the regex into a script argument would silently drop that check unless the audit changes too. Non-PR values and the pkgcost fork condition also differ per step.

- `.github/workflows/tier1-native.yml:554-753` (uncertain) Step names carry issue numbers: #1234, #1238, #1641, #747 and #1636. Drop the numbers and keep the descriptions.
  - These are step names, not comments, and the CLAUDE.md rule is about comments. 747 is also part of the make target name test-perceus-747-native-real-slot-uaf. No tool keys off the step names, so dropping the numbers is harmless but cosmetic.

- `stage2/runtime/harness.h:458-462` (needed) The 'Runtime-aware assert: called from every emitted assert' comment is orphaned above kai_test_running. The function it describes, kai_assert_check, is at line 485. It should move there.
  - The text is accurate about kai_assert_check (test-mode longjmp versus panic). It is only misplaced, so move it above the function near line 485 rather than delete it.

- `stage2/runtime/heap.h:365-367` (needed) The #ifndef override around KAI_CELL_POOL_TRIM_MIN is never used.
  - Added on purpose in 33e033eca, whose message says KAI_CELL_POOL_TRIM_MIN 'becomes overridable so a build can switch the trim off'. It is a manual knob for proving the trim gate fails without trimming, even though no script sets it.

- `stage2/runtime/heap.h:971-974` (needed) 'One region stack per process' is false: it is one per thread. Only the sharing across translation units is true.
  - The comment carries the trap that push and pop in different TUs must share one stack. Only 'per process' is wrong; change it to 'per thread' rather than delete.

- `examples/effects/stream_early_stop.kai:1-17` (uncertain) Claims the producer is driven exactly three times and then stops, but only count=3 is checked.
  - This file checks only count=3, so the claim is right about it. The header is also wrong: 10 is filtered, so four yields are needed for three elements. But stream_laziness_order.out.expected ('take stops the producer', and map/filter/take) runs under the effects goldens and fails if take stops unwinding the producer, so there is no repo-level coverage hole. The fixture itself stays.

- `examples/cache/nmodular_readonly_cache.sh:73-77` (needed) `a read-only cache recompiled C` can never be observed. The second build is the same command with the same output name and hits the binary memo kept under the core cache, so nothing consults the native or runtime object caches.
  - Refuted by running. A loose file's memo sits under KAI_CORE_CACHE_DIR/<tid>/loose/<hash>/bins, which the fixture locks. kept/restore requires cli_sys.touch of the entry's meta, which fails on an immutable or foreign-owned file, so the second build misses the memo and compiles. The locked second build ran a cc link (a memo hit runs none). With the runtime object deleted before locking, it logged one ' -c ' line, so the gate can fail.

- `examples/cache/typedc_cut_wide_package.sh:1-107` (needed) Same properties as typedc_cut_active_byte_identical (cold == warm == plain, one new blob per body edit), only with 10 modules. The quadratic regression it is named for is, by its own header, not detected.
  - Not redundant. It edits m5, which has six or four later modules (m6-m9) folded after it, and requires exactly one new blob. active_byte_identical and shared_core_dir only edit the last module b, so body edits leaking into later modules' inherited keys would pass them. It also exports types. bare_call_hits and iface_hash_gates do not count blobs after a body edit.

- `examples/modules-qualified/interp_const_scope/main.kai:25-26` (uncertain) Binds `rate` beside const `RATE`, so no shadowing of the const is exercised and the print is just a local read.
  - No const is shadowed, but shadowing cannot be expressed (binder and const casing are enforced), and this header claims none. The lines are a control that a local read inside an interpolation still resolves in a module with colliding consts. I did not establish that another test covers that in this context.

- `examples/runtime/deep_chain_call.kai:1-1852` (uncertain) The fixture is two mechanical 200-level call chains stored as 1,852 lines / 412,927 bytes, almost all indentation. The catalog fit is loose (repeated identical blocks). The fix is to emit it from a small generator, or to restore the compact 11-line form and list it in tests/fmt_tree_exempt.txt. The test itself is live and should stay.
  - The test is needed: DEEP_CHAIN_FIXTURES (stage2/Makefile:2703) names it for both test-deep-chains and the native variant. The tested property (C nesting of a 200-deep call chain) depends on the AST, not on the layout, and I found nothing that reads the indentation or line numbers. The one thing holding the expanded form is test-fmt-tree (tests/fmt_tree.sh), which requires every tracked .kai under examples/ to be fmt output. e4b705070 did that deliberately and expanded the sibling deep_value_* fixtures the same way.

Restoring the compact form plus an exempt entry would pass mechanically, since an unformatted exempt file is not reported stale. It would still sit outside the categories the exempt list declares (sources fmt refuses, and diagnostics that quote source spelling), and fmt accepts this file.

The generator route has a precedent in tools/deep-match-fixture.sh, although that one exists because formatter cost is exponential in match nesting, not because of size. It needs a script, the expected output moved, and printf lines in two Makefile targets, so net removal is about 1825. It would also drop this 200-deep chain from the fmt sweeps over examples/. examples/runtime is not in the default corpus of tools/lib/corpus.sh.

Searched: grep for deep_chain across the tree, both Makefile targets, fmt_tree.sh, the exempt list history, corpus.sh, and git log -S. Removing the bulk is feasible but is a formatting-policy choice for the maintainer, not dead code.

- `examples/runtime/deep_chain_call.kai:1-1852` (uncertain) Checked-in 1852-line, 413 KB fixture that is two hand-expanded repetitions (a 200-deep h(f(1), ...) chain and a 200-deep t(s("x"), ...) chain), almost all of it indentation. It could be generated at test time, as deep_value_match already is. The catalog type is approximate: the test itself is valid and must be kept, only its stored form is bulk.
  - The test is needed; the 1852-line stored form is a trade-off, not dead code. I read both Makefile loops (stage2/Makefile test-deep-chains and test-deep-chains-native), test-registry.txt, the git log, fmt_tree.sh and its exempt list, corpus.sh and prune-differential.sh, and grepped the tree for the name and for examples/ walkers. No in-repo consumer depends on the expanded text itself.

Reasons for the current form: test-fmt-tree requires every tracked examples/*.kai to be `kai fmt` output, and e4b705070 expanded the original compact 11-line case for that reason. So it cannot simply be re-compacted in place without an exempt entry.

Moving it to build/deep-gen would keep both deep-chain gates, since both loops already fall back to $gen (the .out.expected must be generated too). It would drop the file from the walks over all of examples/: fmt_tree, fmt_property.sh (AST preservation and idempotence over a 200-deep nested call), field-types-gate.sh and the nightly prune-differential corpus. binop and pipe cover deep chains under fmt, but not this nested-call layout. The deep_value_match precedent was justified by exponential formatter cost, which does not apply here.

An alternative with less machinery is to restore the compact 11-line source and add one line to tests/fmt_tree_exempt.txt. That stretches the list's stated purpose, and fmt_property would still sweep the file.

- `benchmarks/ghc/rb_tree.kai:1-124` (needed) Copy of examples/perceus/rb_tree.kai inside the GHC benchmark. Its header even names the examples/ path.
  - `diff -w` against examples/perceus shows layout-only differences. But bench.sh cds into benchmarks/ghc and measures `kai build`, and `kai build --path` is rejected as an unknown flag (ran it), so examples/perceus is out of reach. A cp step in bench.sh or a symlink would be the only alternative.

- `benchmarks/string-builder/sb_builder.kai:1-18` (uncertain) run.sh never uses this file. It generates the same program from a heredoc. The file also imports core.list without needing it.
  - run.sh generates this program from a heredoc, and no gate or script runs the file (grep; benchmarks is not in corpus.sh or fmt_tree). But the README lists it as one of the two programs and quotes N=200000, outside the run.sh sweep. The hardcoded N is 50000. Removal needs a README rewrite.

- `benchmarks/string-builder/sb_naive.kai:1-16` (uncertain) run.sh never uses this file. The naive program is generated from a heredoc.
  - Unused by run.sh, but the README lists it and it is the only file matching the N=50000 memory claim. Ran it with KAI_MAX_HEAP=2g and it finished in 0.27 s (len=200000), so the README's 4 GiB abort claim is stale and the file's value as its reproducer is doubtful.

- `benchmarks/rb-tree/rbbench.kk:23-26` (needed) fold is defined and never called. It was carried over from the upstream Koka benchmark.
  - fold is uncalled (run.sh only seds `val n`). However, both the file header and the README state the source is rbtree-ck.kk verbatim apart from two listed changes, and keeping the upstream helper keeps that provenance claim true. This is a weak defence: fold is not part of insert or balance.

- `demos/9d9l/Makefile:35-83` (uncertain) The verify loop, status table and single-demo target copy demos/Makefile. The copy has drifted: no --edition, no time bound, no main.env, no stdin redirect.
  - The loop is duplicated, and demos/vs/Makefile looks like a third copy. The copies do not behave alike: no --edition (so kaic2 defaults to tongariki), no time bound, no main.env, no stdin redirect. The `make -C demos/9d9l` targets are documented in its README. demos/Makefile cannot be included as is because of its relative paths and no-regression target, so consolidation is a refactor that changes behaviour.

- `demos/quicksort/main.kai:15-29` (needed) The demo test blocks are never executed. The same holds for demos/factorials/main.kai lines 16-24 and demos/euler1/main.kai lines 10-13.
  - The observation is right: no target runs `kai test` over demos/. The blocks are still valid user-runnable demo content: ran kai test on copies, quicksort 4/4, factorials 2/2, euler1 1/1 pass. Run them rather than delete them.

- `demos/poker_dealer/main.kai:44-209` (needed) The classifier and hand comparison are copied from demos/poker/main.kai. The copy also has a no-op `let _ = [g2, g3, g4, g5]` at line 143.
  - The survivor demos/poker/main.kai has its own main and no pub symbols, and demos/Makefile passes only --path ../stdlib. Each demo is a standalone program, so sharing needs a new module and harness path changes. The `let _ = [g2, g3, g4, g5]` at line 143 is still removable by itself.

- `examples/refinements/requires_method_literal.kai:1-12` (uncertain) The header says the literal reaches the contract through a method call, but the body only uses `div(10, 2)` and `10 |> div(2)`. That is the same direct-plus-pipe rejection as requires_pipe_literal, with `b > 5` in place of `b != 0`. Delete it with its .err.expected.
  - The method-call premise is dead: 432c4f0d5 rewrote 10.div(2) to 10 |> div(2). There is a thin defence against calling it a plain copy of requires_pipe_literal. Among the `literal args violate` goldens found, it is the only requires rejection where a nonzero literal fails a nonzero bound (2 against b > 5); the others compare with 0. It complements requires_pipe_discharged, which passes 6 against the same bound. `>` rejection itself is pinned elsewhere (requires_brace_body_violation, negative/refinements/requires_literal_arg), and a nonzero Real bound is rejected on the refinement-binding path. Only a contrived breakage (bound read as 0 in requires) would be caught by this file alone. Rewriting the header is safer than deleting. No fixture name appears in a Makefile, tools or CI list; test-violations globs the directory.

- `examples/namespace-collisions/handler_nested_escape_rejected/main.kai:1-17` (uncertain) The header says eb.run() escapes, but the golden never says which Emit is unhandled.
  - The golden is coarse; the compiler prints 'effect not handled: eb.Emit', which could be pinned. But the main regression (merging the homonyms and accepting the program) still fails the neg axis; a rejection naming ea.Emit would need a stranger breakage. Nothing to delete.

- `examples/namespace-collisions/layout_be_vs_le_rejected/main.kai:1-6` (uncertain) The fixture is about byte order but only greps 'type mismatch'.
  - If byte order were ignored the program would compile and the neg axis would fail, so the core property is tested. Tightening is possible, but the diagnostic prints Int<be> and Int<le>, not the U16 forms the claim suggests.

- `examples/kir/real_int_conv_raw.kai:5-24` (uncertain) `edge` (a bare real_to_int) and the NaN, infinity and overflow calls in main are not checked by this gate. Add edge to the .kir.fns list; the runtime values are exercised by the identical copy under examples/numeric.
  - edge is indeed absent from .kir.fns. The benefit of adding it is marginal: trunc_raw already pins the real_to_int lowering, main and edge are still dumped by the determinism checks, and runtime edge values run via examples/numeric/FIXTURES (C backend only). The copy is byte-identical, so nothing should be removed.

- `examples/library_mode/def_at_imports.kai:1-10` (needed) The golden records a definition location that does not exist: the querying file's path with the imported module's line and column. The limitation is documented, but the gate locks in the wrong answer.
  - It is the only def probe across modules found (dedicated root Makefile step with --path). It pins that resolution reaches helper_mod's line and column. The wrong `file` is a documented v1 limitation (docs/library-mode.md), so the golden records current behaviour and must change only with a compiler fix.

- `examples/library_mode/diags_t1_type_mismatch.kai:8-8` (needed) The golden freezes an unresolved inference variable in a user-facing note.
  - The golden mirrors the compiler's actual diagnostic, and `?tN` appears in several other diagnostic goldens (negative, sugars, effects). It cannot change without changing compiler output; this is a diagnostics UX matter, not test slop. Line 8 is the program under test.

- `examples/fiber-stack/toml_dotted_header.kai:11-17` (needed) The comment says a header of N segments nests N tables, but large() only counts top-level entries.
  - The claimed breakage is caught. small() in the same fixture prints the full a.b.c and a.d nesting, so truncating a dotted path changes the golden. Truncating large() would give [k0] then [[k0]], which the decoder rejects (ran it: None), so it prints 0, not 1. large() is there to exercise stack depth.

- `examples/multi-module/home-tu-partition/lib/widget.kai:1-8` (needed) The header and the #[doc] on wrap say its spec homes to widget.c. Specs home to the root TU.
  - The stated falsity is refuted. A test generic in a user module emitted spin__mono__Int/String in mathx.c, so specs do home to the defining module. #[doc] is required on both pub fns. Residual: the stem is lib_widget, and both fns are inlined in this program.

- `examples/multi-module/issue-963-cross-module-mono/boxer.kai:1-16` (uncertain) Says each spec must be emitted in the defining module's boxer.c with its prototype in kai_decls.h. Specs are emitted in the root TU and headers are per-TU kai_decls_<stem>.h. Also carries issue narration.
  - The home rule it states holds (specs land in the defining module's TU in c-modular and native-modular), so the 9-line cut is unjustified. Residual defects: the header is kai_decls_<stem>.h, not a shared kai_decls.h, there is an issue label, and box/pick are now inlined so this fixture emits no spec symbol. It needs a small rewrite. The fixture itself is in MODULAR_FIXTURES.

- `examples/multi-module/issue-989-native-modular/mathx.kai:1-5` (needed) Says specs are 'homed to THIS module's object' and resolved externally by the consumer. Specs have no home TU and go to the root object.
  - Refuted by experiment with installed 0.210.2 (matches VERSION): native-modular puts T _kaiu_mathx__spin__mono__* in the module object, U in the root. The emit_native_term comment and efcfb2aab predate or do not describe this. Residual: total is not generic and pick is inlined here.

- `examples/multi-module/issue-989-native-modular/main.kai:1-13` (needed) Says mathx generics are 'homed to mathx's object' and carries '#989 under Model A' plan labels.
  - 'Homed to mathx's object' is the real behaviour for non-inlined specs (same experiment as P307-19), and the axis list explains why test-native-modular has this shape. Only the '(#989 under Model A)' parenthetical is narration, an in-line edit with no line removed.

- `examples/negative/mutable/mutable_param_write_pure_row.kai:1-16` (uncertain) A pub fn with a pure row calling Mutable.array_set on a param Array repeats pub_effect/pub_fn_mutable_unannotated.
  - The cited keep_copy is not equivalent: it also calls Mutable.array_get on the param, which alone raises 'effect not handled: Mutable' (ran it), so it cannot detect a lost write demand. Qualified Mutable.array_set is still covered write-only through a field by mutable_through_field, and direct-param writes by raw_array_set_no_row (bare spelling). Only the combination of qualified write and direct param is unique.

- `examples/negative/patterns/underscore_as_call_arg.kai:1-4` (uncertain) Describes what accepting `_` used to do.
  - The 'silently received 0' text is phrased as history but is the trap that explains why the rejection matters. Better reworded in the present than cut.

- `examples/negative/patterns/underscore_as_let_value.kai:1-3` (uncertain) Describes the old unification of `_`.
  - The past-tense clause also explains the zero-value trap; the `_x` versus `_` note is useful. Mostly a rewording.

- `examples/namespace-collisions/ortho_region_ctor/main.kai:1-8` (needed) A single-home constructor built inside a region, with no homonym. ortho_region_ctor_two_modules does the same construction and match inside a region, plus a second home.
  - Matrix row 207 lists only this and the two_modules fixture. Thin count 72 equals baseline 72, so removal makes the cell thin (73) and fails test-namespace-matrix, a FAST_GATES target. It is also a different arrangement: one home with an uncontested single-variant ctor, against contested homonyms in two_modules.

- `examples/namespace-collisions/ortho_region_ctor/qa.kai:1-5` (needed) Module of the redundant ortho_region_ctor fixture.
  - Module of the P313-13 fixture, which the two-fixture ratchet and the uncontested-ctor arrangement keep.

- `examples/namespace-collisions/protocol_laws_homonym/main.kai:1-4` (needed) The fixture is filed as the protocol 'laws' cell, but neither `Mapper` protocol declares a law or uses an axiom, and no `check` axis runs. Law handling across homonym protocols is not exercised.
  - The fixture pins dispatch across homonym protocols (6 q!), which is its real value. Law keying across homonym protocols is covered by protocol_laws_cross_exempt (row 272, check axis, '6/6 checks passed', 0 checks if keyed by bare name). The claimed gap is therefore covered elsewhere; only the 'laws' row label is loose.

- `examples/namespace-collisions/test_name_homonym/ta.kai:3-5` (needed) The same-label `test` blocks in ta and tb are never executed or emitted as tests. The fixture only builds main normally, so a test-symbol collision or a wrong body under the shared label goes unseen. Add the testsym or `kai test` path.
  - The proposed remedy does not work: with the installed kai, 'kai test' on this fixture reports 0/0 because only the root file's tests run (10735f7c1: each file is the root of its own runner). So ta and tb tests cannot collide under a shared runner. The plain build still checks that two imported modules with the same test label compile and link.

- `examples/perceus/region_return_value.kai:4-8` (uncertain) 'Under the v1 policy' and 'deferred TyBranded follow-up' plan narration.
  - It is plan narration, but docs/benchmarks/region-120-2026-05-31.md:144-146 sends readers to region_return_value.kai for the deferred TyBranded follow-up. Removing it leaves that pointer dangling unless the doc is edited too.

- `examples/runtime/deep_value_list.kai:512-512` (needed) The fixture nests a list 254 deep around "x" but prints only length(l) of the outermost list (expected output: 1). Nothing reads the inner levels or the innermost value. Strengthen it by walking down to the innermost element, or by printing the whole value, so that it checks the outlined levels.
  - The claim's fact is true: only length(l)=1 is read. But the fixture's contract (stage2/Makefile comment above DEEP_CHAIN_FIXTURES) is that nesting at the parser's limit emits C within clang's 256 brackets, then compiles and runs on both backends. The print only keeps the value live, and a compile, link or crash regression still fails it. The premise about 'outlined levels' is stale. Commit 093013423 added deep_hoist/deep_outline and this fixture, and b904d4687 (#3276) deleted the AST-to-C lowering with deep_hoist; the C backend now prints from KIR. A grep for 'outlin' in stage2 found only an unrelated file (driver_lib_query.kai), and grepping two kir_c files showed no depth-specific list path. That is a limited search, not a full read of the KIR lowering. So wrong inner values would come from general list-literal lowering, not something special to this depth. Printing the whole value is expensive: in scratch with installed kai 0.210.2, a copy printing "#{l}" took about 36-39 s to build on each of the C and native backends, against under 1 s for the original on C. A cheaper walk would need about 254 typed head unwraps, since each level has a different type, to guard a path with no known depth-specific behaviour. Sibling deep_value_tuple also prints only the outer field (t.fst). I did not find another test that checks inner values at this depth.

- `examples/packages/native_shim/check.sh:33-39` (uncertain) The kai_in helper (set +e, run in dir, capture .out/.err/status) is copied in three check scripts.
  - The three kai_in bodies are identical. The named survivor cannot be sourced, because sourcing native_libdirs/check.sh runs that whole test. Saving needs a new shared helper file, and there is no such convention for package check scripts. The net gain is small.

- `examples/packages/spawn_by_types/check.sh:20-24` (uncertain) Hand-rolled native capability probe (build an empty main with --backend=native) instead of tools/kaic2-native-capable.sh; also repeated in spawn_in_fiber/check.sh:24-28 and native_libdirs/check.sh:48-50.
  - The probes are not equivalent. The hand-rolled one tests a bin/kai native build including link; kaic2-native-capable.sh tests only object emission by stage2/kaic2. On a host that emits but cannot link, the swap changes skip into failure. test-packages.sh itself uses both forms. The replacement is 4 lines against 5.

- `examples/runtime/nest_limit_256.kai:3256-3512` (uncertain) d_paren no longer reaches the nesting limit its header claims ('Each form nested as deep as the parser accepts: 256 levels'). The tree-wide kai fmt commit e4b705070 dropped the redundant outermost parentheses, turning `= (1 + (1 + ...` into `= 1 + (1 + ...`, so the parenthesis form is now one level short. Restore the level, for example with a shape fmt keeps, or protect the fixture from reformatting.
  - Nothing here can be removed: nest_limit_256 runs in DEEP_CHAIN_FIXTURES (stage2/Makefile test-deep-chains). The narrow fact holds, checked by running installed kai 0.210.2 on scratch copies: the current d_paren accepts one extra paren pair and rejects two, while the d32e6fe9d original rejects one extra pair. So d_paren is one level short of its header claim. It came from the tree-wide fmt commit e4b705070, and the fixture is not in tests/fmt_tree_exempt.txt although the nest_edge_* negatives are. I found no sign the shorter shape is intentional. The claimed consequence is overstated. Parens have no counter of their own: grouping and nested tuples both go through parse_paren_or_lambda, parse_grouped_expr and parse_arg_expr, and the depth check is the shared `p.depth >= nest_max()`. In the same fixture, d_tuple, d_list, d_call, d_let, d_block and d_lamval are still at the edge (one extra wrap is rejected). A shared off-by-one that rejected the last level would therefore still turn the fixture red; only a regression specific to plain grouping parens would slip through. Restoring the level is optional fidelity to the header, not a meaningful loss of coverage.

- `examples/perceus/match_backtrack_unify.kai:69-78` (uncertain) The two test blocks are never executed.
  - No gate runs them (no '# fixture: test' line). The installed kai shows they pass under kai test, and a plain kai build still type-checks them: a deliberate type error in a test body failed the build. So they add some inference coverage to this typer canary; wiring them in beats deleting.

- `examples/perceus/native_unop_locals_shadow.kai:36-42` (uncertain) No .out.expected although the output is deterministic and annotated line by line.
  - There is no golden, but the header states parity with C is the intended oracle and both guarded bugs were native-only. A golden would add protection against shared front-end errors; nothing is removable.

- `examples/perceus/nested_pattern_reuse_balance.kai:105-112` (needed) The fixture for nested-pattern reuse firing only prints the node count.
  - The node count matches the stated bug (a double-used token drops a subtree) and the file also runs under ASAN with no cell pool. Reuse firing on nested rotations is gated elsewhere by test-perceus-1053-nested-rotation-reuse (native alloc_total bound). Only the gate's OK message overstates what it checks.

- `examples/negative/annotation_positions/record_literal_field.kai:1-8` (needed) Differs from record_field_decl.kai only by `: Holder` on the let; both fail on the same record-field check with the same needle.
  - The annotated let takes a different typer path: check_expr_against sends ERecordLit to synth_record_lit with the expected type (infer_synth.kai:75), while the unannotated one passes TyAny (:650). The suite was added as one fixture per annotation position (commit a93cbed4c). Not confirmed by mutation.

- `examples/effects/m12_7_axiom_basic.kai:16-19` (needed) No golden for deterministic output.
  - The stated oracle is that the axiom signature type-checks and builds; backend parity fails when the C oracle build fails (test-backend-parity.sh:363). A golden for a constant print adds nothing to that purpose.

- `examples/effects/m7b_alias_no_capture.kai:19-26` (needed) No golden; the loop's printed 1,2,3 is never compared with an expected value.
  - The purpose (see header) is that the lambda does not capture the alias, which was a C compile error. Parity fails if the C oracle build fails, so the stated oracle is covered without a golden.

- `examples/effects/m7d_27_multi_arg_match.kai:14-18` (needed) Multi-arg match result is printed but never compared with the expected count.
  - examples/match/multi_arg_basic.kai and multi_arg_arm_lowered_once.kai have goldens for the multi-arg desugar (binders, guards, interleaving), so a wrong column binding fails there. A golden here would be optional.

- `examples/effects/m7e_24_main_row_inferred.kai:5-8` (needed) No golden for deterministic output.
  - Inferred main row with printing is covered by many fixtures that have .out.expected (about 70 `fn main() {` files with goldens, e.g. effects/cell_perform_ids.kai).

- `examples/effects/m7a_7_default_random.kai:6-15` (needed) Prints a deterministic `ok` but has no golden and no make target.
  - Random.int_range bounds are asserted by examples/random_range/int_range_inclusive.kai with a golden and FIXTURES manifest. This file is a backend-parity program for the default handler.

- `examples/effects/m7b_2b_mutable_intercept.kai:9-26` (needed) Claims a user handler intercepts Mutable, but clauses delegate unchanged, so bypassing the handler gives the same n == 3.
  - Interception is discriminated by mutable_user_handler_over_default.kai, which has its own make target and reads the next slot. This file covers the per-op generic clauses for all five Mutable ops in one handler.

- `examples/negative/type_invariants/cyclic_type_alias.err.expected:1-1` (uncertain) The golden records `cyclic effect alias` for a cycle between two plain type aliases. It freezes a wrong diagnostic (see P322-B5).
  - The golden matches what the compiler prints and is the pin for rejecting a cycle of bare aliases; `type A = B` is ambiguous between type and effect alias in this form. The wording is misleading (B5), so the golden should change only together with a compiler fix. Nothing to remove.

- `examples/negative/unions/union_component_is_record_type.kai:1-10` (needed) The whole fixture is contained verbatim in unresolved_arm_no_cascade.kai and pins the same message.
  - Not an equivalent oracle. Here the Red diagnostic is the only error, so it alone must make the build fail. In unresolved_arm_no_cascade the Shade error forces a nonzero exit by itself, so a Red diagnostic downgraded to non-fatal would still pass there.

- `examples/negative/stage1_rejections/effect_decl.kai:1-9` (needed) The four stage1_rejections fixtures run twice with the same kaic1 binary: in test-negative and in test-stage1-rejections.
  - Execution overlaps, but the gates differ. test-stage1-rejections is a tier0 gate (KAIC2_GATES_REST), needs only kaic1 and fails a .kai with no golden. test-negative runs in tier1, needs kaic2 and iterates over goldens, so it misses that case.

- `examples/packages/default_inherit_cycle/check.sh:6-24` (uncertain) The prune by backend loop is the same as in default_inherit_lib/check.sh apart from the fixture name. One script taking the directory would serve both.
  - The loops behave the same. But every fixture owns a self-contained check.sh and run_check_script passes no arguments, so sharing needs a parameterised script plus a wrapper, and the net gain is small. The two fixtures test different shapes and both must still run.

- `examples/perceus/variant_projkind_read_1160.kai:48-48` (needed) The Real slot reads are checked only as 3.9 < sum < 4.1, although the sum is exactly 4.0.
  - The addends are 0.5, 1.25 and 2.25, so a dropped or mis-read slot moves the sum by at least 0.5 and fails the 3.9-4.1 window. Printing the exact sum would be tidier but catches no realistic extra failure.

- `examples/perceus/test_body_full_rewrite.kai:30-42` (uncertain) The bench block never executes. The fixture is only run through `kai test`.
  - The bench body is never run by any gate. But kai test does check it: an undefined name inside the bench block made it exit 1. It was added with the commit giving test and bench bodies the full Perceus rewrite, so it may be the only in-place-update shape in a bench body. I did not confirm that test mode runs Perceus or emit on it. test-bench covers other bench fixtures.

- `examples/perceus/trap_mid_derived_binserialize.kai:1-48` (needed) Deterministic output 'trapped workers: 30' has no golden and no explicit check.
  - The stated claim is retention, pinned exactly by rc-leak 65:5 and growth 60:0. The printed count is n by construction once every receive returns, and a lost message would hang into TIMEOUT, so a golden adds little.

- `examples/perceus/trap_mid_derived_json_decode.kai:1-54` (needed) No golden for a deterministic output.
  - Retention claim pinned by rc-leak 791:11 and growth 780:0. Output is constant by construction of supervise.

- `examples/perceus/trap_mid_derived_json_encode.kai:1-49` (needed) No golden for a deterministic output.
  - Retention claim pinned by rc-leak 428:8 and growth 420:0. Output is constant by construction.

- `examples/perceus/trap_mid_set_literal.kai:1-65` (needed) No golden for a deterministic output.
  - Retention claim pinned by rc-leak 367:7 and growth 360:0. Output is constant by construction.

- `examples/perceus/trap_ref_vec_take.kai:1-36` (needed) No golden for a deterministic output.
  - Retention claim pinned by rc-leak 14:4 and growth 10:0. Output is constant by construction.

- `examples/perceus/trap_vec_lent_read.kai:1-47` (needed) No golden for a deterministic output.
  - Retention claim pinned by rc-leak 79:4 and growth 75:0. Output is constant by construction.

- `examples/shadowing/user_tree_does_not_collide_with_private_stdlib_tree.kai:1-26` (uncertain) Claims to guard against the private Tree of collections/map.kai, but never imports it, so that Tree is never in scope.
  - Vacuous as written, confirmed with installed kai 0.210.2: `TEmpty` is 'cannot find in this scope' without the import, and 'private to module collections__map' with it. But the guard can be restored: the fixture with `import collections.map` prepended compiles and prints `height: 2`. No other shadowing fixture covers a user Tree against map.kai's private Tree, so fix it rather than delete it. If it is deleted, 26 lines.

- `stage0/parser.c:425-426` (needed) Orphaned doc comment for parse_sum_type_body sits above parse_variant's own comment. parse_sum_type_body (line 457) has none.
  - The text is accurate for parse_sum_type_body (line 457), including the ownership note 'caller frees td'. It is only misplaced: move it above that function instead of deleting it.

- `stage0/parser_expr.c:397-397` (needed) parse_lambda_from_ident has a failure path for a missing '=>' that cannot occur. It would become a plain cursor advance.
  - The failure path is unreachable (sole caller guards with at(TK_FAT_ARROW)), but expect() also consumes the token. Replacing it with a cursor advance saves no lines, so nothing can be removed.

- `stage0/lexer.c:563-571` (needed) The static assert claims to catch a TOKEN_NAMES table that drifts from TokenKind, but cannot.
  - It can fail: dropping the [TK_ERROR] row, or adding a kind with a row after TK_ERROR, changes the size and breaks the build. tk_name indexes up to TK_ERROR, so this guards an out-of-bounds read. Only the comment overclaims (it misses a row-less token added before TK_ERROR) and should be reworded.

- `examples/stdlib/issue_746_tuple_spread.kai:25-29` (needed) The named regression depended on a removed flag, and the gate that compiles with --test never runs the binary, so these asserts never execute.
  - The gate is compile-time by design (the Makefile comment says the symptom is a type error), and the test block is the shape that created the partition early. The values it asserts are also checked at run time through main's golden in test-stdlib. Only the test name is stale.

- `examples/perceus/borrow_homonym_core_body.kai:1-13` (needed) The premise is stale: `list.reverse` no longer calls `list.reverse_loop` by bare name. The core body that must keep its own borrow convention is never reached, so the homonym cannot miscompile it. The fixture needs a core path that still calls a homonym, or it should go.
  - The header's core-body premise is stale (list.reverse now calls the list_reverse builtin since a7e51e3cd). The fixture can still fail the other way: a root `^xs` reverse_loop homonymous with a consuming stdlib fn must keep its own convention, and the emitted C passes ys with no dup. The borrow_homonym_forward fixtures cover only the opposite direction. A mix-up would move the 0:0 rc-leak pin (by reading; the compiler was not mutated). Gated by Makefile:7590 and gate-variants:223/225. Repair: list.concat still reaches the core reverse_loop through concat_loop.

- `stage0/runtime.h:4617-4644` (uncertain) kai_utf8_encode has no caller. kai_to_string prints a Char with %c instead (see bug P445-B1).
  - It has no caller today and the trimmed build succeeds. It is, however, the encoder that would fix the confirmed Char truncation in P445-B1: wire it into kai_to_string if the bug is fixed, delete it only if that behaviour is accepted as frozen.

- `install.sh:83-119` (needed) latest_tag, the GitHub tags-API fallback for releases that predate latest.json (with its caller at 180-189).
  - tools/test-upgrade-resolver.sh:175 greps install.sh for the exact latest_tag assignment, so removal fails test-upgrade-resolver, part of tier1. docs/install.md:127-161 documents the tags-API fallback and docs/info/install.md documents GITHUB_TOKEN/GH_TOKEN. It also covers a missing or unreachable latest.json.

- `stage0/check.c:87-107` (needed) A second hand-kept list of prelude names that has drifted from the PRELUDE table in stage0/emit.c:446-509.
  - Not interchangeable: check.c includes Some, None, Ok and Err, which emit.c's table lacks, and that table is static in another translation unit. Sharing it would need a new export in frozen stage0 for no net gain. The drift itself is bug P433-B3.

- `stage1/compiler.kai:3372-3374` (needed) concat_all and join_with only rename string_concat_all and string_join (cat2 at 3364 likewise renames string_concat).
  - They are naming shims with a convention behind them: stage2/compiler/util.kai exports the same join_with/concat_all, and they sit in the cat2..cat5 string-helper family. Removal edits about 100 call sites in a frozen file to save 3 lines.

- `stdlib/net/tcp.kai:3-3` (needed) 'IPv4 only, blocking ops' suggests ops block the thread. They park the fiber.
  - 'IPv4 only' is a real limit. 'Blocking ops' is accurate from the calling fiber's view, and the sibling unix.kai uses the same term, qualified with 'park the fiber'. recv_timeout's doc already speaks of parking a fiber. A clarification is optional; nothing here is removable.

- `stdlib/net/http.kai:34-35` (uncertain) pub type HttpHostPort, documented as 'decomposed for connect', is neither produced nor consumed by any function. connect uses HttpUrl.
  - Nothing produces or consumes it, and git shows f78ac9849 removed its last internal users (http_split_authority, http_url_of), so it is an orphan. It is still a pub stdlib type that outside code could name, so removal is a breaking API decision. No docs/info or test mentions it.

- `stdlib/net/http.kai:108-182` (needed) http.parse_url is a second URL parser next to net.url.parse, and the two diverge: the http one keeps the fragment in the path and takes userinfo as part of the host.
  - Deliberate: CHANGELOG (net.url entry) says net.http keeps its own lenient parse_url so HTTP programs neither pay for net.url nor change behaviour. Error strings, the pub HttpUrl shape and verbatim path are pinned by http_wire_test.

- `stdlib/net/http.kai:804-804` (needed) The last assert repeats the host-case same-origin check of the first one.
  - Not redundant. If only a.host were lowercased (b.host left raw), line 798 still passes (upper-case host is on the 'from' side) and so do the other asserts. Only line 804, with the upper case on 'to', fails.

- `examples/sugars/shape_kind_fusion.kai:1-35` (needed) A fusion fixture that never checks fusion: the output is the same unfused. test-shape-fusion-1200 runs the same user Sequence/Chain pipeline and greps the emitted C and allocation count.
  - L32 `list.foldl` beside a user protocol `foldl` was added by commit 32e089d98 (#2530): qualified list fold must stay on list while bare foldl goes to the protocol (fuse_owner_mismatch). test-shape-fusion-1200 has no list pipeline, and no other fixture combining the two was found (shape_kind_laws_list_homonym has no list.foldl). The fixture does not check fusion, but it does check this.

- `examples/sugars/ctor_as_function_value.kai:17-36` (uncertain) Constructors mapped over lists (Box, Pair2, Some, Ok, Wrap, JStr) are checked only by `length`.
  - Some, Ok, Wrap and JStr results are checked only by length. Box and Pair2 payloads are verified via mk, apply and mk2, the types fix which constructor is built, and compiling ctor-as-value is itself the regression.

- `examples/stdlib/string_escape_decode.kai:31-31` (needed) Refers to the retired escape spellings.
  - Carries a current trap: `\a \b \f \v` are not escapes (negative fixtures escape_legacy_*), and it says why these four bytes are written as `\xHH`. At most drop the word 'retired'.

- `stdlib/encoding/json.kai:175-180` (needed) The scalar rendering arms (null, bool, int, real, string) are written twice, in json_encode_at and json_enc_item.
  - Commit d5b5bf14f deliberately added a plain recursive fast path beside the work-stack driver for performance. A scalar-text helper needs a signature, five arms and a fallback for JArr/JObj plus two call sites, so it saves about nothing. Reusing json_enc_item on the fast path would allocate a JEnc per node.

- `stdlib/encoding/json_lex.kai:210-223` (uncertain) json_hex_char_value is a copy of hex_char_value in encoding/hex.kai, and its stated reason for being inlined is wrong.
  - The bodies are identical and the to_int reason is stale. There is no import cycle (hex.kai imports nothing), and char.kai has no public hex-digit helper. Reuse would however need hex_char_value made pub, which widens a published stdlib API, plus a #[doc] and a new import that pulls encoding.hex into every json user. Whether that trade is worth it is a design choice.

- `tests/native_cache_retry.sh:15-36` (uncertain) retry and hold are one scenario (warm build, rebuild with a hook that deletes cached objects, run the binary) over whole and modular paths. They differ by the PREHOLD hook and by hold's extra assertions.
  - The scaffolding is shared, but the two pin different contracts. hold asserts that a cached object exists and that no hold dir remains; retry sets the PREHOLD hook to drive the fallback path. Merging is possible, but it is a parametrisation that also edits tier1-native.yml:653-655, not removal of an equal copy.

- `tests/namespace_matrix_status.sh:46-87` (uncertain) fixture_passes() is a second implementation of the corpus verdicts that tools/nscol-run.sh already produces for CI, and the two have diverged.
  - The divergence is real, but nscol-run.sh cannot simply be called. It runs one axis, needs NSCOL_* compile commands from stage2/Makefile, runs from stage2/ and reports per fixture, while the status script reports per cell per backend. It is a hand-run target (test-wiring-allowlist.txt:14), not used by CI. Replacing it needs a rewrite whose net saving I cannot establish.

- `tests/native_diag_path.sh:82-89` (needed) Its own libLLVM probe greps diagnostic wording, while sibling native scripts use tools/kaic2-native-capable.sh. native_emit_jobs.sh:30-33 greps the same strings.
  - The two probes do not behave the same. kaic2-native-capable.sh exits 1 on any emit failure, so a broken native kaic2 would SKIP the test. The grep probe skips only on the 'not built' sentinel (cli_compile.kai:249), otherwise the checks run and fail loudly. It also probes through the driver. broken_import_paths.sh and watch_survives_error.sh use the same idiom.

- `tests/stdlib/jwt_test.kai:1-65` (needed) A composition demo moved from examples/stdlib/jwt_encoder. There is no jwt module. Its helpers (segment, sign_none, open_token, member) are test-local, and it only re-exercises base64, json, map and option.zip, which have their own module tests. Lines 63-64 also follow from the round-trip equality at line 57.
  - This is a composition regression guard that module tests do not replace. Its predecessor jwt_encoder caught an RC double drop when a lambda read a pair twice (docs/lane-experience-issue-1208.md:117), and a native over-drop that returned the wrong 'kid' (docs/lane-experience-native-reuse-token.md:117-147, which says no new fixture was added because jwt_encoder covers it). eb2f59bef moved it here, payload() keeps the same shape, and tier1-native runs these blocks.

- `tests/stdlib/regexp_test.kai:532-539` (needed) 'deep nesting and long inputs stay linear' checks only match results. A quadratic or backtracking implementation that returns the same spans would pass at these sizes, unless it were slow enough to hit a job timeout.
  - The oracle is crash or hang. (a|aa)*b over 3000 'a's plus 'c' is exponential for a backtracking engine, and 2000 nested groups catch stack overflow. regexp_scaling.kai uses the unambiguous (a|b)*c. Only the title is slightly broad: a merely quadratic engine would pass.

- `tools/assert-runtime-bc.sh:4-11` (needed) Header uses the plan label 'P2' and points to a plan document section.
  - P2 is the working name of the feature, not only a plan phase: it is used in this script's error messages, gen-runtime-bc.sh and the test-p2-status gate. The cited section exists (native-codegen-perf-plan.md line 282). The rest of the header explains why the silent fallback must fail in release and CI.

- `tests/fmt_help_scope.sh:58-65` (uncertain) The help-text check passes when `kai fmt --help` fails or prints nothing.
  - True that this check passes on empty or failed help. But tools/test-kai-cli.sh (in tier1) requires 'kai fmt --help' to exit 0 and print the usage line, so a crashing help is caught elsewhere. Hardening is optional.

- `tests/fmt_paths.sh:22-42` (uncertain) run_fmt, expect and check are near-copies of the helpers in fmt_package.sh.
  - The helpers are near-identical, but fmt_package.sh is a standalone gate and cannot be sourced, so a new helper file is needed. fmt_paths also needs stderr kept in $tmp/err for its m2.kai assertion. Net gain is small.

- `tests/fmt_property.sh:389-394` (needed) Any unparseable file in a directory holding any .err.expected is classed as negative by design, so a parser regression on a valid file there passes silently.
  - Deliberate and documented at lines 340-347: module negatives fail at sibling support files. A parser regression on a valid file there is not silent in CI, because fmt_tree reports REFUSED for every non-exempt tracked example.

- `tests/fmt_property.sh:122-153` (needed) Five KNOWN_* exception lists, all empty.
  - A live ratchet documented in docs/testing-tiers.md. git history shows the lists populated repeatedly (37 to 42 entries in August, 1 entry at e9fcc13a6 on 2026-09-12) and drained again. Empty is the steady state.

- `tests/fmt_property.sh:184-203` (needed) in_list and its comment exist only to query the empty lists. The comment also describes `# refs #N` annotation lines that do not exist.
  - The lookup for the exception mechanism that has been refilled several times. The '# refs #N' sentence in its comment is a minor comment fix, not grounds to remove the function.

- `tests/fmt_property.sh:428-541` (needed) The excused and STALE branches for each property in check_one are unreachable while the lists are empty. Only the plain failure paths are live.
  - Excused and STALE handling for the same ratchet, used as recently as September and documented in docs/testing-tiers.md.

- `stage0/runtime_llvm.c:613-617` (uncertain) Unchecked malloc for variants with more than 16 slots, repeated in kaix_arena_variant.
  - The unchecked malloc is real at 614-617 and again in the arena copy. Nothing is swallowed, though: OOM would crash without a diagnostic. The code is needed and this is a small hardening fix, not removable slop.

- `stage0/runtime_llvm.c:918-918` (uncertain) kaix_cons_tail (and its twin kaix_cons_head at line 917, outside these pages) is emitted by neither backend.
  - No kai_cons_tail or kaix_cons_tail is planted by stage2/compiler (kir_syms, lowering, native and KIR-C emitters), stdlib, tools or tests, and the installed kaic2 has no such string. But 62a168507 removed it and 1260e096e restored it on purpose: nprim_runtime_sym derives kaix_<x> from any kai_<x> prim, so the maintainer keeps forwarders whose target still exists. That is a stated policy, not a current caller. Removal also needs runtime_llvm_decls.h regenerated.

- `stage0/runtime_llvm.c:1917-1920` (uncertain) The kaix_seg_start forwarder is emitted by no backend.
  - No emitter plants seg_start (only KpSegHandle and KpSegRequest), and segment_runtime_test.c calls kai_seg_start directly. It was removed in 62a168507 and deliberately restored in 1260e096e under the keep-if-kai_-target-exists policy. No current caller found.

- `stage0/runtime_llvm.c:1932-1935` (uncertain) The kaix_seg_resume forwarder is emitted by no backend.
  - Same as seg_start: no planted prim or kaix_ string anywhere, tests call kai_seg_resume, and 1260e096e restored it on purpose.

- `stage0/runtime_llvm.c:2830-2833` (needed) kaix_cctx_extend only forwards to kaix_cctx_apply with the same arguments.
  - Both emitters call it, the installed kaic2 emits it, and stage2/Makefile:2413 greps the emitted C for kaix_cctx_extend to prove cons TRMC fired. kaix_cctx_apply is also the terminal-leaf call, so it cannot serve as that marker. Removing it would weaken the gate and break linking of C emitted by the installed release against this runtime.

- `stage1/compiler.kai:7154-7155` (needed) The 'Walk a decl list, loading every module it imports. Post-order' comment sits on top of tag_module, which only stamps the module name on DFn. It describes expand_imports.
  - The two lines are misplaced, not false. They describe expand_imports, which has no comment of its own, and record an ordering invariant (post-order: a module's imports are resolved before its decls are appended; see load_module_src). The fix is to move them, not delete them. Frozen stage1.

- `tools/walker-catchall-audit.sh:103-149` (needed) The self-test only requires a nonzero exit from each of the three injected violations. It does not check which failure was reported, and it never asserts that the unmodified scratch copy passes.
  - After --self-test the script falls through to audit the real tree (lines 151-153). The scratch copy holds exactly the inputs audit reads (compiler/*.kai, baselines, tools/lib). So a malformed baseline, entries.py or comm error, or a detector that stops reading constructors fails the same make target, contrary to the claimed 'self-test OK' outcome. What stays uncovered is a breakage only in the scratch copy, such as a failed cp, which is marginal. Verified by reading.

- `tools/tls-hoist-gate.sh:133-137` (needed) The owner self-test says every function in the good list must pass, but it only greps for the '(in|leaves) <fn>' message shapes. A rejection worded differently is missed.
  - The pattern does miss 'kai_worker_here can switch context'. That miss is only a false positive on the accessor, and the same make target (test-tls-hoist-gate) then runs --owner on the real owner IR, where such a misclassification fails loudly. The other messages naming st_leaf or st_noreturn do match. The loop is the self-test's false-positive check and stays. Verified by reading the awk messages.

- `stdlib/text.kai:128-131` (needed) The cluster-state table comment sits above is_keycap_base, which it does not describe.
  - The only legend for the magic states 0..6 used by cluster_step, selector_step and in_cluster. It is true and heads the block of cluster helpers; at most move it, nothing to remove.

- `tools/rc-budget-gate.sh:61-69` (needed) A missing baseline prints the counts and exits 0. tools/rc-budget-baseline-native.txt does not exist, so the CI step with RC_BUDGET_BACKEND=native can never fail on a count. The same path lets a deleted C baseline pass too.
  - The pass without a baseline is deliberate. Commit 7b1f0b5a5 says a backend with no baseline reports its counts and passes, so CI can print the seed values. The CI step is named for it. The step still fails on a build failure or missing counters. Two points are true: the native baseline was never seeded, and a deleted C baseline would also pass, although the comment says only the default baseline gates. That calls for a guard or a seeded file, not removal.

- `tools/run-mn-c-clang-soundness.sh:578-579` (uncertain) placeholder
  - Void claim: the text is 'placeholder' and the file has only 105 lines, so lines 578-579 do not exist. There is nothing to remove or defend.

- `tools/run-mn-native-soundness.sh:369-386` (uncertain) placeholder
  - Void claim: the text is 'placeholder' and the file has only 101 lines. There is nothing to remove or defend.

- `tools/kai/cli_mutate.kai:91-91` (needed) `digits` is a second copy of cli_fmt's `digits`.
  - The two bodies are identical and both private. Sharing needs a pub export with #[doc] (or a new leaf module) plus an import in cli_mutate, which costs as much as or more than the one line removed. I grepped tools/ for digits and found no existing stdlib or shared helper to call.

- `tools/kai/cli_guard_memo.kai:160-169` (uncertain) The write-to-`<path>.<pid>.part`-then-rename block is rewritten in several modules.
  - The idiom does recur, but there is no survivor function to call: memo_book's copy is inline in `note`. A new helper with #[doc] roughly cancels the saving for this one block, and pays off only if most sites convert. The sites differ in mkdir_p, delete-on-failure and whether the content is produced by a write or by a build.

- `stage1/compiler.kai:3795-3850` (needed) rprelude_find and the raw-prelude call marshalling serve only the native LLVM walk that kaic1 can no longer compile. The table starting before 3745 goes with it.
  - Live in CI: test-rboxed-prim-scope (in KAIC2_GATES_REST) has kaic1 compile a fixture calling llvm_backend_tag, which goes through rprelude_find and this marshalling to emit a direct forwarder call. The table is also the source of the resolver's prim names via rprelude_names() (3009-3020), so removing it would make kaic1 reject those names. Dropping it means reworking that gate first.

- `tools/km-new-files-gate.sh:38-46` (uncertain) A git diff failure is discarded ('2>/dev/null || true'), leaving new_files empty, which prints OK. When merge-base fails the base silently narrows to HEAD~1, so files added earlier on the branch are not judged.
  - The HEAD~1 fallback serves clones without origin/main and the narrowing is real there. In CI the job uses fetch-depth 0, so merge-base works; on a shallow clone HEAD~1 also fails and set -e aborts loudly. A git diff failure with a valid base is nearly unreachable, so the '|| true' is unneeded but low-impact. On a push to main an empty diff is by design.

- `stage0/emit.c:671-701` (uncertain) collect_free_vars_in_string and count_local_uses_in_string are the same interpolation re-lex and re-parse loop, differing only in the visitor called on each parsed expression.
  - The loops are real duplicates, but stage0 is frozen by decision, so the drift a merge prevents is mostly hypothetical. The visitors have different contexts (lam and info versus in_lambda), so merging needs a callback plus adapters in bootstrap code. The net saving is well below 20.

- `tools/nscol-run.sh:81-88` (needed) Only line 1 of main.err.expected is checked, while 9 negative fixtures carry 2-4 lines. imported_upper_tparam's second line, the location badlib.kai:1:11, is never compared, so the same message reported at a wrong location passes.
  - First-line matching is the documented contract (stage2/Makefile, namespace corpus comment). The extra lines in the goldens sampled are rationale prose, so comparing all lines would break them. The one real gap is imported_upper_tparam, whose second line is a location that is never checked; that is a fixture issue.

- `tools/nest-alloc-gate.sh:20-20` (needed) With no stage2/kaic2 the gate prints SKIP and exits 0. Its Make target test-nest-alloc has no kaic2 prerequisite.
  - SKIP with exit 0 is the convention of the sibling gates in KAIC2_GATES_SUBJECT: compile-alloc-gate.sh:25 and block-reuse-gate.sh:17 do the same, and the Makefile documents it for compile-alloc. The group runs under kaic2-gates, which in tier0 follows the selfhost, or after a build (Makefile:712), so the binary exists there.

- `tools/parity-preserve-native.sh:20-28` (needed) native_capable is a second native-capability probe. tools/kaic2-native-capable.sh already does this and progen-diff.sh uses it.
  - The copies test different things. tools/test-backend-parity.sh decides SKIP with 'bin/kai build --backend=native', the same probe as this function, which includes driver and link. kaic2-native-capable.sh only checks object emission. The hermetic test stubs bin/kai and copies only this script into its sandbox.

- `tools/perceus-read-audit.sh:33-37` (uncertain) The 'enclosing fn of each grep hit' loop, with its awk program, is copied from perceus-position-audit.sh:25-30. A sourced helper would serve both.
  - The awk program is identical, but the grep filter and root handling differ. A shared helper in tools/lib plus a source line and calls would save about nothing net. The duplication is real; the claimed 4 removable lines are not.

- `tools/kai/cli_sys.c:529-623` (uncertain) cli_sys.c carries its own streaming SHA-256 (K table, compress, padding), duplicating kai_sha256_init/update/final in the runtime header.
  - The duplication is real, but it cannot be reused as is. kdf.h's SHA functions are static in a header that also uses KaiValue constructors, and cli_sys.c is compiled with no runtime include path. Removal needs a split of the runtime header, which runtime.h includes and which ships with installs, plus a Makefile change. The wrappers (abort guard, str/file/hex) stay in either case.

- `tools/kai/cli_pkg.kai:178-179` (uncertain) dep_roots ignores the exit status of `kai-pkg paths`, so a failure looks like a package with no dependencies.
  - The status is indeed discarded. It is partly mitigated: path_flags runs dep_roots with stderr visible before the quiet call, and kai-pkg prints its own diagnostic and exits 2 on a bad manifest. A transient failure on only the quiet call could still drop native sources. No comment or git evidence says ignoring it is intended. Not reproduced.

- `tools/kai/cli_plan.kai:65-76` (uncertain) The scheduler thread-local guard passes silently when nm is absent or fails.
  - The nm status is ignored and the no-nm case returns false. Commit 44b191eab introduced it with the same `which nm` guard, so skipping without nm looks deliberate (nm is not a build requirement, and tools/tls-hoist-gate.sh --owner covers the property for the owner). Silently accepting a failing nm has no stated rationale.

- `tools/test-native-namespace.sh:22-26` (needed) The native symbol-namespace gate only reaches CI through kaic2-gates-rest in the tier0 jobs, which install the C-only toolchain and use the C-only kaic2 artifact, so it can only skip there. No tier1-native step runs it.
  - Claim refuted. stage2/test-registry.txt:240 puts test-native-namespace in native-gates-2, which tier1-native.yml native-shard-2 runs through `make -C stage2 KAI_LLVM=1 LLVM_CONFIG=... test-native-gates-2` after installing the llvm toolchain. That target fails if kaic2 is not native-capable, so the gate does run in CI. The llvm-config skip serves the C-only tier0 jobs.

- `tools/kai-lsp/main.kai:587-604` (needed) shell_escape is a second POSIX single-quote escaper; kai-pkg has quote_shell.
  - kai-lsp is its own package and kai-pkg is a single main.kai built by build_helper; neither can import the other. Grep of tools and stdlib for quote/escape functions found no public shared quoter, so removing it needs a new module.

- `tools/kai-pkg/main.kai:442-448` (needed) The comment on the Pkg.cache field is split: its second half is orphaned below the closing brace of the type.
  - The orphaned lines carry a real why (cache path is deliberately not in the lockfile, for reproducibility across cache roots; docs/packages.md says the same). The defect is placement: move the text above the field, do not delete it.

- `tools/kai-pkg/main.kai:1257-1275` (uncertain) cmd_update_one filters the named package out of the lock, but the cmd_install it then calls never reads the lock, so the filtering (and filter_out_named) has no effect on resolution.
  - No effect on a successful update, since cmd_install never reads the lock. Running showed a visible effect on failure: the named entry is dropped. docs/packages.md promises that only that package is dropped and re-resolved, so a fix of B5 (install honouring pins) would need exactly this filter.

- `stage2/compiler/kir_c_ops.kai:207-212` (uncertain) kc_call_direct and kc_evf_arg only forward to kc_direct_call and kc_evf_expr in kir_c_ops_calls.
  - Pure forwards, but they sit under an explicit section header 'calls and fn-wide registers, for the fn driver'. kir_c_fn imports only core, fx and ops, never the ops submodules, so this looks like a deliberate facade.

- `stage2/compiler/kir_c_fx.kai:11-12` (uncertain) kc_fx_locals only forwards to kcx_locals.
  - kir_c_fx is the only fx module kir_c_fn imports; it wraps the kcx_* submodules. Removing the wrapper adds an import of an internal submodule to the driver.

- `stage2/compiler/kir_c_fx.kai:18-28` (uncertain) kc_op_fx_expr, kc_prim_fx_expr, kc_stmt_fx and kc_rc_fx only forward to kcx_op, kcx_prim, kcx_stmt and kcx_rc.
  - Same facade layering as passthrough-6 (kc_* public surface over kcx_* submodules, from the KIR C printer commit). Pure forwards, but removal breaks a consistent module boundary and needs extra imports.

- `stage2/compiler/infer_env.kai:362-362` (needed) infer_env.tv duplicates builtins.tv (both are TyVarT(n)).
  - The survivor builtins.tv is private, and infer_call_labels, infer_env_schemes and infer_row_kinds use tv through infer_env without importing builtins. Removing one line needs three new imports and a visibility change, so there is no net saving.

- `stage2/compiler/unbox.kai:320-330` (uncertain) op_is_raw_arith, op_is_raw_cmp and op_is_raw_logical forward to binop_is_arith, binop_is_comparison and binop_is_logical.
  - Single-use forwards, but each name marks the policy of which operators unbox raw, which could diverge from the binop_is_* classification (for example bit ops or power). The comments carry that policy.

- `stage2/compiler/kir_lower_raw.kai:371-382` (uncertain) kir_op_is_raw_iint_arith, kir_op_is_raw_cmp and kir_op_is_raw_logical forward to the binop_is_* predicates.
  - The names mark the raw-lowerable sets and are used at several sites in kir_lower_raw and kir_lower_walk. No behavioural difference today; this is a design seam and not dead code.

- `tools/publish.sh:1-168` (uncertain) Hand-run public-mirror script superseded by the publish-source job in release.yml, and it has drifted from that job. It pushes full filtered history and all tags, and does not strip docs/formal or .github/workflows. Delete only the script; tools/publish/*.public stays because the job copies those files.
  - I searched the Makefiles, workflows, scripts and docs and found no caller. The only reason to keep it is a recorded decision: docs/lane-experience-release-mirror-pipeline-fix.md:111 retains it as the hand-run recovery or one-shot tool, so the owner has to confirm removal. That role looks superseded and hazardous. release.yml has a workflow_dispatch path with a tag input for re-running against an existing tag. publish.sh would instead replace the orphan-snapshot main with filtered full history, force-push all tags (including bootstrap-seed tags), and publish docs/formal and .github/workflows, which CI strips. tools/publish/*.public must stay.

- `tools/kai/cli_cache.c:42-54` (needed) `remove_entry` and `remove_tree` rewrite the nftw tree removal that cli_sys.c already exports as kaicli_remove_tree. An extern declaration replaces both.
  - The copies do not behave the same. cli_cache's remove_entry always returns 0, so nftw keeps going after a failed rmdir/unlink. cli_sys's returns the syscall result, so nftw stops at the first failure. The cache trimmer (lines 83, 95) runs on shared caches where another process can remove an entry mid-walk, and the cli_sys version would leave a partial tree.

- `tools/kai/cli_csingle.kai:28-33` (uncertain) The separate-compilation and runtime-owner defines are spelled out as literals here (lines 28, 33) and in cli_cmodular.kai:22 and 223-224, although cli_native holds them as OWNER_DEFS.
  - The literals are real copies and there is no cycle (csingle and cmodular already import cli_native). Exporting OWNER_DEFS costs a mandatory #[doc] line and nothing is removed in the cited range; at most about one net line across both files. Line 28 holds a single define, not OWNER_DEFS.

- `tools/kai/cli_cdeps.kai:86-94` (needed) Write to a `.<pid>` part file then rename to publish. The same pattern recurs in cli_cmodular.kai:82-88 and cli_file_digest.kai:26-31, with no shared helper.
  - The cited range is also the keep_copy, so nothing goes there. The other sites differ: cmodular copies an object (no write), file_digest does mkdir_p plus write and no cleanup. A shared helper would not remove net lines.

- `tools/kai/cli_compile.kai:357-363` (uncertain) front_flags repeats plan_in's manifest, name check, edition, package path flags and search_flags sequence.
  - The sequence is repeated, but plan_in also needs the manifest afterwards. A shared helper must return (manifest, flags), and its signature and doc cost about what the two call sites save.

- `tools/kai/cli_completions.kai:20-20` (needed) `is_header` is byte-for-byte the body of cli_manifest.opens_table.
  - opens_table is private. Reusing it needs pub, a mandatory #[doc] line and a new import in cli_completions, which cancels the removed function and blank line.

- `tools/kai/cli_doc.kai:114-115` (uncertain) `chomp` duplicates cli_layout's `chomp`.
  - The behaviour is the same and there is no cycle problem, but cli_layout.chomp is private. pub needs #[doc] and cli_doc needs a new import, so net is about 1 line at most and it couples kai doc to the layout module.

- `stage2/compiler/refine_types.kai:223-224` (uncertain) Private with_kind re-implements the pub anf_ops.with_kind
  - It is a real duplicate and there is no cycle. It is already a one-line spread helper, and replacing it costs an import line, so the gain is at most the blank separator.

- `tools/corrective-pass-ratchet.sh:1-36` (needed) The ratchet only tests whether five named files exist. All five are retired and the baseline is 0, so a new corrective pass under any other name passes. The 'improved' branch is unreachable. Delete the script, its baseline and the Make target.
  - It can fail: recreating any of the five retired files raises the count above baseline 0, which is the header's stated purpose ('so it cannot come back'). Wired via test-corrective-ratchet into FAST_GATES, which CI runs; design in docs/namespaces-design.md. Weakness is real: a pass under a new name is not seen, the Makefile overstates this, and the 'improved' branch is unreachable at 0.

- `tools/core-homonym-gate.sh:123-125` (needed) The comment says an operation declared at two arities 'gets one per arity'. The code declares a single function per name, at the largest arity.
  - The claim quotes half the sentence. It continues 'so the name is declared once at the largest', which is exactly what op_max does and explains why. Only the clause 'gets one per arity' is muddled and could be reworded.

- `tools/core-homonym-gate.sh:237-359` (needed) The core-bodies, skip-warning and no-skip sections do not depend on the mode arguments, so they run identically in both Make targets on a native build.
  - The registry puts test-core-homonym in the light pool (C build) and test-core-homonym-native in native-wrapper (native CI). The sections run $ROOT/stage2/kaic2 directly, so in CI they exercise two differently built compilers. On a C tree the native target is a SKIP. Repetition only happens when both run on one native checkout.

- `tools/coverage-probe.sh:109-129` (needed) A heading counts as covered when its single longest word appears anywhere in the first 30 lines, or the name, of any fixture in four directories. A common word covers a feature that no fixture exercises.
  - The loose match is deliberate and stated in the code ('match on the longest word ... to keep noise low'); docs/testing-tiers.md describes the probe, and it runs in daily-tail with a baseline. It is a weak oracle by design, and tightening it is a redesign.

- `tools/field-types-gate.sh:15-18` (needed) The control meant to show that the check ran only shows that a clean program passes. A --check-field-types that never reports anything passes both the control and the sweep. A positive control that must report is missing.
  - A source-level positive control cannot be written: I ran a bad field read and kaic2 stops at the type error before the report mode, and any accepted program that reports would be the typer bug the gate hunts. The control does show the flag is still accepted and exits 0. Residual fragility: the sweep depends on the 'untyped field' wording.

- `tools/gen-runtime-bc.sh:45-46` (needed) History note about keeping the original active/optout vocabulary. The `P2` plan label used in the header and messages is the same kind of narration.
  - It records a live contract: assert-runtime-bc.sh parses --status and test-p2-status.sh:142-146 enforces that the first word is active or optout. Only the word 'original' is history. P2 is also used in user-visible output and docs.

- `tools/kai/cli_toolchain.kai:99-114` (uncertain) Probe and on-disk cache for whether kaic2 accepts --package-root, kept for a compiler older than the flag. The kai driver and the kaic2 it runs are built and shipped together.
  - The #[doc] gives a reason (seed compiler). kai does drive an existing, possibly older, stage2/kaic2: `make kaic2-fast` runs bin/kai build with it, and tools/cost-ab.sh copies a merge-base kaic2 there before `make bin/kai` and kaic2-fast. It only matters if that compiler predates the flag (before v0.180.0), which is an old stale checkout or an old ref. Release and installed layouts ship matching pairs.

- `tools/test-release-platforms.sh:154-172` (needed) The 'unpublished linux-aarch64 is refused' block can no longer run, and its comment ('no matrix entry publishes it') is false.
  - Not impossible code: the branch depends on data parsed from release.yml. aarch64 is published today, but if that matrix row is dropped while install.sh, kai-upgrade or kaic-boot.sh still accept it, this block catches the 404. The comment states a condition ('while no matrix entry publishes it'), so it is not false.

- `tools/rc-budget-gate.sh:64-69` (needed) A missing baseline prints the counts and exits 0. CI runs the native column, whose baseline was never committed, so that CI step cannot fail on any count.
  - Deliberate and documented. The script comment and commit 7b1f0b5a5 say a backend with no baseline reports counts and passes, and only the default C baseline gates. 5419d9ea6 added per-backend baselines. The real gap is that rc-budget-baseline-native.txt was never committed, so the tier1-native step is informational. That is a missing data file, not a script defect to remove.

- `tools/test-packages.sh:135-137` (uncertain) run_parity discards stderr and status (`2>/dev/null ... || true`) for both backends. If both fail to build or crash before printing, "" = "" counts as ok.
  - Both-fail counting as ok is real, and discarding stderr is justified by the comment. Most parity fixtures also have a C run_positive that fails on nonzero status; 'transitive' has only run_parity. The claim that this is the only native-vs-C coverage is wrong: the script header and tools/lib/corpus.sh:32 show test-backend-parity.sh also builds examples/packages. So the breakage is largely caught elsewhere.

- `tools/test-wasi.sh:125-131` (uncertain) The KAI_* macro-mismatch check reports ok on every outcome except a successful build. Any unrelated failure is labelled 'bitcode absent: no macro guard to exercise'.
  - The else branch does accept any failure. However, the same native wasm build has already succeeded earlier in this block, so general crashes are caught. With no bitcode, check_bc_macros passes, and -DKAI_HOST_FIBERS=1 may then fail in cc for a message that does not mention bitcode. The branch may be deliberate tolerance for that; it was not run.

- `tools/field-types-gate.sh:39-41` (uncertain) Each per-file run ends in `exit 0` and keeps only '^untyped field' lines, so a kaic2 segfault or internal error on a corpus file is indistinguishable from a clean file.
  - 'exit 0' is required: grep returns 1 on a clean file, and a failing xargs child would abort under set -e. Tolerating type errors is documented in the header. Ignoring signals or internal errors is not justified there, though the corpus is compiled by other gates that would fail on a crash.

- `tools/native-cgen-quality-gate.sh:83-89` (needed) If the rb_tree__insert_loop symbol is not found (100 lines or fewer), the gate prints SKIP and exits 0, so a rename or mangling change disables it permanently.
  - Deliberate, with the rationale printed by the script: an inlined or renamed symbol is not a codegen-quality verdict. The gate does run in CI (test-registry.txt native-gates-1), and symbol names are chosen per platform. A stale name would disable it, but that trade-off is an explicit design choice.

- `tools/core-full-gate.sh:13-13` (uncertain) A missing stage2/kaic2 is a successful SKIP, and `make test-core-full` has no kaic2 prerequisite, so on a clean tree the gate passes having checked nothing. compile-alloc, nest-alloc and block-reuse share the pattern.
  - SKIP without kaic2 is a documented convention (Makefile comment at test-compile-alloc: 'SKIPs without a built kaic2'). In tier0 and CI, kaic2 is built before kaic2-gates, and such gates are kept out of fast-gates. The vacuous pass happens only on a standalone run of the target on a clean tree.

- `examples/modules/pipe_user_collection/main.kai:1-10` (needed) Pipe operators over a user-defined collection (`|`, `|?`, `||` dispatching to the module's map and flat_map): no gate checks the golden. Wire it into a modules target.
  - Unrun claim confirmed: wire, do not delete. test-multi-module's case list (Makefile:84) omits it and only the golden-blind prune differential runs it. Output matches the golden under kai 0.210.2. It is a user-defined collection under the pipe operators.

- `examples/modules-qualified/cspec_homonym_named_fns/main.kai:1-13` (needed) Closure specialisation on two homonymous `step` functions: the golden is never checked. Add it to QUALIFIED_DIRS.
  - Unrun claim confirmed: wire, do not delete. Absent from QUALIFIED_DIRS and QUALIFIED_NEG_DIRS. Output matches the golden under kai 0.210.2 and it pins closure specialisation of homonymous functions.

- `examples/multi-module/bound_imported_fn_impl_other_module/main.kai:1-6` (needed) Positive case of a protocol bound on an imported pub fn: the golden is never checked. Add it to the test-multi-module case list.
  - Unrun claim confirmed: wire, do not delete. Not in the test-multi-module list; only the golden-blind prune differential runs it. Output matches the golden. It is the positive case of the bound on an imported function.

- `examples/multi-module/builtin-named-module/main.kai:1-12` (needed) A module declaring map/filter/each, reached by qualified calls: the golden is never checked. Add it to the test-multi-module case list.
  - Unrun claim confirmed: wire, do not delete. Not in the test-multi-module list. Output matches the golden under kai 0.210.2.

- `examples/effects/actor_cross_spawn_actor_body.kai:1-20` (needed) Negative fixture (Actor effect unhandled in a spawned fiber) that nothing runs. Wire it, for example with an actor_cross_spawn_*/actor_two_instance_* glob loop like test-effects-mask_escape_required.
  - Unrun claim confirmed: wire, do not delete. No named recipe, glob (only mask_err_* and m12_8_y_phase4_* under effects), registry or walker asserts it. kai 0.210.2 rejects it and every golden line matches.

- `examples/effects/actor_cross_spawn_generic_second.kai:1-17` (needed) Negative spawn-effect fixture (generic second parameter) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; kai check rejects it matching the golden.

- `examples/effects/actor_cross_spawn_higher_order.kai:1-19` (needed) Negative spawn-effect fixture (higher order) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; kai check rejects it matching the golden.

- `examples/effects/actor_cross_spawn_leftover.kai:1-24` (needed) Negative spawn-effect fixture (leftover row) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; kai check rejects it matching the golden.

- `examples/effects/actor_cross_spawn_receive.kai:1-16` (needed) Negative spawn-effect fixture (receive) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; kai check rejects it matching the golden.

- `examples/effects/actor_cross_spawn_send.kai:1-17` (needed) Negative spawn-effect fixture (send) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; kai check rejects it matching the golden.

- `examples/effects/actor_cross_spawn_two_vars.kai:1-17` (needed) Negative fixture (two type variables across spawn) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; it pins a distinct type-parameter diagnostic, which matches under kai 0.210.2.

- `examples/effects/actor_cross_spawn_user_spawner.kai:1-25` (needed) Negative fixture (user-written spawner) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; kai check rejects it matching the golden (user-written spawner).

- `examples/effects/actor_two_instance_mailbox_uncovered.kai:1-23` (needed) Negative two-instance Actor fixture that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; kai check rejects it matching the golden.

- `examples/effects/actor_two_instance_unpinned.kai:1-20` (needed) Negative fixture for an ambiguous Actor instance that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; the ambiguous-instance diagnostic matches the golden.

- `examples/effects/cell_in_handler_clause_spawn_rejected.kai:1-21` (needed) Negative fixture (mutable cell escaping through a handler clause into spawn) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; the mutable-cell escape diagnostic matches the golden. It guards memory safety.

- `examples/effects/lambda_tail_captured_closure.kai:1-26` (needed) Negative lambda-tail effect-row fixture that nothing runs. Wire it, for example with a lambda_tail_* glob loop.
  - Unrun claim confirmed: wire, do not delete. No runner names any lambda_tail_* file; rejection matches the golden.

- `examples/effects/lambda_tail_captured_row_kept.kai:1-18` (needed) Negative lambda-tail row fixture that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; rejection matches the golden.

- `examples/effects/lambda_tail_record_field_captured_row_kept.kai:1-24` (needed) Negative lambda-tail row fixture (record field) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; rejection matches the golden.

- `examples/effects/lambda_tail_record_field_unhandled.kai:1-25` (needed) Negative unhandled-effect fixture (record field lambda) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; rejection matches the golden.

- `examples/effects/lambda_tail_tuple_param_unhandled.kai:1-24` (needed) Negative unhandled-effect fixture (tuple parameter lambda) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; rejection matches the golden.

- `examples/effects/lambda_tail_unhandled_effect.kai:1-25` (needed) Negative unhandled-effect fixture (lambda tail) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. No runner found; rejection matches the golden.

- `examples/effects/spawn_inherited_actor_rejected.kai:1-24` (needed) Negative fixture (inherited Actor rejected in a spawned fiber) that nothing runs. Wire it.
  - Unrun claim confirmed: wire, do not delete. Only a lane doc names it; no runner. Rejection of the inherited Actor matches the golden.

- `examples/negative/silent_contract/program_name_no_row.kai:1-12` (needed) Nothing compiles this fixture, so a closed gap (or a broken program) goes unnoticed. Assert that it is still accepted, so a change in behaviour forces its migration.
  - The fixture records an open gap. The directory README documents the deliberate exclusion and a migration recipe. It is still accepted (installed kai typecheck rc=0). An acceptance assertion would be an optional strengthening, not dead code.

- `examples/negative/silent_contract/spawn_qualified_no_row.kai:1-16` (needed) Nothing compiles this fixture, so the documented gap can close or change without any signal. Add an assertion that it is still accepted.
  - Same deliberate quarantine with a README row and migration recipe. It is still accepted (installed kai typecheck rc=0). Adding an assertion is optional.

- `examples/namespace-collisions/diag_extern_type_candidates/exb.err.expected:1-1` (needed) Per-module golden that no harness reads. Delete it.
  - It is read by glob. tests/fmt_property.sh (`for g in "$dir"/*.err.expected`) marks a file that fails --ast as negative by design. main.kai here fails --ast (conflicting extern type Color), this is the only *.err.expected, and there is no .fmt-class or negative marker. Removing it makes main.kai UNCOVERED and fails test-fmt-property (CI shards, walks all of examples/).

- `examples/namespace-collisions/diag_kind_candidates/kb.err.expected:1-1` (needed) Per-module golden that no harness reads. Delete it.
  - main.kai fails --ast (kind Metric declared in more than one module). This is the only *.err.expected in the directory, and the fmt_property.sh glob uses it to classify that file as negative. Removal makes it UNCOVERED and fails test-fmt-property.

- `examples/namespace-collisions/diag_type_position_owner/dp.err.expected:1-5` (needed) A prose note named as a golden; nothing reads it. Delete it.
  - dp.kai and main.kai both fail --ast (bare name Cfg). This is the only *.err.expected in the directory, so the fmt_property.sh glob depends on it. Without it both files are UNCOVERED and test-fmt-property fails.

- `examples/namespace-collisions/diag_type_position_owner_return/dp.err.expected:1-5` (needed) A prose note named as a golden; nothing reads it. Delete it.
  - dp.kai and main.kai both fail --ast. This is the only *.err.expected in the directory, so the fmt_property.sh glob depends on it. Without it test-fmt-property reports UNCOVERED and fails.

- `stage2/boot_compat/field_by_name.h:1-55` (uncertain) By-name record field entry points (kai_op_field*, kaix_field*) kept only for C emitted by boot compilers older than the constant-slot codegen.
  - docs/build-system.md:198 says to delete the header and its check once no supported boot predates the change. The change is 051484f2f, first in v0.198.0; VERSION is 0.210.2 and recent seed tags are 0.208-0.210.2, so default release and seed boots do not need it. The only consumers left are KAIC_BOOT=<path> with an old kaic2 (documented at :166 as accepting any binary, and boot_needs_compat returns yes for every path) or a clone holding only old seed tags. I did not verify that a pre-0.198 boot can still compile this tree. A kaic1 boot id gets no define. stage1 emits kai_op_field by name, but against its own stage0 runtime. tools/test-kaic-boot.sh asserts nothing about compat. The boot_compat/ procedure in the docs stays valid.

- `stage2/runtime.h:73-75` (uncertain) Conditional include of boot_compat/field_by_name.h under KAI_BOOT_COMPAT_FIELD_BY_NAME.
  - Same decision as X-legacy-1; it must go together with the header. The macro is defined only by tools/kaic-boot.sh (searched the whole tree). Release and seed boots do not need it; the old KAIC_BOOT=<path> case is the only open consumer.

- `tools/kaic-boot.sh:286-300` (uncertain) boot_needs_compat version matcher and COMPAT_DEF for boots below v0.198.
  - The version patterns cannot match current release or seed boots, but the 'path *' arm still fires for every KAIC_BOOT=<path>, a documented route. docs/build-system.md:198 names boot_needs_compat and gives the removal condition. Removal also needs edits to hop_a (lines 315-317), cmd_compat_flags, stage2/Makefile:249 (HOP_COMPAT) and docs:198.

- `tools/kaic-boot.sh:395-402` (uncertain) compat-flags subcommand (cmd_compat_flags) whose only job is to emit the old-boot define.
  - The only callers are stage2/Makefile:260 and :290. It matters only for a one-hop stage2.c from an old boot, that is, KAIC_BOOT=<path> or old stale seeds. Removal needs both Makefile call sites, the dispatch arm at line 422 and the docs:198 mention. Follows the X-legacy-1 decision.

- `tools/baselines/runtime-globals/kai_rc_reuse_total:1-1` (needed) Runtime-global audit entry for the legacy reuse counter; goes with X-legacy-5.
  - tools/runtime-global-audit.sh also scans stage0/runtime.h, which defines 'static int64_t kai_rc_reuse_total' at line 616, and matches entries by symbol name. Ran it on a scratch copy with the stage2 definition removed: with the baseline kept it exits 0; with the baseline deleted it fails with UNCLASSIFIED kai_rc_reuse_total.

- `tools/audit-canonical-aliases.sh:1-131` (uncertain) Migration audit for the prefix-to-canonical rename (<prefix>_<op> aliases and the typer's legacy-prefix fallback); the migration is finished and the fallback retired.
  - As wired it cannot fail (bug confirmed), and the fallback it was written for is gone (docs/stdlib-layout.md, Qualified surface). The script still encodes a live convention, canonical bare names in stdlib, and exits 1 on a new prefixed-only pub fn (reproduced with q_zzz). I found no other gate that checks this: the namespace matrix scripts have no prefix or canonical check. Deleting it or fixing the pipe is a policy choice. If deleted, also edit FAST_GATES (Makefile:236), the comments and tier1 echo near lines 624 and 678, and .PHONY if listed.

- `Makefile:930-936` (uncertain) test-canonical-aliases target for the finished alias migration.
  - Only runner of the script, and listed in FAST_GATES and the tier1 coverage comment. It currently gates nothing, so removal loses no enforcement today, but dropping the '| tail -6' would make it a working ratchet. Goes with X-legacy-8.

- `tools/kaic-boot.sh:110-115` (needed) kaic1-chain boot route, also the last fallback of KAIC_BOOT=auto, although stage 1 no longer compiles stage 2.
  - boot_kaic1 is called by resolve for both KAIC_BOOT=kaic1 (line 264) and the auto fallback (line 267). It is documented in docs/build-system.md (table; line 154 says it holds for trees stage 1 can still parse) and tested by tools/test-kaic-boot.sh (record, hops, freshness, auto fallback). That it cannot compile the current stage2 is a documented limitation; removing the mode is a feature change, not dead code.

- `stage2/Makefile:3473-3476` (needed) The --strict-holes step in test-holes accepts any nonzero exit.
  - The step can fail: it goes red if --strict-holes accepts a holed program. tools/test-kai-cli.sh:170-172 also checks only exit status, through the driver, so no other in-repo check found by grep for strict-holes pins the diagnostic. The weakness is partly real (a strict-only crash would pass), but an unrelated type error would not slip through, because line 3476 compiles the same file without the flag under set -e. Strengthen it, do not remove it.

- `stage2/compiler/modules_homes.kai:289-348` (needed) qtchk_expr's arms from EIntrinsic down, and qtchk_elems, are a plain fold over children.
  - The comment above qtchk_expr states the constraint: every variant is named so that a new one is a compile error rather than a position the check leaves unread. This check reads type annotations and record heads, which xp_positions does not enumerate (EVariantsOf yields no children), so a new type-carrying variant would be silently skipped after folding over xp_children.

- `tools/wasm-parity-baseline.txt:1-73` (needed) The WebAssembly and WASI allowed-difference lists (this file, wasm-native, wasi, wasi-native) carry at most group-level reasons, and their 'a closed one must be removed' rule is not enforced. Require a reason per entry and fail on a closed entry.
  - These lists are live gate inputs for the wasm and WASI ratchets, so nothing can go. Exiting 0 on closed gaps is deliberate in test-backend-parity.sh (prompt only, with flakiness rechecks). The true part: the list headers and docs/build-system.md say a closed entry `must be removed` and nothing enforces it, and the script's message names native-parity-baseline.txt even on wasm/wasi runs. Adding reasons or enforcement is an enhancement, not slop removal.

- `Makefile:347-348` (needed) The root test-prune-differential repeats the stage2 target (same script, same arguments).
  - docs/build-system.md:343 tells users to run 'make test-prune-differential' alongside the root-level prune-differential-combos and prune-differential. The stage2 copy is not reachable from the root, so deleting the root target breaks the documented command.

- `stage2/Makefile:2970-2989` (needed) test-monitor-ref-asan reimplements the asan row runner with a fixture loop.
  - MONITOR_REF_ASAN_FIXTURES is shared with test-monitor-ref-asan-native (3029, run by tier1-native.yml). A static gate row cannot read a make variable, so the list would be duplicated and the two halves could drift. The row also turns on UBSan. A define shared with test-perceus-asan is the safe way to remove the repeated loop.

- `stage2/Makefile:2995-3012` (needed) test-perceus-asan is the same loop as test-monitor-ref-asan and expressible as one row.
  - PERCEUS_ASAN_FIXTURES (16 names) feeds both this and the native sibling CI runs. A gate row would need a second copy as full paths. The loop duplicates test-monitor-ref-asan, but a shared define, not a row, is what would preserve the single list.

- `Makefile:1634-1634` (uncertain) The daily workflow runs the Perceus RC leak ledger twice: halves 1/2 and 2/2 in tier1-shard-4 and tier1-shard-5, then the whole ledger again in tier1-unsharded. Drop rc-leak-gate from tier1-unsharded.
  - Shards 4 and 5 cover all fixtures, so it is a rerun by fixture set, but not identical. daily.yml calls tier1-unsharded directly, so KAI_C_OPT is unset and bin/kai defaults to -O2 (cli_toolchain.kai:36). The shard halves export -O0. rc-leak-gate.sh builds through bin/kai, so this is the only -O2 run of the leak ledger I found in CI. Nothing documents that as intended: rc-leak-gate was in the list from before the halves both moved into shards.

- `.github/workflows/linux-aarch64.yml:168-173` (needed) The 64 KiB page check passes with zero iterations for a binary that is missing from the tarball or that readelf cannot read. It should require at least one LOAD alignment per binary.
  - No change needed in practice. The for-list behaviour is real (run in sh), but build-release.sh, earlier in the same job, runs objdump -T on the same four binaries on Linux and exits 2 if any is missing or unreadable, before packing the tarball. A zero-iteration pass would need a readable ELF with no LOAD segment.

- `examples/negative/ffi/legacy_extern_c_axiom.kai:1-11` (needed) Duplicate rejection of the removed extern_c axiom syntax, with a shorter needle.
  - It is the only golden under examples/negative for the removed extern_c axiom rejection, so the only test-check-parity (--check and --diags-json) pin for it, and it runs with the repo edition. The survivor's target runs a plain flagless kaic2 build.

- `examples/sequence/pipe_map_basic.kai:1-13` (uncertain) Identical map-pipe program and golden in sequence/ and sugars/.
  - Execution coverage is a subset of the sugars copy. But docs/ci-time-analysis.md:605-610 reviewed this pair and calls it legitimate, saying deletion drops an issue's anchor; the claim cites the doc without that conclusion.

- `examples/unions/simple_union.kai:1-24` (uncertain) Same union match program twice in one directory; only the phase narration differs.
  - Same code, golden, directory and runner. docs/ci-time-analysis.md:605-610 records a deliberate decision to keep both as separate phase anchors, so it needs an owner's call.

- `examples/sugars/m7b_4_at_state.kai:1-15` (uncertain) Same var/@/:= program twice in one directory.
  - Code identical and no check on the specialised lowering. However, ci-time-analysis.md keeps both anchors on purpose and lane docs name m7b_4.

- `examples/namespace-collisions/cache_warm_same_result/main.kai:1-4` (uncertain) Claims to check a warm cache but runs once per axis, so it repeats green_fn_homonym.
  - It adds no execution coverage over green_fn_homonym, but it is the only fixture of the cache/warm matrix cell. Making the harness compile it warm (B2) is the better fix than deleting it.

- `examples/namespace-collisions/cache_warm_same_result/fa.kai:1-1` (uncertain) Module of the redundant cache_warm_same_result fixture.
  - Module of cache_warm_same_result; follows its main.kai verdict.

- `examples/namespace-collisions/cache_warm_same_result/fb.kai:1-1` (uncertain) Module of the redundant cache_warm_same_result fixture.
  - Module of cache_warm_same_result; follows its main.kai verdict.

- `examples/negative/ffi/extern_fn_signature_conflict/main.kai:1-7` (needed) Second copy of the extern signature conflict fixture.
  - It is the only extern function signature conflict under examples/negative, so the only --check and --diags-json parity run for this cross-module diagnostic. The namespace axes never run test-check-parity.

- `examples/negative/ffi/extern_fn_signature_conflict/xa.kai:1-3` (needed) Module of the duplicate extern conflict fixture.
  - Module of the needed negative/ffi extern conflict fixture.

- `examples/negative/ffi/extern_fn_signature_conflict/xb.kai:1-3` (needed) Module of the duplicate extern conflict fixture.
  - Module of the needed negative/ffi extern conflict fixture.

- `examples/pipes/trailing_pipe_still_works.kai:1-15` (needed) The trailing-pipe fixture contains only leading pipes, leaving a copy of leading_pipe_apply. Restore it rather than delete.
  - It is meant to be the only trailing |> regression. Restore the pre-e4b705070 body (it still runs and prints 9 with installed kai 0.210.2) and add it to tests/fmt_tree_exempt.txt; do not delete.

- `tests/fmt_ledger.sh:19-19` (needed) 'before and after a lane'
  - 'Run it before and after a lane' in fmt_ledger/km_ledger is a usage instruction for a report, not a lane name or history.

- `tools/publish.sh:2-29` (needed) 4 tagged lines (mostly lane-* file globs; strip only narrative)
  - The tagged lines are the actual lane-* file globs and the sed step the script documents; no narrative found in lines 1-32.

- `tools/rc-native-census-skips.txt:1-11` (uncertain) 'closing lane' wording; same in tools/native-perf/benches/rb_tree.kai:1-35 (#210) and native-selfhost-baseline.txt:23 (#1021)
  - The 'closing lane removes the line' text is a live procedure; only the #210 and #1021 tags elsewhere are clear provenance.

- `examples/literals/binary_basic.kai:1-2` (uncertain) Remaining example dirs with tags (literals, modules*, editions, imports, actors, intervals, records, types, library_mode, llvm, string, tco, typer, aspirational, fmt, migrate, numeric, sequence, kir, packages and single-file dirs; also example .sh/Makefile)
  - Catch-all over many directories including scripts and fmt inputs; only one literals sample read, so not verified file by file.
