# com: stage2-runtime

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/runtime/alloc.h`

### 59-66  net 5, risk low, false-comment
- **Claim** (P232-1, C4-false-comment, 59-66): Pre-split comment: says the handler-stack runtime 'lives further down' and the Spawn default handlers 'come later in the file'. Neither is in this fragment. Also carries m8 milestone tags.
  - Evidence: struct KaiEvidence is defined in evidence.h:264 and kai_default_spawn_* in mn_boot.h:532-690. At most one line is needed (KaiFiber precedes kai_free_value, forward declaration of KaiEvidence).
  - Defence: The fragments compile as one translation unit, so 'further down' is loosely true there, but the pre-split 'the file' wording and the m8 tags are stale. Keep the invariant that the KaiFiber layout must precede the free path, plus the KaiEvidence forward declaration.
- **Second judge** (remove, net 5, risk low): 'Further down' and 'later in the file' refer to pre-split layout. Keep that KaiFiber precedes kai_free_value because the free path needs its layout.

### 69-81  net 6, risk low, history-comment
- **Claim** (P232-2, C2-history, 69-81): KaiFiberState comment narrates the pre-v0.4.0 synchronous spawn, when READY/RUNNING/PARKED were added, and a compatibility policy quote. Enum values are tagged /* m8.x */.
  - Evidence: Durable content is the state meanings and that numeric values carry no ABI promise. The rest is version history.
  - Defence: Version history and /* m8.x */ tags. The durable parts are the state meanings, the docs/fibers-impl.md pointer and that numeric values carry no ABI promise. Keep those.
- **Claim** (X-comments-history-45, C2-history, 69-76): 'pre-v0.4.0 runtime ran spawn synchronously... landed v0.4.0'
  - Evidence: keep the state list
  - Defence: Release history; keep the state meanings.
- **Second judge** (remove, net 6, risk low): Version and policy narrative. Keep the meaning of READY, RUNNING and PARKED.

### 102-307  net 4, risk low, false-comment
- **Claim** (P232-3, C2-history, 102-307): Tracker ids, phase and plan labels throughout the KaiFiber struct and its forward declarations: #959, Phase 5, Tier 2 Monitor, (#4), 'm8.x cooperative scheduler additions', 'm8.x Phase 3', 'm8 v1 behaviour', 'R4 fix', 'Issue #611 Phase R1', 'F2'.
  - Evidence: Lines 102, 112-113, 128-129, 142, 162, 170, 197, 213, 237, 282, 307 (also 414). The surrounding invariants are live and must stay. Only the tags go.
  - Defence: Issue, phase and milestone tags, which the repo CLAUDE.md bans. Remove the tags only; the surrounding invariants and doc pointers stay.
- **Claim** (P232-4, C4-false-comment, 123-127): Claims cancel_requested is 'the ONE per-fiber field that goes atomic' and 'the sole synchronized field'.
  - Evidence: The same struct declares state (139), linked_head (184), home_thread (263), cancel_wake (306) and exit_rec (322) as _Atomic.
  - Defence: False: the same struct has several _Atomic fields (state, linked_head, home_thread, cancel_wake, exit_rec). The stated orderings are also off: mn_boot.h:871 uses a seq_cst atomic_store and the yield checks in segments.h:659 and runtime_llvm_decls.h:834 load relaxed. Rewrite briefly (cross-thread cancel flag, keeps the object RC path atomic-free) rather than delete.
- **Second judge** (remove, net 4, risk low): Other fields (state, home_thread, linked_head, cancel_wake) are also atomic, so 'sole' is false. Strip the tracker and phase tags; keep the invariants.

### 312-318  net 4, risk low, bloated-comment
- **Claim** (P232-6, C3-bloat, 312-318): The tsan_fiber field comment repeats the TSAN shadow-stack explanation given in full in the ThreadSanitizer section of the same file.
  - Evidence: Lines 575-590 carry the same rationale (ucontext switch invisible to TSAN, shadow stack walking off its mapping). The field needs only its meaning and a pointer to that section.
  - Copy that stays: stage2/runtime/alloc.h:575
  - Defence: Repeats the ThreadSanitizer section at alloc.h:575-590 of the same file. Keep one or two lines: per-fiber TSAN handle, NULL outside TSAN builds, see KAI_TSAN_SWITCH_TO.
- **Second judge** (remove, net 5, risk low): Repeats the TSAN section of the same file. A pointer to KAI_TSAN_SWITCH_TO and 'NULL outside TSAN' suffice.

## `stage2/runtime/core_basic.h`

### 329-381  net 1, risk low, history-comment
- **Claim** (P233-3, C2-history, 329-381): Phase and tracker narration inside kai_to_string: 'Phase 2:' (329), 'closes the follow-up the #257 retro left open' (367-368), 'Lane 4 (#473)' (380).
  - Evidence: Durable facts are that primitive slots are boxed on the fly and that Ref renders as Ref(<inner>).
  - Defence: 'Phase 2', the '#257 retro' narrative and 'Lane 4 (#473)' are history. Keep that primitive slots are boxed on the fly and that Ref renders as Ref(<inner>).
- **Second judge** (remove, net 1, risk low): Phase, retro and lane tags only. Keep the on-the-fly boxing note.

### 471-475  net 2, risk low, false-comment
- **Claim** (P233-1, C4-false-comment, 471-475): States core calling convention is borrow semantics with no decref on arguments. Core functions consume their arguments.
  - Evidence: kai_core_print decrefs arg (489), eprint (503), write_stdout (524), int_to_string (715). core_collections.h:113 says 'Callee-consumes at the boundary, like every core fn'. A maintainer following this comment would introduce leaks or double frees.
  - Defence: False: kai_core_print, eprint, write_stdout and int_to_string all decref their argument. Replace with a short callee-consumes note scoped to kai_core_* (helpers such as kai_to_string and kai_string_concat borrow, and *_borrow variants exist). Do not leave the convention undocumented.
- **Second judge** (remove, net 3, risk low): kai_core_print and others decref their arguments, so the borrow convention stated is wrong. Replace with a one-line consume rule that notes the _borrow variants.

## `stage2/runtime/core_collections.h`

### 194-208  net 2, risk low, history-comment
- **Claim** (P234-2, C2-history, 194-208): Refs section header carries the issue id and narrates the replaced length-1 KAI_ARRAY representation. Issue #1120 tags on the borrow variants at 36 and 64 are the same kind.
  - Evidence: '(The earlier length-1 KAI_ARRAY hack from #257 is replaced here.)'. The layout and ownership facts stay.
  - Defence: The '#257 hack is replaced here' sentence and the issue ids (also at lines 36 and 64) are history. Keep the Ref layout, the one-slot invariant and the ownership convention.
- **Claim** (X-comments-history-41, C2-history, 206-206): 'The earlier length-1 KAI_ARRAY hack is replaced here'
  - Evidence: tombstone
  - Defence: Tombstone; lines 202-205 already state why Ref is not an array.
- **Second judge** (remove, net 2, risk low): Drop issue ids and the replaced-hack sentence. Keep the layout and the consume convention.

### 325-345  net 19, risk low, false-comment
- **Claim** (P234-1, C4-false-comment, 325-345): Orphaned, dated refactor narrative for map/filter. It sits above the unwind declarations and the Seq section, about 500 lines from kai_core_map, and describes a p = p->as.cons.tail walk the code no longer uses.
  - Evidence: 'Iterative refactor (Perceus Tier 2 part 3, 2026-04-29). Pre-flip these were recursive' plus 'walk iteratively with KaiValue *p = xs'. map/flat_map/filter/reduce/each (847-955) use KaiSeqIt. Callback ownership is already stated at 347-350.
  - Defence: Dated refactor narrative, detached from map/filter by the unwind declarations and the Seq section, describing a pointer walk that KaiSeqIt replaced. Ownership across a non-local exit is stated at 347-350. Keep the section header at 324, and at most one line that the callback consumes its arguments.
- **Claim** (X-comments-history-40, C2-history, 326-332): 'Iterative refactor... 2026-04-29. Pre-flip these were recursive'
  - Evidence: keep: iterate under xs's single reference, decref once
  - Defence: Refactor history; keep that xs's single reference keeps the chain alive and is decref'd once.
- **Second judge** (remove, net 19, risk low): Dated refactor narrative, orphaned far from map/filter. The ownership rule is visible in the held-slot comments at those helpers.

### 863-869  net 0, risk low, history-comment
- **Claim** (P234-3, C2-history, 863-869): flat_map comment opens with an issue id.
  - Evidence: 'issue #201: runtime backing for the flat-map-pipe operator'. The ownership note stays.
  - Defence: The 'issue #201' prefix is banned history. The description of the operator and the ownership note stay.
- **Second judge** (remove, net 0, risk low): Only drop the issue id; the ownership description stays.

## `stage2/runtime/core_fileio.h`

### 2-30  net 10, risk low, history-comment
- **Claim** (P235-6, C2-history, 2-30): The section header carries issue numbers (#771, #801) and plan narrative. Rewrite it, keeping the Result convention, the EOF sentinel, linear consumption and the tagged-Int rule.
  - Evidence: 'core: chunked / streaming file io (issue #771)', 'the carrier (line surface, #801)'. The repo CLAUDE.md bans issue numbers in comments.
  - Defence: Issue numbers and plan narrative are banned by CLAUDE.md. The tagged-Int rule the claim wants kept is itself false: KAI_MASK_FILEHANDLE=1 (record_layout.h) marks fd as a raw i64 slot, and _kai_file_handle_fd reads .i64 directly. Drop that paragraph and fix lines 29-30. Keep the handle shape, the Result convention, Ok("") at EOF and linear consumption.
- **Second judge** (remove, net 10, risk low): Drop issue and plan narrative. Keep the Result convention, EOF sentinel, linear consumption and tagged-Int trap.

## `stage2/runtime/core_ops_io.h`

### 3-15  net 7, risk low, history-comment
- **Claim** (P235-10, C2-history, 3-15): The operator preamble is migration narrative: a dated phase label, 'Steps A + B' and a list of what was or was not flipped. Keep only the consume-after-read rule and the non-consuming exceptions.
  - Evidence: 'Linear-consumption primitives (m5.x-flip Phase 3, 2026-04-28)', '(Steps A + B)', 'NOT flipped:'.
  - Defence: Dated migration narrative. Keep the read-before-decref aliasing rule and the list of non-consuming operations (kai_op_eq, field_at, apply, truthy).
- **Second judge** (remove, net 8, risk low): Migration narrative. Keep read-before-decref aliasing safety and the non-consuming exceptions.

### 16-29  net 9, risk low, bloated-comment
- **Claim** (P235-11, C3-bloat, 16-29): Fourteen lines justify unsigned wrap arithmetic for Int add, sub and mul. It sits above kai_fixed_arith rather than the functions it describes (line 72 onward).
  - Evidence: The facts that must survive are: Int wraps by design, hashing relies on it, and signed overflow is UB, so compute in uint64_t.
  - Defence: Condense to about 4 lines above kai_op_add: Int wraps by design and hashing relies on it; signed overflow is UB (trips UBSan), so compute in uint64_t; division and comparison stay signed.
- **Second judge** (remove, net 9, risk low): Condense to: Int wraps by design, compute in uint64_t to avoid signed-overflow UB, division stays signed. Move it to the functions it describes.

### 377-385  net 8, risk low, history-comment
- **Claim** (P235-13, C2-history, 377-385): The first of two comment blocks on kai_op_truthy narrates the runtime flip and a pending cleanup under an issue number. The second block (386-387) states the current contract.
  - Evidence: 'intentionally NOT flipped under the m5.x runtime flip ... tracked in issue #82 as future cleanup (predicate consumes + emit-side incref)'.
  - Defence: Migration narrative with an issue number. The leak rationale is stale: Bool singletons are immortal (rc INT32_MAX), so nothing leaks. The second block does not say the predicate is non-consuming, so keep one line saying so.
- **Claim** (X-comments-history-38, C4-false-comment, 377-385): Claims the C path leaks the truthiness operand (issue #82 cleanup)
  - Evidence: lines 386-390: every Bool is an immortal singleton, so nothing leaks
  - Defence: Booleans are immortal singletons (386-390), so the leak claim is false; a one-line 'non-consuming predicate' note may stay.
- **Second judge** (remove, net 8, risk low): Flip narrative and pending cleanup. Keep one line that the predicate does not consume, since the second block does not say so.

### 474-491  net 9, risk low, bloated-comment
- **Claim** (P235-14, C3-bloat, 474-491): Two consecutive comment blocks explain KAI_STDLIB_PATH twice, with a project codename and install narrative.
  - Evidence: Lines 475-479 and 484-491 both say the macro is set by the stage Makefiles. The surviving facts are: the compile-time default, the KAIKAI_STDLIB_PATH override set by bin/kai, and the 'stdlib' fallback.
  - Defence: Two blocks say the same thing with a codename and install narrative. Keep the compile-time default, the KAIKAI_STDLIB_PATH override (bin/kai, the seed boot in docs/build-system.md and cache tests rely on it) and the 'stdlib' fallback. The live #ifndef block inside the range stays.
- **Second judge** (remove, net 11, risk low): Two blocks explain KAI_STDLIB_PATH. Merge: compile-time default, 'stdlib' fallback, KAIKAI_STDLIB_PATH override for installs.

## `stage2/runtime/core_parse.h`

### 4-6  net 2, risk low, history-comment
- **Claim** (P235-16, C2-history, 4-6): A dated audit note ('m5.x flip Phase 3 closeout ... 2026-04-29') about 'the next 8 helpers'.
  - Evidence: Only the rule that the helpers consume their args linearly is durable; the count of 8 does not describe the file.
  - Defence: Dated audit note and a meaningless count. Keep one line: compute the result, then decref the arguments before constructing.
- **Second judge** (remove, net 2, risk low): Dated audit note. Keep a one-line 'these helpers consume their args'.

### 316-324  net 4, risk low, false-comment
- **Claim** (P235-17, C4-false-comment, 316-324): The int_to_byte_string comment cites a 'documented limitation sidebar in stdlib/protocols.kai' that does not exist, plus issue and phase narrative.
  - Evidence: grep for 'int_to_byte_string|serdes|ASCII' in stdlib/protocols.kai returns nothing. The text also says 'only closes once Phase A/B serdes routes through this' and '(issue #592)'.
  - Defence: No ASCII-only sidebar exists in stdlib/protocols.kai (grepped). Keep the reason the builtin exists: interpolating int_to_char escape-renders non-ASCII and truncates NUL, while this is byte-exact for 0..255.
- **Second judge** (remove, net 4, risk low): protocols.kai has no such sidebar. Keep why it differs from interpolation: byte-exact 0..255.

### 332-362  net 7, risk low, history-comment
- **Claim** (P235-18, C2-history, 332-362): The le4/le8 and byte_at comments narrate the earlier kaikai spellings and benchmark history, with an issue number.
  - Evidence: 'The kaikai spellings emitted the same bytes one at a time ...', 'The KAB2 cache decoder (#592) calls this ~1M times ... from ~0.26s to under 0.04s'.
  - Defence: Spelling and benchmark history. Keep: one allocation per block; -1 when out of bounds or on a wrong type; exists to avoid the Option and Char allocation on a hot decode path.
- **Second judge** (remove, net 7, risk low): Benchmark history and former spellings. Keep the return contract (-1) and the single-allocation reason.

### 469-479  net 4, risk low, false-comment
- **Claim** (P235-19, C4-false-comment, 469-479): The string_hash comment speaks of a 'future HashMap (#374)', but HashMap already exists. It also carries issue numbers.
  - Evidence: stdlib/collections/hashmap.kai exists; the comment also has '(issue #373)'.
  - Defence: HashMap exists and normalises negative hashes (hashmap.kai bucket_index). Keep: full 64-bit digest, may be negative by design, done in C to avoid a boxed Int per byte.
- **Second judge** (remove, net 5, risk low): HashMap already exists. Keep that the digest may be negative and callers normalise it, and why it is done in C.

## `stage2/runtime/ctors.h`

### 222-232  net 4, risk low, bloated-comment
- **Claim** (P238-7, C3-bloat, 222-232): 'R4 fix' label and a long rationale for the deferred fiber free. Condense to the invariant: the running fiber cannot free its own stack, so the free is deferred through a single slot.
  - Evidence: The code at 233-235 is the current-fiber check and kai_pending_free_set.
  - Defence: The label and part of the prose can go. Keep both invariants: the running fiber cannot free its own stack, and one pending slot suffices because the trampoline tail is the only producer (kai_pending_free_set has one caller) and consumers drain first.
- **Second judge** (remove, net 4, risk low): Condense to: the running fiber cannot free its own stack; deferral uses one slot, drained before the next producer.

### 341-356  net 12, risk low, bloated-comment
- **Claim** (P238-6, C3-bloat, 341-356): Sixteen lines with a milestone tag and a walkthrough of AST rewriting, over two one-line wrappers. Keep that the emitter lowers __perceus_dup and __perceus_drop to them and that drop returns unit.
  - Evidence: The bodies at 357-358 are kai_incref, and kai_decref followed by return unit.
  - Defence: Milestone tag and AST rewrite walkthrough over two one-line wrappers. Only the lowering target names and the unit return of drop need to stay.
- **Second judge** (remove, net 12, risk low): Keep that the emitter lowers __perceus_dup and __perceus_drop to these and that drop returns unit.

### 370-377  net 6, risk low, history-comment
- **Claim** (P238-5, C2-history, 370-377): Tombstone for the deleted Int cache.
  - Evidence: 'The Int cache that used to live here is GONE ... which is exactly this port.'
  - Defence: Tombstone for the deleted Int cache. Lines 368-369, the char cache rc pinning, stay.
- **Claim** (X-comments-history-39, C2-history, 370-377): Story of the removed Int cache
  - Evidence: 'used to live here is GONE'
  - Defence: Story of the removed Int cache; line 368-369 about the Char cache stays.
- **Second judge** (remove, net 6, risk low): Tombstone for the Int cache. Keep that cached chars have rc = INT32_MAX so incref and decref skip them.

### 397-414  net 18, risk low, false-comment
- **Claim** (P238-1, C4-false-comment, 397-414): Orphaned essay describing a lazy per-entry Int cache that no longer exists. It sits above kai_char_cache_warm, which warms all 128 chars eagerly.
  - Evidence: The function at 415-422 loops over KAI_CHAR_CACHE_SIZE and sets every entry. Comments at 371-377 and 426-427 state the Int cache is gone.
  - Defence: The comment describes a lazy per-entry Int cache. The function under it warms all 128 chars eagerly, and no Int cache remains. Searched the runtime, docs and tools; only a lane retrospective mentions the old design. It carries no invariant for the char cache.
- **Second judge** (remove, net 18, risk low): Describes a lazy Int cache that no longer exists, above an eager char warm.

### 424-438  net 9, risk low, history-comment
- **Claim** (P238-4, C2-history, 424-438): The kai_int comment narrates the removed 5 MB cache and the earlier NOINLINE version of kai_int. The durable facts are that small ints are immediates and only out-of-range ones allocate.
  - Evidence: 'The 5 MB int cache is gone' and 'Before this split kai_int was wholly NOINLINE'.
  - Defence: History of the removed cache and of the earlier NOINLINE version. Keep that small ints are immediates, that only out-of-range values allocate (NOINLINE helper), and that int slots are skipped by the drop walker.
- **Second judge** (remove, net 9, risk low): Keep that small Ints are immediates, only out-of-range ones allocate, and the fast path stays inline with a NOINLINE tail.

### 449-453  net 2, risk low, history-comment
- **Claim** (P238-8, C2-history, 449-453): The accessor comment narrates the removed boxed/unboxed frontier and a past benchmark measurement.
  - Evidence: 'the re-box-on-every-boundary that the rb-tree bench measured) is gone'.
  - Defence: The removed frontier and the benchmark mention are history. That both Int forms are accepted stays.
- **Second judge** (remove, net 3, risk low): Keep 'accessors handle both immediate and heap Int'; the removed boxed/unboxed frontier, benchmark and Koka note go.

### 632-654  net 13, risk low, false-comment
- **Claim** (P238-2, C4-false-comment, 632-654): The intern comment claims a pointer match hits 100% of literal calls. The table stores a malloc'd copy as the key, so it cannot. The rest is lane, DIAG and issue narration (Lane FIX, core_table, #300/#304).
  - Evidence: kai_str_intern_insert does owned = malloc(len+1), then atomic_store(&b->cstr, owned) (719-728). A literal's .rodata pointer never equals that heap pointer, so every hit goes through memcmp.
  - Defence: The '100% pointer match' claim is false because the key stored is a malloc'd copy. Condense, but keep three facts: data-derived strings must use kai_str_dyn, values are pinned with rc=INT32_MAX, and long strings or a full table fall through.
- **Second judge** (remove, net 14, risk low): The table keys are malloc'd copies, so the pointer match cannot hit for literals. Drop the lane, DIAG and issue narration; keep that entries are immortal and data-derived strings must not be interned.

## `stage2/runtime/effects.h`

### 2-20  net 12, risk low, false-comment
- **Claim** (P238-11, C4-false-comment, 2-20): The header says m7a runs a single implicit fiber, m8 will add a scheduler and m7a #6 'will wire' handle lowering with kai_evidence_push and kai_evidence_lookup. All of that is past, and those function names are not the current ones.
  - Evidence: The scheduler is M:N (mn_worker.h). The evidence API is kai_evidence_push_l and kai_evidence_push_with_jmp_l (evidence.h 500, 542), with lookups in segments.h.
  - Defence: The m7a/m8 future tense is past and the named functions are not the current ones. Keep the title, the per-fiber stack and the untyped handler slot.
- **Claim** (X-comments-history-36, C4-false-comment, 17-19): 'm7a #6 will wire handle lowering to kai_evidence_push/pop'
  - Evidence: lowering exists
  - Defence: Future-tense note about handle lowering, which exists.
- **Second judge** (remove, net 12, risk low): Single-fiber and 'm7a #6 will wire' text is past. Keep the section title and that the handler slot is untyped and cast at the call site.

### 22-27  net 4, risk low, history-comment
- **Claim** (P238-12, C2-history, 22-27): Handler-id comment with a milestone tag and speculation that 'm8 may revisit'.
  - Evidence: 'm7a #6a' and 'Monotonic + unique-per-process is enough for v1; m8 may revisit'. The block at 30-34 already states the uniqueness rule.
  - Defence: Milestone tag and speculation. Keep one line saying the id is cosmetic and the status byte is the one-shot check.
- **Second judge** (remove, net 4, risk low): Keep that the id is cosmetic and unique per process, while the continuation status byte is the real one-shot check.

### 83-91  net 5, risk low, history-comment
- **Claim** (P238-13, C2-history, 83-91): Phase label and 'later polish / lands first' plan narration. It also says write faults propagate through fputs, but the code uses fwrite and fputc.
  - Evidence: 'm12.8 Phase 4b' and 'fputs's default behaviour'. Lines 97-99 call fwrite and fputc.
  - Defence: Phase label and plan narration, and it names fputs where the code uses fwrite and fputc. Keep what the handlers write and why self is opaque.
- **Second judge** (remove, net 7, risk low): Phase and plan narration; the fputs remark is wrong because the code uses fwrite and fputc. One line on print/eprint appending a newline is enough.

### 130-141  net 5, risk low, history-comment
- **Claim** (P238-14, C2-history, 130-141): Stdin header with a milestone, an issue number, the 'Phase R3' label and a divergence note about m7a.
  - Evidence: 'm7a #7 + Issue #620 - Phase R3 reactor' and 'm7a simplifies to : Option[String]'.
  - Defence: Tags and milestone divergence. Keep the EOF to None and partial line behaviour, nonblocking fd 0, and the panic on a second concurrent reader.
- **Second judge** (remove, net 6, risk low): Drop labels and the m7a divergence; keep EOF gives None, a partial line is returned, non-blocking park, and a second concurrent reader panics.

### 193-200  net 2, risk low, history-comment
- **Claim** (P238-15, C2-history, 193-200): read_bytes comment with issue number, phase labels and the LSP use-case narrative.
  - Evidence: 'Issue #453 + #620 - Phase R3' and 'R3 wiring: same shape as read_line'.
  - Defence: Issue and phase labels plus use-case narrative. Keep the short-read-at-EOF contract.
- **Second judge** (remove, net 5, risk low): Keep: at most n bytes, shorter or empty on EOF, no Result, parks on EAGAIN.

### 341-344  net 3, risk low, false-comment
- **Claim** (P238-16, C4-false-comment, 341-344): The comment says the env list is built head-down via list_append. The code walks environ backwards and conses.
  - Evidence: Line 349 is `for (int i = count - 1; i >= 0; --i)` and line 361 is `acc = kai_cons(pair, acc)`. There is no list_append call.
  - Defence: No list_append call exists; the loop walks backwards and conses. One line saying that keeps environ[0] at the head is enough.
- **Second judge** (remove, net 3, risk low): The code conses backwards and does not use list_append. Keep one line saying environ[0] is the head.

### 365-375  net 3, risk low, history-comment
- **Claim** (P238-18, C2-history, 365-375): File handler header with milestone, phase and issue tags.
  - Evidence: 'm7a #7', 'Phase R1 reactor's file-pool worker (issue #611)'.
  - Defence: Milestone, phase and issue tags. Keep that the thunk runs on a pool thread and the arg struct lives on the fiber stack.
- **Second judge** (remove, net 5, risk low): Drop the tags; keep that blocking syscalls run on the pool and the _arg struct lives on the fiber stack.

### 427-432  net 1, risk low, history-comment
- **Claim** (P238-20, C2-history, 427-432): Issue number and phase labels in the chunked File handler comment.
  - Evidence: 'Issue #771 Phase 1' and 'R1 pool worker'.
  - Defence: Issue and phase labels. The pool-readiness reason and the arg lifetime stay, as does the incref ownership note above.
- **Second judge** (remove, net 1, risk low): Remove issue and phase labels; keep that regular files are not pollable so the pool is used, and the arg ownership paragraph above.

### 532-534  net 2, risk low, false-comment
- **Claim** (P238-21, C4-false-comment, 532-534): Points to builtin_mutable_decl in compiler.kai for a divergence note. No such symbol exists in the compiler.
  - Evidence: grep for builtin_mutable_decl over stage2, stage0, stage1 and tools matches only this comment and its frozen stage0/runtime.h copy.
  - Defence: builtin_mutable_decl appears in no compiler source, only in docs history and the frozen stage0 copy.
- **Second judge** (remove, net 2, risk low): builtin_mutable_decl does not exist in stage2; drop the pointer and keep the consume/incref rule.

### 675-683  net 5, risk low, history-comment
- **Claim** (P238-22, C2-history, 675-683): The sleep_ns comment narrates the earlier EINTR busy loop around nanosleep, with issue and phase tags.
  - Evidence: 'A previous EINTR-based busy loop around nanosleep(2) blocked the OS thread; the new path...'
  - Defence: The nanosleep history can go. Keep that sleep_ns parks on the reactor timer wheel, and line 684 about field order.
- **Second judge** (remove, net 6, risk low): Keep that sleep_ns parks the fiber on the reactor timer wheel and the field order note; drop the old busy-loop story.

### 754-775  net 22, risk low, false-comment
- **Claim** (P238-10, C4-false-comment, 754-775): Orphaned NetTcp banner at end of file with no code after it. The handlers live in net_handlers.h. Its claims ('Six ops, all blocking', IPv4 only) no longer match that file.
  - Evidence: effects.h ends at 775. net_handlers.h defines kai_default_nettcp_connect, listen, accept, send, send_bytes, recv, recv_bytes and recv_timeout, parks fibers through KAI_SCHED_FN, and handles AF_UNIX.
  - Defence: Banner with no code after it. runtime.h does include net_handlers.h two lines later, but that file documents the Conn and Listener shapes itself (lines 66 and 652-653) and handles AF_UNIX, so the banner's claims are stale.
- **Second judge** (remove, net 22, risk low): Orphan banner at the end of the file with no code after it; the handlers live in net_handlers.h and are no longer six all-blocking ops.

## `stage2/runtime/evidence.h`

### 103-120  net 10, risk low, bloated-comment
- **Claim** (P238-27, C3-bloat, 103-120): Eighteen-line issue narrative over a six-statement function. Keep the trap-exit contract (bypass user Cancel handlers only when the pad is live and a trap-exit link exists).
  - Evidence: 'Issue #103' and 'so this is the linkage-relevant case the issue scopes the fix to'.
  - Defence: Issue narrative. Keep the trap-exit bypass condition (live pad and trap-exit link), why it exists (the link must see the crash), and the docs/actors.md pointer.
- **Second judge** (remove, net 12, risk low): Keep the trap-exit contract: user Cancel handlers are bypassed only when the pad is live and a trap-exit link exists, so the supervisor sees the termination in its mailbox.

### 263-263  net 1, risk low, restating-comment
- **Claim** (P238-28, C3-bloat, 263-263): Comment that only notes where the typedef was forward-declared.
  - Evidence: '(typedef forward-declared above, before KaiFiber.)'
  - Defence: Only says where a typedef was forward-declared. No invariant.
- **Second judge** (remove, net 1, risk low): Only records where the typedef was forward-declared.

## `stage2/runtime/harness.h`

### 4-6  net 1, risk low, history-comment
- **Claim** (P241-7, C2-history, 4-6): 'is byte-for-byte what it has always been' narrates the change that added NDJSON.
  - Evidence: Only the facts 'human format is the default, NDJSON is opt-in via KAI_TEST_JSON' describe current behaviour.
  - Defence: 'Byte-for-byte what it has always been' is history. A shorter 'human format is the default; NDJSON is opt-in' keeps every current fact.
- **Second judge** (remove, net 1, risk low): Drop 'byte-for-byte what it has always been'; keep human default and NDJSON opt-in through KAI_TEST_JSON.

### 309-310  net 1, risk low, false-comment
- **Claim** (P241-4, C4-false-comment, 309-310): Says the line is stamped by both emitters before begin/run_one. No stage2 emitter calls kai_test_line.
  - Evidence: The only caller of kai_test_line in stage2 is kai_test_run_entry at harness.h:428. A grep of stage2/compiler finds no reference.
  - Defence: kai_test_line is static and its only caller is kai_test_run_entry (line 428). No emitter in stage0, stage1 or stage2 names it, so 'stamped by both emitters' is false.
- **Second judge** (remove, net 1, risk low): The line is stamped by kai_test_run_entry, not by emitters. Keep 'declaration line of the block about to run'.

### 369-378  net 4, risk low, false-comment
- **Claim** (P241-2, C4-false-comment, 369-378): The comment says the C-direct backend weaves setjmp inline into each `_kai_test_<id>` and that only the native backend uses this helper. Both backends now register bodies and drive them through it.
  - Evidence: stage2/compiler/kir_c_prog.kai:199-204 emits kaix_test_register, and kcg_runner_driver emits kaix_test_drive().
  - Defence: False: kir_c_prog.kai registers bodies with kaix_test_register and drives them with kaix_test_drive, so no setjmp is woven inline. Keep the invariant that setjmp lives here and not in body, and that the returned value is decref'd.
- **Second judge** (remove, net 4, risk low): The C path also registers bodies through kaix_test_register, so nothing is woven inline. Keep why setjmp lives in the helper and that the result is decref'd.

### 401-402  net 1, risk low, false-comment
- **Claim** (P241-3, C4-false-comment, 401-402): 'The C backend registers its self-contained `_kai_test_<id>`; the native one a body' is false: both register a body.
  - Evidence: kir_c_prog.kai:202 and emit_native.kai:167 both call kaix_test_register, which passes run=NULL (stage0/runtime_llvm.c:2504).
  - Defence: Only the last sentence is false, since both backends register a body with run=NULL. The KAI_TEST_HOMES text above it is needed.
- **Second judge** (remove, net 1, risk low): Both backends register a body; drop the last sentence and keep the KAI_TEST_HOMES contract.

### 498-513  net 4, risk low, history-comment
- **Claim** (P241-6, C2-history, 498-513): Issue number, 'piece 2', 'piece-1' and 'gate the lane on this' narration. Keep the ownership rule (cond and val consumed, temporaries released before the longjmp) and the appended message format.
  - Evidence: Lines 498 'Issue #86 (piece 2)', 503 'piece-1', 513 'ASAN gate the lane on this'.
  - Defence: The issue number, 'piece 2', 'piece-1' and 'gate the lane' are narration. The function is live (kir_syms.kai, emit_native_ops.kai), so keep what it is for, that cond and val are consumed, release before longjmp, and the appended line format.
- **Second judge** (remove, net 8, risk low): Drop issue and piece narration; keep that cond and val are consumed, temporaries are released before the longjmp, and the appended message format.

## `stage2/runtime/harness_extra.h`

### 1-445  net 26, risk medium, false-comment
- **Claim** (X-comments-history-102, C2-history, 1-445): bench/check v1.x plans and '#40 split plan' (lines 11-12)
  - Evidence: 5 tagged blocks
  - Defence: Deferred-to-v1.y plan and issue tags; keep the env knob description.
- **Claim** (P242-11, C2-history, 2-13): Issue numbers, 'v1.x', and the deferred selfhost-bench plan in the bench banner.
  - Evidence: 'bench v1.x (issue #437)' and 'Selfhost-bench ... deferred to v1.y; see issue #40 for the split plan'.
  - Defence: Issue numbers, version tags and the deferred selfhost-bench plan are narrative. Keep the warmup, iters, env knobs and median/MAD description.
- **Claim** (P242-4, D1-impossible, 28-38): The integer parser handles a sign and then rejects every negative result. The `v < 0` clamp on warmup at line 54 is unreachable for the same reason.
  - Evidence: A negative input ends in `return fallback` at line 38, so rejecting '-' as a non-digit gives the same result (except '-0', which would give the fallback instead of 0). The function never returns a negative when the fallback is non-negative.
  - Defence: Every negative result returns the fallback, so rejecting '-' as a non-digit behaves the same. The only difference is '-0': KAI_BENCH_WARMUP=-0 would give 50 instead of 0, which nothing tests or documents.
- **Claim** (P242-7, X1-duplicate, 60-65): kai_bench_now_ns is identical to kai_test_now_ns.
  - Evidence: Both bodies are a CLOCK_MONOTONIC read converted to ns. runtime.h includes harness.h (line 83) before harness_extra.h (line 85).
  - Copy that stays: stage2/runtime/harness.h:43
  - Defence: Body is identical to kai_test_now_ns. harness.h is included unconditionally at runtime.h:83, before the guarded harness_extra.h, so the survivor is always visible. Two call sites get renamed.
- **Claim** (P242-3, D1-impossible, 85-88): The index range guard in the static kai_bench_record cannot fire.
  - Evidence: The only caller is the loop `i < iters` at lines 165-170, after kai_bench_ensure_capacity(iters), which exits on allocation failure.
  - Defence: kai_bench_record is static. Its only caller loops i from 0 below iters after ensure_capacity(iters), which exits on failure.
- **Claim** (P242-2, D1-impossible, 107-112): The iters <= 0 report path in kai_bench_finalize cannot run.
  - Evidence: The only stage2 caller is kai_bench_run_one (line 172). It passes kai_bench_iters(), which clamps to at least 1 (line 45).
  - Defence: The only caller is kai_bench_run_one, which passes kai_bench_iters(), clamped to at least 1. The woven C loops are gone and the C backend calls kaix_bench_run_one.
- **Claim** (P242-8, C4-false-comment, 151-158): Says the C-direct backend weaves the bench loop inline into each `_kai_bench_<id>` and only the native backend calls this. The C backend calls kaix_bench_run_one too.
  - Evidence: stage2/compiler/kir_c_prog.kai:205-206. Keep the no-setjmp reason: an assertion inside a bench panics.
  - Defence: False: the C backend also calls kaix_bench_run_one (kir_c_prog.kai:206). Keep the reason there is no setjmp pad.
- **Claim** (P242-9, C4-false-comment, 183-187): Says the first counterexample is reported with no shrinking and that shrinking is deferred. Shrinking is implemented below.
  - Evidence: Lines 317-492 define the shrinkers and kai_check_fail_shrunk; stage0/runtime_llvm.c:2613-2619 runs the shrink loop.
  - Defence: False: shrinking exists below and runtime_llvm.c runs the shrink loop. The protocol-generator deferral is roadmap narrative.
- **Claim** (X-comments-history-33, C4-false-comment, 183-186): 'no shrinking. Shrinking... deferred to v1.x'
  - Evidence: shrinkers implemented at 317 onward; check_shrinking fixture exists
  - Defence: Shrinkers exist at harness_extra.h:317 onward, so 'no shrinking' is false.
- **Claim** (P242-12, C2-history, 199-201): Announces a KAI_CHECK_SEED env var that 'lands in v1.x' and does not exist.
  - Evidence: A grep of stage2/Makefile, tools, docs/info and .github for KAI_CHECK_SEED finds nothing, and no getenv reads it in this file.
  - Defence: No getenv reads KAI_CHECK_SEED; the only other mentions are the stage0 copy and a lane doc. Keep that the constant seed makes reports reproducible.
- **Claim** (P242-1, G1-dead, 260-264): kai_check_fail has no caller. kai_check_fail_shrunk replaced it, and its else branch prints the same line.
  - Evidence: A grep of the tree finds only this definition, the frozen stage0/runtime.h copy and a lane doc. The check runner calls kai_check_fail_shrunk (stage0/runtime_llvm.c:2619), and no stage2 emitter names kai_check_*.
  - Defence: Static function with no caller. rg finds only this definition, the frozen stage0/runtime.h copy and lane docs. No emitter in stage0, stage1 or stage2 names it. The check runner calls kai_check_fail_shrunk.
- **Claim** (P242-13, C2-history, 272-304): Issue and roadmap wording ('issue #44 path b', 'v1 supports primitive elements only ... lands in v1.x') in the generator comments. Keep the value ranges and the primitive-only limit.
  - Evidence: Lines 272-275 and 301-303.
  - Defence: Only the issue and roadmap wording goes. The value ranges and primitive-only limit are real constraints.
- **Claim** (P242-10, C4-false-comment, 317-340): The shrinker banner says the String shrinker also shrinks the first non-'a' byte toward 'a', but the code only deletes the first byte. It also has long design debate and issue numbers. Keep the ownership rule (returns a new value or NULL, input untouched) and the per-type strategy.
  - Evidence: kai_shrink_string (lines 371-379) has only the delete-first-byte branch. Lines 332-339 are rambling rationale about rejection and backtracking.
  - Defence: kai_shrink_string only deletes the first byte. The re-call rationale also disagrees with the runner, which moves to the next strategy or param. Keep ownership (new value or NULL, input untouched) and a corrected per-type strategy.
- **Claim** (P242-6, D1-impossible, 393-393): The `v->tag == KAI_NIL` check is subsumed by the next line, `v->tag != KAI_CONS`, which returns the same NULL.
  - Evidence: Lines 393-394.
  - Defence: The next line returns NULL for any tag other than KAI_CONS, which includes KAI_NIL.
- **Second judge** (remove, net 26, risk medium): History banner with v1.x and split plans, plus a stale inline-weaving note. The duplicate now_ns (identical to kai_test_now_ns), unreachable iters<=0 and index guards, and dead sign handling can go; only '-0' parsing would change.

## `stage2/runtime/heap.h`

### 255-307  net 20, risk low, history-comment
- **Claim** (P243-9, C2-history, 255-307): Cell-pool and block-pool comments carry issue numbers, lane names, past measurements and the replaced design. Keep: pool disabled under KAI_TRACE_RC and why, the cap, and why the pool is a TLS pointer and not a TLS array.
  - Evidence: 'Issue #118 follow-up #3', '262Ki oscillates 9.9-10.3x by run', '(issue #1212/#1213: hello-world 2 MiB -> 162 MiB)', 'FAM lane ... Replaces the cell_pool + slot_pool pair'.
  - Defence: Much is measurements, issue numbers and the replaced design. Keep why the pool is off under KAI_TRACE_RC, the cap, why it is a TLS pointer and not a TLS array, and that reuse is size-matched by arity.
- **Second judge** (remove, net 22, risk low): Keep: pool disabled under KAI_TRACE_RC and why, the cap, TLS pointer rather than array, and the uncapped per-arity block list threaded through dead blocks.

### 330-335  net 3, risk low, bloated-comment
- **Claim** (P243-10, C3-bloat, 330-335): Repeats the lazy-calloc rationale already given above the pool pointer, with issue numbers.
  - Evidence: Lines 278-288 state the same lazy zero-page argument. Keep the fact that a calloc failure falls back to libc.
  - Defence: The lazy-calloc rationale repeats lines 278-288. Keep that calloc failure falls back to libc.
- **Second judge** (remove, net 4, risk low): Lazy-calloc rationale is already stated above; keep that calloc failure falls back to no pool.

### 442-465  net 14, risk low, history-comment
- **Claim** (P243-11, C2-history, 442-465): Slab allocator essay on the former per-node malloc, benchmark percentages and design review. Keep: variant blocks come from slabs and are never passed to free().
  - Evidence: '(issue: malloc 6.2% of bench)', 'A fresh variant block used to be malloc(...)', '(slab-only, per asu)'. The never-free invariant is repeated at lines 752-761.
  - Defence: Benchmark history and design-review notes. Keep that blocks are slab-interior and never passed to free(), and that teardown exists for ASAN.
- **Claim** (X-comments-history-44, C2-history, 444-451): 'A fresh variant block used to be malloc... 6.96M'
  - Evidence: design at 452-465 stands alone
  - Defence: Benchmark history; the design and free() trap at 452-465 stand alone.
- **Second judge** (remove, net 17, risk low): Keep: every variant block comes from a slab, is never passed to free(), is recycled through arity lists, and slabs are freed at teardown.

### 583-591  net 5, risk low, history-comment
- **Claim** (P243-13, C2-history, 583-591): Compares with the old size and the old pointer-arithmetic spelling.
  - Evidence: '40 = 48 vs the old 80' and 'the old `(char *)&((KaiValue *)1)->...` trick'.
  - Defence: The old size and old pointer spelling are history. Keep the header-up-to-as layout, the sizeof(KaiValue) floor and offsetof.
- **Second judge** (remove, net 6, risk low): Drop the old size and spelling; keep that slots overlap the union at offsetof(as) and the sizeof(KaiValue) floor applies to no-pool builds.

### 626-630  net 2, risk low, false-comment
- **Claim** (P243-8, C4-false-comment, 626-630): Says the variant allocator 'never touches the separate slot pool'. The stage2 runtime has no slot pool. 'FAM lane' is also lane narration.
  - Evidence: The only slot_pool definitions are in stage0/runtime.h; in stage2 the name appears only in this comment and the one at line 302.
  - Defence: stage2 has no slot pool and 'FAM lane' is narration. Keep that this allocator uses the per-arity block lists and not the cell pool.
- **Second judge** (remove, net 3, risk low): No separate slot pool exists, and 'FAM lane' is narration. Keep inline slots from the per-arity block pool.

### 665-678  net 8, risk low, bloated-comment
- **Claim** (P243-14, C3-bloat, 665-678): Benchmark instruction counts and Koka comparison. Keep: slots are left uninitialised, so the caller must write all of them before any read.
  - Evidence: 'measured 22M instructions (6%) of the rb-tree bench sat in _int_malloc+calloc'.
  - Defence: Instruction counts and the Koka comparison can go. Keep that every slot must be written before any read and which header fields are set.
- **Second judge** (remove, net 10, risk low): Keep that slots and payload are left uninitialised, so the caller writes all of them before any read, and that header fields are set explicitly.

### 752-761  net 6, risk low, bloated-comment
- **Claim** (P243-12, C3-bloat, 752-761): Restates the slab-only never-free invariant from the slab banner and adds 'FAM lane'.
  - Evidence: Same content as lines 455-465.
  - Defence: Repeats the slab banner. Keep a short never-free() warning at this site, since this is where the mistake would be made.
- **Second judge** (remove, net 6, risk low): Keep one or two lines: slab blocks are returned to the arity list and never free()d.

### 795-815  net 12, risk low, history-comment
- **Claim** (P243-15, C2-history, 795-815): Singleton comment narrates the optimisation when it was introduced. Keep: rc = INT32_MAX is the saturation sentinel that incref and decref skip.
  - Evidence: 'm5 #7', '~78% combined', 'Selfhost stays byte-identical because the emitted text is unchanged - only the runtime semantics shift'.
  - Defence: Narrates the introduction of the optimisation. Keep that rc=INT32_MAX is the sentinel incref and decref skip, so .data is never freed. The identity comment at 816-819 is outside the range and stays.
- **Second judge** (remove, net 15, risk low): Keep that rc = INT32_MAX is the saturation sentinel incref and decref skip, so statics are never freed.

### 838-867  net 18, risk low, bloated-comment
- **Claim** (P243-16, C3-bloat, 838-867): Region design essay with issue, review names and 'P0'. Keep: arena values carry the immortal sentinel, so RC and in-place reuse are off, and bulk free settles the live count through n_live.
  - Evidence: 'issue #120 - opt-in Perceus regions ... (P0)', 'KEY TRICK (asu + linus, ...)', 'BOOKKEEPING LANDMINE'. Lines 868-872 are counted in P243-6.
  - Defence: Essay with issue, reviewer names and P0. Keep the immortal sentinel (no RC, no in-place reuse) and that bulk free settles counts through n_live and the arena counters.
- **Second judge** (remove, net 18, risk low): Keep: arena values carry the immortal sentinel, which disables RC and reuse; bulk free settles the live count through n_live.

### 868-872  net 3, risk low, false-comment
- **Claim** (P243-6, C4-false-comment, 868-872): Says the arena stack is a plain global, not __thread, with a per-fiber stack as follow-up. The stack is declared KAI_TLS.
  - Evidence: Lines 977-984 declare kai_arena_stack and kai_arena_sp with KAI_TLS.
  - Defence: False: the stack is KAI_TLS. Keep the no-deps reason for malloc chunks and the invariant that a region never spans a fiber switch.
- **Second judge** (remove, net 3, risk low): The stack is KAI_TLS, not a plain global. Keep malloc rather than mmap for portability and that a region must not span a fiber switch.

## `stage2/runtime/host.h`

### 190-197  net 2, risk low, history-comment
- **Claim** (P244-8, C2-history, 190-197): KAI_CONST comment carries an issue number and a note that it is defined outside KAI_TRACE_RC.
  - Evidence: '(issue #1139)' at line 190 is banned by the repo rules; lines 196-197 explain where the definition is not, relative to an earlier placement.
  - Defence: The issue number is banned. The placement note was checked as a possible invariant and does not hold: grep of stage1 and stage2 (outside build output) finds no emitter that writes KAI_CONST. The only hits are host.h and a purity.kai mention of __attribute__((const)). The AST-to-C lowering was deleted later (git log: b904d4687, 9c8886deb), so 'the C emitter prefixes KAI_CONST' and 'every C build references it' look false too. The macro itself may be dead, which is outside this claim.
- **Second judge** (remove, net 2, risk low): Drop the issue number; keep what const promises and that it is defined regardless of KAI_TRACE_RC because emitted code always uses it.

### 307-313  net 6, risk low, false-comment
- **Claim** (P244-1, C4-false-comment, 307-313): The sockets header says the handler is blocking-only, that there is no readiness reactor yet and that socket reads and writes park the OS thread, with kqueue/epoll as a Tier 2 follow-up. All of this is false now.
  - Evidence: net_handlers.h:148 and 251 set sockets non-blocking and :159 calls kai_reactor_park_socket_write; mn_boot.h:833-835 walks kai_reactor_socket_read/write_waiters; docs/fibers-honesty-targets.md:140 records Reactor R2 (TCP sockets) as shipped.
  - Defence: Read the range, net_handlers.h and docs/fibers-honesty-targets.md. The claims are false: sockets are set O_NONBLOCK and park on the reactor, and Reactor R2 is recorded as shipped. At most a one-line 'sockets API for the NetTcp handler' header survives.
- **Second judge** (remove, net 6, risk low): The reactor exists, so the blocking-only and follow-up text is false; a one-line sockets note suffices.

### 353-357  net 4, risk low, false-comment
- **Claim** (P244-2, C4-false-comment, 353-357): Reactor include comment carries an issue number and phase label and ends with 'Sockets stay on the blocking path until R2', which is false.
  - Evidence: Same as P244-1: R2 shipped and net_handlers.h uses O_NONBLOCK sockets parked on the reactor. At most one line about poll/pthread/fcntl needs to survive.
  - Defence: The last sentence is false (R2 shipped). The issue number and phase label are banned. The rest only says why poll, pthread and fcntl are included, which fits in one line.
- **Second judge** (remove, net 4, risk low): 'Sockets stay blocking until R2' is false; at most one line on poll, pthread and fcntl uses.

### 366-374  net 6, risk low, history-comment
- (entry withheld, ask the maintainer)
- **Second judge** (remove, net 6, risk low): Keep the trap: floor of 4096 because darwin PATH_MAX is 1024, and PATH_MAX may be undefined.

### 381-385  net 3, risk low, history-comment
- **Claim** (P244-5, C2-history, 381-385): KAI_ENV_NAME_BUF comment narrates the copy-paste cleanup and 'matching the prior behaviour'.
  - Evidence: Only 'env names longer than this are truncated' is a present-tense fact.
  - Defence: Copy-paste history. Only the facts that this sizes env var names and that longer ones are truncated are worth keeping.
- **Second judge** (remove, net 3, risk low): Keep that longer env names are truncated.

### 388-390  net 2, risk low, history-comment
- **Claim** (P244-6, C2-history, 388-390): KAI_NET_HOST_BUF comment calls 256 a 'historical' bound 'shared by both call sites, kept as-is, just named'.
  - Evidence: net_handlers.h uses the macro at many sites (41, 47, 61, 122, 128, ...), so 'both call sites' is also stale.
  - Defence: 'Historical', 'kept as-is, just named' and 'both call sites' are narrative and stale: the runtime has many more than two references. One line saying it bounds host strings passed to getaddrinfo, below NI_MAXHOST, is enough.
- **Second judge** (remove, net 2, risk low): Keep one line: getaddrinfo host buffer for connect and listen.

### 404-405  net 1, risk low, history-comment
- **Claim** (P244-7, C2-history, 404-405): KAI_DIR_MODE comment: 'Named to document intent; value unchanged'.
  - Evidence: Narrates the change that introduced the macro.
  - Defence: 'Named to document intent; value unchanged' narrates the change. The permission-bits fact fits on one line.
- **Second judge** (remove, net 1, risk low): Drop 'value unchanged'; keep rwxr-xr-x subject to umask.

## `stage2/runtime/mn_boot.h`

### 512-519  net 6, risk low, false-comment
- **Claim** (P244-14, C4-false-comment, 512-519): Header for the Spawn handlers says cancel delivery 'is Phase 3' (pending), though it is implemented. It carries an 'm8.x' plan label and lists each op again.
  - Evidence: kai_fiber_request_cancel at 870-875 delivers cancellation; docs/fibers-impl.md:382 marks Phase 3 landed. The durable part is the op-argument ownership ABI at 520-530.
  - Defence: Narrowed to the header and op list. 'Delivery is Phase 3' reads as pending although kai_fiber_request_cancel delivers it, and m8.x is a plan label. Lines 520-530 are the op-argument ownership ABI and are needed; keep a one-line header.
- **Second judge** (remove, net 6, risk low): Cancel delivery is implemented and the op list restates the code. Keep a one-line header and the op-argument ABI note that follows.

### 654-659  net 3, risk low, false-comment
- **Claim** (P244-12, C4-false-comment, 654-659): Says a cancelled fiber's result is set to kai_unit() by the cancel pad. The cancel pad leaves it NULL.
  - Evidence: mn_worker.h cancel landing: 'did not finish; result stays NULL'. mn_boot.h:635-640 says the same and substitutes unit in kai_fiber_result_for_awaiter. The issue number also violates the comment rules.
  - Defence: False: the cancel landing in mn_worker.h (line 689) leaves result NULL, and unit is substituted only in kai_fiber_result_for_awaiter. Keep one line saying CANCELLED also counts as terminated.
- **Second judge** (remove, net 3, risk low): The cancel pad leaves result NULL, not kai_unit(). Keep that both CANCELLED and DONE count as terminated.

### 1187-1195  net 2, risk low, history-comment
- **Claim** (P244-16, C2-history, 1187-1195): Default Cancel.raise comment uses plan labels ('m8 #4 + Phase 3', 'Doc B', 'm8 v1 behaviour').
  - Evidence: The durable facts are: longjmp to the pad if set, otherwise banner and exit(0) because root cancellation is expected.
  - Defence: Plan labels only. The durable facts must stay: longjmp to the pad if set, otherwise banner and exit 0 because root cancellation is expected. main has no pad, including under the bootstrap trampoline.
- **Second judge** (remove, net 3, risk low): Drop plan labels; keep longjmp to the cancel pad for spawned fibers and banner plus exit 0 for main.

## `stage2/runtime/mn_infra.h`

### 193-196  net 2, risk low, false-comment
- **Claim** (P247-5, C4-false-comment, 193-196): Says whichever of MAP_ANON or MAP_ANONYMOUS is missing gets defined from the other.
  - Evidence: Lines 197-199 only define MAP_ANON from MAP_ANONYMOUS; there is no reverse definition.
  - Defence: Only MAP_ANON is defined from MAP_ANONYMOUS; no reverse definition exists, and sched_base.h:308 uses MAP_ANON only. The one-direction note is still worth keeping.
- **Second judge** (remove, net 3, risk low): The code only defines MAP_ANON from MAP_ANONYMOUS; one line is enough.

### 230-302  net 11, risk low, false-comment
- **Claim** (P247-9, C2-history, 230-289): Milestone and ticket labels in mailbox and fiber comments (m8 #3, m8 #7 + m8.x, R4 fix, m8 #8, Phase 4, Phase 5). The same style recurs at 138, 158, 433, 438, 465, 489, 497, 515, 523, 589, 599, 750, 829, 1012 and 1028 (#812, #296).
  - Evidence: Repo rules ban issue numbers and plan labels in comments. Keep the ownership and lifetime facts.
  - Defence: Repo CLAUDE.md line 130 bans ticket numbers and plan labels in comments. The surrounding ownership and lifetime facts must stay.
- **Claim** (P247-8, C3-bloat, 259-265): The overflow-policy comment repeats the block just above (249-252): all four policies implemented, BlockSender parks on send_waiter.
  - Evidence: Lines 249-252 and 262-265 state the same facts. Keep the code values and the stdlib/actor.kai MailboxPolicy correspondence.
  - Defence: Lines 262-265 restate 249-252 (all four policies, BlockSender parks on send_waiter). Keep the code values and the MailboxPolicy/overflow_code correspondence, which is a real cross-file invariant.
- **Claim** (P247-6, C4-false-comment, 288-302): owner_fiber comment says spawn_actor is yet to land (292-294). The mu comment says a same-thread send takes a fast path and never locks (299-300).
  - Evidence: spawn_actor exists (stdlib/actor.kai:108) using unowned mailboxes. At N>1 every send goes through kai_mailbox_push_cross_thread, and both pushes lock via kai_mailbox_reserve_slot.
  - Defence: spawn_actor exists (stdlib/actor.kai:108), so 'when it lands' is stale. At N>1 the mutex is initialised for the mailbox and kai_mailbox_reserve_slot locks on every send, so 'a same-thread send never locks' holds only at N=1. Keep what mu and owner_fiber guard.
- **Claim** (X-comments-history-37, C4-false-comment, 292-294): 'spawn_actor (when it lands in m8.x #6)'
  - Evidence: spawn_actor is in stdlib/actor.kai and core_ops_io.h:533
  - Defence: spawn_actor exists in stdlib/actor.kai; keep the one-owner-fiber-per-mailbox sentence.
- **Second judge** (remove, net 17, risk low): Labels, the duplicated overflow-policy text, the spawn_actor 'when it lands' note and the 'never locks' claim (same-thread push locks when armed) go. Keep policy codes, waiter-chain exclusivity, owner_fiber and what mu guards.

### 438-527  net 5, risk low, false-comment
- **Claim** (P247-3, C4-false-comment, 438-527): Forward-declaration comments give dead locations: 'line 8868+' (440), 'a few thousand lines further down' (468-469), '~1700 lines above' (490-491), '~1000 lines above' (498), '~line 6300' and '~line 7030' (525-526). Lines 187-189 'later in the file' are stale too.
  - Evidence: The file is a 1039-line fragment. The bodies are in other fragments (kai_check_cancel_yield_point at segments.h:663, kai_default_signal_on at signal_process.h:122).
  - Defence: The declarations and their contracts are needed; only the location phrases go. The file is 1039 lines, so 'line 8868+', '~line 6300' and '~line 7030' cannot be right. kai_default_signal_on is in signal_process.h:122, kai_reactor_signal_handler in reactor.h:231 and the yield-point hook in segments.h:663.
- **Claim** (P247-2, G1-dead, 484-484): kai_reactor_detach_fiber is forward-declared twice.
  - Evidence: Identical static declarations at lines 463 and 484.
  - Copy that stays: stage2/runtime/mn_infra.h:463
  - Defence: Same static declaration as line 463, with no preprocessor conditional between them. Removing either changes nothing.
- **Second judge** (remove, net 6, risk low): Dead line numbers and distances go, plus one duplicate kai_reactor_detach_fiber prototype. Keep the socket-list exclusivity and the fd held in reactor_wait_pid.

### 529-531  net 1, risk low, false-comment
- **Claim** (P247-7, C4-false-comment, 529-531): Says that at N=1 the mailbox lock is armed but never taken.
  - Evidence: kai_mailbox_init_mu (line 534) calls pthread_mutex_init only when kai_nthreads > 1, so at N=1 it is never armed.
  - Defence: kai_mailbox_init_mu calls pthread_mutex_init only when kai_nthreads>1, so at N=1 the lock is not armed. The 'init never races' sentence stays.
- **Second judge** (remove, net 1, risk low): The lock is armed only when kai_nthreads > 1, so at N=1 it is not armed.

## `stage2/runtime/mn_worker.h`

### 788-821  net 3, risk low, history-comment
- **Claim** (P247-13, C2-history, 788-821): Tail comments carry 'R4 fix', 'byte-identical to the pre-M:N path' and 'Issue #611'. Similar labels appear at 434 (Issue #611 Phase R1), 615 (Phase 3) and 703 (Phase 5).
  - Evidence: Plan and ticket narration. Keep the invariant that the scheduler ref must not drop while the tail still runs on the fiber's stack.
  - Defence: 'R4 fix', 'pre-M:N path' and 'Issue #611' are plan narration banned by CLAUDE.md. The pending_sched_drop explanation is a memory-safety invariant (munmap of the running stack) and must stay.
- **Second judge** (remove, net 3, risk low): Drop 'R4 fix', 'byte-identical to the pre-M:N path' and 'Issue #611'. Keep the invariants: hold the ref across the tail at N>1, and re-read w because the fiber may have been stolen.

## `stage2/runtime/net_handlers.h`

### 409-433  net 5, risk low, history-comment
- **Claim** (P247-24, C2-history, 409-433): send comments narrate 'Issue #630 Phase R2', 'pre-R2 contract' and a 'follow-up' for chunked send. The same labels are at 104, 247, 269, 302 and 485.
  - Evidence: Plan narration; send_bytes already covers large buffers. Keep the [Byte] mod 256 and partial-write loop facts.
  - Defence: Plan narration; the 'chunked send is a follow-up' note is stale next to send_bytes. Keep the mod-256 and partial-write facts. The 'never sees a short write' sentence is wrong on the error path (B3), so fix both together.
- **Second judge** (remove, net 6, risk low): Issue, phase and pre-R2 narration. Keep: data is a [Byte] taken mod 256, the fd is non-blocking, partial writes and EAGAIN are looped, and the return is the total byte count.

### 870-879  net 4, risk low, history-comment
- **Claim** (P247-23, C2-history, 870-879): NetDns header narrates the issue number and an out-of-scope follow-up to share a helper.
  - Evidence: 'issue #352', 'the out-of-scope follow-up the issue names'. Keep the capability rationale and IPv4-only parity with connect.
  - Defence: Issue number and follow-up narration banned by CLAUDE.md. Keep the capability rationale (resolve without NetTcp) and the IPv4 parity with connect.
- **Second judge** (remove, net 4, risk low): Drop the issue and follow-up text. Keep: resolve needs no socket capability, uses the same hints as connect, and is IPv4 only.

### 943-949  net 3, risk low, false-comment
- **Claim** (P247-22, C4-false-comment, 943-949): Says the UDP handlers are copied 'verbatim' from stage0 and that the reactor lifts NetTcp and NetUdp together.
  - Evidence: stage0/runtime.h:9129 differs (max->tag == KAI_INT, fputs/exit). NetTcp already parks on the reactor while UDP is still blocking. Keep the fact that UDP ops block in v1.
  - Defence: stage0/runtime.h UDP code differs (KAI_INT tag checks, fputs/exit, different error helper), so 'verbatim' is false. NetTcp already parks on the reactor while UDP blocks. Keep the fact that UDP ops block and the record shapes.
- **Second judge** (remove, net 3, risk low): TCP handlers already park on the reactor while UDP does not, so 'the reactor lifts NetTcp and NetUdp together' is false. Keep the spec pointer and the note that UDP ops block.

## `stage2/runtime/perceus_vec.h`

### 8-31  net 1, risk low, false-comment
- **Claim** (P250-6, C4-false-comment, 8-31): The header comment cites an emitter function emit_match_default that does not exist, and says the reuse counter is at the 'top of file', but kai_rc_count_reuse is defined in types.h.
  - Evidence: git grep 'emit_match_default' in stage2/compiler returns nothing. kai_rc_count_reuse is at stage2/runtime/types.h:845.
  - Defence: emit_match_default is not defined in stage1 or stage2; only comments mention it. kai_rc_count_reuse is at types.h:845, not at the top of this file. Keep the incref-on-unique ownership contract and fix the two false references.
- **Second judge** (remove, net 1, risk low): 'See top of file' is wrong for the counter, and the emit_match_default name appears only in comments among the hits seen. Keep the incref and ownership discipline.

### 34-42  net 7, risk low, history-comment
- **Claim** (P250-7, C2-history, 34-42): The kai_check_unique comment narrates the removed singleton guard and that the function 'was a plain static int'. Only 'rc==1 excludes immortals; immediates have no header' needs to stay.
  - Evidence: Text: 'the explicit singleton guard the old code carried was a dead check' and 'Also marked inline (was a plain `static int`...)'.
  - Defence: Narrates removed code. The only invariants are that rc==1 excludes immortals and that immediates have no header.
- **Claim** (X-comments-history-43, C2-history, 34-42): 'the old code carried... Also marked inline (was a plain static int)'
  - Evidence: keep the rc==1 implies not singleton invariant
  - Defence: Old-code narrative; keep that rc==1 excludes singletons and that immediates are checked first.
- **Second judge** (remove, net 7, risk low): Narrates a removed guard. Two lines cover it: immediates have no header, and rc==1 already excludes immortals.

### 235-260  net 12, risk medium, bloated-comment
- **Claim** (P250-8, C3-bloat, 235-260): The drop-reuse token comment is a long essay with Koka pseudocode and the story of a past leak. The unique/shared/mismatch contract and the non-recursive decrement fit in about 12 lines.
  - Evidence: Includes 'the 14x-tree leak/UAF from the misplaced first attempt' and a transcribed Koka snippet, over a 26-line function.
  - Defence: Essay with Koka pseudocode and a story of a past leak. The unique, shared and mismatch contract and the non-recursive decrement must be kept. The atomic-count note at 261-262 is a separate comment and stays.
- **Second judge** (remove, net 12, risk medium): Shrink the pseudocode and leak story. Keep the unique/shared/mismatch contract, the non-recursive decrement because children are borrowed, and the atomic-count note.

### 292-298  net 3, risk low, false-comment
- **Claim** (P250-9, C4-false-comment, 292-298): The kai_variant_at comment says 'n_args >= n checked', but the code checks ==. It also carries design narration about the 'correct embryo' and 'see lane memory'.
  - Evidence: Line 306: at->var_n_args == n. Line 297: 'see lane memory'.
  - Defence: The code checks var_n_args == n, not >=, and 'see lane memory' is banned narrative. Keep the move-semantics point: the donor's old slots are not decref'd.
- **Second judge** (remove, net 4, risk low): The code checks ==, not >=, and 'embryo' and 'lane memory' are narration. Keep the move semantics: donor slots are not decref'd.

### 309-317  net 6, risk low, history-comment
- **Claim** (P250-10, C2-history, 309-317): Narrates the removed slotmask register call and why it was dropped. Keep one line: the reuse target's mask is already registered.
  - Evidence: 'the steady-state register was pure redundant work... Dropping it removes a call'.
  - Defence: History of a removed register call. One line saying the reuse target's mask is already registered is enough.
- **Second judge** (remove, net 7, risk low): Explains a removed register call. Keep one line saying a reuse target's mask is already registered by tag.

### 330-368  net 16, risk medium, bloated-comment
- **Claim** (P250-12, C3-bloat, 330-368): The kai_reuse_free comments are essays that include the history of the old mask-stamping trick and of past false-LEAK reports. The invariants to keep are: free the cell only, never cascade, and mirror the per-tag free counter.
  - Evidence: 'so the old trick of stamping this node's mask "all-INT" would...' and 'this surfaced as a false LEAK in the #747 trace'.
  - Defence: Essay with history, and partly stale: it says 'We zero n_args' and then describes freeing the block directly. Keep these: free the cell only, never cascade, null is a no-op, mirror the per-tag free counter.
- **Second judge** (remove, net 17, risk medium): Keep: free only the cell and never cascade, the token is linear, NULL is a no-op, do not stamp the per-tag mask, and mirror the free counters.

## `stage2/runtime/ranges.h`

### 238-259  net 12, risk low, bloated-comment
- **Claim** (P250-16, C3-bloat, 238-259): The reusable-tag registry comment is a long rationale with issue numbers. The facts to keep are that reuse-target tags must not be immortalised and that the bitset is indexed by tag.
  - Evidence: '(issue #118 layer 3)', 'on the #293 premise', 'keep the #293 win intact' over a 7-line declaration.
  - Defence: Rationale with issue numbers. Keep: reuse-target tags must not be immortalised, the bitset is indexed by tag, and out-of-range tags count as non-reusable. It also names the unemitted kai_reuse_or_alloc_variant.
- **Second judge** (remove, net 12, risk low): Keep: reuse-target tags must not be immortalised or reuse never fires, the bitset is indexed by tag, and out-of-range tags count as non-reusable.

### 285-293  net 6, risk low, history-comment
- **Claim** (P250-17, C2-history, 285-293): Describes the former kai_variant / kai_variant_u pair and the legacy path that this function replaced.
  - Evidence: 'Replaces the older `kai_variant` / `kai_variant_u` pair that diverged during Phase 2 #440'.
  - Defence: History of the former constructor pair. Only 'cache fast paths apply when mask==0' is current.
- **Second judge** (remove, net 6, risk low): Drop the replaced kai_variant pair story. Keep that the caches apply only when mask==0 and the slot ownership semantics that follow.

### 404-413  net 4, risk low, bloated-comment
- **Claim** (P250-19, C3-bloat, 404-413): The immortal-args comment restates the reusable-tag rationale already given at lines 238-255.
  - Evidence: 'Issue #118 layer 3 — a tag the program rewrites in place ... is excluded: immortalising it would saturate its rc' duplicates the block at line 238.
  - Copy that stays: stage2/runtime/ranges.h:238
  - Defence: Lines 409-413 repeat the registry comment at 238-255. Keep the note on why primitive-slot cells are not cached, plus a one-line pointer for reusable tags.
- **Second judge** (remove, net 5, risk low): The reusable-tag rationale repeats the registry comment. Keep the mask==0 and all-immortal condition and a short reusable exclusion.

### 851-858  net 2, risk low, history-comment
- **Claim** (P250-22, C2-history, 851-858): The slot-box comment carries an issue and phase label and 'legacy code' wording.
  - Evidence: 'Issue #440 Phase 2 — borrow a slot...' and 'pointer slots are the majority by far in legacy code'.
  - Defence: Issue label and 'legacy code' remark. Keep the ownership rule: pointer slots are borrowed, primitive slots give a fresh box the caller must release.
- **Second judge** (remove, net 3, risk low): Drop the issue label and branch-predictor remark. Keep the ownership rule: pointer slots are borrowed, primitive slots give an owned temporary.

## `stage2/runtime/rc_trace.h`

### 200-231  net 1, risk low, history-comment
- **Claim** (P253-1, C2-history, 200-231): Tracker and plan labels in the report body: 'issue #118', '#2 parity probe' (twice), 'Phase 1.B.1', 'issue #120'. The label-only comments go; the durable facts (tokens freed rather than donated, arena_live != 0 means leak) stay.
  - Evidence: Lines 200, 210-211, 216, 225, 229-231. The repo CLAUDE.md bans issue numbers and lane or phase names in comments.
  - Defence: Read each comment: issue numbers, '#2 parity probe' and 'Phase 1.B.1' are labels banned by the repo rules. Nothing parses them. Keep the facts: the reuse_freed 'upper bound' note and 'arena_live != 0 at exit is a leak ASAN cannot see'.
- **Second judge** (remove, net 1, risk low): Only the tracker and plan labels go. The notes on freed versus donated tokens and on arena_live stay.

### 255-287  net 18, risk low, bloated-comment
- **Claim** (P253-2, C3-bloat, 255-287): 33-line essay on strict tracing, headed 'Track #2 of issue #291', with platform allocator narrative.
  - Evidence: Facts to keep fit in about 12 lines: build flag, the three facilities (per-tag free counters, sentinel-on-free, KAI_RC_HISTORY ring), and the KAI_TRACE_RC_QUIET reporting rule.
  - Defence: docs/runtime-tracing.md already documents the sentinel pattern, KAI_RC_HISTORY and KAI_TRACE_RC_QUIET, so the source needs only the short facts. Line 267 'frees > allocs -> double-free' also promises a flag the code cannot print (B1).
- **Second judge** (remove, net 18, risk low): Condense the essay. Keep the build flag, the three facilities, KAI_RC_HISTORY and KAI_TRACE_RC_QUIET.

### 396-416  net 10, risk low, bloated-comment
- **Claim** (P253-3, C3-bloat, 396-416): Site-attribution essay with an 'issue #296' banner. It also says a saturated table drops sites 'silently', but the report prints 'TABLE SATURATED' (lines 525-528).
  - Evidence: Facts to keep: keyed by return address, wrappers marked KAI_RC_NOINLINE, fixed 16K open addressing, alloc_site stored in the chunk under KAI_TRACE_RC.
  - Defence: Issue banner and narrative. 'Drops the site silently' is false: the report prints TABLE SATURATED. Keep the return-address key, KAI_RC_NOINLINE, fixed 16K probing and alloc_site. docs/runtime-tracing.md covers the user-facing side.
- **Second judge** (remove, net 11, risk low): Keep: keyed by return address so wrappers are noinline, fixed size with lossy saturation (it is reported, not silent), and the alloc_site field.

## `stage2/runtime/reactor.h`

### 2-13  net 4, risk low, history-comment
- **Claim** (P253-5, C2-history, 2-13): The header narrates the F1 design and the starvation it had ('F2', 'F1 drained it on thread 0 only when that thread went idle'). Keep only the present design: a dedicated thread owns poll() and the shared structures. The same F/R phase and issue labels recur at lines 32-34, 225, 576, 589, 743, 775, 802, 836, 848, 967 and 979.
  - Evidence: Lines 3-6 describe removed behaviour. 'Phase R2/R3/R4' and 'Issue #...' are plan and tracker labels banned by the repo CLAUDE.md.
  - Defence: F1/F2 history of removed behaviour. The present design (dedicated thread owns poll and the lists under reactor_mu, park is committed by the root, self-pipe poke) is the invariant and must stay.
- **Second judge** (remove, net 4, risk low): Drop the F1 history. Keep the dedicated thread owning the shared structures and the lock-order invariant.

### 558-563  net 3, risk medium, false-comment
- **Claim** (P253-8, C4-false-comment, 558-563): Claims the mutex round-trip around the result store gives portable release ordering, but no reader takes kai_filepool_mu.
  - Evidence: item->result is read unlocked in kai_reactor_filepool_drain (line 481) and in the 'while (!item.result)' loop (line 945).
  - Defence: The mutex claim is false: the drain (line 481) and the re-park loop (line 945) read item->result without kai_filepool_mu, so the lock gives the reader no ordering. Only the comment should change. Keep 'store result before writing the byte' and leave the mutex code alone.
- **Second judge** (remove, net 3, risk medium): The drain reads item->result without kai_filepool_mu, so the mutex round-trip does not give the claimed ordering. State only that the result is stored before the notify.

### 967-971  net 3, risk low, false-comment
- **Claim** (P253-11, C4-false-comment, 967-971): Says it counts unique fds and that two fibers on the same fd in one direction are impossible. The function counts list nodes, and the drain below explicitly handles two readers on a shared listener.
  - Evidence: Lines 972-976 count nodes. Lines 992-996: 'two readers on a shared listener, accept() distributes connections across them'.
  - Defence: The function counts list nodes, not unique fds, and the drain below explicitly handles two readers on one listener. The comment is false.
- **Second judge** (remove, net 4, risk low): The function counts list nodes, and two readers on a shared listener occur, so the 'impossible' claim is wrong. One line suffices.

## `stage2/runtime/reactor_thread.h`

### 80-89  net 6, risk low, false-comment
- **Claim** (P253-12, C4-false-comment, 80-89): Two stacked sizing comments: one says 2 self-pipes, the other 3 self-pipes plus a separate signal-waiter slot that 'is kept in the count'. The code counts 3 + 1 (stdin) + sockets, with no such slot.
  - Evidence: Line 90: max_fds = 3 + 1 + nread + nwrite.
  - Defence: The two comments disagree and mention a signal-waiter slot the code does not count (3 + 1 + nread + nwrite). Lines 84-85 are code and stay. Keep about two comment lines: what the slots are, and stack buffer with heap fallback.
- **Second judge** (remove, net 6, risk low): Stacked, contradictory sizing comments. Replace with: 3 self-pipes, stdin, and one slot per socket waiter.

### 116-121  net 4, risk low, false-comment
- **Claim** (P253-13, C4-false-comment, 116-121): Says a signal arriving with no parked waiter is dropped by the drain. The drain keeps it in kai_reactor_signal_pending for the next await.
  - Evidence: reactor.h:516-520 'is NOT discarded', and reactor.h:531 stores signo in kai_reactor_signal_pending.
  - Defence: False: kai_reactor_signal_drain keeps an unclaimed signo in kai_reactor_signal_pending for the next await. Keep about two lines saying the signal pipe stays in the poll set for the whole process.
- **Second judge** (remove, net 4, risk low): The drain keeps an unclaimed signo in kai_reactor_signal_pending, so it is not dropped. Keep that the pipe stays in the poll set for the process lifetime.

### 540-550  net 2, risk low, history-comment
- **Claim** (P253-17, C2-history, 540-550): 'Phase 5 forward decl' and 'Tier 2 Monitor' plan labels on forward declarations. Similar labels appear at lines 45, 116, 128, 138, 208 and 273.
  - Evidence: Lines 541 and 549; the repo CLAUDE.md bans phase and lane names in comments.
  - Defence: 'Phase 5 forward decl' and 'Tier 2 Monitor' are plan labels on forward declarations, and the text only says where the definitions are. No invariant is lost.
- **Second judge** (remove, net 2, risk low): Phase and tier labels on forward declarations.

### 796-803  net 5, risk low, bloated-comment
- **Claim** (P253-16, C3-bloat, 796-803): 8-line layout explanation that repeats the slot comment at lines 566-575 and speaks of munmap covering the region, although default-size stacks go back to the pool.
  - Evidence: kai_stack_unmap (713-738) pools default-size slots. The only unique fact is that stack_base points at the guard and stack_size is the usable size.
  - Defence: Repeats the slot layout comment above kai_stack_map, and the munmap remark covers only non-default sizes because default slots return to the pool. Keep that stack_base is the guard/mapping base and stack_size is the usable size.
- **Second judge** (remove, net 6, risk low): The layout repeats the slot comment. Keep that stack_base points at the guard page and the usable region starts one page above.

## `stage2/runtime/sched_base.h`

### 2-30  net 18, risk low, bloated-comment
- **Claim** (P256-4, C3-bloat, 2-30): Essay header for the Log default handler: issue number and roadmap tier, repeated format description, a v1 limitations list and ahu.log layering notes. It also says the level is 'left-padded' when the padding is on the right ('INFO ').
  - Evidence: The literals at lines 77-83 are "INFO " and "WARN ". The user-facing contract is already in the #[doc] of stdlib/log.kai. The facts worth keeping are the line format, the reason for not using the Clock effect, and the flush.
  - Defence: Issue and roadmap labels plus a limitations list already covered by the stdlib/log.kai #[doc]. 'Left-padded' is wrong, since the padding is on the right (stdlib/log.kai:8 has the same error). Keep the line format, the reason for not using the Clock effect, and the flush.
- **Second judge** (remove, net 18, risk low): Keep the output format (padding is on the right), the stderr flush and why Clock is not used.

### 93-118  net 12, risk low, false-comment
- **Claim** (P256-5, C4-false-comment, 93-118): SecureRandom banner carries 'issue #140' and a v1 limitations list that says 'POSIX only', although the code right below has a wasi branch using __wasi_random_get. The rest is bulk restating docs/effects-stdlib.md.
  - Evidence: Lines 125-126 and 144-148 handle __wasi__. docs/effects-stdlib.md section SecureRandom covers the platform sources and error model. The modulo-bias note should stay.
  - Defence: Platform sources and the error model are in docs/effects-stdlib.md SecureRandom, and the modulo bias is also in stdlib/random_secure.kai. 'POSIX only' sits above a wasi branch. Keep 'never a userspace PRNG', the fatal-on-failure note and the modulo-bias note.
- **Second judge** (remove, net 15, risk low): 'POSIX only' is false given the wasi branch. Keep: platform CSPRNG only, failure is fatal, and modulo bias in int_range.

### 158-160  net 3, risk low, false-comment
- **Claim** (P256-6, C4-false-comment, 158-160): 'Op named int_range (not the doc's int())' is stale: the effect declaration and the effects doc both name the op int_range.
  - Evidence: stdlib/effects.kai:178 and docs/effects-stdlib.md (SecureRandom declaration) both say int_range.
  - Defence: The effect and docs both name the op int_range. I also checked the C-keyword rationale with installed kai 0.210.2: an effect op named int compiles with --backend=c and runs, so there is no live trap. Removing the three lines needs the closing */ moved to line 157.
- **Second judge** (remove, net 3, risk low): The documented op is int_range, so 'not the doc's int()' is stale.

### 179-184  net 3, risk low, false-comment
- **Claim** (P256-7, C4-false-comment, 179-184): Says the result is 'surface-typed [Byte] but stage 2 has no first-class Byte yet'. The surface type is [Int], and Byte exists in the runtime.
  - Evidence: stdlib/effects.kai:179 declares bytes(n: Int) : [Int]. The loop at line 198 conses kai_int. net_handlers.h:384 uses kai_byte.
  - Defence: The surface type is [Int] (stdlib/effects.kai) and Byte exists in the runtime. Keep the n <= 0 behaviour and the 1 MiB cap with its reason.
- **Second judge** (remove, net 3, risk low): The surface type is [Int] and the Byte note is stale. Keep n<=0 giving an empty list and the 1 MiB cap.

### 204-220  net 9, risk low, false-comment
- **Claim** (P256-8, C4-false-comment, 204-220): Scheduler banner says 'single-threaded' with an implicit dispatcher and no separate scheduler context, and narrates Phase 2 to Phase 5.
  - Evidence: mn_worker.h:336-346 runs a per-worker loop that swapcontexts from a root context into fibers, across multiple worker threads (KAI_WORKER_STACK_SIZE, kai_nthreads). The phase list is history.
  - Defence: 'Single-threaded' with no scheduler context is contradicted by kai_worker_loop in mn_worker.h, which switches from a per-worker root context. The phase list is history. Keep the section header and the docs/fibers-impl.md pointer.
- **Claim** (X-comments-history-35, C2-history, 217-219): 'v1 ships Phase 2; Phase 3 adds...; Phase 5 adds' plan
  - Evidence: all shipped
  - Defence: Shipped phase plan with no invariant.
- **Second judge** (remove, net 9, risk low): 'Single-threaded' is false with kai_nthreads>1, and the phase plan is delivered. Keep the spec pointer and the ucontext/swapcontext model.

### 644-682  net 28, risk low, false-comment
- **Claim** (P256-11, C4-false-comment, 644-682): Reactor essay is stale and partly false. It says sockets stay on blocking syscalls until a future R2, the reactor is single-threaded with three parking surfaces and two self-pipes, and reactor state is mutated only inside kai_reactor_wait. It also carries phase and issue labels and an orphan note about a forward declaration.
  - Evidence: The same file declares socket waiter lists (813-831) and a signal pipe (718-725). net_handlers.h parks fibers on socket readiness (lines 159 and 300). The park functions in reactor.h write the waiter slots directly (796, 829) under kai_reactor_lock. There is no NetTcp runtime note in this file.
  - Defence: reactor.h has a dedicated reactor thread at N>1, park functions write waiter slots directly under the lock, and net_handlers.h parks on socket readiness. The single-owner, single-threaded and blocking-socket statements are false. Keep a short header naming the parking surfaces and pointing to reactor_thread.h for locking.
- **Claim** (X-comments-history-34, C4-false-comment, 665-677): Says sockets stay on blocking syscalls until R2 ships and the kqueue path is queued
  - Evidence: net_handlers.h / reactor.h implement non-blocking Phase R2 waiters
  - Defence: net_handlers.h implements non-blocking Phase R2 socket waiters; keep the single-owner invariant at 655-663.
- **Second judge** (remove, net 32, risk low): Stale: sockets now park on the reactor, a reactor thread exists, and reactor state is mutated outside kai_reactor_wait. Keep a short present-tense summary of the parking surfaces and self-pipes.

### 710-717  net 3, risk low, history-comment
- **Claim** (P256-12, C2-history, 710-717): Issue and phase label plus 'Replaces the v1 sigwait body' narration on the signal pipe.
  - Evidence: Lines 711-715 describe current behaviour. Lines 715-717 describe removed code.
  - Defence: Issue and phase label and the 'replaces v1 sigwait' narration are banned history. Keep the description of the pipe and the handler.
- **Second judge** (remove, net 3, risk low): Drop the labels and the replaced sigwait note. Keep the self-pipe write from signal context and the drain.

### 752-756  net 1, risk low, false-comment
- **Claim** (P256-13, C4-false-comment, 752-756): Says the one-reactor-structure invariant is 'asserted by the parking call sites', but there is no assertion.
  - Evidence: grep for assert in stage2/runtime/reactor.h returns nothing.
  - Defence: grep for assert in reactor.h finds nothing and the only hit in sched_base.h is this comment. Keep the invariant (one reactor structure per fiber through reactor_next); drop only the claim that it is asserted.
- **Second judge** (remove, net 1, risk low): No assertion was reported at the parking sites. Keep the rule that a fiber sits on at most one reactor list.

### 834-842  net 2, risk low, false-comment
- **Claim** (P256-15, C4-false-comment, 834-842): Says the delivered signo is parked in f->reactor_data. It is stored in f->reactor_wait_status. Also carries an issue and phase label.
  - Evidence: reactor.h:502-508 sets f->reactor_wait_status, and signal_process.h reads me->reactor_wait_status. reactor_data is used only by the file pool.
  - Defence: reactor.h stores the signo in reactor_wait_status and signal_process.h reads it there. reactor_data is used by the file pool. Keep the singleton and panic rationale, correct the field name and drop the label.
- **Second judge** (remove, net 3, risk low): The signo lands in reactor_wait_status, not reactor_data. Keep the single-waiter rule and drop the labels.

### 852-858  net 2, risk low, history-comment
- **Claim** (P256-16, C2-history, 852-858): Explains the sticky pending signo partly by contrast with the removed sigwait body.
  - Evidence: The durable fact is that a signal landing before the park commit must not be lost. 'The old sigwait body never had that window' is history.
  - Defence: The lost-signal invariant and the lock note must stay. Only the comparison with the removed sigwait body is history.
- **Second judge** (remove, net 2, risk low): Drop the sigwait contrast. Keep the lost-wakeup trap and the kai_reactor_mu guard.

## `stage2/runtime/segments.h`

### 537-544  net 8, risk low, false-comment
- **Claim** (P259-1, C4-false-comment, 537-544): Orphaned doc comment for an effect-handler stack walk. It sits above the KaiRtEvCancel struct comment, not above any lookup function.
  - Evidence: Lines 538-544 say 'Walk the current fiber's stack and return the innermost handler for eff_label. Returns NULL...'. What follows at 546 is the Cancel evidence struct. The function it describes is at 673.
  - Defence: Read the range. The comment sits above the KaiRtEvCancel typedef, which has its own comment. It describes a by-label stack walk (kai_evidence_lookup_l, line 673). No invariant in it is needed where it stands.
- **Second judge** (remove, net 8, risk low): Orphaned lookup doc sitting above the KaiRtEvCancel comment.

### 692-847  net 5, risk low, history-comment
- **Claim** (P259-4, C2-history, 692-847): Issue numbers, milestone labels and past-state wording in comments: 'm8 bug #12' (692, 841), 'Issue #103' (697, 845), 'm7a #6e' (726), '(no longer pushed)' (734), 'm7b #15' (831).
  - Evidence: The repo bans issue numbers and narrative in comments. The durable reasons (skip the in-dispatch node, Cancel bypass) stay.
  - Defence: The labels at 692, 697, 726, 734, 831, 841 and 845 are issue or milestone history, which the repo's CLAUDE.md bans. The durable reasons stay, so this is mostly rewording with almost no net lines.
- **Claim** (P259-2, C4-false-comment, 739-743): The comment describing the unhandled-effect report sits above kai_evidence_diag and a second comment, away from kai_evidence_require, and repeats that function's own comment.
  - Evidence: 739-743 say 'Report it instead of dereferencing the NULL node'. kai_evidence_diag (753) only prints state. kai_evidence_require (777-780) has its own comment with the same content.
  - Defence: The comment sits above the comment for kai_evidence_diag. kai_evidence_require and kai_evidence_require_reachable already say a capability does not cross a spawn and that NULL is reported. The list of fiber-local ops (Actor/Cancel/Link/Monitor/Spawn) could be folded into the require comment.
- **Second judge** (remove, net 5, risk low): Drop the issue and milestone labels and the misplaced report comment at 739-743. Move the 'capability does not cross spawn' point to kai_evidence_require if wanted.

## `stage2/runtime/signal_process.h`

### 2-31  net 18, risk low, false-comment
- **Claim** (P259-6, C4-false-comment, 2-31): The Signal header describes the superseded design: signals blocked with sigprocmask, dequeued by sigwait inside await(), and await() blocking the OS thread so other fibers cannot run.
  - Evidence: on() unblocks and installs a sa_handler (131-135). await() parks the fiber with kai_reactor_park_signal (192). docs/effects-stdlib.md says other fibers keep running.
  - Defence: False. The code unblocks and installs a sa_handler, and await parks the fiber. Keep the POSIX-only, SIGCHLD-absent, RT-signal and single-waiter limits. docs/effects-stdlib.md also still says on() blocks the signal, so the doc needs a fix too.
- **Second judge** (remove, net 20, risk low): Describes the superseded sigwait design that blocks the OS thread. Replace with the handler and self-pipe shape and the platform limits.

### 91-197  net 9, risk low, history-comment
- **Claim** (P259-7, C2-history, 91-197): Phase and version narration: 'Issue #671 Phase R4 ... Replaces v1's sigprocmask-only block' (91-97), 'R4 wants ... sigwait() pulls it' (128-130), 'R4 path' (164), 'mirrors the v1 behaviour' (174-176), 'v1 contract ... R3 stdin-multiplex' (194-198).
  - Evidence: They describe how the code evolved. The durable facts are that the handler writes to the self-pipe, SA_RESTART is used and there is a single waiter.
  - Defence: Phase and v1 narration is banned by CLAUDE.md. Keep the facts: SA_RESTART and why, the signal must be unblocked for the handler to fire, the implicit SIGINT subscription, and the single waiter.
- **Claim** (P259-9, X1-duplicate, 127-188): on() and await()'s defensive SIGINT path repeat the same subscribe sequence: sigaddset, build a one-signal set, SIG_UNBLOCK, install handler, kai_reactor_init.
  - Evidence: Lines 127-139 and 182-188 are the same steps. A _kai_signal_subscribe(signo) helper covers both.
  - Copy that stays: stage2/runtime/signal_process.h:127
  - Defence: The two sequences are the same steps in the same order: sigaddset, one-signal set, unblock, install, kai_reactor_init. Both are in the same header, so a helper is reachable with no cycle. A helper would also be one place to fix the ordering in B2.
- **Claim** (P259-8, C4-false-comment, 145-151): The off() comment says the late-signal edge (a byte left in the self-pipe for the next await) is documented in docs/effects-stdlib.md Signal. The doc describes something else.
  - Evidence: The doc's off() bullet says an undrained signal is delivered with the default disposition after off returns. Its Limitations section does not mention a stale self-pipe byte.
  - Defence: Read the whole Signal section of docs/effects-stdlib.md. It does not mention a stale self-pipe byte; its off() bullet describes a different behaviour. Only the 'Documented in docs' sentence goes. The race note itself is a real caveat.
- **Second judge** (remove, net 9, risk low): Phase and v1 narration, and the off() edge disagrees with the docs. Keep SA_RESTART, the unblock, the default SIGINT and the single-waiter rules. The on/await code dedup is not a comment change.

### 256-276  net 17, risk low, history-comment
- **Claim** (P259-10, C3-bloat, 256-276): A 21-line history of how the variant Int slot representation flipped (phases, lane name, commit hash, a red test) above a three-line constructor.
  - Evidence: It names '#440 Phase 2', '#741', 'i64-inline Lane B (commit 1f4f66f)'. The surviving fact is: mirror the emitter with a raw .i64 and mask KAI_VAR_SLOT_INT so drop does not decref it.
  - Defence: This is representation history. Keep about four lines: mirror the emitter with a raw .i64, and mask KAI_VAR_SLOT_INT so drop does not decref it.
- **Claim** (X-comments-history-42, C2-history, 258-273): Chronology of the Exited slot representation flipping twice
  - Evidence: keep 274-276: raw .i64, mask INT, mirrors emitter
  - Defence: Chronology; keep the emitter-must-match contract (256-261, condensed) and 274-276.
- **Second judge** (remove, net 17, risk low): Chronology of representation flips. Keep the trap: the slot must mirror the emitter, raw .i64 with KAI_VAR_SLOT_INT, so the drop walker does not decref it.

## `stage2/runtime/types.h`

### 17-762  net 20, risk low, false-comment
- **Claim** (P259-16, C2-history, 17-34): KaiTag comments narrate the Ref-as-array hack and its retro, and carry 'm8 #3', 'm8 #7', 'Lane 4 (#473)' and 'numeric lane A' labels.
  - Evidence: 18-22 describe removed code ('The earlier hack backed Ref with a length-1 KAI_ARRAY').
  - Defence: The Ref-as-array history and the issue or lane labels are banned narrative. Keep that a Ref is exactly one slot and distinct from KAI_ARRAY, and the cross-thread handle rule at 23-27, which is an invariant.
- **Claim** (X-comments-history-117, C2-history, 18-762): 17 tagged blocks; 340-354 also narrates the old 24/80-byte layout
  - Evidence: 'the 80 B -> 48 B shrink'
  - Defence: Tags plus the 'not the old 24' and '80 B to 48 B' history; keep the header layout.
- **Claim** (P259-18, X1-duplicate, 180-189): KaiImplEntry and KaiImplSlot are identical four-field structs.
  - Evidence: Lines 173-178 and 184-189 have the same fields in the same order. A typedef of one to the other suffices, since generated code names KaiImplEntry.
  - Copy that stays: stage2/runtime/types.h:173
  - Defence: Same fields and order. KaiImplSlot is used only in types.h (stage0 has its own copy), and generated C and runtime_llvm.c name KaiImplEntry. A typedef keeps the layout; keep the hashmap comment.
- **Claim** (P259-19, G1-dead, 194-278): kai_impl_count is declared, defined, incremented and reset but never read.
  - Evidence: Tree grep: only writes at types.h 265 and 278 plus declarations (stage0 has its own unread copy). The baseline tools/baselines/runtime-globals/kai_impl_count would be removed with it.
  - Defence: A tree grep finds only declarations and writes, with no reader and no string-built use. The baseline entry must stay: runtime-global-audit dedupes globals across stage2 and stage0, and stage0 still defines kai_impl_count. The claim that the baseline goes with it is wrong.
- **Claim** (P259-23, C2-history, 340-354): The header-layout comment narrates the old 24-byte header, what moved out and the 80 B to 48 B shrink.
  - Evidence: '8 bytes, not the old 24', 'slot_mask moved OUT', 'This is the 80 B → 48 B shrink'. Only the field roles and the slot_mask table need to stay.
  - Defence: Migration history. Keep the field roles, the limit of 255 slots and 256 tags, and that slot_mask and variant_name live in tag-keyed tables. The _Static_assert already pins the offsets.
- **Claim** (P259-24, C4-false-comment, 394-405): An orphaned variant-slot comment above the closure struct says slot_mask is in the header and n_args is not stored per node. Both are false.
  - Evidence: Lines 349-357 say slot_mask moved out of the header to a tag table, and var_n_args is a header field. The accurate copy of the overlap explanation is at 488-494.
  - Defence: It sits above the closure struct, and it says slot_mask is in the header and n_args is not stored per node, both contradicted by lines 349-358. The C99 flexible-array trap it mentions is also at 492-494, which must then be kept.
- **Claim** (P259-25, C3-bloat, 488-514): The variant-slot overlap is explained again at 488-494 and 511-514, both with history (80 B shrink, old var.var_slots FAM).
  - Evidence: 'down from 80 B' and 'Replaces the old v->as.var.var_slots[i] FAM'. One short explanation at the union end is enough.
  - Defence: History and repetition. One copy of 'slots are not a union member, because Linux clang rejects the FAM under c99' must survive, especially if P259-24 also goes.
- **Claim** (P259-26, C3-bloat, 567-589): An essay on porting Koka's tagged Int: provenance, benchmark allocation counts and the v1 design choice.
  - Evidence: 'the structure kaikai never had', 'removes the rb-tree's 68.75M kai_int heap allocations (75% of all allocs)'. The surviving facts are the low-bit encoding, the no-op dup/drop and the heap fallback out of range.
  - Defence: Benchmark counts and v1 narrative. Keep the low-bit encoding, the no-op dup/drop, the heap fallback out of range, and a one-line attribution to Koka's kklib. The code is ported and I found no NOTICE file that credits it.
- **Claim** (P259-29, C4-false-comment, 721-726): Claims the refcount counters are always on and add increments to every alloc and free. They are now gated at run time.
  - Evidence: 'we keep them on rather than ifdef'ing them in/out' against the early return in kai_rc_count_alloc and kai_rc_count_free (828-836).
  - Defence: The always-on claim contradicts the KAI_RC_LEDGER_ON gate at 823-835. The next comment (727-732) carries the real invariant.
- **Claim** (X-legacy-5, L1-legacy, 738-739): Separate global kai_rc_reuse_total kept for C emitted by an older compiler that incremented it by name.
  - Evidence: df8bf7808 changed emit_c to call kai_rc_count_reuse(); it is first contained in v0.133.0. No file under stage2/compiler or stage1 names the global at v0.197.0, v0.209.0 or HEAD. The stage0 runtime has its own static, which is unrelated. Also edit rc_trace.h:30 and 88.
  - Defence: Whole-tree grep finds no writer of kai_rc_reuse_total against the stage2 runtime: nothing in stage2/compiler, stage1 or runtime_llvm*. stage0/runtime.h has its own static. git tag --contains df8bf7808 starts at v0.133.0, far below any release or seed boot. Only a hand-supplied pre-0.133 path boot would name it. Remove together with rc_trace.h:35 (field), :67 and :88. Keep the audit baseline (see X-legacy-7).
- **Claim** (P259-30, C4-false-comment, 751-762): The arena-counter comment names kai_rc_alloc_total and kai_rc_free_total, which no longer exist, and carries an issue number.
  - Evidence: The ledger is now kai_rc_hot.alloc_total and free_total (734, 741). The old names appear only in comments.
  - Defence: The names kai_rc_alloc_total and kai_rc_free_total exist only in stage0 (and in an example that uses them), not in the stage2 runtime, and the comment carries an issue number. Keep that arena alloc and free must converge at exit.
- **Second judge** (remove, net 20, risk low): Real savings are the Ref hack story, the old header-size narration and the stale slot_mask/n_args note above the closure struct. Most labelled lines only lose a label, so 63 is overstated.

### 853-870  net 10, risk low, bloated-comment
- **Claim** (P259-31, C3-bloat, 853-870): Reuse-token counter comments recount a '#2 parity probe' investigation, with the rb-tree balance arm and whether a token pass is worth it.
  - Evidence: 'if it is small relative to alloc_total, #2 is not worth the ABI cost'. Each counter needs one line saying what it counts.
  - Defence: Investigation narrative with '#2' labels. Keep one line per counter, including what unique, null_shared and null_mismatch mean.
- **Second judge** (remove, net 10, risk low): Drop the probe investigation. Keep what each of the freed, unique, shared and mismatch counters counts.

## `stage2/runtime/vec_ops.h`

### 374-379  net 3, risk low, history-comment
- **Claim** (P262-2, C2-history, 374-379): kai_closure comment carries the plan label 'm5.x #2' and narrates the earlier bug ('latent under the loose runtime').
  - Evidence: The durable rule is only that each captured value is increffed, symmetric with kai_free_value.
  - Defence: Plan label and past-bug narrative. Keep the invariant: each capture is increffed, symmetric with kai_free_value.
- **Second judge** (remove, net 3, risk low): Keep the ownership rule: each capture is incref'd and kai_free_value decrefs it.

### 501-515  net 10, risk low, history-comment
- **Claim** (P262-3, C2-history, 501-515): kai_apply comment is a 15-line account of issue #298: pre-fix and post-fix behaviour, a leak percentage, and old emitter file names.
  - Evidence: What must survive: kai_apply consumes the closure, every KaiValue* passed is owned by the call, and the body cannot read self after return.
  - Defence: Issue history, leak percentage and old emitter names. The ownership contract (closure and arguments consumed, self dead after return) must stay in about 5 lines.
- **Second judge** (remove, net 10, risk low): Pre-fix and post-fix story. Keep the contract that kai_apply consumes the closure and every argument.
