# dead: stage0

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage0/parser.c`

### 17-18  net 2, risk low, dead-code
- **Claim** (P439-2, G1-dead, 17-18): Unused includes <assert.h> and <ctype.h>.
  - Evidence: grep of parser.c finds no assert( and no is*/toupper/tolower call.
  - Defence: A scratch copy without both includes compiled cleanly with -Wall -Wextra -Wpedantic -Werror=implicit-function-declaration. The only 'assert' hits are parse_assert and TK_ASSERT.
- **Second judge** (remove, net 2, risk low): parser.c uses no assert() and no ctype function (kai_new_node/N_ASSERT/parse_assert are unrelated). A scratch copy without the two includes passes cc -std=c99 -Wall -Wextra -Werror=implicit-function-declaration -fsyntax-only.

## `stage0/parser_expr.c`

### 13-15  net 3, risk low, dead-code
- **Claim** (P439-8, G1-dead, 13-15): Includes <stdio.h>, <stdlib.h> and <string.h> are unused.
  - Evidence: grep finds no stdio, stdlib or string function in parser_expr.c; size_t and integer types come from parser_internal.h (<stddef.h>, <stdint.h>). Confirm NULL still resolves when removing.
  - Defence: A scratch copy without the three includes compiled cleanly with -Werror=implicit-function-declaration on macOS. NULL and size_t still resolve through parser_internal.h (<stddef.h>). Not checked on Linux.
- **Second judge** (remove, net 3, risk low): parser_expr.c calls no stdio, stdlib or string function. A scratch copy without the three includes passes the syntax check with implicit declarations as errors.

## `stage0/runtime.h`

### 294-353  net 3, risk low, dead-code
- **Claim** (P439-20, G1-dead, 294-353): kai_impl_count is written and never read. Its writes at lines 340 and 353 go with it.
  - Evidence: Its only uses in stage0/runtime.h are lines 294, 340 and 353. stage2/runtime/types.h has its own copy. tools/baselines/runtime-globals/kai_impl_count would need updating.
  - Defence: Written at 340 and 353, declared at 294, never read. Delete only those three lines, not the range between. The baseline tools/baselines/runtime-globals/kai_impl_count should stay, because stage2/runtime/types.h still defines the global; the claim that it needs updating is doubtful.
- **Second judge** (remove, net 3, risk low): In stage0/runtime.h kai_impl_count appears only at its declaration, an increment and a reset; nothing reads it. The runtime-globals baseline entry must stay because stage2's runtime defines the same symbol.

### 1631-1638  net 8, risk low, dead-code
- **Claim** (P442-2, G1-dead, 1631-1638): The KAI_TRACE_RC copies of kai_slots_alloc and kai_slots_free exist 'so the variant constructors below link', but no constructor calls them.
  - Evidence: Same grep as P442-1: definitions only.
  - Defence: No constructor calls them (same search). The comment's 'constructors below link' is false: deleting the range with -DKAI_TRACE_RC compiles.
- **Second judge** (remove, net 8, risk low): kai_slots_alloc and kai_slots_free have no call site anywhere in stage0/runtime.h, only definitions, so the KAI_TRACE_RC copies and their comment are dead. A scratch copy without them passes a -DKAI_TRACE_RC syntax check.

### 1667-1700  net 34, risk low, dead-code
- **Claim** (P442-1, G1-dead, 1667-1700): Variant slot free-list (kai_slot_pool, kai_slots_alloc and kai_slots_free in both the pooled and non-pooled branches) has no caller; variant slots are inline in the cell block (kai_alloc_var).
  - Evidence: grep for kai_slots_alloc and kai_slots_free over stage0, stage1, stage2, tools and examples finds only the definitions (lines 1635, 1638, 1677, 1686, 1697, 1700). KAI_NO_SLOT_POOL appears nowhere else. Removal also needs tools/baselines/runtime-globals/kai_slot_pool and kai_slot_pool_n.
  - Defence: Searched the whole tree, stage0/emit.c, stage1/compiler.kai and in-file uses: only definitions. Every build of stage2-emitted C puts -I stage2 ahead of stage0. With the range deleted in scratch, the header compiles, including KAI_TRACE_RC, PROFILE_RC and NO_SLOT_POOL, and so does the C that kaic0 emits for stage1. The #else at 1696 goes too and the #endif at 1701 stays. The two runtime-globals baselines must go in the same change or the audit fails.
- **Second judge** (remove, net 34, risk low): No caller of the slot pool; variant slots are inline via kai_alloc_var, and the scratch copy compiles without it. The baselines tools/baselines/runtime-globals/kai_slot_pool and kai_slot_pool_n must be deleted too (stage0-only symbols), or runtime-global-audit fails on stale entries.

### 3110-3118  net 9, risk low, dead-code
- **Claim** (P444-1, G1-dead, 3110-3118): kai_foreign and kai_foreign_ptr are unused in stage0. The comment above them describes Byte, not Foreign (orphaned).
  - Evidence: stage0/emit.c and stage1/compiler.kai contain no 'kai_foreign', and the only in-file occurrences are the definitions (3110, 3116). stage2 and runtime_llvm.c bind stage2/runtime, which has its own copies.
  - Defence: No kai_foreign use in emit.c, stage1/compiler.kai or in-file; stage2 and runtime_llvm.c bind stage2's copies. Deletion compiles, including kaic0's output for stage1. The comment at 3107-3109 describes Byte and should stay, above kai_byte.
- **Second judge** (remove, net 9, risk low): kai_foreign and kai_foreign_ptr appear only at their definitions, and no stage0/stage1 emitter or C fixture names them. Keep the Byte comment above, which then sits directly on kai_byte.

### 3241-3248  net 8, risk low, dead-code
- **Claim** (P444-3, G1-dead, 3241-3248): kai_record_h has no caller in stage0 or in C emitted by stage0 or stage1.
  - Evidence: 'kai_record_h' count is 0 in stage0/emit.c and stage1/compiler.kai. In runtime.h it appears only in its comment and definition.
  - Defence: Neither emitter prints kai_record_h (both use kai_record), and there is no in-file caller. deep_copy_out sets head_type_tag directly. Deletion compiles.
- **Second judge** (remove, net 8, risk low): kai_record_h appears only at its definition and in one comment in kai_record (update that comment). stage0/emit.c and stage1/compiler.kai never emit it.

### 3351-3388  net 38, risk low, dead-code
- **Claim** (P444-6, A1-speculative, 3351-3388): Reusable-tag registry (bitset, kai_register_reusable_tags, kai_tag_is_reusable) is never populated in stage0 programs, so the !kai_tag_is_reusable(tag) condition is always true.
  - Evidence: stage0/emit.c and stage1/compiler.kai never emit kai_register_reusable_tags. In runtime.h it appears only as a definition. Removal also touches line 3504 and baseline tools/baselines/runtime-globals/kai_reusable_tag_bits.
  - Defence: stage0 and stage1 never emit kai_register_reusable_tags, and runtime_llvm.c does not compile against this header. Deletion plus removing the condition at 3504 compiles with kaic0's stage1 output. The kai_reusable_tag_bits baseline file must go too.
- **Second judge** (remove, net 38, risk low): No stage0 or stage1 emitter calls kai_register_reusable_tags, so the bitset stays zero and the condition in kai_variant_u is always true (drop it and its comment paragraph). The baseline entry stays because stage2 has the same global.

### 3532-3673  net 142, risk low, dead-code
- **Claim** (P444-10, G1-dead, 3532-3673): Region constructors (kai_arena_cons, kai_arena_record, kai_arena_variant) and kai_deep_copy_out are unused: neither stage0 nor stage1 lowers region blocks.
  - Evidence: 'kai_arena' and 'kai_deep_copy' count 0 in stage0/emit.c and stage1/compiler.kai. examples/perceus/region_arena.c, which includes this header, uses only the arena primitives, not these four. runtime_llvm.c binds stage2/runtime.h.
  - Defence: Neither emitter lowers region blocks. region_arena.c uses only the primitives: compiled and run against the trimmed header, it reports OK. stage2 has its own constructors.
- **Second judge** (remove, net 142, risk low): The arena constructors and kai_deep_copy_out are referenced only by their own definitions and recursion. region_arena.c uses arena push/pop/alloc/raw/current, not these; neither emitter mentions arena or region. A scratch copy compiles without them.
- **Second judge** (remove, net 142, risk low): kai_arena_cons, kai_arena_record, kai_arena_variant and kai_deep_copy_out have no reference outside 3532-3673 in stage0/runtime.h, in the stage0 or stage1 emitters, or in region_arena.c, which uses only the arena primitives. The kaix_arena_* callers in runtime_llvm.c bind to stage2/runtime.h. A header copy without the range passes cc -fsyntax-only, including the arena fixture. The freeze covers keeping the stages, and this header has been edited since it was declared. No compiler was built.
- **Second judge** (remove, net 142, risk low): kai_arena_cons/record/variant and kai_deep_copy_out have no callers in stage0/runtime.h outside the range (deep_copy_out only recurses). No stage0 or stage1 emitter names them, and neither lowers region. The runtime_llvm.c references bind to stage2/runtime.h: it uses <runtime.h> and every build path puts stage2 first. The arena primitives (push, pop, alloc, raw, current) are outside the range and stay for region_arena.c (test-arena). Proof: a temp copy with all eight clusters trimmed compiles, and the arena fixture passes. kaic0 and kaic1 were not built. The stage freeze is about language capability, and this header is still edited after it.

### 3703-3707  net 5, risk low, dead-code
- **Claim** (P444-11, G1-dead, 3703-3707): kai_take_real has no caller in stage0 (kai_take_int does).
  - Evidence: Only its definition appears in runtime.h, and 'kai_take_' counts 0 in stage0/emit.c and stage1/compiler.kai.
  - Defence: Only the definition exists for stage0 builds; the other hits are stage2's copy. A user-level name resolving to kai_take_real would not type as a kaikai call. Deletion compiles.
- **Second judge** (remove, net 5, risk low): kai_take_real appears only at its definition in stage0/runtime.h and neither stage0 nor stage1 emits it. Stage2 output uses stage2's own runtime.

### 3709-3848  net 128, risk medium, dead-code
- **Claim** (P444-12, G1-dead, 3709-3848): Reuse-in-place helpers kai_reuse_or_alloc_cons, _record, _record_h and _variant are never emitted by stage0 or stage1. Only kai_check_unique (3740-3747) is used, by the vec code.
  - Evidence: 'kai_reuse' counts 0 in stage0/emit.c and stage1/compiler.kai. In runtime.h the other mentions are comments. kai_check_unique has live uses at 4232, 4261 and 4322.
  - Defence: No kai_reuse emission in emit.c or compiler.kai. kai_check_unique (3740-3747) must survive for the vec code at 4232, 4261 and 4322, with a short comment. Deleting the rest compiles. The reuse_*.kai examples are stage2 programs despite their comments naming stage0.
- **Claim** (X-c-named-once-4, G1-dead, 3794-3804): kai_reuse_or_alloc_record_h is never called or emitted. It is the only stage0 caller of the 4-argument kai_reuse_or_alloc_record (line 3770), which becomes orphaned with it.
  - Evidence: git grep finds only the definition. No reuse_or_alloc_ string in stage0/emit.c or stage1/compiler.kai. stage0/runtime_llvm.c:977 passes five arguments, so it targets the stage2 function.
  - Defence: Nothing calls or emits kai_reuse_or_alloc_record_h: stage0/emit.c and stage1 have no reuse_or_alloc string. stage0/runtime_llvm.c is compiled with -I ../stage2 first, and its 5-argument calls bind to stage2/runtime/perceus_vec.h. Removal leaves the stage0 kai_reuse_or_alloc_record (from line 3770) orphaned too, and examples/perceus/reuse_record_basic.kai:8 mentions it in a comment. Risk is high only because stage0 is frozen.
- **Second judge** (remove, net 128, risk low): The four kai_reuse_or_alloc_* helpers (including record_h and its sole callee use of _record) are never emitted by stage0 or stage1. kai_check_unique must stay: the vec code and region_arena.c call it.
- **Second judge** (remove, net 128, risk low): kai_reuse_or_alloc_cons, _record, _record_h and _variant have no stage0 callers or emitter names. runtime_llvm.c uses the stage2 versions (its record helper takes 5 arguments). kai_check_unique must stay: the vec code calls it, and so does region_arena.c:58. The count keeps that function and a short comment in place of the 31-line reuse header. A header copy trimmed this way passes the syntax check.
- **Second judge** (remove, net 129, risk medium): The reuse_or_alloc cons, record, record_h and variant helpers are called only from within the range; mentions elsewhere in the header are comments, and stage0/stage1 never emit them. kai_reuse_or_alloc_record_h has no reference anywhere. kai_check_unique (3740-3747) MUST stay: vec code and examples/perceus/region_arena.c (tier0 arena gate) assert on it, so keep it even once the vec code goes. Net is the range minus that function and a short comment for it. Trimmed-header compile passes. stage2 has its own copies. Comments in examples/perceus/reuse_*_basic.kai that point at stage0/runtime.h would go stale.

### 3849-3932  net 84, risk low, dead-code
- **Claim** (P444-13, G1-dead, 3849-3932): TRMC constructor-context and reuse-token block (KaiCctx, kai_cctx_*, kai_field_addr_create, KaiReuse, kai_ptr_reuse, kai_variant_at) is unused in stage0. Its comment also wrongly says holes point into a separate slots[] array.
  - Evidence: 'kai_cctx', 'kai_ptr_reuse', 'kai_variant_at', 'KaiCctx' and 'KaiReuse' count 0 in stage0/emit.c and stage1/compiler.kai, and there is no other use in runtime.h. stage2 has its own copy in stage2/runtime/perceus_vec.h.
  - Defence: No TRMC or reuse-token emission in stage0 or stage1 and no in-file users; stage2 has its own copy in perceus_vec.h. Deletion compiles.
- **Second judge** (remove, net 84, risk low): KaiCctx, kai_cctx_*, kai_field_addr_create, KaiReuse, kai_ptr_reuse and kai_variant_at are referenced only inside this block; stage0/emit.c and stage1/compiler.kai have no mention. A scratch copy compiles without it.
- **Second judge** (remove, net 84, risk low): KaiFieldAddr, KaiCctx, kai_cctx_*, kai_field_addr_create, KaiReuse, kai_reuse_null, kai_ptr_reuse and kai_variant_at have no use outside 3849-3932 in stage0/runtime.h or either old emitter. The uses in runtime_llvm.c resolve to stage2/runtime.h. A header copy without the range passes the syntax check.
- **Second judge** (remove, net 84, risk low): KaiCctx, kai_cctx_*, kai_field_addr_create, KaiReuse, kai_reuse_null, kai_ptr_reuse and kai_variant_at are used only inside the range in stage0/runtime.h. Neither stage0 nor stage1 does TRMC or emits them. The native backend and runtime_llvm.c resolve these names against stage2/runtime.h. No string or token-pasting construction found. Trimmed-header compile passes.

### 4130-4363  net 234, risk medium, dead-code
- **Claim** (P445-1, G1-dead, 4130-4363): Vec element read, make, empty, clone, bounds, get, raw_slot, set, push, slice, reserve and from_list are reachable only through the kai_core_vec_* wrappers, which no stage0 or stage1 emitter names. kai_vec_raw_slot has no caller at all.
  - Evidence: A whole-file reference scan shows the only outside callers are lines 5196-5252 (the dead wrappers). stage0/emit.c and stage1/compiler.kai contain no vec_ builtin. runtime_llvm.c includes <runtime.h>, which resolves to stage2/runtime.h, so its kaix_vec_* wrappers do not reach this copy. kai_vec_eq stays referenced by kai_op_eq.
  - Defence: Searched the whole tree, stage0 and stage1 emitters, .c consumers and runtime_llvm.c (its include binds stage2). Only the kai_core_vec_* wrappers call in, so this goes only together with P445-2. kai_vec_eq and the alloc/meta helpers stay. A scratch trimmed header (all G1 ranges cut) built stage1 kaic1, four minimal examples and region_arena.c.
- **Second judge** (remove, net 302, risk medium): No stage0/stage1 emitter names any vec builtin, and the *_impl functions are used only by each other and the kai_core_vec_* wrappers. The wrapper section (about 68 more lines, outside the cited range) must be removed in the same edit or it will not compile. Keep kai_vec_eq and the vec counters; the scratch copy compiles.
- **Second judge** (remove, net 234, risk low): Only valid together with K2847. Removing 4130-4363 alone fails to compile, because the kai_core_vec_* wrappers call make, empty, get_impl, set_impl, push_impl, slice_impl, reserve_impl and from_list_impl. With both removed the header and region_arena.c pass the syntax check. No emitter names the wrappers, and free, equality and to_string do not use these functions. kai_vec_raw_slot has no caller at all. kai_check_unique stays for region_arena.c.
- **Second judge** (remove, net 234, risk medium): The vec read, make, clone, bounds, get, set, push, slice, reserve and from_list impls are reachable only from the kai_core_vec_* wrappers (K2847), which stage0/stage1 never emit; their prelude tables hold no vec_ entry. kai_vec_raw_slot has no caller in this header (runtime_llvm.c binds to stage2). It must be removed together with K2847, or the header stops compiling. kai_check_unique stays for region_arena.c. Helpers left orphaned before the range are not counted. Trimmed-header compile passes.

### 4459-4473  net 15, risk low, dead-code
- **Claim** (P445-3, G1-dead, 4459-4473): kai_apply_borrow is never called against this runtime.
  - Evidence: The only occurrence in stage0 is the definition. emit.c and compiler.kai never emit it. The kaix wrapper in runtime_llvm.c binds the stage2 header.
  - Defence: Neither stage0/stage1 emitter names kai_apply_borrow. Stage2 output compiles against stage2/runtime.h. The trimmed build succeeded.
- **Second judge** (remove, net 15, risk low): kai_apply_borrow appears only at its definition in stage0/runtime.h and neither stage0 nor stage1 emits it. Stage2 emits it against its own runtime.

### 4488-4498  net 11, risk low, dead-code
- **Claim** (P445-4, G1-dead, 4488-4498): kai_op_field_at is never called. stage0 and stage1 emit kai_op_field and kai_op_field_borrow only.
  - Evidence: One occurrence in runtime.h and none in emit.c or compiler.kai.
  - Defence: Emitters produce only kai_op_field and kai_op_field_borrow, with no name built by concatenation. The trimmed build succeeded.
- **Second judge** (remove, net 11, risk low): kai_op_field_at appears only at its definition. The stage0 and stage1 emitters produce only kai_op_field and kai_op_field_borrow.

### 4935-5005  net 71, risk low, dead-code
- **Claim** (P445-6, G1-dead, 4935-5005): The Byte conversion and arithmetic core functions (int_to_byte, byte_to_int, add, sub, eq, lt, to_string) are unreachable from stage0 and stage1 output.
  - Evidence: Each occurs once. No byte_ entry in either builtin table, and there are no thunks.
  - Defence: No byte_ rows in the stage0/stage1 tables and no thunks. The kaix wrappers and kai-builtins.txt rows bind stage2. The trimmed build succeeded.
- **Second judge** (remove, net 71, risk low): The seven Byte core functions have no reference beyond their definitions: no thunks, and the emitter tables only have int_to_byte_string and string_byte_at_int, which are separate functions. runtime_llvm.c binds stage2's runtime.
- **Second judge** (remove, net 71, risk low): The seven kai_core byte functions have no thunk, no PRELUDE or EP table entry in stage0 or stage1, and no other reference in stage0/runtime.h. tools/kai-builtins.txt names them for stage2's runtime. A header copy without the range passes the syntax check.
- **Second judge** (remove, net 71, risk low): kai_core_int_to_byte, byte_to_int, byte_add, sub, eq, lt and to_string have no reference in stage0/runtime.h, no thunk, and no entry in the stage0 or stage1 prelude tables (only int_to_byte_string, a different function). stage1 loads no stdlib core and has no extern form to reach them. stdlib uses of these names compile against stage2/runtime.h. Trimmed-header compile passes.

### 5124-5130  net 7, risk low, dead-code
- **Claim** (P445-7, G1-dead, 5124-5130): kai_core_array_empty is referenced only by its own unreferenced thunk.
  - Evidence: array_empty is absent from emit.c and compiler.kai. The only other use is the thunk at 7113.
  - Defence: Only the thunk at 7113 uses it, and array_empty is in neither stage0 nor stage1 table. Remove together with that thunk.
- **Second judge** (remove, net 8, risk low): In stage0/runtime.h the only user is _kai_core_array_empty_thunk (line 7113), which nothing names; delete both. The call in runtime_llvm.c resolves to stage2's runtime.h, and neither stage0 nor stage1 lists array_empty.

### 5138-5143  net 6, risk low, dead-code
- **Claim** (P445-8, G1-dead, 5138-5143): kai_core_array_length_borrow is dead. stage0 and stage1 never emit borrow variants.
  - Evidence: One occurrence in runtime.h and none in either emitter.
  - Defence: Borrow variants are never emitted by stage0 or stage1. The trimmed build succeeded.
- **Second judge** (remove, net 6, risk low): kai_core_array_length_borrow is not reachable from stage0/emit.c, stage1/compiler.kai or region_arena.c. Neither emitter has borrow variants. The trimmed header passes a syntax check.

### 5152-5160  net 9, risk low, dead-code
- **Claim** (P445-9, G1-dead, 5152-5160): kai_core_array_get_borrow is dead.
  - Evidence: One occurrence in runtime.h and none in either emitter.
  - Defence: Same as P445-8: no emitter or caller against this header. The trimmed build succeeded.
- **Second judge** (remove, net 9, risk low): kai_core_array_get_borrow is unreachable from every stage0 header consumer. Syntax check of the trimmed header passes.

### 5187-5254  net 68, risk low, dead-code
- **Claim** (P445-2, G1-dead, 5187-5254): The kai_core_vec_* section (make, empty, length, get, set, push, slice, tail_from, reserve, from_list) has no emitter, thunk or caller.
  - Evidence: Each name occurs once in runtime.h (its definition) and zero times in stage0/emit.c and stage1/compiler.kai.
  - Defence: No EP or emit.c table row, no thunk, no other consumer (including vec_length, whose kaix wrapper binds stage2). kai-builtins.txt rows target the stage2 runtime. The trimmed-header build succeeded.
- **Second judge** (remove, net 68, risk low): No kai_core_vec_* name is in either prelude table or emitted text. None of its 10 items is reachable.
- **Second judge** (remove, net 68, risk low): The ten kai_core_vec_* wrappers have no thunk, no emitter table entry and no caller within stage0/runtime.h. The uses in kai-builtins gate scripts target stage2. A header copy without the range passes the syntax check, both alone and with K2833.
- **Second judge** (remove, net 68, risk low): The kai_core_vec_* wrappers have no thunk, no caller in stage0/runtime.h and no stage0/stage1 emitter entry. The extern declarations in kai-builtins-gate.sh and the runtime_llvm.c forwarders target stage2/runtime.h. It can be removed on its own, and is a prerequisite for K2833. Trimmed-header compile passes.

### 5651-5689  net 39, risk low, dead-code
- **Claim** (P445-10, G1-dead, 5651-5689): kai_op_pow_int is never emitted by stage0 or stage1.
  - Evidence: One occurrence in runtime.h. The emit.c binop table (lines 798-809) has no caret operator, and compiler.kai never names the symbol.
  - Defence: The binop tables in both emitters have no caret or pow entry. The trimmed build succeeded.
- **Second judge** (remove, net 39, risk low): kai_op_pow_int is not among the operator names stage0 or stage1 emits, and nothing live in the header calls it.

### 5795-5804  net 10, risk low, dead-code
- **Claim** (P445-11, G1-dead, 5795-5804): kai_core_program_name is referenced only by its own unreferenced thunk.
  - Evidence: program_name is absent from emit.c and compiler.kai.
  - Defence: Only its thunk at 7130 uses it, and program_name is in neither table.
- **Second judge** (remove, net 10, risk low): kai_core_program_name is used only by its thunk at 7130, which neither prelude table names. Delete that thunk in the same change (counted in K2861).

### 5852-5969  net 118, risk medium, dead-code
- **Claim** (P445-12, G1-dead, 5852-5969): The whole core mailbox section (alloc, unowned, assign_owner, bounded, send, recv, recv_timeout, free) is unreachable.
  - Evidence: No mailbox_ builtin in emit.c or compiler.kai. The only same-file references are the unreferenced thunks at 7161-7166.
  - Defence: No mailbox_ builtin in either emitter. Only its own thunks reference these functions. The trimmed build succeeded.
- **Second judge** (remove, net 118, risk low): The core mailbox functions are referenced only by thunks 7161-7166, which nothing names. Delete them together (thunks counted in K2861).
- **Second judge** (remove, net 124, risk low): The claim misses that six _kai_core_mailbox_*_thunk lines (7161-7166) reference this section, so they must go too. The emitter only takes a thunk for names in its builtin table, and no mailbox name is there in stage0 or stage1. Removing the 118-line section plus the 6 thunks passes the syntax check.
- **Second judge** (remove, net 124, risk medium): The claim misses callers: the six _kai_core_mailbox_*_thunk lines at 7161-7166 call into this section, so deleting only the cited range breaks the header. Those thunks are themselves unreachable, because stage1 names thunks only from its prelude and user function tables, which have no mailbox entry. Remove section and thunks together (118 + 6). stdlib/actor.kai compiles against stage2/runtime.h. Trimmed-header compile with both removed passes.

### 6227-6265  net 35, risk low, dead-code
- **Claim** (P445-13, G1-dead, 6227-6265): kai_core_file_exists and kai_core_file_delete are dead. file_rename, which follows, is live.
  - Evidence: Neither name is in either builtin table. file_rename is at compiler.kai:3573. The only references are the thunks at 7135-7136.
  - Defence: file_exists and file_delete are reached only by their thunks. file_rename is live and stays, as does the shared comment that covers it. The trimmed build succeeded.
- **Second judge** (remove, net 39, risk low): file_exists and file_delete are used only by thunks 7135-7136, which must go too. file_rename and its thunk are live and stay.

### 6294-6416  net 123, risk medium, dead-code
- **Claim** (P445-14, G1-dead, 6294-6416): The binary file IO functions kai_core_file_read_bytes and kai_core_file_write_bytes are dead.
  - Evidence: Absent from emit.c and compiler.kai. The only references are the thunks at 7138-7139.
  - Defence: Only the thunks at 7138-7139 use them. No table row in stage0 or stage1.
- **Second judge** (remove, net 123, risk low): file_read_bytes and file_write_bytes are used only by dead thunks 7138-7139. Neither emitter names them.
- **Second judge** (remove, net 125, risk low): kai_core_file_read_bytes and kai_core_file_write_bytes are referenced in stage0/runtime.h only by their two thunks (7138-7139), which no emitter table names; those 2 lines go with the 123-line range. The KAIX_FILE_THUNK uses in runtime_llvm.c bind to stage2/runtime.h. The trimmed header passes the syntax check.
- **Second judge** (remove, net 125, risk medium): The claim misses the two thunks at 7138-7139 (_kai_core_file_read_bytes_thunk and _write_bytes_thunk), which must go in the same edit (123 + 2). No stage0 or stage1 table has file_read_bytes or file_write_bytes; read_bytes is the separate stdin function. stdlib's extern "kai"("kai_core_file_read_bytes") binds to stage2/runtime.h, which is also the only runtime.h a release ships. Trimmed-header compile passes.

### 6417-6642  net 226, risk low, dead-code
- **Claim** (P445-15, G1-dead, 6417-6642): The directory ops (list_dir, create_dir, remove_dir, walk) are dead.
  - Evidence: No dir_ builtin in either table. The only references are the thunks at 7140-7143.
  - Defence: No dir_ builtin in either table. Only the thunks reference the four functions. The trimmed build succeeded.
- **Second judge** (remove, net 226, risk low): The dir_* functions are used only by dead thunks 7140-7143. Delete together.
- **Second judge** (remove, net 230, risk low): The range alone does not compile: the _kai_core_dir_*_thunk lines at 7140-7143 call the four ops, so delete them too. Syntax check of a copy with both removed passes on macOS. dir_* is absent from stage0 PRELUDE and from stage1. kaix_core_dir_* in runtime_llvm.c binds stage2/runtime.h, since every link line puts stage2 first. stage0 is frozen but not deleted, and nothing kaic0 or kaic1 emits can reach these.
- **Second judge** (remove, net 230, risk low): The only references to kai_core_dir_{list_dir,create_dir,remove_dir,walk} in this header are the four thunks at stage0/runtime.h:7140-7143. Neither kaic0's PRELUDE table (stage0/emit.c) nor stage1 emits any of them. runtime_llvm.c and stdlib externs bind the stage2 runtime, not this one. Deletion test: removing 6417-6642 leaves errors only on those four thunk lines, and removing both compiles. 226 lines plus the 4 thunks. KAI_DIR_MODE at line 128 also becomes unused. stage0 is frozen, but this file is still edited and nothing reaches these functions.

### 6857-6888  net 32, risk low, dead-code
- **Claim** (P445-16, G1-dead, 6857-6888): kai_core_string_reverse is dead.
  - Evidence: string_reverse is absent from emit.c and compiler.kai. The only reference is the thunk at 7158.
  - Defence: Added by commit 288abe5c1 for the stdlib reverse, which is a stage2 matter. The stage0/stage1 tables have no string_reverse, so only the thunk references it here.
- **Second judge** (remove, net 32, risk low): string_reverse is used only by the dead thunk at 7158. Neither prelude table has it.

### 7113-7166  net 20, risk low, dead-code
- **Claim** (P445-17, G1-dead, 7113-7166): Core thunks for builtins in neither table are dead: array_empty, ref_make/get/set, program_name, file_exists/delete, file_read_bytes/write_bytes, dir_*, string_reverse and mailbox_* (20 lines).
  - Evidence: A thunk is only emitted as &_<mapped>_thunk when find_prelude (emit.c) or the EP table (compiler.kai) maps the name. These bases appear in neither. The ref_* core functions stay, as the default handlers at 8222-8233 use them.
  - Defence: Thunks are referenced only when a table maps the name, and none of these names is mapped. Cutting exactly lines 7113, 7118-7120, 7130, 7135-7136, 7138-7143, 7158 and 7161-7166 built cleanly with implicit declarations as errors. The ref_* core functions stay.
- **Second judge** (remove, net 20, risk low): Exactly 20 thunk lines are unreachable: 7113, 7118-7120, 7130, 7135-7136, 7138-7143, 7158, 7161-7166. The other 34 thunks in the range are live and stay.

### 7198-7661  net 464, risk medium, dead-code
- **Claim** (P448-1, G1-dead, 7198-7661): The bench harness (kai_bench_*) and the property-check harness (kai_check_*, kai_arbitrary_*, kai_shrink_*) in the stage0 header have no consumer.
  - Evidence: Neither stage0/emit.c nor stage1/compiler.kai emits any of these names (stage1/compiler.kai:7066: 'does not parse bench/check'). A script over the functions, macros and variables of the range found no use outside it. stage0/runtime_llvm.c calls same-named symbols but includes <runtime.h>, which binds to stage2's header. stage2 link lines put -I . or -I stage2 before -I ../stage0, and the live copy is stage2/runtime/harness_extra.h. kai_check_fail has no caller in either runtime. stage0 is frozen; tools/runtime-global-audit.sh lists this file, so its expectations may need updating.
  - Defence: Searched the emitters, string-built names, Makefiles, tools, CI scripts, release packaging and region_arena.c: no consumer. build-release.sh ships the stage2 header, and runtime_llvm.c binds <runtime.h> to stage2. In a scratch copy with all three ranges deleted, kaic0 built, stage0 and stage1 'make test' passed, kaic1 compiled compiler.kai and linked, region_arena passed, and runtime-global-audit reported 0 stale and 0 unclassified, so no baseline update is needed. Risk high only because the stage is frozen; Linux was not exercised.
- **Second judge** (remove, net 464, risk medium): Neither stage0 nor stage1 emits any bench, check, arbitrary or shrink name, and none of the 60 items is reachable. Remove any runtime-global-audit baseline entry left stale. The header was edited after the freeze and no gate requires it to mirror stage2.
- **Second judge** (remove, net 464, risk low): Neither stage0 emit.c nor stage1 emits any kai_bench_*, kai_check_*, kai_arbitrary_* or kai_shrink_* name (only kai_test_* and kai_assert_check, which lie outside the range). The header compiles with 7198-7661 deleted. The kaix_bench/check wrappers in runtime_llvm.c bind the stage2 header. The same global names still exist in stage2, so the runtime-globals baseline does not go stale.
- **Second judge** (remove, net 464, risk low): stage0 parses no bench or check blocks, and stage1 says the same in a comment (only DTest). No emitted kai_* root reaches any of the 30 functions. Deleting 7198-7661 alone compiles with no errors and no dangling static references, with and without KAI_TRACE_RC. kai_assert_check and kai_test_* lie outside the range. tools/runtime-global-audit.sh still passes because stage2 mirrors these globals. The comment in examples/stdlib/check_basic.kai citing stage0 becomes stale. stage0 is frozen, but this is unreachable.

### 7679-7716  net 38, risk low, dead-code
- **Claim** (P448-2, G1-dead, 7679-7716): kai_assert_check_with_value is never called against the stage0 header.
  - Evidence: Its only caller is stage0/runtime_llvm.c:344, which includes <runtime.h> and so binds to stage2's header. No occurrence in stage0/emit.c or stage1/compiler.kai. The neighbouring kai_assert_check (7662-7677) is live.
  - Defence: No emitter or other stage0 consumer; the runtime_llvm.c caller binds to the stage2 header. Covered by the same scratch deletion, build and tests.
- **Second judge** (remove, net 38, risk low): kai_assert_check_with_value is not emitted by stage0 or stage1; only the live kai_assert_check is.

### 7802-9844  net 2043, risk medium, dead-code
- **Claim** (P448-3, G1-dead, 7802-9844): All default effect handlers in the stage0 header (Stdout, Stderr, Stdin, Env, File, Mutable, Random, Clock, NetTcp, NetDns, NetUdp, Signal, Process, Log, SecureRandom) and their private helpers, types and state are unreferenced.
  - Evidence: grep for kai_default_ in stage0/emit.c and stage1/compiler.kai returns nothing. A scan of the 103 names defined in the range, with comments stripped, found no use elsewhere in the header, in the two emitters or in examples/perceus/region_arena.c. runtime_llvm.c and all stage2 builds resolve to stage2/runtime.h first (CPPFLAGS_CORE := -I .). Reactor helpers used only by these handlers (e.g. kai_reactor_park_stdin) would become orphans; their closure was not computed. High risk: frozen stage, and the fixture-level compile with stage0 was not exercised.
  - Defence: A token scan found none of the 99 names it extracted used elsewhere in the header. The scratch deletion built and passed the stage0 and stage1 tests and the kaic1 self-compile on macOS. The Linux-only sys/random.h include in the range serves only code inside it. Comments in examples/ and stage2/compiler/emit_shared_rows.kai that name these stage0 handlers would go stale. Linux was not built.
- **Second judge** (remove, net 2043, risk medium): None of the 103 items is reachable from emitted names, and the header parses without them. No program was built, because kaic0 and kaic1 are not built in the clone. Remove any stale runtime-global baseline entries.
- **Second judge** (remove, net 2043, risk medium): No emitted C from stage0 or stage1, and no C fixture (region_arena.c included), names a kai_default_* handler or its state. The segment_runtime_test.c uses are against stage2. The header compiles with 7802-9844 deleted and no outside reference remains. Medium because of the size and because only macOS clang was checked; the only include in the range (sys/random.h) serves SecureRandom. docs that describe these stage0 handlers need updating.
- **Second judge** (remove, net 2043, risk medium): Neither kaic0 nor stage1 emits any kai_default_* or evidence call, and none of the 89 functions in 7802-9844 is reachable from the emitted roots or region_arena.c. Deleting the range alone compiles with no errors and no undefined statics, so it does not depend on K2873. No type or macro defined there is named by the emitters. stage2/bench/bench_perform_resume.c includes this header via -I ../stage0, but it already fails to compile today, and the deletion adds no errors. Medium because the frozen stage0 header loses a large block and only the macOS compile was checked.

### 10362-12046  net 730, risk medium, dead-code
- **Claim** (P451-15, C2-history, 10362-12034): Issue numbers, phase, R1-R4, Tier and m8 plan labels, and CHANGELOG narrative throughout the reactor, scheduler and handler comments. Mostly strip the label in place.
  - Evidence: Examples: #620 (10362), #630 (10539, 10552), #611 (10983), #679 (11029, 11312), #959 (11401), #103 (11629, 11647), #682 (11843); 'R1 Phase 3 flipped only the 13 primitives named in CHANGELOG v0.2.0' (11175-11177). The repo CLAUDE.md bans these. Some blocks also fall inside the G1 ranges.
  - Defence: The grep confirms the issue numbers, phase and plan labels, which the repo CLAUDE.md bans. Strip them in place; much of the block also goes with the G1 removals.
- **Claim** (P451-14, C4-false-comment, 10633-10637): Says two fibers parked on the same fd in the same direction is impossible.
  - Evidence: The socket drain comment (10656-10661) describes two readers on a shared listener, and the drain code ORs revents to handle it.
  - Defence: The drain comment describes two readers on a shared listener. Counting waiters is still a safe upper bound, so the 'impossible' claim is not an invariant to keep.
- **Claim** (P451-13, C4-false-comment, 10741-10750): Two stacked pfds-sizing comments disagree: the first says 2 self-pipes, the second says 3.
  - Evidence: max_fds = 3 + 1 + nread + nwrite (10751) and three self-pipes are added at 10765-10788.
  - Defence: The code adds three self-pipes, so the first block's count of 2 is wrong. Keep its stack-buffer and heap-fallback sentence.
- **Claim** (P451-2, G1-dead, 10913-10956): kai_fiber_init_ctx has no live caller.
  - Evidence: grep -w: only the definition (10922) and the call at 11206 inside kai_default_spawn_spawn, which is unreferenced (P451-1). The pragma push/pop around this region would need care.
  - Defence: The only call is at 11206 inside the unreferenced spawn handler. The pragma push sits in this range and its pop is at 11157-11159, so both must be handled. Goes only with P451-1 and P451-3.
- **Claim** (P451-3, G1-dead, 11050-11156): kai_fiber_trampoline can never run, since no fiber can be created.
  - Evidence: Its only use is makecontext at 10955 in kai_fiber_init_ctx, which only the unreferenced kai_default_spawn_spawn calls.
  - Defence: The only use is makecontext in the dead kai_fiber_init_ctx. The forward declaration at 10894 goes too.
- **Claim** (P451-1, G1-dead, 11161-11775): Default Spawn, Cancel, Link and Monitor handlers, with their nursery, link and monitor helpers. Nothing can reach them.
  - Evidence: No kai_default_* symbol is named by stage0/emit.c or stage1/compiler.kai, and runtime.h installs no table of them (each name occurs only at its definition). The helpers are called only from these handlers, from the evidence lookups (also unreferenced, P451-4) or from kai_fiber_trampoline, whose only route is spawn_spawn -> kai_fiber_init_ctx. Stage2 builds put stage2 headers first on the include path. The forward declarations near line 10907 would go too. stage0 is frozen.
  - Defence: Searched stage0 emit.c, stage1/compiler.kai, ## pasting in runtime.h, C files including stage0/runtime.h (only region_arena.c, arena only) and include order (stage2 builds bind stage2/runtime.h). No handler is named. Must be removed together with P451-3, because the trampoline calls the link and monitor propagate helpers. Some examples mention these names in comments only. stage0 is frozen.
- **Claim** (P451-6, C4-false-comment, 11173-11175): Cites kai_core_map as documented at runtime.h:1031-1040.
  - Evidence: Lines 1031-1040 are the KAI_TRACE_RC_LEAKSITE scope helpers; kai_core_map is at line 5363.
  - Defence: Confirmed: lines 1031-1040 are leaksite scope helpers and kai_core_map is at 5363. Only the citation is wrong; the borrow contract stays. It also falls inside P451-1.
- **Claim** (P451-7, C4-false-comment, 11242-11244): Says a cancel-driven unwind sets result to kai_unit().
  - Evidence: The trampoline cancel branch (11079-11086) says result stays NULL, and 11261 handles the NULL.
  - Defence: The trampoline cancel branch leaves result NULL and await handles the NULL, which contradicts the sentence.
- **Claim** (P451-8, C4-false-comment, 11377-11381): Says cancel delivery will land in Phase 3.
  - Evidence: Delivery already exists: kai_check_cancel_yield_point (11923) is called from the lookups and from kai_sched_park.
  - Defence: Delivery exists through kai_check_cancel_yield_point, so the Phase 3 future tense is stale.
- **Claim** (P451-9, C4-false-comment, 11552-11554): Says trap-exit semantics are queued for post-MVP.
  - Evidence: trap_exit delivery is implemented at 11584-11599 and set by kai_default_spawn_set_trap_exit.
  - Defence: trap_exit delivery is implemented just below. Keep the fact that propagation happens on both DONE and CANCELLED.
- **Claim** (P451-5, G1-dead, 11792-11821): kai_evidence_push and kai_evidence_push_with_jmp are unreferenced.
  - Evidence: grep -w: only the definitions at 11796 and 11811; no stage0 or stage1 emitter names kai_evidence_*.
  - Defence: Neither push function is named anywhere that binds stage0/runtime.h. kai_evidence_pop is still used by the cancel dispatch and is outside this range.
- **Claim** (P451-11, C4-false-comment, 11835-11841): Orphaned doc for the evidence lookup, sitting above the KaiRtEvCancel mirror struct.
  - Evidence: The next declaration after it is the 'Issue #682' comment and struct KaiRtEvCancel; kai_evidence_lookup is at 11945.
  - Defence: The doc is detached from kai_evidence_lookup by the KaiRtEvCancel struct. That function is itself dead (P451-4), so the doc has no live target.
- **Claim** (P451-4, G1-dead, 11945-12046): Evidence lookup and require family (lookup, lookup_node, require, require_reachable, lookup_node_by_id) is unreferenced.
  - Evidence: grep -w in stage0/runtime.h shows only the definitions; zero hits in stage0/emit.c and stage1/compiler.kai. effect_runtime_test.c and stage2 builds bind to stage2/runtime.h.
  - Defence: No caller in stage0, emit.c or compiler.kai. The effect runtime test compiles with -I . and binds stage2/runtime.h. kai_check_cancel_yield_point stays because sched_park uses it. The trap-exit bypass helper becomes unused.
- **Second judge** (remove, net 720, risk medium): Delete only 10913-10956, 11050-11156, 11161-11628 and 11675-11775, plus the orphaned trampoline forward declaration. Keep 10957-11049 and 11629-11674: dead reactor and evidence code outside the claim still calls them, so cutting the claimed 11161-11775 does not compile. The trimmed header passes a syntax check. Strip comment labels in place (no line saving) and fix the 2-versus-3 self-pipe comment.
- **Second judge** (remove, net 730, risk medium): Dead code is real, but the claimed ranges are wrong. Keep 11629-11674 (kai_fiber_has_trap_exit_link and kai_check_trap_exit_cancel_bypass): the cancel yield point and evidence lookup call them. Delete 10918-10956 (with the pragma push), 11050-11159 (with the pop), 11161-11628 and 11675-11775, plus the leftover forward declarations. That variant syntax-checks on macOS. Comment fixes (labels, duplicate pfds sizing note) save only a few lines, so the claimed 912 is inflated.
- **Second judge** (remove, net 775, risk medium): Only the three code claims hold. Delete kai_fiber_init_ctx (10913-10956, but keep the pragma push at 10918-10921, whose pop at 11157 still covers the code between), kai_fiber_trampoline (11050-11156) and the Spawn/Cancel/Link/Monitor handlers (11161-11775): about 762 lines. Also remove the three calls to kai_check_trap_exit_cancel_bypass (11950, 11972, 12039) with their if blocks, and the orphaned forward declarations near 10894-10911. With those calls removed the header compiles clean. The label stripping and the two stale comments save about nothing, so 912 is overstated.

## `stage0/runtime_llvm.c`

### 208-285  net 78, risk medium, dead-code
- **Claim** (P451-16, G1-dead, 208-285): Twelve kaix_bit_* wrappers have no producer. They duplicate the kaix_core_bit_* bodies later in the file.
  - Evidence: git-tracked search: the only hits are the definitions and the generated runtime_llvm_decls.h. Native lowering emits raw bit instructions (kir_lower_calls.kai lower_bit_op_raw) and boxed values use kaix_core_bit_*. No kai_bit_* prim is planted for nprim_runtime_sym. Regenerate the decls header.
  - Copy that stays: stage0/runtime_llvm.c:1435
  - Defence: Checked the dynamic kai_ to kaix_ mapping (nprim_runtime_sym, kir_kaix_symbol): no kai_bit_* prim or callee string exists. Raw lowering emits instructions and boxed calls use kaix_core_bit_*. Regenerate the decls header.
- **Second judge** (remove, net 78, risk low): No kaix_bit_* (non-core) name appears outside its definition and the generated decls header, including at tag v0.210.2. Emitters build kaix_core_bit_*. Regenerate runtime_llvm_decls.h.
- **Second judge** (remove, net 78, risk low): Native lowering emits kaix_core_bit_* or raw ops. No kai_bit_* string exists for nprim_runtime_sym to rename to kaix_bit_*. Release tags checked from v0.130 to v0.210.2 mention kaix_bit only in a comment, and the seed stage2.c grep found none. stage2/runtime/runtime_llvm_decls.h is generated from this file and gated, so regenerate it (it drops more lines, not counted here). Also fix the kir_lower_raw.kai:87 comment.
- **Second judge** (remove, net 153, risk medium): The twelve kaix_bit_* bodies behave like kaix_core_bit_* (same operators and decrefs). The native path calls kaix_core_<name>. Commit 1260e096e deliberately restored them because the emitter derives kaix_<x> from any kai_<x> callee, but no kai_bit_* runtime function, literal or extern exists in stage2/compiler, stdlib or tools/kai, and a stage2 Makefile check rejects kai_bit_ in emitted C. Count: 78 source lines plus 12 prototypes and 63 body lines in the tracked generated runtime_llvm_decls.h, which must be regenerated.

### 296-302  net 7, risk low, dead-code
- **Claim** (P451-17, G1-dead, 296-302): kaix_to_bool, kaix_to_real and kaix_to_str_data are never emitted.
  - Evidence: No hits outside the definitions and the generated decls. The only kaix_to_* strings in stage2/compiler are kaix_to_int and kaix_to_char, and no 'kaix_to_' prefix is concatenated.
  - Defence: No kai_to_bool, kai_to_real or kai_to_str_data string feeds the kaix_ mapping, and no other tracked C file calls them. Line 303 (kaix_to_char) stays.
- **Second judge** (remove, net 7, risk low): kaix_to_bool, kaix_to_real and kaix_to_str_data have no emitter at HEAD or v0.210.2, and no kai_-to-kaix_ mapping produces them. Regenerate the decls header.

### 320-321  net 2, risk low, dead-code
- **Claim** (P451-18, G1-dead, 320-321): kaix_string_concat and kaix_to_string are never emitted.
  - Evidence: String concat goes through kai_core_string_concat (kir_syms.kai KpStringConcat -> kaix_core_string_concat). No kai_to_string KCall exists for the native path; stage1 emits kai_to_string directly in C.
  - Defence: No kai_string_concat or kai_to_string prim or callee string in stage2; concat uses kai_core_string_concat.
- **Second judge** (remove, net 2, risk low): kaix_string_concat and kaix_to_string are not emitted. The lowering plants kai_core_string_concat, not kai_string_concat. Regenerate the decls header.

### 719-747  net 29, risk low, dead-code
- **Claim** (P451-19, G1-dead, 719-747): kaix_is_variant, kaix_is_variant_tag and kaix_variant_tag_of are not called: both backends read variant_tag inline.
  - Evidence: nemit_tagof is an inline header load ('no shim'), and kc_tag_of emits ((int32_t)(x)->variant_tag). Remaining hits are comments (llvm_codegen.h:435-436, kir_lower_stmts.kai:478, a baseline file, an example header). Their doc comments claim the emitter uses them.
  - Defence: git grep -w for all three, including kaix_is_variant_tag, finds only comments and the generated decls. The tag read is inline (nemit_tag_read). Update the comment in llvm_codegen.h.
- **Claim** (X-legacy-10, L1-legacy, 719-726): String-comparing kaix_is_variant, described as a legacy fallback discriminator for emit paths that no longer exist.
  - Evidence: git grep -w kaix_is_variant finds only this definition, a comment at line 733 and the generated declarations in stage2/runtime/runtime_llvm_decls.h (lines 478 and 971). No emitter string names it; the native backend uses kaix_is_variant_tag. stage0 is frozen, and runtime_llvm_decls.h must be regenerated.
  - Defence: Searched the whole tree with -w and searched emitter strings for built names: the compiler emits kaix_is_variant_tag, kaix_is_nil and kaix_is_cons, never kaix_is_variant. The only other hits are the generated runtime_llvm_decls.h and old lane docs. kaix_* is not a public API. Regenerate the decls header with tools/gen-runtime-decls.py and fix the comment at lines 728-734 that mentions it. The file lives in stage0 but is the current native runtime shim.
- **Second judge** (remove, net 29, risk low): Only comments mention kaix_is_variant, kaix_is_variant_tag and kaix_variant_tag_of, at HEAD and v0.210.2. Fix the stale note in llvm_codegen.h and regenerate the decls header.

### 787-807  net 21, risk low, dead-code
- **Claim** (P451-20, G1-dead, 787-807): kaix_variant_arg_i64 and kaix_variant_arg_f64 are superseded by inline slot reads.
  - Evidence: nemit_proj_slot calls nemit_slot_read_i64 and nemit_slot_read_real. Only comments mention them (emit_native_term.kai:763, runtime_llvm.c:1154).
  - Defence: Only comments mention them. The emitted string is the unsuffixed kaix_variant_arg and no suffix is concatenated.
- **Second judge** (remove, net 21, risk low): kaix_variant_arg_i64 and _f64 are named only in comments; the native emitter reads the slot inline. Regenerate the decls header.

### 827-833  net 6, risk low, dead-code
- **Claim** (P451-21, G1-dead, 827-833): kaix_match_panic is never emitted and is identical to kaix_core_panic just below.
  - Evidence: Only the definition, the decls header and a comment at line 1463. KpPanic maps to kai_core_panic.
  - Defence: No kai_match_panic or kaix_match_panic string; panic maps to kai_core_panic. The comment at line 1463 must be updated.
- **Second judge** (remove, net 6, risk low): kaix_match_panic has no emitter and has the same body as kaix_core_panic. One comment line near 1463 mentions it and needs rewording; regenerate the decls header.

### 837-840  net 4, risk low, dead-code
- **Claim** (P451-22, G1-dead, 837-840): kaix_incref is never emitted.
  - Evidence: No emitter string and no kai_incref KCall; the native path uses kaix_internal_dup and the kaix_incref_if_* helpers.
  - Defence: The nprim_runtime_sym doc mentions incref, but kir_syms has no kai_incref prim. The only 'kai_incref(' string is C text in emit_reuse, which does not go through the kaix_ mapping.
- **Second judge** (remove, net 4, risk low): kaix_incref is not emitted: lowering uses kaix_incref_if_shared and kaix_incref_if_token_null, and no KCall plants kai_incref. Regenerate the decls header.

### 859-863  net 5, risk low, dead-code
- **Claim** (P451-23, G1-dead, 859-863): kaix_arena_alloc is never emitted.
  - Evidence: Only the definition and the generated decls. Region constructors use kaix_arena_cons, variant and record_* variants.
  - Defence: No producer of kaix_arena_alloc or kai_arena_alloc as a prim; region constructors use other symbols.
- **Second judge** (remove, net 5, risk low): kaix_arena_alloc has no emitter; the region forwarders that are used are arena_cons, record and variant. Regenerate the decls header.

### 865-865  net 1, risk low, dead-code
- **Claim** (P451-24, G1-dead, 865-865): kaix_arena_record (the unsuffixed form) is never emitted.
  - Evidence: Emitter strings are kaix_arena_record_p, _s and _w4. The only other hit is a comment at emit_native_ops_cons.kai:843.
  - Defence: Emitters name only the _p, _s and _w4 forms; the unsuffixed form appears only in a comment.
- **Second judge** (remove, net 1, risk low): No emitter (KIR C, native, or tag v0.210.2) names kaix_arena_record; only the _p, _s and _w4 forms are used. Regenerate runtime_llvm_decls.h (checked by test-runtime-decls). This runtime file is the live native runtime despite sitting under stage0/.

### 917-917  net 1, risk low, dead-code
- **Claim** (P451-25, G1-dead, 917-917): kaix_cons_head is never emitted.
  - Evidence: Only the definition and the decls header; no kai_cons_head prim or kaix_cons_head string exists.
  - Defence: No kai_cons_head or kaix_cons_head string anywhere in the compiler, tools or C.
- **Second judge** (remove, net 1, risk low): No emitter or lowering names kaix_cons_head or kai_cons_head; no hit in stage1, tools or Makefiles. Regenerate the decls header.

### 920-927  net 8, risk low, dead-code
- **Claim** (P454-2, G1-dead, 920-927): The kaix_reuse_or_alloc_cons forwarder and its comment are unused; the emitters use kaix_cons_reuse_move.
  - Evidence: git grep -w finds it only in runtime_llvm_decls.h (generated) and a comment in tools/native-parity-baseline.txt. kir_c_ops_cons.kai:215 and emit_native_ops_cons.kai:790 emit kaix_cons_reuse_move.
  - Defence: No planted kai_reuse_or_alloc_cons prim and no kaix_ string; both emitters use kaix_cons_reuse_move. Other mentions are comments, fixtures describing the kai_ helper, and the generated header. The installed 0.210.2 kaic2 does not contain the name, so booting from it does not need it. Regenerate runtime_llvm_decls.h.
- **Second judge** (remove, net 8, risk low): kaix_reuse_or_alloc_cons (lines 920-927) has no emitter; cons reuse goes through kaix_cons_reuse_move. Only docs and baseline comments mention it. Regenerate the decls header.

### 970-978  net 5, risk low, dead-code
- **Claim** (P454-3, G1-dead, 970-978): The boxed-fields kaix_reuse_or_alloc_record is unused; only the _s form is emitted.
  - Evidence: kir_c_ops_cons.kai:236 and emit_native_ops_cons.kai:834 emit only kaix_reuse_or_alloc_record_s. The bare name appears only in comments and the generated decls header.
  - Defence: Only kaix_reuse_or_alloc_record_s is emitted (kir_c_ops_cons.kai:236, emit_native_ops_cons.kai:834, installed kaic2 strings). The bare name is only in comments, the parity baseline comment and the generated header. Keep or reword the lead comment at 970-973 for the _s form if wanted.
- **Second judge** (remove, net 5, risk low): The boxed-fields wrapper (974-978) is unused; emitters use only _record_s. The comment at 970-973 also introduces the surviving _s form, so keep and reword it: 5 lines, not 9.

### 984-1032  net 43, risk low, dead-code
- **Claim** (P454-4, G1-dead, 984-1032): The boxed-args kaix_reuse_or_alloc_variant and kaix_variant_reuse_at, each with its own stack/heap slot bridge, are no longer emitted.
  - Evidence: The emitters use kaix_variant_reuse_at_k (kir_c_ops_cons.kai:185) and kaix_variant_reuse_at_i64 (emit_native_ops_cons.kai:450). The bare names occur only in doc strings, comments, a negative grep at stage2/Makefile:8881 and the generated header.
  - Defence: Emitters and installed kaic2 use kaix_variant_reuse_at_k / _i64 (defined separately, not calling these). No string-built or planted name reaches the boxed forms. The Makefile:8881 grep is a negative match that still works without them. The invariant in the move-semantics comment (no child decref) is worth moving to the surviving _i64/_k.
- **Claim** (X-dups-runtime-15, X1-duplicate, 990-999): kaix_reuse_or_alloc_variant repeats the same slot bridge.
  - Evidence: 990-997 matches 610-617. Only the constructor called afterwards differs.
  - Copy that stays: stage0/runtime_llvm.c:610
  - Defence: Identical bridge; only the final constructor differs. The same helper as in 14 serves it.
- **Claim** (X-dups-runtime-16, X1-duplicate, 1021-1030): kaix_variant_reuse_at repeats the same slot bridge.
  - Evidence: 1021-1028 matches 610-617.
  - Copy that stays: stage0/runtime_llvm.c:610
  - Defence: Identical bridge before kai_variant_reuse_at. The move-semantics note in the comment concerns the constructor called, not the slot filling.
- **Second judge** (remove, net 43, risk low): Neither boxed-args reuse function is emitted, only kaix_variant_reuse_at_i64 and the _k and _move_k forms; Makefile:8881 matches by substring. The move-semantics rationale must be moved to the i64 twin, and the comment near line 1048 reworded.

### 1110-1118  net 8, risk low, dead-code
- **Claim** (P454-5, G1-dead, 1110-1118): The kaix_variant_arg_borrow shim was replaced by an inline GEP and load.
  - Evidence: emit_native_fn.kai:20-25 says a KProjBorrow used to route through this shim and is now a static getelementptr plus load. No code string names it.
  - Defence: Only comments name kaix_variant_arg_borrow (emit_native_fn.kai:22 says it was replaced by an inline load; kir.kai:286; stage2/Makefile:8932). No code string or installed-compiler string.
- **Second judge** (remove, net 8, risk low): kaix_variant_arg_borrow is not emitted; the native backend loads the slot inline. Remaining mentions are comments, some of which should be updated.

### 1119-1149  net 28, risk low, dead-code
- **Claim** (P454-6, G1-dead, 1119-1149): Dead cluster: kaix_variant_at_argv (boxed) has no caller, and kaix_variant_at is called only by it.
  - Evidence: The emitters use kaix_variant_at_argv_i64 (kir_c_fx_trmc.kai:240) and kaix_variant_at_argv_k (kir_c_ops_cons.kai:221). The only outside mention of kaix_variant_at is the negative grep at stage2/Makefile:8881.
  - Defence: kaix_variant_at is called only by kaix_variant_at_argv (line 1147), which nothing references; emitters use kaix_variant_at_argv_i64 and _k. Other hits are comments, the CHANGELOG, the negative grep and the generated header.
- **Claim** (X-dups-runtime-17, X1-duplicate, 1127-1136): kaix_variant_at repeats the same slot bridge.
  - Evidence: 1127-1134 matches 610-617.
  - Copy that stays: stage0/runtime_llvm.c:610
  - Defence: Identical bridge before kai_variant_at. I found no difference that requires a separate copy.
- **Second judge** (remove, net 28, risk low): The only emitted form is kaix_variant_at_argv_i64. The boxed argv function has no caller and kaix_variant_at is called only by it. Comments on the i64 twins and token protocol need rewording, which uses a few lines.

### 1936-1958  net 23, risk low, dead-code
- **Claim** (P454-9, G1-dead, 1936-1958): kaix_op_discarded and kaix_handle_discard_unwind are unused. The second is also a byte-for-byte copy of the body of kaix_op_discard (lines 1780-1784).
  - Evidence: git grep -w finds only the definitions, the generated header and a comment at line 1836. The discard path goes through kaix_op_finish, which calls kaix_op_discard. Restored by 1260e096e, although no kai_ counterpart exists to derive them from.
  - Defence: No kai_op_discarded or kai_handle_discard_unwind exists, so the prefix-derivation policy of 1260e096e cannot reach them. Only the definitions, the generated header and a comment at 1836. The discard path is kaix_op_finish -> kaix_op_discard.
- **Second judge** (remove, net 23, risk low): kaix_op_discarded and kaix_handle_discard_unwind are not emitted or called anywhere. The only other mention is a comment near line 1836 to update. kaix_op_discard is a separate function and stays.

### 2711-2720  net 8, risk low, dead-code
- **Claim** (P454-10, G1-dead, 2711-2720): kaix_head_tag and kaix_lookup_impl are unused, and the comment saying the emitted __proto_ dispatch shim uses them is false.
  - Evidence: Native dispatch calls kaix_proto_dispatchN, whose kaix_proto_resolve calls kai_head_tag and kai_lookup_impl directly. emit_c_shims.kai:758-759 prints the kai_ names, not kaix_.
  - Defence: emit_c_shims prints kai_head_tag and kai_lookup_impl, and native goes through kaix_proto_dispatchN, which calls the kai_ functions. No kaix_ reference outside the generated header. kaix_panic_no_impl follows and stays, so a short comment may remain.
- **Second judge** (remove, net 9, risk low): Dispatch is emitted as kaix_proto_dispatchN, which calls the kai_ functions directly. C shims use kai_head_tag and kai_lookup_impl, not the kaix_ forms. The false comment goes with them.

### 2797-2800  net 4, risk low, dead-code
- **Claim** (P454-11, G1-dead, 2797-2800): kaix_field_addr is unused and identical to kaix_variant_slot_addr (lines 2821-2823).
  - Evidence: The emitters call kaix_variant_slot_addr (kir_c_fx_trmc.kai:257, emit_native_trmc.kai:278) and kaix_cons_tail_addr; no reference to field_addr in either spelling.
  - Defence: No reference in either spelling besides comments and the generated header; emitters use kaix_variant_slot_addr and kaix_cons_tail_addr.
- **Second judge** (remove, net 4, risk low): kaix_field_addr is not emitted; TRMC uses kaix_variant_slot_addr (same body) and kaix_cons_tail_addr. The block comment that names kaix_field_addr must be retargeted.
