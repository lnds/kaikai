# no-line-changes

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. These save no lines; confirmed by the reader and one defender.

## `stage0/Makefile`

- **3-6** (P433-18, C2-history): Issue number in the LDLIBS_M comment; rewrite without 'issue #343'.
  - Evidence: '# issue #343 — math/real libm bindings live in stage0/runtime.h.'
  - Defence: The issue number is banned by CLAUDE.md. The -lm explanation must stay. Comment-only reword, rated high only because stage0 is frozen.

- **3-6** (X-comments-history-129, C2-history): 'issue #343' (same at stage1/Makefile:3-6, which also cites a dated decision doc at 119)
  - Evidence: tags
  - Defence: Only the issue tag goes (the -lm trap and the docs/decisions pointer stay); frozen stage0/stage1.

## `stage0/emit.c`

- **85-1830** (X-comments-history-75, C2-history): 13 tagged blocks
  - Evidence: same list
  - Defence: Sampled: phase/issue tags; bodies stay, stage0 frozen.

- **129-132** (P436-7, C2-history): Issue number in the cur_fn comment.
  - Evidence: 'Issue #42 — TCO state'. Only the tag needs to go. Line 410 and line 826 carry the same tag, and line 455 cites issue #343.
  - Defence: CLAUDE.md bans issue numbers in comments. Remove only the tag; the cur_fn explanation stays.

- **220-223** (P436-4, C4-false-comment): Says pat_add_locals is used by emit_pat_binds.
  - Evidence: emit_pat_binds (1168-1232) never calls it. The callers are the use counter, collect_free_vars, emit_match and emit_let.
  - Defence: Grep of emit.c shows emit_pat_binds never calls pat_add_locals; its callers pair the two. Fix the wording and keep the note that the PAT_BIND node is the binding identity.

- **279-294** (P436-5, C4-false-comment): The doc block for count_local_uses sits above count_ident_use, detached from its function.
  - Evidence: Line 295 is count_ident_use's own comment. count_local_uses is defined at 341. The fix is to move the block.
  - Defence: The block describes count_local_uses (defined at 341) but sits above count_ident_use. It carries real invariants, so move it rather than delete it.

## `stage0/lexer.c`

- **256-264** (P436-31, C4-false-comment): The string-literal doc block sits above skip_string_in_interp, not lex_string.
  - Evidence: Line 265 is the comment for skip_string_in_interp. lex_string is at 290 with no header.
  - Defence: Misplaced above skip_string_in_interp. It documents the accepted literal syntax, so move it to lex_string.

- **384-386** (P436-32, C4-false-comment): The lex_operator comment sits above single_char_token.
  - Evidence: lex_operator is defined at 421 and line 387 starts the real single_char_token comment.
  - Defence: The comment describes lex_operator but sits above single_char_token. Move it.

## `stage0/main.c`

- **4-7** (P436-36, C4-false-comment): The header flag list omits --test.
  - Evidence: main.c:59 parses --test and usage() at 44 documents it.
  - Defence: The header omits --test, which main parses and usage() documents. Add it or drop the duplicated list.

## `stage0/parser_expr.c`

- **376-378** (P439-9, C4-false-comment): Comment says the parser must avoid grabbing the block braces of if/while, but the code takes any uppercase IDENT followed by '{' as a record literal (and there is no while).
  - Evidence: Line 379 is the only condition. `if c == Red { ... }` fails in a scratch kaic0 build with 'expected `:` after field name'.
  - Defence: The claim that block braces are not grabbed is false: kaic0 rejects `if c == Red { ... }`. There is no while. Rewrite to state the limitation rather than delete the comment.

## `stage0/runtime.h`

- **23-2329** (X-comments-history-70, C2-history): 61 comment blocks (70 lines) with issue/phase/lane tags; strip tags
  - Evidence: mechanical tag match; per-block list in <tmp>
  - Defence: Sampled tagged list shows issue and phase provenance (some 'legacy' hits are false matches); in-line tag strip only, in frozen stage0.

- **78-844** (P439-28, C2-history): Issue numbers and lane or phase labels in comments throughout this section; strip the ids and keep the rationale.
  - Evidence: Lines 78 (#611, Phase R1), 175 (Lane 4 #473), 176 (#417), 364 and 378 (#440), 404 (#296), 412 (Lane DIAG #293), 600 (#120), 614 (#118), 670, 684, 704 (#291), 804, 844 (#296). CLAUDE.md bans tracker ids in comments.
  - Defence: CLAUDE.md line 130 bans issue numbers and lane names in comments, with no stage0 exemption found. Strip ids only and keep the rationale. Ids are also at 622-627 (#812), 703 and 843 (the grep lines, not 704/844).

- **395-398** (P439-21, C2-history): KaiValue header comment narrates the former size and where fields moved from.
  - Evidence: 'so the variant node is 48 B (...), down from 80 ... `slot_mask` / `variant_name` moved to tag→* tables.'
  - Defence: Only the wording 'down from 80' and 'moved to' is history. The 8-byte header and 48-byte variant node layout, stage2 mirroring, and where slot_mask and variant_name live are invariants. Reword with essentially no line saving.

- **408-409** (P439-22, C4-false-comment): Says vanilla builds keep a 'two-word header'; the header is 8 bytes (one word). The same claim is at lines 863-864.
  - Evidence: Lines 396-402: int32 rc + uint8 tag + uint8 var_n_args + uint16 variant_tag = 8 bytes, which line 397 itself states.
  - Defence: The header is int32+uint8+uint8+uint16 = 8 bytes. Lines 862-864 call the added void* 'one extra word', so a two-word header is wrong there too. Fix the wording in both places.

- **413-415** (P439-23, C4-false-comment): Says the emitter sets the scope via kai_set_scope_fn(<name>) at the top of each function (repeated at 1017-1018). The emitter emits kai_scope_enter.
  - Evidence: stage1/compiler.kai:5325 emits `KaiScopeGuard _kai_sg = kai_scope_enter("`. kai_set_scope_fn is only called by kai_scope_enter (line 1047).
  - Defence: stage1/compiler.kai:5325 emits kai_scope_enter (with scope restore), and kai_set_scope_fn is only called from it. Fix the name here and at 1017-1018; the rest of the comment is useful.

- **870-870** (P439-26, C4-false-comment): KaiRcSite.tag is described as the dominant tag observed at the site; it is the first tag seen.
  - Evidence: kai_rc_site_lookup sets b->tag only when inserting the bucket (lines 899-903) and never updates it.
  - Defence: b->tag is assigned only when the bucket is inserted (line 902), and no other write to that struct's tag was found. It is the first tag seen, so fix the wording.

- **2351-5269** (X-comments-history-71, C2-history): 61 tagged blocks (74 lines)
  - Evidence: same list
  - Defence: Sampled: provenance tags; strip tags only, stage0 frozen.

- **2359-2359** (P443-3, C4-false-comment): Hard-coded source line reference is stale: kai_check_cancel_yield_point is not near line 8868.
  - Evidence: The body is at line 11923.
  - Defence: The body is at line 11923, not 8868. Only the line reference should be dropped.

- **5340-9272** (X-comments-history-72, C2-history): 61 tagged blocks (77 lines)
  - Evidence: same list
  - Defence: Sampled: provenance tags; strip tags only, stage0 frozen.

- **7199-7208** (P448-6, C2-history): Bench, check and shrink comments carry issue numbers, version plans and lane splits (also 7348-7358, 7473-7475, 7699). Contained in P448-1 and P448-2.
  - Evidence: 'bench v1.x (issue #437)', 'see issue #40 for the split plan'; the repo bans issue numbers and plan narrative in comments.
  - Defence: Issue numbers, version plans and split plans, which the repo rules ban in comments. The warmup and env-knob description is worth keeping.

- **7371-7373** (P448-4, C4-false-comment): Says reseeding through a KAI_CHECK_SEED env var lands in v1.x; nothing reads that variable. Contained in P448-1.
  - Evidence: grep KAI_CHECK_SEED finds only this comment and a docs lane note.
  - Defence: Nothing reads KAI_CHECK_SEED; only this comment, its stage2 copy and a lane doc mention it. Keep the fixed-seed reproducibility sentence and drop the version plan.

- **7495-7510** (P448-5, C4-false-comment): The shrinker comment says String deletes the first byte, else shrinks the first non-'a' byte toward 'a'. Only deletion is implemented. Contained in P448-1.
  - Evidence: kai_shrink_string (7540-7548) returns the tail whenever len > 0 and NULL otherwise.
  - Defence: kai_shrink_string only drops the first byte and otherwise returns NULL, so the described fallback toward 'a' does not exist.

- **7802-9844** (P448-7, C2-history): Comments throughout the handlers narrate milestones, issues and phases (7802, 7829-7840, 7975, 8072-8082, 8115, 8217, 8303-8312, 8438-8446, 8839-8848, 9266-9272, 9453-9471, 9522-9529). Contained in P448-3.
  - Evidence: 'm12.8 Phase 4b', 'Issue #620 — Phase R3', 'm7b #2b', and at 9453-9471 the history of three slot representations. The durable fact there is: raw .i64 with mask 1, matching the emitter.
  - Defence: Read the samples at 7802, 7826-7840 and 9453-9471: milestone and issue narrative. The durable fact (raw .i64 slot, mask 1) should stay.

- **8048-8051** (P448-8, C4-false-comment): Says the env list is built with list_append; the code conses while iterating in reverse. Contained in P448-3.
  - Evidence: Lines 8055-8068 loop from count-1 down and call kai_cons.
  - Defence: The code conses while iterating from count-1 down and never calls list_append. The stated head order is right, the described mechanism is wrong.

- **8363-8383** (P448-9, C4-false-comment): NetTcp header says 'Six ops, all blocking in v1'. There are seven handlers and they park on the reactor. Contained in P448-3.
  - Evidence: connect, listen, accept, send, recv, recv_timeout and close; accept, send and recv call kai_reactor_park_socket_*.
  - Defence: There are seven handlers (including recv_timeout), and accept, send and recv park on the reactor. The record-shape and IPv4 notes are worth keeping.

- **8679-8685** (P448-10, C4-false-comment): Says macOS lacks MSG_NOSIGNAL and that the install side makes SIGPIPE ignored; the stage0 header installs no SIGPIPE disposition. Contained in P448-3.
  - Evidence: The macOS SDK sys/socket.h defines MSG_NOSIGNAL; grep SIGPIPE in stage0/runtime.h hits only this comment.
  - Defence: The current macOS SDK sys/socket.h defines MSG_NOSIGNAL (line 596), and the header installs no SIGPIPE disposition; grep for SIGPIPE hits only this comment.

- **8940-8946** (P448-15, X1-duplicate): _kai_net_make_udpsocket is identical to _kai_net_make_listener. Contained in P448-3.
  - Evidence: Both build a record of fields fd and port.
  - Defence: Body identical to _kai_net_make_listener (fields fd and port), in the same translation unit and defined earlier.

- **8980-8990** (P448-16, X1-duplicate): Three integer record-field readers differ only in the field name (also 9441-9451). Contained in P448-3.
  - Evidence: _kai_net_record_fd, _kai_net_record_port and _kai_process_record_pid share one loop body.
  - Defence: The fd, port and pid readers differ only in the field name string; no behavioural difference.

- **9016-9038** (P448-18, X1-duplicate): IPv4 bind-address setup with the getaddrinfo fallback is copied from TCP listen into UDP bind. Contained in P448-3.
  - Evidence: Lines 8543-8565 and 9016-9038 differ only in the socktype hint.
  - Defence: Compared both blocks: they differ only in the socktype hint and comment text.

- **9088-9100** (P448-17, X1-duplicate): The [Int]-to-byte-buffer materialisation is repeated between TCP send and UDP send. Contained in P448-3.
  - Evidence: Lines 8656-8668 and 9088-9100: count cells, malloc, mask with 0xff.
  - Defence: Same count, malloc and mask loop, with the same out-of-memory message as TCP send.

- **9191-9221** (P448-11, C4-false-comment): Signal header describes blocking signals with sigprocmask and sigwait on the OS thread. The code unblocks them, installs a sigaction handler and parks the fiber. Contained in P448-3.
  - Evidence: kai_default_signal_on uses SIG_UNBLOCK plus _kai_signal_install_handler; kai_default_signal_await calls kai_reactor_park_signal.
  - Defence: The code does SIG_UNBLOCK, installs a sigaction handler and parks the fiber. The sigprocmask and sigwait rationale and the 'blocks the OS thread' limitation are false.

- **9385-9425** (P448-12, C4-false-comment): Process header says exec failure panics, all ops block and wait parks the OS thread in waitpid, and points to stage2/compiler.kai. Contained in P448-3.
  - Evidence: The child calls _exit(127) on execvp failure (9567); wait uses WNOHANG and kai_reactor_park_pid (9598-9603); stage2/compiler.kai does not exist and no builtin_process_decl is found.
  - Defence: fork failure does fprintf and exit(1), exec failure does _exit(127), and wait uses WNOHANG plus reactor parking. stage2/compiler.kai does not exist. The field-name and raw-signo notes are still valid.

- **9385-12036** (X-comments-history-73, C2-history): 59 tagged blocks (83 lines)
  - Evidence: same list
  - Defence: Sampled: provenance tags; strip tags only, stage0 frozen.

- **9482-9488** (P448-14, X1-duplicate): _kai_process_err has the same body as _kai_net_err. Contained in P448-3.
  - Evidence: Lines 8385-8391 and 9482-9488: strerror, fallback text, Err variant, resume.
  - Defence: Same body as _kai_net_err at 8385, which is defined earlier in the same header with no conditional guard between them. Only matters if P448-3 is rejected.

- **9663-9665** (P448-13, C4-false-comment): Says the log level field is left-padded; the strings are padded on the right. Contained in P448-3.
  - Evidence: The literals are "INFO " and "WARN ".
  - Defence: "INFO " and "WARN " are padded on the right, so 'left-padded' is wrong. It is a one-word fix.

- **10292-10292** (P448-26, D1-impossible): `if (n > 0)` is always true after the preceding `if (n <= 0) break;`.
  - Evidence: Lines 10288-10292.
  - Defence: n is not modified after 'if (n <= 0) break;', so the test is always true.

- **11653-11657** (P451-10, C4-false-comment): Says a child walks an inherited evidence chain cloned at spawn time.
  - Evidence: spawn_spawn (11198-11205) sets evidence_top = NULL and states the child does not inherit the parent's stack.
  - Defence: spawn_spawn sets evidence_top = NULL and says the child does not inherit the stack, so the comment is false. Rewrite in place; the trap-exit rationale stays.

- **11851-11853** (P451-12, C4-false-comment): Says the runtime EvCancel mirror is two pointers wide.
  - Evidence: struct KaiRtEvCancel (11855-11860) has four fields: handler_id, env, state, raise.
  - Defence: The struct has four fields, so 'two pointers wide' is false. Fix the sentence and keep the layout convention.

## `stage0/runtime_llvm.c`

- **20-2820** (X-comments-history-74, C2-history): 41 tagged blocks (47 lines)
  - Evidence: same list
  - Defence: Sampled: lane and issue tags; bodies stay, stage0 frozen.

- **112-898** (P451-33, C2-history): Issue numbers and lane or milestone labels in section headers and comments. Strip in place.
  - Evidence: 'numeric lane A' (112), 'KIR Lane 1.2 Parte B' (185, 738), 'm13' (208), '#87' (287), 'M3b/M3c' (313, 319), '#86' (323), '#1130' (378), '#747' (653, 749), 'M3e' (898).
  - Defence: Issue numbers and lane or milestone labels confirmed at the cited lines; banned by CLAUDE.md. Strip in place.

- **138-139** (P451-28, C4-false-comment): The unsigned-division comment sits over the int/real conversion shims instead of udiv_chk and umod_chk.
  - Evidence: Lines 140-141 are kaix_int_to_real_raw and kaix_real_to_int_raw; 142-143 are the unsigned ops.
  - Defence: The comment sits above the int/real conversion shims. Move it above udiv_chk and umod_chk.

- **409-2310** (X-comments-history-32, C4-false-comment): Comments cite absent core_prims.kai(409), kir_lower_variant.kai(813), emit_c.kai(1426,1853), emit_llvm.kai(2310)
  - Evidence: basename check; emit_c.kai appears 15 times in 12 files
  - Defence: All five cited files are absent from git ls-files; stage0 is frozen, so only a comment rename, if touched at all.

- **928-934** (P454-27, C4-false-comment): Points to emit_c's emit_match_arm_reuse_cons, which no longer exists. The same stale 'mirrors emit_c' pointers appear at 1426, 2807 (emit_trmc_cons_step) and 2850 (emit_main_wrapper).
  - Evidence: grep finds none of those functions in stage2/compiler after b904d4687. The ownership rule in the comment should stay.
  - Defence: emit_match_arm_reuse_cons no longer exists (only comments mention it). The borrow/owned ownership rule in the same comment is a real invariant and stays.

- **1034-2629** (P454-29, C2-history): Issue numbers and plan or lane labels in comments on live code: #872 (1034, 1087), tarea C (1171), M12 (1285), FFI v1 #260 (1373), numeric lane A (1386, 1634), m13 (1425), #522/#523 (1579, 1602), Lane 4 #473 (1622), m7c (1735, 1754, 1994), #622 (1811), net-tcp-v1 (2078), #352/#354/#141/#140 (2142-2228), #771 Phase 1 (2328), m7c-d (2485), Option C (2629).
  - Evidence: Repo CLAUDE.md bans issue numbers, lane names and narrative in comments.
  - Defence: CLAUDE.md of the repo bans issue numbers and lane names in comments; the cited tags are present and no script greps for them in this file (searched Makefiles, tools and CI). Edit the text only.

- **1880-1881** (P454-21, C4-false-comment): Says the evidence node is reserved as [9 x ptr]; it is 11.
  - Evidence: Line 1882 asserts sizeof(KaiEvidence) <= 11 * 8, and emit_native_fx.kai:312-314 has nfx_node_slots() = 11.
  - Defence: Says [9 x ptr] while nfx_node_slots() is 11 and the assert below uses 11. The comment should be corrected, not dropped.

## `stage1/Makefile`

- **46-50** (P454-31, H1-masked-gate): test-tokens pipes both compilers into awk without pipefail, so their exit status is lost.
  - Evidence: set -e sees only awk's status. If both kaic1 and kaic0 fail on a file with empty stdout, diff succeeds and it prints 'tokens OK'.
  - Defence: Recipe uses set -e without pipefail, so only awk's status is seen. Partial mitigation: a one-sided failure shows in the diff, and test-check/test-run would catch a general compiler crash, but not a --tokens-only failure on both sides or a crash after full output.

- **53-64** (P454-32, T2-weak-oracle): test-ast says --ast must produce output and that equivalence is checked downstream by comparing C output; it checks only the exit status.
  - Evidence: Line 62 redirects to a file that is never inspected, so an empty AST dump passes. test-run compares program stdout, not C text.
  - Defence: The .ast file is never read, so an empty dump passes. No later check compares stage1 against stage0 C text: test-run diffs program stdout and selfhost compares kaic1 with kaic1b.

- **66-67** (P454-33, C4-false-comment): test-check claims to run lex, parse and check without emission, but it runs the default command, which emits C.
  - Evidence: Line 72 is `./$(TARGET) $$f > /dev/null`; test-run line 84 uses the same invocation to produce the .c file.
  - Defence: Line 72 runs the default command, the same one test-run line 84 uses to produce the .c file, so emission does happen.

- **103-106** (P454-30, H1-masked-gate): test-blocks discards both test binaries' exit status with || true and compares only their stderr files.
  - Evidence: If both binaries crash after writing the same stderr, or exit with different codes and the same text, the target prints 'tests OK'. The status is never saved or compared.
  - Defence: Confirmed by reading: both exit statuses are discarded with || true and only stderr is diffed. No other stage1 target runs --test binaries (selfhost compares emitted C). The examples with tests use passing asserts, so no expected non-zero exit justifies discarding it.

## `stage1/compiler.kai`

- **205-205** (P457-14, D1-impossible): `string_length(text) == 1 and` is redundant before `text == "_"`.
  - Evidence: String equality with "_" already implies length 1.
  - Defence: Equality with "_" implies length 1. The check is at most a trivial short-circuit, with no semantic role.

- **428-429** (P457-40, C2-history): Issue numbers in comments: here (#744), also at 465, 512, 1103, 1951, 2986 and 3535 (#744, #315, #328, #343). Rewrite to drop the numbers.
  - Evidence: Repo and user rules ban tracker ids in comments. Each comment has durable content apart from the number (2986/3535 keep 'libm bindings').
  - Defence: Tracker ids are banned by the repo rules and the surrounding text is durable. The list is incomplete (also 3782, 4249, 4302 and others). The '#315' inside the TkError string at line 514 is diagnostic output, not a comment, and is out of scope.

- **428-4460** (X-comments-history-76, C2-history): 24 tagged blocks
  - Evidence: same list
  - Defence: Sampled: issue and lane tags; bodies stay, stage1 frozen.

- **1388-1388** (P457-29, C4-false-comment): Banner says 'primary expressions — placeholders for later implementations' above the complete implementation.
  - Evidence: parse_primary (1391-1427) and the functions it calls are fully implemented.
  - Defence: parse_primary below is fully implemented. Keep the banner and drop 'placeholders for later implementations'.

- **1949-1949** (P457-13, A1-speculative): parse_list_pattern_loop has a rest parameter that is always None and never read.
  - Evidence: Call sites 1945 and 1992 pass None, and the body never references rest.
  - Defence: rest is never read in the body and both call sites pass None.

- **2278-2286** (P457-39, C2-history): skip_effect_row comment carries the plan label 'm12.8.x phase 4'.
  - Evidence: Plan labels are banned by the repo rules. The behaviour description stays.
  - Defence: Only the 'm12.8.x phase 4' prefix goes, edited in place, so no net lines. The description stays.

- **3389-3396** (P457-31, C4-false-comment): The EVar comment says tags 0..10 are reserved for builtins and user variants start at 11.
  - Evidence: builtin_variants assigns SigWinch = 11 (3481), user_variant_tag_base() is 12 (3485), and stage0/emit.c:37 defines KAI_USER_VARIANT_TAG_BASE 12.
  - Defence: builtin_variants reaches tag 11 (SigWinch) and user_variant_tag_base is 12. Fix the numbers; the rest of the comment carries a real invariant.

- **3646-3647** (P457-32, C4-false-comment): RInt is documented as used only by emit_object.
  - Evidence: rprelude_table has several RInt prims, for example native_ctx_ok (3692), native_ctx_reg_slot (3702) and llvm_buf_len (3729).
  - Defence: Many prims are RInt (native_ctx_ok, llvm_buf_len, native_target_abi and others). Reword 'only emit_object'; the boxing explanation is needed. Line 5641 repeats the same false claim.

- **3813-6954** (P460-8, A1-speculative): `src` is threaded through the entire emitter (emit_expr and all its helpers) and never read.
  - Evidence: After stripping `(src,` and `src: String` from lines 3813-6954, no use of `src` as a value remains (about 118 pass-through sites).
  - Defence: A script stripped the src parameter and pass-through occurrences from 3813-6954 and found no remaining use of src as a value in code.

- **4293-4297** (P460-23, C4-false-comment): Says is_alias=false for the top-level _scr and _letv; both are passed is_alias=true.
  - Evidence: emit_match_arm at 4435 and emit_let_stmt at 5254 both pass true.
  - Defence: Both _scr (match arm) and _letv (let) are passed is_alias=true. Rewrite rather than delete; the is_alias contract is worth keeping.

- **5074-7309** (X-comments-history-77, C2-history): 24 tagged blocks
  - Evidence: same list
  - Defence: Sampled: issue tags; bodies stay, stage1 frozen.

- **5250-5253** (P460-24, C4-false-comment): Says 'With is_alias=false, PBind transfers raw'; the call right below passes true.
  - Evidence: Line 5254: emit_pat_binds(src, pat, "_letv", true, ...).
  - Defence: The call at 5254 passes true, contradicting the comment. Reword and keep the note on why _letv is decref'd.

- **5575-5610** (P460-13, G1-dead): Stale entries in native_handle_fns name functions that do not exist: nemit_field_read, nbuf1, nbuf2, nemit_reuse_variant_call, nemit_apply_call, nslot_type_of_tag, nemit_evf_slot_node. Lines are already counted in P460-12.
  - Evidence: grep -rw over stage2/**/*.kai finds zero non-comment hits for each. The list is also far behind: about 172 `: Handle` fns in stage2/compiler/emit_native*.kai are unlisted, contrary to the 'MUST be listed' comments.
  - Defence: grep -rnw over all .kai files finds nemit_field_read, nbuf1, nbuf2, nemit_reuse_variant_call, nemit_apply_call, nslot_type_of_tag and nemit_evf_slot_node only in this list.

- **6077-6087** (P460-10, A1-speculative): pcs_is_non_last takes `line` and `col` and never reads them, and its name describes the abandoned last-use rule.
  - Evidence: The body uses only in_lam_here, last_use_for and the use count.
  - Defence: The body never reads line or col.

- **6937-6954** (P460-9, A1-speculative): emit_program's `file` parameter is unused.
  - Evidence: The body at 6938-6953 never mentions `file`; the single caller at 7312 passes path.
  - Defence: The identifier file occurs only in the signature of emit_program.

- **7029-7029** (P460-39, C2-history): User-visible --help text ends with 'issue #318' (the number also recurs in comments at 6997, 7036 and 7065).
  - Evidence: eprint in usage().
  - Defence: Issue number in --help output. A grep for the help text and 'issue #318' found no test that asserts on it.

- **7033-7043** (P460-27, C4-false-comment): load_prelude's doc comment sits above `type Prelude`, merged with the type's own comment.
  - Evidence: Lines 7033-7039 describe the function that starts at 7045; 7043 declares the type.
  - Defence: Misplaced doc comment: 7033-7039 describe load_prelude but sit above type Prelude. Move it; nothing to delete.
