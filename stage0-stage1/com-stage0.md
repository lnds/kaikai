# com: stage0

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage0/ast.c`

### 44-48  net 3, risk low, false-comment
- **Claim** (P433-19, C4-false-comment, 44-48): Claims a _Static_assert fails the build for any kind without a row, including holes. There is no _Static_assert, and a missing middle entry does not change the array size.
  - Evidence: Lines 108-112 use a typedef array-size check on sizeof(NODE_NAMES) only; designated initializers leave NULL holes silently, which nk_name maps to "?".
  - Defence: There is no _Static_assert. The typedef at 108-112 only checks the array size, so a kind added in the middle leaves a NULL hole that does not trip it. Keep the designated-initializer sentence; the assert has its own correct comment.
- **Second judge** (remove, net 3, risk low): There is no `_Static_assert` and holes do not trip anything. The real typedef assert has its own comment further down. Keep the designated-initializer note.

## `stage0/check.h`

### 11-13  net 1, risk low, false-comment
- **Claim** (P433-23, C4-false-comment, 11-13): Says the checker surfaces wrong arities on prelude calls; it performs no arity check.
  - Evidence: grep arity stage0/check.c: no matches; check_node only visits children for N_CALL.
  - Defence: check.c performs no arity check on calls, so the 'wrong arities' claim is false. Keep the undefined-names sentence.
- **Second judge** (remove, net 1, risk low): check.c has no arity check. Say it only surfaces undefined names.

## `stage0/emit.c`

### 30-36  net 4, risk low, false-comment
- **Claim** (P436-1, C4-false-comment, 30-36): The comment says the Signal and ProcessExit constructors are never in the table and that stage 0 only knows four builtins.
  - Evidence: register_builtin_variants (1951-1964) registers SigInt, SigTerm, SigHup, SigUsr1, SigUsr2, Exited, Signaled and SigWinch.
  - Defence: False. register_builtin_variants registers all 12 constructors, Signal, ProcessExit and SigWinch included. Keep a short note that tags 0..11 are reserved (docs/variant-tags.md).
- **Second judge** (remove, net 4, risk low): The table does include Signal and ProcessExit tags 4..11. Keep that tags 0..11 are reserved for builtins (docs/variant-tags.md).

### 85-97  net 5, risk low, history-comment
- **Claim** (P436-6, C2-history, 85-97): Plan, phase and date narration (m5.x flip Phase 3 closeout, Step D, 2026-04-29) around the use-counter rule.
  - Evidence: Only the single-use and eager-dup ownership rule needs to stay.
  - Defence: Phase, step and date narration, which CLAUDE.md bans. The single-use versus eager-dup ownership rule must stay.
- **Second judge** (remove, net 5, risk low): Drop the plan and date labels. Keep: uses are keyed by declaring node, single-use non-captured bindings transfer their ref, others are dup'd and leak one ref per read.

### 592-612  net 10, risk low, history-comment
- **Claim** (P436-8, C2-history, 592-612): Dated phase and step narration ('m5.x-flip Phase 3 — Step D refinement (2026-04-29, deeper 2026-04-29)', 'retrofit') that also repeats the rule at lines 85-97.
  - Evidence: The single-use rule is already stated on the LocalUse struct. Two or three lines per branch are enough.
  - Defence: Dated narration that repeats the LocalUse rule. The range includes code at 603-608, which stays. Keep a line per branch, including the decl=NULL fallthrough.
- **Second judge** (remove, net 10, risk low): Both comments repeat the use-counter rule. Keep short notes: a single use emits raw; otherwise dup, which leaks but never use-after-frees.

### 864-886  net 2, risk low, false-comment
- **Claim** (P436-21, D1-impossible, 864-886): NULL handling for `call` in emit_args_with_prepend and `call_or_null` in emit_variant_construction.
  - Evidence: The only callers (912, 917, 972) pass n or rhs, which are non-null N_CALL nodes.
  - Defence: All callers checked: emit_args_with_prepend gets n or rhs, and emit_variant_construction gets only n. Both are non-null. prepended can still be NULL and must stay checked.
- **Claim** (P436-2, C4-false-comment, 879-884): Says builtins are tags 0..10 and users start at 11.
  - Evidence: KAI_USER_VARIANT_TAG_BASE is 12 (line 37) and SigWinch holds tag 11 (line 1963).
  - Defence: The tag ranges are wrong: the base is 12 and SigWinch holds 11. The 'boxed args, mask 0' fact can stay.
- **Second judge** (remove, net 2, risk low): Builtins are tags 0..11 and users start at 12. Shrink, keeping that stage 0 emits only boxed args (mask 0). The NULL checks are code and are not judged here.

### 920-923  net 0, risk low, history-comment
- **Claim** (P436-9, C2-history, 920-923): Issue #298 tag in the closure-call comment.
  - Evidence: The fact that kai_apply consumes the closure is durable. The tracker id is not.
  - Defence: Issue tag only. The fact that kai_apply consumes the closure is an ownership invariant and stays.
- **Second judge** (remove, net 0, risk low): Drop only the issue tag. Keep that kai_apply consumes the closure, so the callee goes through emit_ident_value.

### 1140-1144  net 0, risk low, history-comment
- **Claim** (P436-10, C2-history, 1140-1144): 'm5.x §4b' plan label in the record pat_test comment. Line 1274 has the same label and lines 1208-1209 cite 'Issue #440 ... Phase 1'.
  - Evidence: Plan labels and issue ids. Only the borrow-versus-incref fact should stay.
  - Defence: Plan label. The borrow versus incref distinction must stay.
- **Second judge** (remove, net 0, risk low): Drop only the plan label. Keep the borrow-not-consume rule so failing arms do not leak.

### 1251-1257  net 1, risk low, false-comment
- **Claim** (P436-3, C4-false-comment, 1251-1257): Claims _scr leaks one ref per match.
  - Evidence: Line 1281 emits kai_decref(_scr) and the comment at 1274-1280 says it is consumed linearly.
  - Defence: The leak sentence is false: every arm's break exits the do/while and reaches kai_decref(_scr). Keep the reason binds are treated as alias, since the next arm reads _scr.
- **Second judge** (remove, net 1, risk low): _scr is consumed by kai_decref(_scr) at the end of the match, so the leak sentence is false. Keep the shared-scrutinee and alias incref reason.

### 1302-1302  net 1, risk low, restating-comment
- **Claim** (P436-13, C1-restates, 1302-1302): 'Collect parts in order.' restates the loop below it.
  - Evidence: The Part struct and the loop say the same thing.
  - Defence: Restates the loop that follows; no invariant.
- **Second judge** (remove, net 1, risk low): Restates the loop below.

### 1551-1583  net 17, risk low, bloated-comment
- **Claim** (P436-11, C3-bloat, 1551-1583): Empty 'declarations' section header followed by a long TCO essay with milestone and issue tags and stage 1/2 history.
  - Evidence: The durable facts are which positions count as tail position and the drop rule (1577-1583). Lines 1826-1830 repeat the label rationale.
  - Defence: Empty section header plus milestone history. Keep the tail positions, the drop rule and one line on why TCO exists in stage 0 (bootstrap stack overflow on an 8 MiB stack).
- **Second judge** (remove, net 17, risk low): Remove the empty header and history. Keep the tail-position list, that the label is planted only when a call is marked, and the drop rule at the goto.

### 1826-1830  net 4, risk low, bloated-comment
- **Claim** (P436-12, C3-bloat, 1826-1830): Repeats the TCO block comment, with an issue number.
  - Evidence: Same explanation as lines 1562-1568.
  - Defence: Repeats the TCO block comment, including the label and byte-identical-output rationale, and carries an issue number.
- **Second judge** (remove, net 4, risk low): Duplicates the TCO block comment; at most one line is needed.

### 2083-2083  net 1, risk low, restating-comment
- **Claim** (P436-14, C1-restates, 2083-2083): 'Free tables.' above a run of free() calls.
  - Evidence: Deleting it loses no fact.
  - Defence: Restates the free() calls below it.
- **Second judge** (remove, net 1, risk low): Restates the free() calls.

## `stage0/lexer.c`

### 486-487  net 1, risk low, false-comment
- **Claim** (P436-33, C4-false-comment, 486-487): Says the leaked error messages are consulted by the caller before exit.
  - Evidence: main.c never calls kai_lex_error_message, and it returns NULL.
  - Defence: main.c never consults the messages and the accessor returns NULL.
- **Second judge** (remove, net 1, risk low): Nobody consults the messages; kai_lex_error_message returns NULL. Keep one line saying the leak at exit is deliberate.

## `stage0/lexer.h`

### 73-75  net 1, risk low, false-comment
- **Claim** (P436-35, C4-false-comment, 73-75): Promises a retrievable message per TK_ERROR. Line 48 also names a nonexistent kai_lex_errors(), and line 83 repeats the promise.
  - Evidence: kai_lex_error_message returns NULL (lexer.c:499-502) and no kai_lex_errors exists.
  - Defence: Promises messages that the NULL stub never returns, and line 48 names a nonexistent kai_lex_errors(). Keep 'lexing continues' and 'check for TK_ERROR'. Also fix lines 48 and 83.
- **Second judge** (remove, net 1, risk low): No message is retrievable. Keep that lexing is error-tolerant and callers must check for TK_ERROR. Fix the related promises at lines 48 and 83 too.

## `stage0/parser.c`

### 8-11  net 2, risk low, false-comment
- **Claim** (P439-1, C4-false-comment, 8-11): The header says the parser synchronizes so multiple errors can surface in one run. Only the first error is ever printed.
  - Evidence: error_at (lines 58-76) prints only when !p->had_error. A scratch build of kaic0 on a file with two broken declarations reported only the first.
  - Defence: error_at prints only when !had_error. A scratch kaic0 build on two broken decls reported only the first. Keep one line saying errors go to stderr, set had_error, and only the first is printed. Risk is high only because stage0 is frozen.
- **Second judge** (remove, net 2, risk low): error_at prints only the first error because of the had_error gate. Keep that errors go to stderr and set had_error.

## `stage0/parser_expr.c`

### 4-7  net 1, risk low, history-comment
- **Claim** (P439-7, C2-history, 4-7): Header narrates that the file was split out of parser.c for size. Only the pointer to what stays in parser.c and parser_internal.h is durable.
  - Evidence: 'Split out of parser.c (...) so each translation unit stays a readable size.'
  - Defence: Only the 'split out' and size narration goes. The pointer to what lives in parser.c and parser_internal.h is useful and stays.
- **Second judge** (remove, net 1, risk low): Keep the pointers to parser.c and parser_internal.h; drop the split narrative.

## `stage0/parser_internal.h`

### 8-12  net 2, risk low, history-comment
- **Claim** (P439-6, C2-history, 8-12): Comment narrates the file split and what was static in the original single-file parser.
  - Evidence: 'The file was split purely to keep each translation unit a readable size; the helpers below were `static` in the original single-file parser'.
  - Defence: Lines 8-9 are durable (private header shared by parser.c and parser_expr.c). Lines 10-12 narrate the split. Keep a note that it is internal to stage0.
- **Second judge** (remove, net 2, risk low): Drop the file-split story. Keep that these helpers are internal to stage 0.

## `stage0/runtime.h`

### 31-33  net 2, risk low, history-comment
- **Claim** (P439-14, C2-history, 31-33): Anecdote about a past corruption during 'Phase 2'. The ABI-size reason is already stated at lines 25-30.
  - Evidence: 'exactly what bit Phase 2 once (kai_main_fiber.evidence_top got clobbered ...)'.
  - Defence: The anecdote about Phase 2 is history. Line 31 also finishes the sentence about corrupting adjacent data, and the size trap (lines 25-31) must stay, as should the doc pointer on line 34.
- **Second judge** (remove, net 2, risk low): The corruption mechanism is already stated above. Keep the spec pointer.

### 63-69  net 4, risk low, false-comment
- **Claim** (P439-15, C4-false-comment, 63-69): Says the NetTcp handler is blocking-only with no readiness reactor, and socket ops park the OS thread. Line 82 also says sockets stay blocking until R2. Both are false.
  - Evidence: kai_reactor_park_socket_read/write are declared at 2399-2400 and called from the TCP handlers at 8487, 8624, 8696 and 8749. Lines 2390-2398 describe R2 as implemented.
  - Defence: False: the TCP connect, accept, send and recv handlers call kai_reactor_park_socket_read/write (8487, 8624, 8696, 8749). Keep line 63 and the 'POSIX everywhere we ship' fact. Line 82 ('Sockets stay on the blocking path until R2') is also stale.
- **Second judge** (remove, net 5, risk low): NetTcp sockets are non-blocking and park on the reactor, so this and line 82 are stale. The replacement must not claim the same for datagram sockets, which still do not park.

### 88-96  net 4, risk low, history-comment
- (entry withheld, ask the maintainer)
- **Second judge** (remove, net 5, risk low): Shrink, keeping: floor of 4096 because macOS PATH_MAX is 1024, and PATH_MAX may be undefined.

### 103-107  net 1, risk low, history-comment
- **Claim** (P439-17, C2-history, 103-107): KAI_ENV_NAME_BUF comment narrates the former copy-pasted literal and 'prior behaviour'.
  - Evidence: '1024 was copy-pasted across the three env entry points ... matching the prior behaviour.'
  - Defence: Copy-paste history and 'prior behaviour' go. Keep that this is the buffer for env var names across three entry points and that over-long names are truncated.
- **Second judge** (remove, net 3, risk low): Keep that it bounds env var names and over-long names are truncated.

### 169-172  net 2, risk low, history-comment
- **Claim** (P439-18, C2-history, 169-172): KAI_REF comment narrates the earlier array-backed hack and a retro.
  - Evidence: 'The earlier hack backed Ref with a length-1 KAI_ARRAY (issue #257); this is the "clean fix" the #257 retro flagged.'
  - Defence: The earlier-hack and retro narrative go. Keep that Ref has no length or indexing, unlike KAI_ARRAY (lines 168-169).
- **Second judge** (remove, net 2, risk low): The earlier array-backed hack and retro are history.

### 500-506  net 2, risk low, history-comment
- **Claim** (P439-24, C2-history, 500-506): kai_var_slots comment narrates the old flexible-array member it replaced.
  - Evidence: 'This replaces the old `v->as.var.var_slots[i]` flexible-array member ... only the spelling changes.'
  - Defence: Keep the overlap-at-offset-0 invariant and why a flexible array member is not used (Linux clang rejects it under -std=c99). Only the 'replaces the old ... only the spelling changes' wording goes.
- **Second judge** (remove, net 3, risk low): Shrink, keeping: slots overlap `as` at offset 0, and a flexible array member there is rejected by Linux clang under -std=c99.

### 622-629  net 2, risk low, history-comment
- **Claim** (P439-25, C2-history, 622-629): incref/decref counter comment narrates the earlier ifdef gating, with a phase label and issue number.
  - Evidence: '#812 — ... previously they sat behind -DKAI_TRACE_RC, so any binary built without that define ... reported 0.'
  - Defence: Keep what is counted (rc-touching only), why, and that increments are always compiled and gated at report time. The phase label, issue number and 'previously' clause go.
- **Second judge** (remove, net 3, risk low): Keep: pinned values are not counted, counters are always compiled, and KAI_TRACE_RC only gates the report.

### 1009-1014  net 1, risk low, history-comment
- **Claim** (P439-27, C2-history, 1009-1014): Section comment narrates work lanes (Lane DIAG, Lane FIX) and their plan.
  - Evidence: 'so the fix lane (Lane FIX) can rank scope_fns by leak volume and patch the missing decrefs'.
  - Defence: Drop the lane names and the fix-lane plan. Keep the purpose: map leaked chunks to the allocating kaikai function so leaks can be ranked.
- **Second judge** (remove, net 2, risk low): Drop the lane names and plan. Keep that leaks are attributed to the allocating kaikai function.

### 1229-1267  net 22, risk low, bloated-comment
- **Claim** (P442-3, C3-bloat, 1229-1267): 39-line KAI_PROFILE_RC header with lane and phase narration, benchmark discussion and overhead estimates. Only the categories, the exclusivity rule and the two switches need to stay.
  - Evidence: Names 'lane #426', 'Phase 4' and docs/benchmarks/rb_tree_2026-05-09.md, which does not exist in the tree (ls fails).
  - Defence: Lane and phase narration, and a cited benchmark doc that does not exist. Keep the categories, the fact that decref time includes free, the two switches, and that absolute times are inflated.
- **Second judge** (remove, net 23, risk low): Keep the four categories, that decref time includes free time, the build and env switches, and a brief timer-overhead caveat.

### 1292-1295  net 0, risk low, false-comment
- **Claim** (P442-4, C4-false-comment, 1292-1295): Comment says 'Stack depth 32 is overkill' but KAI_PROF_STACK_CAP is 64.
  - Evidence: Line 1296: #define KAI_PROF_STACK_CAP 64.
  - Defence: Says depth 32 while KAI_PROF_STACK_CAP is 64. A rewording; keep the note that overflow saturates and mis-attributes.
- **Second judge** (remove, net 0, risk low): Stale number: the comment says 32 but KAI_PROF_STACK_CAP is 64.

### 1641-1662  net 12, risk low, bloated-comment
- **Claim** (P442-5, C3-bloat, 1641-1662): Cell-pool comments carry issue history and benchmark measurements (262Ki oscillates 9.9-10.3x). The durable facts are that the pool is bounded and disabled under trace and profile.
  - Evidence: Lines 1641-1653 and 1656-1662 sit around two preprocessor lines and one #define.
  - Defence: Issue number and benchmark figures. Keep that the pool is bounded and why it is off under trace and profile (poisoning and leak attribution).
- **Second judge** (remove, net 12, risk low): Keep: bounded pool, disabled under trace and profile because recycling breaks leak attribution, and the cap must exceed the peak free depth. Benchmark history goes.

### 1776-1796  net 11, risk low, bloated-comment
- **Claim** (P442-6, C3-bloat, 1776-1796): Singleton-pool comment narrates the m5 #7 measurement and selfhost history. Only the rc = INT32_MAX sentinel rule is needed.
  - Evidence: Text such as '~78% combined' on kaic2 self-compile and 'Selfhost stays byte-identical because...' describes the change, not the current code.
  - Defence: Measurement and selfhost history. Keep the rc=INT32_MAX rule: incref and decref skip it, otherwise free() would hit static storage.
- **Second judge** (remove, net 14, risk low): Keep: the nullary singletons use rc = INT32_MAX so incref and decref short-circuit and never free() static data.

### 1802-1837  net 18, risk low, bloated-comment
- **Claim** (P442-7, C3-bloat, 1802-1837): Region arena essay with agent names, issue number, phase labels and lane-doc pointer. Keep the sentinel trick, the live-count rule and the malloc portability reason.
  - Evidence: Contains 'asu + linus', 'issue #120', '(P0)' and 'docs/lane-experience-issue-120.md', which CLAUDE.md-style rules ban in comments.
  - Defence: Agent names, phase labels and lane-doc pointer. Keep the sentinel trick, the n_live accounting rule, why chunks use malloc and not mmap, and that a region never spans a fiber switch.
- **Second judge** (remove, net 20, risk low): Keep the INT32_MAX sentinel trick, the separate live count, the malloc/no-deps reason and the no-fiber-switch trap. Drop issue numbers, agent names and doc pointers.

### 1968-1972  net 2, risk low, history-comment
- **Claim** (P442-8, C2-history, 1968-1972): Narrates why the incref counter was once behind #ifdef (#812).
  - Evidence: 'Keeping it behind #ifdef KAI_TRACE_RC made every kai build-produced binary report incref_total=0' describes removed code.
  - Defence: History of removed code, but it carries a trap: the counter must stay compiled without KAI_TRACE_RC or the RC-balance gates pass vacuously. Condense to about two lines, do not delete.
- **Second judge** (remove, net 2, risk low): Keep that the counter is always compiled because kai build does not pass -DKAI_TRACE_RC. Drop the narrative.

### 2416-2419  net 1, risk low, false-comment
- **Claim** (P443-4, C4-false-comment, 2416-2419): Approximate line references '~line 6300' and '~line 7030' are stale.
  - Evidence: kai_default_signal_on is at line 9297 and kai_reactor_signal_handler is at line 10124.
  - Defence: The functions are at 9297 and 10124, not about 6300 and 7030. Keep that the handler is async-signal-safe and forward-declared.
- **Second judge** (remove, net 1, risk low): Stale '~line' references; delete them.

### 3018-3045  net 20, risk low, bloated-comment
- **Claim** (P443-6, C3-bloat, 3018-3045): Small-int cache comment with phase labels, dates, benchmark doc and future plans. Only the ranges and the immortal sentinel matter.
  - Evidence: 'Phase 1.A (perceus-int-cache, 2026-05-29)', 'Phase 1.B remains the real follow-up', and docs/benchmarks/perceus_promise_2026-05-29.md does not exist.
  - Defence: Phase labels, dates, plans and a benchmark doc that does not exist. Keep the Int and Char ranges and the immortal sentinel.
- **Second judge** (remove, net 21, risk low): Keep the ranges, the immortal sentinel, lazy warm and that these are not tagged pointers. Drop dates, benchmarks and plans.

### 3046-3048  net 3, risk low, false-comment
- **Claim** (P443-5, C4-false-comment, 3046-3048): Says the Int cache is warmed in one O(size) pass on first use. It is warmed per entry.
  - Evidence: kai_int (3087-3093) initialises only the requested slot, and the comment at 3059-3076 says so. That second comment also sits above kai_char_cache_warm instead of kai_int.
  - Defence: kai_int warms one slot at a time, so the O(size) one-shot claim is false. The correct explanation is at 3059-3076, above the wrong function.
- **Second judge** (remove, net 3, risk low): The Int cache warms per entry, not in one pass; the next comment already explains it.

### 3155-3158  net 2, risk low, false-comment
- **Claim** (P444-2, C4-false-comment, 3155-3158): Claims a pointer match hits 100% of literal calls. The table stores a private malloc copy, so b->cstr == cstr never matches a caller literal.
  - Evidence: Lines 3197-3201 copy cstr into 'owned' and store it. The check at 3211 therefore always falls to memcmp. Line 3170 also says 'Owned via strdup' though malloc plus memcpy is used.
  - Defence: b->cstr is a private malloc copy, so a caller literal never matches by pointer and the 100% claim is false. 'strdup' is also wrong. Keep the content-match and immortal description.
- **Second judge** (remove, net 3, risk low): The table stores a private copy, so a caller literal never pointer-matches. Keep content interning, the length cap and the immortal value.

### 3250-3272  net 14, risk low, bloated-comment
- **Claim** (P444-4, C3-bloat, 3250-3272): Nullary singleton comment is mostly self-compile allocation statistics and issue history, with an outdated '20-30 nullary variants' estimate.
  - Evidence: '50.7M allocations', '63.8% of total live count'. stage1/compiler.kai declares more than 60 nullary constructors.
  - Defence: Allocation statistics and a false 20-30 estimate (69 nullary constructors counted in stage1). Keep why the singletons are immortal and the (tag, name pointer) key.
- **Second judge** (remove, net 15, risk low): Keep the immortal singleton per (tag, name pointer), why that is safe, and the table-full fallback. Drop statistics.

### 3316-3338  net 13, risk low, bloated-comment
- **Claim** (P444-5, C3-bloat, 3316-3338): Immortal-variant cache comment narrates the bucket-count tuning history (16384 to 262144) with measurements.
  - Evidence: 'issue #297 EP wave, 2026-05-07', '642K leaks -> 45 cached chunks'.
  - Defence: Tuning history with dates and measurements. Keep the immortal-args rule, the n<=4 cap, and that a full table degrades to a fresh allocation.
- **Second judge** (remove, net 13, risk low): Keep the immortality premise, the n<=4 key, the silent install failure when full and the .bss cost. Drop the tuning history.

### 3404-3406  net 0, risk low, false-comment
- **Claim** (P444-7, C4-false-comment, 3404-3406): Says mask bit 1 << i selects pointer or primitive. The mask holds two bits per slot.
  - Evidence: kai_var_slot_kind (lines 390-391) returns (mask >> (2*i)) & 3 with kinds PTR=0, INT=1, REAL=2.
  - Defence: The mask is two bits per slot (kai_var_slot_kind), not 1<<i. Keep the ownership-transfer note.
- **Second judge** (remove, net 0, risk low): The mask holds two bits per slot; correct the wording.

### 4410-4415  net 2, risk low, history-comment
- **Claim** (P445-22, C2-history, 4410-4415): The kai_closure comment carries a milestone tag and tells how the code behaved under the old loose runtime.
  - Evidence: 'm5.x #2' and 'latent under the loose runtime'. Only the ownership rule is durable.
  - Defence: The milestone tag and 'loose runtime' history can go. Keep the invariant that the closure increfs captures, symmetric with the free path, or they dangle.
- **Second judge** (remove, net 3, risk low): Keep that the closure increfs captures and kai_free_value decrefs them. Drop the milestone tag and old-runtime remark.

### 4430-4448  net 13, risk low, history-comment
- **Claim** (P445-23, C2-history, 4430-4448): The kai_apply comment is an issue-numbered pre-fix and post-fix story with leak statistics.
  - Evidence: 'Issue #298', 'Pre-fix the helper borrowed clo', '27.97% closure leak'. The durable fact is that kai_apply consumes clo and every arg.
  - Defence: Issue number, pre-fix story and statistics. Keep that kai_apply consumes clo and every arg, so looping helpers must incref the closure per call.
- **Second judge** (remove, net 13, risk low): Keep the contract that kai_apply consumes the closure and args, so loop helpers must incref. Drop the leak story.

### 4499-4505  net 3, risk low, history-comment
- **Claim** (P445-24, C2-history, 4499-4505): The field_borrow comment narrates the pre-fix pat_test leak.
  - Evidence: 'm5.x §4b sibling' and 'Pre-fix every pat_test ... leaked one ref'.
  - Defence: Pre-fix narration. Keep that this read is borrowed, for pattern tests only, while bindings use the incref-ing kai_op_field.
- **Second judge** (remove, net 3, risk low): Keep the borrow contract and that bindings use the incref variant. Drop the pre-fix leak.

### 4579-4583  net 0, risk low, history-comment
- **Claim** (P445-25, C2-history, 4579-4583): The record Eq comment points to a LIMITATION 'in the handoff', a work document that is not part of the code.
  - Evidence: grep for LIMITATION and handoff in runtime.h finds no such section.
  - Defence: Only the 'see LIMITATION in the handoff' pointer is dead. That nested record fields carry no head tag is a real trap and must stay.
- **Second judge** (remove, net 0, risk low): Drop 'in the handoff'; keep the limitation that nested record fields get no head tag.

### 4811-4815  net 3, risk low, false-comment
- **Claim** (P445-19, C4-false-comment, 4811-4815): The core calling-convention header says arguments are borrowed, with no incref or decref on them. The functions below consume their arguments.
  - Evidence: kai_core_print calls kai_decref(arg) at 4827, and conversions, strings and file ops all decref their inputs.
  - Defence: The comment is false: kai_core_print and the other core functions decref their arguments. Replace it with a short callee-consumes note rather than leaving no convention stated.
- **Second judge** (remove, net 3, risk low): The core functions decref their arguments. Replace with one line: args are consumed, returns are owned.

### 4919-4922  net 1, risk low, history-comment
- **Claim** (P445-26, C2-history, 4919-4922): The real_to_int comment defers to a future math lane for NaN-aware predicates, which already exist.
  - Evidence: 'Revisit when the math/real lane adds NaN-aware predicates'. kai_core_real_is_nan is defined at 5064.
  - Defence: Only the 'Revisit when the lane adds NaN predicates' sentence is stale. Keep that out-of-range, NaN and Inf collapse to 0 to avoid a UB cast.
- **Second judge** (remove, net 2, risk low): Keep that out-of-range, NaN and Inf give 0. Drop the future-lane note.

### 5267-5273  net 3, risk low, history-comment
- **Claim** (P445-27, C2-history, 5267-5273): The Ref comments describe the replaced length-1 array representation and 'Front A'.
  - Evidence: 'The earlier length-1 KAI_ARRAY hack from #257 is replaced here' and 'the array-backed version did one of each'.
  - Defence: History about the replaced array representation and 'Front A'. Keep that the Ref steals init into the cell and follows callee-consumes.
- **Second judge** (remove, net 3, risk low): Drop the replaced array representation and 'Front A'; keep the one-slot and RC rules.

### 5339-5361  net 15, risk low, false-comment
- **Claim** (P445-20, C4-false-comment, 5339-5361): The higher-order block says kai_apply does not consume f. It does. The first paragraph is also refactor history.
  - Evidence: Lines 5353-5354 contradict kai_decref(clo) at 4455 and the per-iteration kai_incref(f) at 5369. Lines 5340-5347 narrate the dated 'Pre-flip' recursive version.
  - Defence: 'kai_apply does not consume f' contradicts the decref in kai_apply and the incref(f) in map, and the first paragraph is history. Keep the notes on owned args, incref of head and f per iteration, a single final decref, and reverse once.
- **Second judge** (remove, net 15, risk low): The helpers do not pass f itself to kai_apply; they pass an incref'd copy and decref f afterwards. Keep that rule and the reverse-accumulate note; drop refactor history.

### 5393-5397  net 3, risk low, false-comment
- **Claim** (P445-21, C4-false-comment, 5393-5397): The flat_map comment says kai_core_list_append consumes both arguments and appends. The code never calls it and copies piece cons-by-cons onto acc.
  - Evidence: Lines 5398-5403 are a plain while loop with kai_cons followed by kai_decref(piece).
  - Defence: The code never calls list_append and copies cons by cons. Keep one line saying piece is copied onto the reversed acc and then released.
- **Second judge** (remove, net 3, risk low): kai_core_list_append is never called; the code conses each piece element onto acc.

### 5468-5479  net 4, risk low, history-comment
- **Claim** (P445-28, C2-history, 5468-5479): The operator header narrates the m5.x flip phases and steps.
  - Evidence: 'm5.x-flip Phase 3, 2026-04-28', 'Steps A + B', 'NOT flipped'.
  - Defence: Phase and date narration, and the 'NOT flipped: kai_apply' line is now false. Keep the invariant that all fields are read before decref, which makes op(x, x) alias-safe.
- **Second judge** (remove, net 4, risk low): Keep read-before-decref aliasing safety and the list of ops that do not consume. Drop phases and steps.

### 5805-5822  net 9, risk low, bloated-comment
- **Claim** (P445-29, C3-bloat, 5805-5822): Two stacked comments both explain the KAI_STDLIB_PATH macro, its Makefile origin and the override, with a 'Hanga Roa' plan label.
  - Evidence: Lines 5805-5810 and 5814-5822 repeat the compile-time macro explanation.
  - Defence: Two stacked comments repeat the macro origin. Keep one with the 'stdlib' default and the KAIKAI_STDLIB_PATH override precedence.
- **Second judge** (remove, net 9, risk low): Merge the two comments: Makefile sets the path, 'stdlib' is the default, KAIKAI_STDLIB_PATH overrides for installs.

### 6712-6714  net 2, risk low, history-comment
- **Claim** (P445-30, C2-history, 6712-6714): Audit narration about 'the next 8 helpers' in an m5.x closeout.
  - Evidence: 'm5.x flip Phase 3 closeout (Perceus Tier 2 audit, 2026-04-29)'.
  - Defence: Audit date and 'next 8 helpers' narration. One line saying the helpers consume their args is enough.
- **Second judge** (remove, net 2, risk low): Keep one line on linear consumption; drop the audit narration.

### 7717-7735  net 10, risk low, history-comment
- **Claim** (P448-19, C2-history, 7717-7735): Effects runtime header narrates m7a/m8 milestones and future wiring ('m7a #6 will wire', single implicit fiber).
  - Evidence: The scheduler and the push/lookup lowering exist. Keep: one Evidence stack per fiber, and the handler slot is untyped and cast at the call site.
  - Defence: Milestone narrative and a 'will wire' claim about code that exists. Keep the per-fiber Evidence stack and the untyped handler-slot cast.
- **Second judge** (remove, net 11, risk low): Keep the per-fiber evidence stack and the untyped handler slot. Drop milestones and future wiring.

### 7737-7759  net 7, risk low, history-comment
- **Claim** (P448-20, C2-history, 7737-7759): Handler-id and continuation comments carry milestone labels and later-milestone plans.
  - Evidence: 'm7a #6a', 'm7a #6d ships only the identity continuation', 'a later milestone'. Keep the one-shot status contract.
  - Defence: Milestone labels and later-milestone plans. Keep the one-shot status contract and that resume invokes fn with env.
- **Second judge** (remove, net 8, risk low): Keep that the id is diagnostic only and the status byte enforces one-shot resume. Drop milestone plans.

### 9845-9861  net 4, risk low, history-comment
- **Claim** (P448-21, C2-history, 9845-9861): Scheduler header lists delivery phases.
  - Evidence: 'v1 ships Phase 2 (scheduler core); Phase 3 adds...; Phase 4...; Phase 5...' (9858-9860).
  - Defence: Lines 9858-9860 are only a delivery-phase list; the scheduler model above them stays.
- **Second judge** (remove, net 4, risk low): The delivery-phase paragraph goes; the scheduler model stays.

### 9968-9992  net 14, risk low, false-comment
- **Claim** (P448-22, C4-false-comment, 9968-9992): Reactor header says three surfaces, poll on two self-pipes, and NetTcp still on blocking syscalls until a future R2.
  - Evidence: The same file declares a signal pipe (10016), stdin and socket waiter lists (10039-10051), and accept/send/recv park on sockets.
  - Defence: The same file has a signal pipe, a stdin waiter and socket read and write waiter lists, so 'three surfaces', 'two self-pipes' and 'sockets stay blocking' are false.
- **Second judge** (remove, net 14, risk low): Sockets now park on the reactor and there are more than three surfaces. Keep the single-threaded poll and self-pipe design.

### 10008-10022  net 4, risk low, history-comment
- **Claim** (P448-23, C2-history, 10008-10022): Signal-pipe and timer-wheel comments describe the replaced sigwait version and a heap planned for a named release.
  - Evidence: 'Replaces the v1 sigwait body...' and 'A heap is queued for Orongo'.
  - Defence: History of the replaced sigwait version and a release-named heap plan. The pipe protocol and the O(n) insertion note stay.
- **Second judge** (remove, net 4, risk low): Drop the sigwait predecessor and the planned heap; keep the pipe contract and O(n) insertion.

### 10053-10062  net 1, risk low, false-comment
- **Claim** (P448-24, C4-false-comment, 10053-10062): Says the delivered signo is parked in f->reactor_data.
  - Evidence: kai_reactor_signal_drain stores it in f->reactor_wait_status (10302) and kai_default_signal_await reads that field.
  - Defence: The drain stores signo in reactor_wait_status (10302) and the await handler reads it (9376); reactor_data is used by the file pool.
- **Second judge** (remove, net 1, risk low): The signo is parked in reactor_wait_status, not reactor_data. Keep the single-waiter rule.

### 10274-10282  net 3, risk low, false-comment
- **Claim** (P448-25, C4-false-comment, 10274-10282): Says the first byte pulled is the signo and later ones are discarded; the code keeps the last byte. It also refers to a design comment 'in stage0/runtime.h' from inside that file.
  - Evidence: Line 10282-10292 region: signo = (int) buf[n - 1], commented 'Keep the most recent signo'.
  - Defence: The code keeps buf[n-1], the last byte, contradicting 'first byte'; the self-reference is useless. Keep the note that a signal with no waiter is dropped.
- **Second judge** (remove, net 3, risk low): The drain keeps the last byte, not the first. Fix that and drop the self-reference; keep the lost-signal race.

## `stage0/runtime_llvm.c`

### 16-18  net 3, risk low, false-comment
- **Claim** (P451-26, C4-false-comment, 16-18): The header's link line 'clang -I stage0 foo.ll stage0/runtime_llvm.c' is wrong.
  - Evidence: Lines 31-36 say stage2 must precede stage0 on the include path, and stage2/Makefile links with -I ../stage2 -I ../stage0.
  - Defence: With only -I stage0, <runtime.h> binds the stage0 runtime, which contradicts lines 30-36 of the same header.
- **Second judge** (remove, net 3, risk low): The link line omits the stage2 include that must come first; the next block and the build files cover it.

### 20-29  net 7, risk low, history-comment
- **Claim** (P451-27, C2-history, 20-29): Lane narrative about how the runtimes were unified, with old benchmark ratios.
  - Evidence: '(llvm-c-parity lane). The LLVM backend used to link the stage0 heap-everything runtime...'. Only the fact that the shim resolves runtime.h to stage2/runtime.h needs to stay.
  - Defence: Narrative and old benchmark ratios. Keep one sentence saying the shim binds stage2/runtime.h; the include-order trap is explained at lines 30-52.
- **Second judge** (remove, net 7, risk low): Lane story and old ratios go; keep that this shim binds stage2/runtime.h through include order.

### 323-329  net 4, risk low, history-comment
- **Claim** (P451-29, C2-history, 323-329): Tells how the LLVM arm used to ignore SAssert.
  - Evidence: 'the LLVM arm used to be a no-op ... so contracts never fired'. The KAI_HOT_ONLY owner-only rule at 331-337 is the durable part.
  - Defence: History of the old LLVM no-op. The durable owner-only rule from line 330 stays.
- **Second judge** (remove, net 4, risk low): Drop the old no-op behaviour; keep the KAI_HOT_ONLY owner-only trap.

### 654-685  net 24, risk low, bloated-comment
- **Claim** (P451-30, C3-bloat, 654-685): 32-line essay on i64-inline parity with old performance counts and a stage1 bug story. Its first half describes a slot_mask supplied by the IR, then the second half says the mask is not an argument.
  - Evidence: 663-678 against 679-685, over a 4-line function. Keep only that the mask comes from the tag's startup registration and that slots aliases the [n x i64] buffer.
  - Defence: The essay contradicts itself on where the mask comes from. Keep the startup-registered mask, the four-argument signature and the [n x i64] aliasing.
- **Second judge** (remove, net 24, risk low): Keep that slots are one raw word each, the mask comes from the tag registry, and the ctor stays at 4 args because a wider CallInst breaks verification. Drop counts and the contradicting first half.

### 755-761  net 4, risk low, history-comment
- **Claim** (P451-31, C2-history, 755-761): Explains how the accessor used to incref every read before #747.
  - Evidence: 'Before #747 this accessor incref'd every read ("uniform ownership")...'. The borrow contract above it is the fact to keep.
  - Defence: Pre-fix history. The borrow contract above and the out-of-line note on the scalar helper stay.
- **Second judge** (remove, net 4, risk low): Keep the borrow contract and that the emitter increfs survivors. Drop the pre-#747 story.

### 903-914  net 2, risk low, false-comment
- **Claim** (P451-32, C4-false-comment, 903-914): Contrasts with an '.ll-text emitter' that compares kaix_is_cons inline; that emitter no longer exists.
  - Evidence: stage2/compiler has only emit_native_* and kir_c_* backends; no LLVM text emitter file.
  - Defence: The llvm-text backend was removed (commit 9a5ac9c99 and later), so the contrast is stale. Keep the boxed-Bool, borrowing and range-normalisation facts.
- **Second judge** (remove, net 2, risk low): Drop the contrast with the removed .ll-text emitter; keep the boxed-Bool and range-normalising notes.

### 1046-1067  net 13, risk low, bloated-comment
- **Claim** (P454-13, C3-bloat, 1046-1067): Long design essay on the reuse-token model, with a lane name. It describes steps through dead helpers (kaix_variant_arg_borrow, kaix_variant_at, kaix_reuse_or_alloc_variant above).
  - Evidence: Those three are reported dead above. The fact worth keeping is the token protocol (unique yields the shell, shared gives NULL), about 8 lines.
  - Defence: Carries a lane name and walks through helpers that are unreferenced. The token protocol (unique gives the shell, shared gives NULL, free an unused shell without cascade) must be kept in a shorter form.
- **Second judge** (remove, net 13, risk low): Keep the ownership rules of the reuse token and why eager decref double-frees. Drop the lane name and step essay.

### 1150-1159  net 4, risk low, false-comment
- **Claim** (P454-14, C4-false-comment, 1150-1159): Cites llvm_emit_trmc_goto, which does not exist, and narrates an issue number and a past rb-tree divergence.
  - Evidence: grep finds no llvm_emit_trmc_goto in stage2/compiler. The invariant to keep is that rebuild and fresh construction write the same slot kinds.
  - Defence: llvm_emit_trmc_goto is defined nowhere (only comments mention it), plus an issue number and past-bug narration. Keep the invariant that rebuild and fresh construction write the same slot kinds.
- **Second judge** (remove, net 5, risk low): llvm_emit_trmc_goto does not exist. Keep that rebuild must write the same slot word kinds as construction.

### 1182-1190  net 3, risk low, false-comment
- **Claim** (P454-15, C4-false-comment, 1182-1190): Says the function mirrors the C backend's emit_reuse_variant_body, which no longer exists, and retells a fixed bug.
  - Evidence: grep for emit_reuse_variant_body in stage2/compiler finds no function; commit b904d4687 removed the AST-to-C lowering.
  - Defence: emit_reuse_variant_body no longer exists. Keep the two facts: the mask comes from the tag registration, and the call stays at 4 args.
- **Second judge** (remove, net 4, risk low): emit_reuse_variant_body is gone. Keep the single mask source and 4-arg constraint; drop the fixed-bug story.

### 1464-1466  net 1, risk low, false-comment
- **Claim** (P454-28, C4-false-comment, 1464-1466): Refers to exists/delete/rename wrappers 'above'; they are below.
  - Evidence: kaix_core___file_exists, _delete and _rename are at lines 1472-1474, and there are none earlier.
  - Defence: The only kaix_core___file_exists/delete/rename are at 1472-1474, below; nothing above matches except the unrelated thunk macros. A reword plus removing the issue number.
- **Second judge** (remove, net 3, risk low): The wrappers are below, not above; the comment adds nothing beyond the forwarders.

### 1662-1668  net 4, risk low, false-comment
- **Claim** (P454-16, C4-false-comment, 1662-1668): Says the native backend lowers unit_name as a plain call and that static resolution lands later. It is resolved at lowering now.
  - Evidence: kir_lower_calls.kai:371-375 (CkUnitName -> lower_unit_name) makes it a constant; examples/effects/unit_name_interp.kai documents that fix.
  - Defence: lower_unit_name (kir_lower_exits.kai:651) now folds unit_name to a KStrV constant, so the comment's 'lowers as a plain call' is false. The function at 1669 is outside this finding.
- **Second judge** (remove, net 5, risk low): unit_name is resolved at lowering now. At most keep one line: this fallback consumes x and returns an empty string.

### 1742-1748  net 2, risk low, false-comment
- **Claim** (P454-17, C4-false-comment, 1742-1748): Says it mirrors emit_c's clause_state_prologue, which does not exist, and carries a subset label and a legacy alias note.
  - Evidence: No clause_state_prologue in stage2/compiler.
  - Defence: clause_state_prologue does not exist and 'subset 2b' is a plan label. The byte-16 layout note carries the only invariant and should stay.
- **Second judge** (remove, net 3, risk low): clause_state_prologue does not exist. Keep that the state is read at the fixed Ev offset.

### 1787-1790  net 3, risk low, false-comment
- **Claim** (P454-18, C4-false-comment, 1787-1790): Orphaned comment about the Ev state slot with no code under it, plus stray blank lines.
  - Evidence: Line 1789 is followed by a blank and then kaix_evidence_lookup_node_l, which has nothing to do with the state slot.
  - Defence: The comment at this spot is followed by a blank line and an unrelated evidence lookup function; it documents nothing.
- **Second judge** (remove, net 3, risk low): Orphan comment with no code under it, plus stray blank lines.

### 1824-1838  net 9, risk low, bloated-comment
- **Claim** (P454-19, C3-bloat, 1824-1838): Essay repeating the Ev header layout already encoded in KaixEvBlob (lines 1675-1678) and restated at 1718 and 1735. It also points to the dead kaix_handle_discard_unwind.
  - Evidence: The typedef and KAIX_EV_OP define the layout; only 'op i is field 3+i, state is NULL for stateless handlers' is extra.
  - Defence: The header layout is already stated at KaixEvBlob and near clause_state_set. Keep 'op i is field 3+i, state NULL when stateless'. The closing pointer names an unused function.
- **Second judge** (remove, net 10, risk low): The layout is already in KaixEvBlob. Keep that op i is field 3+i, state is NULL when stateless, and layout knowledge stays in C.

### 1851-1866  net 10, risk low, false-comment
- **Claim** (P454-20, C4-false-comment, 1851-1866): Cites emit_c.kai at ~4025 and ~1684 and runtime.h ~8796, all stale, under a lane-named header.
  - Evidence: stage2/compiler/emit_c.kai does not exist. KaiEvidence is at stage0/runtime.h:11777, not ~8796.
  - Defence: emit_c.kai does not exist and the line pointers are stale. Keep the trap: setjmp must run in the handle frame (longjmp into a returned frame is UB) and sizeof(jmp_buf) stays on the C side.
- **Second judge** (remove, net 10, risk low): File and line citations are stale. Keep that setjmp must run in the handle frame and jmp_buf size stays on the C side.

### 2305-2316  net 8, risk low, history-comment
- **Claim** (P454-22, C2-history, 2305-2316): Narrates how the install path used to work, with issue numbers and segfaulting fixtures, and cites emit_llvm.kai, which does not exist.
  - Evidence: No stage2/compiler/emit_llvm.kai. The durable fact is that the install is AST-driven, so every extern-handler default needs a kaix_default_ forwarder.
  - Defence: History with issue numbers and a nonexistent emit_llvm.kai. Keep that any all-extern_handler default block needs a kaix_default_ forwarder or the link fails.
- **Second judge** (remove, net 8, risk low): Keep that every extern-handler default needs a kaix_default_* forwarder or linking fails. Drop the narrative and the emit_llvm.kai reference.

### 2512-2514  net 2, risk low, false-comment
- **Claim** (P454-23, C4-false-comment, 2512-2514): Says the runner must stay step-for-step with the C-direct _kai_check_<id> from emit_check_fn. That emitter is gone and the C backend calls this same function.
  - Evidence: No emit_check_fn in stage2/compiler; kir_c_prog.kai:192 emits kaix_check_run_one.
  - Defence: emit_check_fn is gone; kir_c_prog.kai:192 makes the C backend call kaix_check_run_one itself. Keep 'the body borrows args; this loop owns and drops them'.
- **Second judge** (remove, net 3, risk low): emit_check_fn is gone and both backends call this runner. Keep that the body borrows args and the loop drops them.

### 2678-2681  net 1, risk low, false-comment
- **Claim** (P454-24, C4-false-comment, 2678-2681): Claims each impl registration is O(1) amortised.
  - Evidence: Every kaix_register_one_impl call runs kai_register_impls over the whole array (line 2708), and stage2/runtime/types.h:272-286 frees, reallocates and reinserts all entries. The cost is O(n) per call.
  - Defence: False: every registration calls kai_register_impls, which frees, reallocates and reinserts the whole table, so each call is O(n).
- **Second judge** (remove, net 1, risk low): Each call accumulates and then calls kai_register_impls over the whole table, so it is not O(1) amortised. Drop that sentence.

### 2779-2796  net 7, risk low, false-comment
- **Claim** (P454-25, C4-false-comment, 2779-2796): The TRMC header documents the unused kaix_field_addr and says the caller recomputes the hole with it.
  - Evidence: The emitters use kaix_variant_slot_addr or kaix_cons_tail_addr; kaix_field_addr has no reference.
  - Defence: The field_addr paragraph and the 'computes the hole via kaix_field_addr' sentence describe an unused function. The apply and extend contracts must stay, so fewer than 10 lines go.
- **Second judge** (remove, net 7, risk low): kaix_field_addr has no caller: it is only defined and declared. Cut lines 2779-2783 and the recompute paragraph, keeping the apply/extend contract.

### 2812-2820  net 5, risk low, false-comment
- **Claim** (P454-26, C4-false-comment, 2812-2820): Says slots are a separate array and the LLVM backend builds every variant mask==0 with boxed slots. Both conflict with the inline and masked slot code.
  - Evidence: emit_native_fn.kai describes the inline slot array inside the node; kaix_variant_at_masked and _argv_i64 write raw i64 slots. The comment also carries a lane name.
  - Defence: The mask==0 'every slot boxed' claim contradicts kaix_variant_at_masked and the _i64 paths, and it carries a lane name. Keep that the hole address is stable for the node's lifetime.
- **Second judge** (remove, net 5, risk low): Slots are inline (kai_var_slots casts &v->as), not a separate array, and masked variants exist. Keep that the hole is always a pointer slot and its address stays stable.
