# dup: stage2-runtime

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/runtime/core_basic.h`

### 416-435  net 18, risk low, duplicate-logic
- **Claim** (P233-5, X1-duplicate, 416-435): kai_string_concat_all_impl re-implements kai_string_join_impl with no separator (same two-pass measure, allocate, memcpy loops).
  - Evidence: join_impl (438-467) with sep = NULL gives slen 0 because kai_is_ptr(NULL) is 0 (types.h:596-598), and all separator copies are guarded by slen > 0. concat_all can be a one-line call once join_impl is declared first. No users outside this file.
  - Copy that stays: stage2/runtime/core_basic.h:438
  - Defence: Same behaviour: with sep NULL, kai_is_ptr is 0 (types.h:596), so slen is 0 and no separator is copied. The only caller is core_basic.h:961, which can call join_impl(xs, NULL), so no forward declaration is needed. stage0/runtime.h has its own frozen copy and nothing references the stage2 static by string. Move the O(n^2) rationale comment to the survivor.
- **Claim** (X-dups-runtime-12, X1-duplicate, 416-435): kai_string_concat_all_impl is kai_string_join_impl with no separator, and can be return kai_string_join_impl(xs, NULL).
  - Evidence: join computes slen = kai_is_ptr(sep) && ... ? len : 0, and kai_is_ptr(NULL) is false (types.h:596-598), so both passes reduce to concat_all. It adds only a count and a per-element branch.
  - Copy that stays: stage2/runtime/core_basic.h:438
  - Defence: kai_is_ptr(NULL) is false (types.h:596-598), so join with NULL gets slen 0 and copies the same bytes under the same element guards. The only caller is core_basic.h:961. It needs a forward declaration because join is defined later. stage0/runtime.h has its own frozen pair, which is unaffected.
- **Second judge** (remove, net 18, risk low): join with a NULL sep gives slen 0 because kai_is_ptr(NULL) is false, so output and borrowing are identical. Only the core wrapper calls concat_all_impl in the stage2 runtime. Move the O(n) rationale to the join comment.

## `stage2/runtime/core_fileio.h`

### 47-1019  net 55, risk low, duplicate-logic
- (entry withheld, ask the maintainer)
- **Claim** (X-dups-runtime-1, X1-duplicate, 53-996): The String-to-path-buffer copy (plen clamp, memcpy, NUL terminator) is written out at each File primitive. One helper, which should also reject over-long paths, replaces them.
  - Evidence: grep for 'sizeof(pbuf|fbuf|tbuf|rbuf) - 1' matches lines 53,111,172,188,213,214,243,303,365,412,433,457,630,700,994, with the same three or four line shape. removable_lines counts only those idiom lines, not the whole span.
  - Copy that stays: stage2/runtime/core_fileio.h:53
  - Defence: The grep confirms the repeated clamp, memcpy and NUL idiom (about 15 buffers in core_fileio.h). No gate or generator greps these bodies and nothing needs them written out. Net is about 20 after a helper of about 7 lines. The helper must be defined before core_ops_io.h, and adding over-long rejection is a behaviour change (bug B2) that adds lines.
- **Claim** (P235-2, X1-duplicate, 134-145): write_chunk re-implements the EINTR and partial-write loop of _kai_write_all.
  - Evidence: _kai_write_all at core_ops_io.h 809-822 has the same loop and returns errno. It is already visible here, since core_fileio.h calls it at line 516.
  - Copy that stays: stage2/runtime/core_ops_io.h:809
  - Defence: The loop behaves the same as _kai_write_all (EINTR retry, partial writes, returns errno). core_ops_io.h is included before core_fileio.h, so there is no visibility problem. Lines 134-145 reduce to one call.
- **Claim** (X-dups-runtime-5, X1-duplicate, 183-431): Err-from-literal results are open-coded as kai_str plus kai_variant_u, although _kai_file_err at line 36 does exactly that.
  - Evidence: Sites at 184, 205, 208, 239, 296, 299, 408 and 429 are each a two-line form of _kai_file_err(msg).
  - Copy that stays: stage2/runtime/core_fileio.h:36
  - Defence: The sites at 184, 205, 208, 239, 296, 299, 408 and 429 are literal-message versions of _kai_file_err (line 36), which builds the same variant. That is eight two-line pairs becoming one line each.
- **Claim** (P235-3, X1-duplicate, 184-629): The String-argument Err results are built inline (kai_str, then kai_variant_u(3, "Err", ...)) although _kai_file_err does exactly that. The same applies to read_file, write_file and file_append in core_ops_io.h if the helper moves there.
  - Evidence: _kai_file_err is at core_fileio.h 36-39. Inline copies are at core_fileio.h 184-185, 205-206, 208-209, 239-240, 296-297, 299-300, 408-409, 429-430, 454, 574, 627, and core_ops_io.h 728-729, 778-779, 781-782, 829-830, 832-833.
  - Copy that stays: stage2/runtime/core_fileio.h:36
  - Defence: _kai_file_err does exactly kai_str plus the Err variant. Only the two-line sites save a line: 8 in core_fileio.h and 5 in core_ops_io.h (the helper must move to core_ops_io.h). The sites at 454, 574 and 627 save none.
- **Claim** (P235-7, C2-history, 229-235): The binary file IO comment narrates issues and a refactor (#482, #345, #452, #488).
  - Evidence: 'Issue #482 (follow-up to #345) + Array[Byte] refactor (prereq for #452): ... post-#488'. Lines 164-166 and 346 carry 'Issue #345' and 'Issue #344' prefixes of the same kind.
  - Defence: Issue numbers and refactor history only. The durable facts are that the pair works on Array[Byte] and consumes its arguments. The issue prefixes at 164 and 345 should go too.
- **Claim** (P235-4, X1-duplicate, 246-270): file_read_bytes repeats the fopen, directory rejection, fseek, ftell and fseek error ladder of read_file. A shared slurp helper returning a buffer and length serves both.
  - Evidence: core_ops_io.h 735-759 is line-for-line the same ladder, including the comment about the Linux ext4 EOF sentinel.
  - Copy that stays: stage2/runtime/core_ops_io.h:735
  - Defence: The open, directory-reject and fseek/ftell ladder is the same as in read_file. The buffers differ: read_file freads straight into a kai_heap_malloc String, read_bytes into a plain malloc temporary. So only an open-and-size helper works without an extra copy or allocator mismatch, and the saving is smaller than claimed.
- **Claim** (X-dups-runtime-4, X1-duplicate, 246-270): file_read_bytes repeats read_file's sequence of fopen, directory rejection, fseek/ftell sizing and per-step error returns. A shared open-and-size helper covers both.
  - Evidence: core_fileio.h:246-270 matches core_ops_io.h:735-759 line for line (km group of 28 lines). The functions diverge only after sizing (String versus Array[Byte]).
  - Copy that stays: stage2/runtime/core_ops_io.h:735
  - Defence: core_fileio.h:246-270 and core_ops_io.h:735-759 are the same open, directory check, seek and tell sequence with identical errors. They diverge only at allocation, and no gate or comment requires two copies. Net is about 16 after helper and call-site overhead.
- **Claim** (P235-5, X1-duplicate, 361-670): dir_list_entries and dir_list_dir duplicate the readdir collect loop: dot filtering, growable name array and reverse cons build. They differ only in the kind-letter prefix and the Result wrapper.
  - Evidence: Compare core_fileio.h 374-399 with 638-663: same cap=16 growth, same '.'/'..' test, same reverse kai_cons(kai_str_dyn) loop.
  - Copy that stays: stage2/runtime/core_fileio.h:361
  - Defence: The growth, dot filter and reverse cons loops match. The differences are the kind letter (needs the live dirent) and the error contract (nil against Err). A collector that takes an open DIR* plus a kind flag keeps both, leaving each caller its own open-error path.
- **Claim** (P235-9, C2-history, 887-900): The read_bytes comment carries issue numbers, a plan label ('R3 unification') and history about stage 0 and predating the reactor.
  - Evidence: 'Issue #453 + #620', 'R3 unification: ...', 'it predates the reactor and is reachable from stage 0 binaries'.
  - Defence: Issue numbers, plan label and history. Keep: short or empty result at EOF; read(2) plus the shared buffer with no stdio in between (the invariant B1 is about); the flat path blocks and polls on EAGAIN while the handler parks the fiber.

## `stage2/runtime/core_ops_io.h`

### 189-202  net 14, risk low, duplicate-logic
- **Claim** (P235-12, X1-duplicate, 189-202): kai_fixed_gt is kai_fixed_lt with the operands swapped.
  - Evidence: The only caller is line 241, and kai_fixed_lt(b, a, &out) gives the same result for every handled tag (lines 177-188). A grep of stage2, stage1, stdlib and tools shows no other reference.
  - Copy that stays: stage2/runtime/core_ops_io.h:177
  - Defence: git grep of the whole tree, including the generated LLVM decls, finds only the definition and the call at line 241. It is static, and kai_fixed_lt(b, a, &out) returns the same result for all five tags.
- **Second judge** (remove, net 14, risk low): kai_fixed_gt(a,b) equals kai_fixed_lt(b,a): the tag check is symmetric, all cases are integers and there is no side effect. Its only caller is kai_op_gt at core_ops_io.h:241.

### 511-838  net 12, risk low, duplicate-logic
- **Claim** (X-dups-runtime-2, X1-duplicate, 511-838): The same path-copy idiom is repeated in read_file, write_file, file_append and the function at line 511.
  - Evidence: Lines 511, 732, 785 and 836 are identical to the core_fileio.h copies. core_ops_io.h is included before core_fileio.h (runtime.h:78-79), so the helper belongs here or earlier.
  - Copy that stays: stage2/runtime/core_fileio.h:53
  - Defence: Lines 511, 732, 785 and 836 are the same idiom. core_ops_io.h is included before core_fileio.h (runtime.h:78-79), so one helper placed here reaches both without a cycle. I found no reason to keep the copies.
- **Claim** (P235-15, C4-false-comment, 533-593): The alloc_unowned and assign_owner comments say to pair allocation with kai_core_mailbox_assign_owner. The stdlib actor paths pair it with spawn_actor_fiber. The same stale instruction is repeated at 591-593, with 'Tier 2' and issue labels.
  - Evidence: stdlib/actor.kai 109-110 and 144-149 use mailbox_alloc_unowned or mailbox_alloc_bounded_unowned followed by spawn_actor_fiber. mailbox_assign_owner has no in-tree caller; it remains public in stdlib/core/runtime.kai:25.
  - Defence: The 'Pair with assign_owner' advice on the two unowned allocators is stale: stdlib/actor.kai 109-148 pairs them with spawn_actor_fiber. The 'Tier 2' and issue labels are C2. The assign_owner comment is accurate, and the function is public API (stdlib/core/runtime.kai:25) and stays.
- **Claim** (X-dups-runtime-6, X1-duplicate, 727-834): read_file, write_file and file_append open-code the same Err-from-literal pair. The helper would have to move to this earlier header.
  - Evidence: Sites at 728-729, 778-779, 781-782, 829-830 and 832-833 match the body of _kai_file_err.
  - Copy that stays: stage2/runtime/core_fileio.h:36
  - Defence: Five identical pairs. _kai_file_err has no dependency beyond kai_str and kai_variant_u, so it can move up into core_ops_io.h and remain visible to core_fileio.h.
- **Second judge** (remove, net 12, risk low): abspath, read_file, write_file and file_append repeat the same path copy and literal Err pairs. Depends on the K1806 helper, and _kai_file_err has to move up into core_ops_io.h. The assign_owner comments that describe the old pairing can be corrected at the same time.

## `stage2/runtime/core_parse.h`

### 583-600  net 8, risk low, duplicate-logic
- **Claim** (P235-20, X1-duplicate, 583-600): kai_utf8_valid re-implements the lead-byte and continuation validation of kai_utf8_valid_len.
  - Evidence: Lines 91-110 apply the same lo/hi table (E0, ED, F0, F4). valid_len returns 1 for an invalid sequence, so validity is a walk that rejects any byte >= 0x80 whose width is 1.
  - Copy that stays: stage2/runtime/core_parse.h:91
  - Defence: Checked by reading: kai_utf8_valid_len (line 91, same file) uses the same lead and lo/hi table and continuation test, and returns 1 for every invalid byte >= 0x80, while valid multibyte sequences are 2 or more. A walk rejecting width 1 on a high byte is equivalent.
- **Second judge** (remove, net 8, risk low): kai_utf8_valid_len applies the same ranges and truncation rule. A sequence is invalid exactly when the width is 1 and the byte is >= 0x80, so the validator becomes a short loop over it. Same file, defined earlier.

## `stage2/runtime/effects.h`

### 266-332  net 5, risk low, duplicate-logic
- **Claim** (X-dups-runtime-3, X1-duplicate, 266-332): The env name copy into nbuf is repeated three times (get, set_var, unset_var).
  - Evidence: Lines 266, 295 and 328 are the same clamp, memcpy and NUL sequence as the path idiom.
  - Copy that stays: stage2/runtime/core_fileio.h:53
  - Defence: The three env-name copies match the path idiom, and effects.h is included after the file headers. host.h:381-385 documents env-name truncation as intentional, so the shared helper must keep truncating here and not reject.
- **Second judge** (remove, net 6, risk low): The three env name copies are identical truncate, memcpy and NUL code. The saving only exists with the K1806 helper (cap = KAI_ENV_NAME_BUF), about 2 lines per site; nlen is still needed for the error path.

### 376-378  net 3, risk low, duplicate-logic
- **Claim** (P238-19, X1-duplicate, 376-378): KaiFileReadFileArg is the same one-field {KaiValue *path} struct as KaiFileOpenArg.
  - Evidence: Line 433 is `typedef struct { KaiValue *path; } KaiFileOpenArg;`. Declare it before read_file and reuse it.
  - Copy that stays: stage2/runtime/effects.h:433
  - Defence: Identical one-field struct in the same file. The only uses are lines 380 and the initializer in the handler; move the KaiFileOpenArg typedef above them. No string-built or emitted use; the stage0 copy is separate.
- **Second judge** (remove, net 3, risk low): Both are one-field {KaiValue *path} structs used only inside effects.h. KaiFileOpenArg must move above read_file, or be renamed to a neutral path-argument name. The stage0 copy is separate and stays.

## `stage2/runtime/evidence.h`

### 500-516  net 13, risk low, duplicate-logic
- **Claim** (X-dups-runtime-11, X1-duplicate, 500-516): kai_evidence_push_l is kai_evidence_push_with_jmp_l with jmp and discard_slot set to NULL, and can simply call it.
  - Evidence: The two bodies assign the same fields in the same order and end with the same evidence_top and kai_fl_push calls. The only difference is NULL versus the two parameters.
  - Copy that stays: stage2/runtime/evidence.h:542
  - Defence: Field for field identical with jmp and discard_slot NULL. The only callers of push_l are stage2/tests/effect_runtime_test.c, segment_runtime_test.c and bench_perform_resume.c; the compiler emits push_with_jmp_l. It needs a forward declaration or a reorder, and the public name must stay for those callers.
- **Claim** (P238-24, X1-duplicate, 501-515): kai_evidence_push_l repeats kai_evidence_push_with_jmp_l field for field, with handle_jmp and discard_slot NULL. Keep the name and delegate the body.
  - Evidence: Bodies 501-515 and 545-559 differ only in the two values assigned to handle_jmp and discard_slot.
  - Copy that stays: stage2/runtime/evidence.h:542
  - Defence: The two bodies differ only in handle_jmp and discard_slot. push_l can call push_with_jmp_l with NULLs, keeping its name. It needs a forward declaration or reordering since the target is defined later. This is the handler push path, so check the effect benchmarks.
- **Second judge** (remove, net 13, risk low): push_l sets exactly the same fields as push_with_jmp_l with jmp and discard_slot NULL. Keep the name, since stage2/bench/bench_perform_resume.c calls it, and delegate the body. Needs a reorder or a forward declaration.

### 680-683  net 3, risk low, duplicate-logic
- **Claim** (P238-25, X1-duplicate, 680-683): The kai_ctx_holds loop re-implements kai_ev_on_chain(top, seg->base, node).
  - Evidence: Lines 629-634 walk n != stop and n != NULL and return 1 on n == node. That is the same walk.
  - Copy that stays: stage2/runtime/evidence.h:629
  - Defence: Same walk as kai_ev_on_chain(top, seg->base, node), which is defined above. The only difference is the helper's extra NULL stop, which changes nothing for any input that does not already crash.
- **Second judge** (remove, net 3, risk low): kai_ev_on_chain(top, seg->base, node) is the same walk and is defined earlier in the file. Its extra NULL check differs only where the original loop would dereference NULL.

## `stage2/runtime/heap.h`

### 653-658  net 5, risk low, duplicate-logic
- **Claim** (P243-5, X1-duplicate, 653-658): The traced-allocation epilogue (alloc_site, site record, register once, history log) is repeated in kai_alloc, kai_alloc_var, kai_alloc_var_nz and kai_alloc_rec. One helper taking (v, tag, site) covers all four.
  - Evidence: Lines 565-569, 654-658, 697-701 and 741-745 differ only in the tag constant.
  - Copy that stays: stage2/runtime/heap.h:565
  - Defence: The four epilogues differ only in the tag. All are in heap.h and take an explicit site, so a static helper does not disturb __builtin_return_address capture. It compiles only under KAI_TRACE_RC.
- **Second judge** (remove, net 5, risk low): The traced epilogue is identical in the four allocators. The helper takes (v, tag, site), so the captured return address is unchanged, and the history log does not read the stack. The #ifdef stays at each site because site only exists under tracing.

## `stage2/runtime/mn_infra.h`

### 767-793  net 23, risk low, duplicate-logic
- **Claim** (P247-1, X1-duplicate, 767-793): kai_mailbox_push_cross_thread repeats kai_mailbox_push; delete it and the two N>1 branches that call it.
  - Evidence: Both bodies do reserve_slot, calloc node, append, len++, dequeue recv waiter, unlock, wake. The only difference is kai_sched_unpark vs kai_sched_remote_unpark, and kai_sched_unpark (mn_worker.h:559) already routes to remote_unpark when kai_nthreads>1, the only case the cross variant is called (core_ops_io.h:626, mn_boot.h:1244).
  - Copy that stays: stage2/runtime/mn_infra.h:749
  - Defence: Tried to defend it and failed. The bodies are identical. kai_sched_unpark (mn_worker.h:557-559) sends to kai_sched_remote_unpark when kai_nthreads>1, the only case where the cross variant is called (core_ops_io.h:626, mn_boot.h:1244). git grep finds no other code, emitted or LLVM user; only docs/formal/FiberWorker.tla, its README and design docs name it, and no tool checks them (tools, Makefiles and CI searched). The ownership note at 767-771 (deep-copied message, single owner) should move to the survivor, hence fewer than 27.
- **Second judge** (remove, net 25, risk low): The only difference is the wake call. kai_sched_unpark forwards to kai_sched_remote_unpark when nthreads > 1, the only case in which the cross-thread copy is called, and it is already declared before kai_mailbox_push. Both call sites collapse to one line. Keep the useful part of the comment; docs/formal names the removed function.

## `stage2/runtime/net_handlers.h`

### 519-546  net 9, risk medium, duplicate-logic
- **Claim** (P247-16, X1-duplicate, 519-546): recv_bytes copies recv; they differ only in the byte builder and the message prefix.
  - Evidence: Lines 497-516 and 526-545 are the same sequence: record_fd, recv_cap, exit on cap<=0, malloc, recv_some, err_peer, build, free.
  - Copy that stays: stage2/runtime/net_handlers.h:493
  - Defence: Same sequence as recv except the builder and prefix. The handler symbol is referenced by stdlib and must stay as a wrapper, and the helper has its own cost, so net is about 10.
- **Claim** (X-dups-runtime-7, X1-duplicate, 519-546): nettcp_recv_bytes is nettcp_recv with a different byte converter and message prefix. A shared helper parameterised on those removes the second body.
  - Evidence: Bodies 497-516 and 526-545 differ only in the op name in strings and _kai_net_byte_list versus _kai_net_byte_array.
  - Copy that stays: stage2/runtime/net_handlers.h:492
  - Defence: The bodies differ only in message strings and the byte converter (_kai_net_byte_list or _kai_net_byte_array). Both entry points stay. The helper has to take the strings and converter and sit outside the KAI_SCHED_DECL_ONLY guard, so the net is nearer 14 than 18.
- **Second judge** (remove, net 9, risk medium): The recv and recv_bytes bodies differ only in the byte builder and the op name in three diagnostics. A helper taking the name and the builder can keep the messages exact by formatting them. The exit and error order must be preserved. The claimed 14 lines ignores the formatting cost.

### 590-626  net 15, risk medium, duplicate-logic
- **Claim** (P247-15, X1-duplicate, 590-626): recv_bytes_timeout copies recv_timeout; they differ only in the byte builder and the message prefix.
  - Evidence: Lines 561-587 and 599-625 match apart from _kai_net_byte_list vs _kai_net_byte_array. A shared helper taking the builder would serve both.
  - Copy that stays: stage2/runtime/net_handlers.h:554
  - Defence: Same sequence as recv_timeout except the byte builder and message prefix. Both entry points are public extern handlers (stdlib net/tcp.kai and unix.kai) and must remain as wrappers with their KAI_SCHED_DECL_ONLY guards and messages; only the body can be shared, inside the guarded region.
- **Claim** (X-dups-runtime-8, X1-duplicate, 590-626): recv_bytes_timeout is recv_timeout with a different byte converter and message prefix.
  - Evidence: Bodies 561-587 and 599-625 differ only in the strings and _kai_net_byte_list versus _kai_net_byte_array.
  - Copy that stays: stage2/runtime/net_handlers.h:554
  - Defence: recv_timeout and recv_bytes_timeout are the same code apart from strings and converter. Both entry points must remain, but the second body is not needed. Net is about 20 after parameterisation.
- **Second judge** (remove, net 15, risk medium): The two timeout bodies are identical apart from the builder and the op name in messages, so the same kind of name-and-builder helper covers them. The messages must be reproduced exactly.

### 989-992  net 2, risk low, duplicate-logic
- **Claim** (P247-19, X1-duplicate, 989-992): The truncating String to host_buf copy is written four times (122-125, 200-203, 917-920, 989-992).
  - Evidence: Identical four-line blocks; one helper would replace them and give a single place to reject bad hosts.
  - Copy that stays: stage2/runtime/net_handlers.h:122
  - Defence: Four identical truncating copies (connect, listen, resolve, udp bind). The buffer declaration and a call remain at each site. A shared helper is also the place to fix B5.
- **Second judge** (remove, net 6, risk low): The four host copies are identical truncating copies and can call the K1806 helper, saving about 2 lines each. The helper is charged to K1806.

### 1003-1035  net 14, risk low, duplicate-logic
- **Claim** (P247-18, X1-duplicate, 1003-1035): UDP bind repeats TCP listen's address setup (INADDR_ANY, inet_pton, getaddrinfo fallback) and the getsockname port readback.
  - Evidence: Lines 1003-1023 match 218-239 except SOCK_DGRAM; 1029-1035 match 255-260.
  - Copy that stays: stage2/runtime/net_handlers.h:218
  - Defence: Address setup and getsockname readback match TCP listen apart from SOCK_DGRAM. Both functions are outside the guard in the same file. A helper with socktype and gai return costs more than the claim allows.
- **Claim** (X-dups-runtime-10, X1-duplicate, 1009-1023): The IPv4 hostname fallback through getaddrinfo in the UDP bind copies the TCP listen one. They differ only in ai_socktype.
  - Evidence: 1010-1022 equals 226-238 except SOCK_DGRAM versus SOCK_STREAM.
  - Copy that stays: stage2/runtime/net_handlers.h:224
  - Defence: The getaddrinfo fallback matches the TCP listen one except for ai_socktype, which is easily a parameter. I found no guard or platform difference between the two.
- **Second judge** (remove, net 14, risk low): TCP listen and UDP bind share the address setup, differing only in ai_socktype, and the same getsockname readback. A helper returns the gai code and each caller keeps its close and error path.

### 1062-1074  net 6, risk low, duplicate-logic
- **Claim** (P247-17, X1-duplicate, 1062-1074): UDP send repeats TCP send's [Byte] cons list to malloc buffer conversion.
  - Evidence: Lines 434-446 and 1062-1074 are identical apart from the OOM message. The shared helper must live outside the KAI_SCHED_DECL_ONLY guard.
  - Copy that stays: stage2/runtime/net_handlers.h:434
  - Defence: Identical to 434-446, including the OOM message (the claim's 'apart from the OOM message' is moot). The helper must live outside #if !KAI_SCHED_DECL_ONLY, since UDP handlers compile in every TU, and must tell OOM apart from an empty list, so net is well below 12.
- **Claim** (X-dups-runtime-9, X1-duplicate, 1062-1074): The [Byte] cons list to malloc'd buffer conversion in netudp_send copies the one in nettcp_send.
  - Evidence: 1062-1074 matches 434-446 line for line, including the out-of-memory message.
  - Copy that stays: stage2/runtime/net_handlers.h:434
  - Defence: Same count, malloc and fill loop as nettcp_send, including the error text. The helper must be defined outside the KAI_SCHED_DECL_ONLY block, because netudp_send is compiled unconditionally. Net is about 9.
- **Second judge** (remove, net 6, risk low): The list-to-buffer conversion is identical, including the 'send: out of memory' message. The helper must sit outside the !KAI_SCHED_DECL_ONLY block, because netudp_send is compiled in both modes, and it has to report OOM and return both buffer and length.

### 1134-1135  net 1, risk medium, duplicate-logic
- **Claim** (P247-20, X1-duplicate, 1134-1135): UDP recv rebuilds the byte list inline instead of using _kai_net_byte_list.
  - Evidence: Same reverse cons loop as lines 389-391. The helper is inside #if !KAI_SCHED_DECL_ONLY, so it must move out to be reused.
  - Copy that stays: stage2/runtime/net_handlers.h:388
  - Defence: Same reverse cons loop as _kai_net_byte_list. The helper must move outside #if !KAI_SCHED_DECL_ONLY or non-owner TUs will not compile.
- **Second judge** (remove, net 1, risk medium): The inline loop is identical to _kai_net_byte_list. That function is inside #if !KAI_SCHED_DECL_ONLY (lines 312-407) while netudp_recv is not, so it must be moved above the guard or modular builds break.

## `stage2/runtime/perceus_vec.h`

### 486-515  net 5, risk low, duplicate-logic
- **Claim** (P250-13, X1-duplicate, 486-515): array_get_impl and array_set_impl each repeat the static buffer, snprintf 'index %lld out of range' and kai_trap_abort sequence. One index-trap helper would serve them and kai_index_check_owned.
  - Evidence: Lines 490-495 and 505-510 are identical to each other and match core_collections.h:46-52. kai_index_check_owned is already forward-declared at line 852.
  - Copy that stays: stage2/runtime/core_collections.h:45
  - Defence: The two trap blocks are identical and match kai_index_check_owned. A helper must be declared before line 486, because the survivor is in core_collections.h, included later, and it decrefs its container. So use a small trap-only helper here or pass no owned values with care. The 6 lines assume one helper shared with P250-14.
- **Second judge** (remove, net 5, risk low): array_get_impl, array_set_impl and kai_index_check_owned use the same format and abort. An index-trap helper must live in perceus_vec.h, which is included before core_collections.h. check_owned must still decref before aborting.

### 718-741  net 6, risk low, duplicate-logic
- **Claim** (P250-14, X1-duplicate, 718-741): kai_vec_bounds and kai_fixed_vec_idx repeat the same out-of-range format and abort block.
  - Evidence: Lines 723-727 and 735-739 differ only in the length expression.
  - Copy that stays: stage2/runtime/core_collections.h:45
  - Defence: Same format, buffer and abort sequence; only the length expression differs. Both functions stay (kaix_fixed_vec_idx calls one) and only the trap body is shared.
- **Second judge** (remove, net 6, risk low): kai_vec_bounds and kai_fixed_vec_idx have the identical format and abort block and can use the K1888 helper. kai_fixed_vec_idx keeps its signature for emitted C.

### 878-910  net 9, risk medium, duplicate-logic
- **Claim** (P250-15, X1-duplicate, 878-910): kai_vec_push_rec_raw copies the capacity computation, ensure_unique call and grow-at-capacity branches of kai_vec_push_impl. A shared reserve helper would cover both.
  - Evidence: Lines 880-887 repeat 818-825, and the floor-4 grow at 903-909 repeats 829-835. The comment at 879 says 'see kai_vec_push_impl'.
  - Copy that stays: stage2/runtime/perceus_vec.h:815
  - Defence: The capacity and ensure_unique block and the grow-at-capacity branch are identical to kai_vec_push_impl, in the same file, so no include cycle. Only the PENDING classification differs. Net is nearer 8 than 12 after the helper signatures and calls. This is a hot path, so the helpers should be static inline.
- **Claim** (X-dups-runtime-13, X1-duplicate, 878-887): kai_vec_push_rec_raw repeats the capacity computation and ensure_unique block of kai_vec_push_impl.
  - Evidence: 878-887 and 815-825 are identical code, and the comment at 879 says 'see kai_vec_push_impl'.
  - Copy that stays: stage2/runtime/perceus_vec.h:815
  - Defence: The capacity and ensure_unique block is identical to kai_vec_push_impl, and the comment points there. A static helper taking v and len keeps the ownership behaviour. Nothing needs it duplicated.
- **Second judge** (remove, net 9, risk medium): The type check, capacity computation and ensure_unique prefix are verbatim copies with the same diagnostic. Share only that prefix; the PENDING classification branches differ. This is a hot path.

## `stage2/runtime/reactor.h`

### 855-914  net 17, risk medium, duplicate-logic
- **Claim** (P253-10, X1-duplicate, 855-914): kai_reactor_park_socket_read, _write and _read_timeout repeat the same body: stamp the fd, stamp pending_park at N>1, else push on a list, count it and park. One helper taking the park reason and list head covers all three.
  - Evidence: Lines 856-868, 875-887 and 898-909 differ only in KAI_PARK_SOCKET_READ/WRITE, the list variable and the deadline stamp.
  - Defence: The three bodies really are the same sequence (flush, stamp fd and status, stamp pending_park or link and count, park), differing in reason, list head and deadline handling. All are static in one file, so a helper has no cycle problem. About 17 net lines after the helper. A smaller variant has read_timeout set the deadline and call park_socket_read, which never touches reactor_deadline_ns.
- **Second judge** (remove, net 17, risk medium): Read and write parking differ only in the park reason and list head, both plain addressable globals. The timeout variant can set its deadline, call the read park and then compute the result. Scheduler code.

## `stage2/runtime/reactor_thread.h`

### 300-336  net 2, risk low, duplicate-logic
- **Claim** (P253-14, X1-duplicate, 300-336): The append to a slot's steal deque is written three times (commit_park twice, kai_sched_enqueue once). A single slot-push helper covers them.
  - Evidence: Lines 300-303, 333-336 and 454-457 are the same sched_next/steal_head/steal_tail sequence.
  - Defence: Same append sequence in the three cited places, and a fourth copy exists in kai_sched_remote_unpark (mn_worker.h:126-128). The helper costs about 6-7 lines, so net is about 2 for the cited sites (more with the fourth). enqueue must still read was_empty before the call, and the helper must be declared before mn_worker.h.
- **Second judge** (remove, net 3, risk low): The steal-deque append is identical at reactor_thread.h 301, 334 and 455, with another copy at mn_worker.h:126. A small slot-push helper under the already-held lock covers all four.

## `stage2/runtime/signal_process.h`

### 400-445  net 4, risk low, duplicate-logic
- **Claim** (P259-13, X1-duplicate, 400-445): Four helpers (_kai_proc_pipe_cmd, _own_group, _fd, _close_stdin) each repeat the same lock, walk-by-pid, unlock loop. _drop walks it once more.
  - Evidence: Lines 403-407, 412-415, 426-431 and 437-442 differ only in the field accessed. A find-by-pid helper called under the lock replaces them.
  - Defence: The four accessors use the same lock and walk-by-pid pattern and are all in one file. The find helper costs about 6 lines, so the net saving is about 4, not 10. _drop also unlinks, so it gains little.
- **Second judge** (remove, net 6, risk low): The five accessors (cmd, own_group, fd, close_stdin, drop) repeat the same walk by pid. An unlocked _kai_proc_pipe_find(pid), with locks left in the callers, keeps the behaviour and is not flag-laden. All functions are static with direct callers only. Not compiled.

### 905-908  net 4, risk low, duplicate-logic
- **Claim** (P259-15, X1-duplicate, 905-908): The start_piped doc comment is copied verbatim into the unsupported-host stub branch.
  - Evidence: Identical to lines 754-757.
  - Copy that stays: stage2/runtime/signal_process.h:754
  - Defence: Verbatim copy of the comment at 754-757 above a one-line unsupported-host stub. The function is private, so no doc rule requires it.
- **Second judge** (remove, net 4, risk low): The comment at 905-908 is a verbatim copy of the start_piped contract on the supported branch, placed over one-line unsupported-host stubs.

## `stage2/runtime/vec_ops.h`

### 695-747  net 6, risk low, duplicate-logic
- **Claim** (P262-8, X1-duplicate, 695-747): The custom-Eq dispatch (head tag, kai_eq_impl_of, incref both, call, truthy, decref) is written twice, for KAI_VARIANT (695-703) and KAI_RECORD (739-746).
  - Evidence: The two blocks are identical line for line. One static helper in the same header can serve both, with no include cycle.
  - Defence: Blocks at 695-703 and 739-747 are identical (head tag, impl lookup, incref, call, truthy, decref). A static helper in the same header needs a 'no impl' return value. Risk is medium because it sits on the refcount and equality path.
- **Claim** (P262-6, C2-history, 734-738): Comment points to 'LIMITATION in the handoff' and a state true 'today'. The handoff document is not something a reader of the file can consult.
  - Evidence: Lines 736-737: '(see LIMITATION in the handoff: nested record fields do not get a tag today)'.
  - Defence: Refers to an unavailable handoff document. Keep the fact that the hook fires only when head_type_tag was stamped.
- **Second judge** (remove, net 6, risk low): The VARIANT and RECORD arms have identical custom-Eq dispatch. A static helper returning -1 when there is no impl preserves the incref, call and decref order. The record comment can also drop the 'handoff' and 'today' wording. Count is after the helper; not compiled.
