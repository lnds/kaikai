# dup: stdlib

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stdlib/actor.kai`

### 38-56  net 15, risk low, duplicate-logic
- **Claim** (P463-4, X1-duplicate, 38-56): with_mailbox repeats the whole Actor handler block of with_mailbox_policy. It can be with_mailbox_policy(Unbounded, body).
  - Evidence: Lines 40-55 and 71-86 are identical. The only difference is mailbox_alloc() versus the Unbounded arm, which calls mailbox_alloc(). Canonical copy: with_mailbox_policy.
  - Defence: Defence failed. I copied the stdlib to scratch, replaced the body with with_mailbox_policy(Unbounded, body), and ran a spawn/ping/pong program with KAI_STDLIB on native and C; both printed pong. A tree grep shows no compiler dependency on the with_mailbox body, only comments. The actor fixture suite was not run.
- **Claim** (X-dups-tools-1, X1-duplicate, 39-55): with_mailbox repeats with_mailbox_policy. Its body can be `with_mailbox_policy(Unbounded, body)`.
  - Evidence: Lines 40-55 and 71-86 are identical. The policy version's Unbounded arm calls mailbox_alloc(), the same allocator as line 39. No new pub symbol is needed; public names and signatures stay. A grep of stage2/compiler found these names only in core_refs tables and hint text for the spawn pair, so check row inference after the change.
  - Copy that stays: stdlib/actor.kai:66
  - Defence: No reason found to keep two bodies. A scratch copy of the installed stdlib (identical sources) with with_mailbox delegating to with_mailbox_policy(Unbounded, body) ran correctly on native and C. Signature and name are unchanged. Compiler name matching (known_fns) covers only the spawn pair.
- **Second judge** (remove, net 15, risk low): with_mailbox is with_mailbox_policy(Unbounded, body): same alloc, same handler. The forward was tested on a stdlib copy with the installed kai and ran.

### 108-130  net 19, risk low, duplicate-logic
- **Claim** (P463-5, X1-duplicate, 108-130): spawn_actor repeats spawn_actor_policy (unowned alloc, fiber spawn, handler block). It can be spawn_actor_policy(Unbounded, body).
  - Evidence: Lines 110-129 and 148-167 are identical, and the Unbounded arm calls mailbox_alloc_unowned(), as spawn_actor does. The compiler refers to both names (core_refs.kai:226-227), so both stay as pub.
  - Defence: The same patched-stdlib run compiles and works with spawn_actor forwarding to spawn_actor_policy, on native and C. The compiler matches both names at user call sites (core_refs.kai, spawn_row.kai), so both stay pub. That check does not depend on the body. The actor fixture suite was not run.
- **Claim** (X-dups-tools-2, X1-duplicate, 109-129): spawn_actor repeats spawn_actor_policy with the Unbounded policy. It can be `spawn_actor_policy(Unbounded, body)`.
  - Evidence: Lines 110-129 equal 148-167. Line 145 maps Unbounded to mailbox_alloc_unowned(), as line 109 does. core_refs.kai:226-227 references both names, which remain.
  - Copy that stays: stdlib/actor.kai:138
  - Defence: spawn_actor delegating to spawn_actor_policy(Unbounded, body) compiled and ran on native and C. Both names stay in known_fns, so the Pid-return allow-list and the spawn-row exemption still apply. Commit d2d11e47e (no Pid-returning helper) is the trap: the delegate must be the allow-listed public name.
- **Second judge** (remove, net 19, risk low): spawn_actor forwards to spawn_actor_policy(Unbounded, body). Both are known_fns, so both are exempt from the Pid escape check. Compiled and ran on a stdlib copy.

### 149-163  net 9, risk low, duplicate-logic
- **Claim** (X-dups-tools-3, X1-duplicate, 149-163): The Actor handler clause block is written again inside spawn_actor_policy. Extract one private `run_mailbox(mb, body)` from with_mailbox_policy and call it here.
  - Evidence: The handle/with Actor[msg](mb) clauses at 149-163 match 71-85 line for line. The count is net of the new helper header. It depends on the two findings above removing the other two copies.
  - Copy that stays: stdlib/actor.kai:71
  - Defence: A private run_mailbox shared by both policy functions compiled and ran in scratch. It takes a Pid and returns the body result, so the Pid-producer allow-list does not reject it. Holds only if X-1 and X-2 land.
- **Second judge** (remove, net 9, risk low): A private run_mailbox(mb, body) can serve both policy functions. It type-checks and runs, including a BlockSender bounded mailbox, on native and C. Count is after the helper.

## `stdlib/collections/hashmap.kai`

### 297-306  net 10, risk low, duplicate-logic
- **Claim** (P463-10, X1-duplicate, 297-306): hm_collect is a byte-for-byte copy of from_loop apart from the name.
  - Evidence: Compare 263-269 with 299-305: both match the list, put(acc, p.fst, p.snd), then recurse. Keep from_loop; map and filter call it instead.
  - Copy that stays: stdlib/collections/hashmap.kai:263
  - Defence: hm_collect and from_loop are identical private functions in the same module. A scratch stdlib using from_loop in map and filter compiles and runs on native and C. The duplicate-key note in the hm_collect comment is already on the from_loop comment.
- **Claim** (X-identical-kai-70, X1-duplicate, 297-305): hm_collect is from_loop
  - Evidence: Same file, both private; callers at :314 and :350 can use from_loop.
  - Copy that stays: stdlib/collections/hashmap.kai:263
  - Defence: Private, same signature and body as from_loop; only callers are lines 314 and 350; no tool or table names it.
- **Second judge** (remove, net 10, risk low): hm_collect is identical to the private from_loop in the same file. Output matched the baseline after the swap.

## `stdlib/collections/hashset.kai`

### 93-101  net 9, risk low, duplicate-logic
- **Claim** (P463-11, X1-duplicate, 93-101): from_loop and add_all are the same loop (add each element into acc) with the parameters swapped.
  - Evidence: Compare 94-100 with 112-118. Keep add_all; from can call add_all(s, xs).
  - Copy that stays: stdlib/collections/hashset.kai:112
  - Defence: Same loop with the parameters swapped, both private. A scratch stdlib with from calling add_all(s, xs) compiles and gives the right size on native and C. Update the 'Shared helper for union' comment.
- **Second judge** (remove, net 9, risk low): from_loop is add_all with the parameters swapped, both private, with the same insertion order. Output matched the baseline. The add_all comment should stop saying it serves only union.

## `stdlib/collections/map.kai`

### 350-365  net 16, risk low, duplicate-logic
- **Claim** (P463-14, X1-duplicate, 350-365): pairs_eq_loop hand-rolls list equality over pairs, which the existing Eq impls for [t] and Pair already provide. eq(to_pairs(a), to_pairs(b)) should do.
  - Evidence: stdlib/protocols.kai:228 has impl Eq for [t] and :259 has impl Eq for Pair[a, b]. Not compiled with the replacement, so generic dispatch inside an impl body needs checking.
  - Copy that stays: stdlib/protocols.kai:228
  - Defence: I compiled the replacement in a scratch stdlib: eq(to_pairs(a), to_pairs(b)) inside the impl works on native and C, including a custom non-structural element Eq and different insertion orders. git log shows the helper arrived with the content-equality fix (f708ab342), with no stated reason to avoid the list impl. Keep the comment above it about walking in order.
- **Second judge** (remove, net 16, risk low): eq(to_pairs(a), to_pairs(b)) resolves through the list and Pair Eq impls. Results matched the baseline on native and C, including a value type with a custom Eq and empty maps.

## `stdlib/collections/set.kai`

### 186-195  net 10, risk low, duplicate-logic
- **Claim** (P463-15, X1-duplicate, 186-195): elems_eq_loop re-implements list equality. eq(map.keys(s.index), map.keys(t.index)) should do.
  - Evidence: stdlib/protocols.kai:228 has impl Eq for [t] with the same element-wise eq. Not compiled with the replacement.
  - Copy that stays: stdlib/protocols.kai:228
  - Defence: The same scratch stdlib with eq(map.keys(s.index), map.keys(t.index)) compiles and gives correct results on native and C. Set equality across insertion orders is preserved.
- **Second judge** (remove, net 11, risk low): elems_eq_loop is list_eq_loop. eq on the key lists matched the baseline on native and C.

## `stdlib/core/option.kai`

### 58-63  net 4, risk low, duplicate-logic
- **Claim** (P466-1, X1-duplicate, 58-63): `and_then` has the same signature and body as `flat_map` (lines 33-39). One could be a one-line forward to the other.
  - Evidence: Both are `match o { None -> None; Some(x) -> f(x) }` over `(Option[a], (a) -> Option[b] / ef)`. Both are public and `||` uses flat_map, so both names must stay.
  - Copy that stays: stdlib/core/option.kai:34
  - Defence: Signature and body are identical to flat_map in the same module. A scratch copy of the clone stdlib (KAI_STDLIB) with `= flat_map(o, f)` passed the 33/33 option tests and a qualified and bare call. Same module, so no import cycle. Both public names and both #[doc] stay. Grep of the compiler and stage0 found only name strings (lint, pipe desugar), nothing that depends on the body. Net 4 after the two-line forward.
- **Second judge** (remove, net 4, risk low): Option and_then has the same signature and body as flat_map. A one-line forward compiled and gave the same output. Both pub names and docs stay.

## `stdlib/core/result.kai`

### 35-40  net 4, risk low, duplicate-logic
- **Claim** (P466-2, X1-duplicate, 35-40): `and_then` repeats the body and signature of `flat_map` (lines 43-48).
  - Evidence: Both are `match r { Ok(x) -> f(x); Err(e) -> Err(e) }`. Public names stay; only the body is duplicated.
  - Copy that stays: stdlib/core/result.kai:43
  - Defence: Same as P466-1. In the scratch copy, `and_then ... = flat_map(r, f)` passed the 26/26 result tests and a user call. Name, signature and doc are unchanged.
- **Second judge** (remove, net 4, risk low): Result and_then has the same body as flat_map. A one-line forward compiled and gave the same output.

## `stdlib/core/string.kai`

### 259-282  net 24, risk low, duplicate-logic
- **Claim** (P466-14, X1-duplicate, 259-282): string_encode_cp is a hand-written UTF-8 encoder that duplicates char_to_string. from_chars can map each Char through char_to_string.
  - Evidence: char.kai:126 declares char_to_string -> kai_core_char_to_string, whose kai_utf8_encode (core_basic.h:206-228) has the same 1-4 byte branches. Its only divergence, surrogates to U+FFFD, is unreachable because int_to_char panics on surrogates. The comment justifying the separate encoder is false (P466-13). The only caller is string_from_chars_loop (line 285).
  - Copy that stays: stdlib/core/char.kai:126
  - Defence: Byte-identical to char_to_string for 0, 9, 10, 127, 128, 233, 2047, 2048, 65535, 65536 and 0x10FFFF (run on the native backend; the C backend shares the same runtime function, not run). Surrogates are rejected both by int_to_char (panic) and by the literal '\u{D800}' (compile error). kaix_core_char_to_string exists for LLVM. A scratch stdlib with the encoder removed passed the 32/32 string tests. The only caller is line 285. The encoder existed because Show[Char] used to truncate, which ff73d0097 fixed.
- **Second judge** (remove, net 29, risk low): list.map(cs, char_to_string) produces the same bytes: identical output at all UTF-8 width boundaries, including 0 and 0x10FFFF, on native and C. int_to_char rejects non-scalars. string_encode_cp has no other user.

## `stdlib/crypto/mac.kai`

### 29-40  net 10, risk low, duplicate-logic
- **Claim** (P466-25, X1-duplicate, 29-40): mac_byte_len and mac_byte_len_loop reimplement list_length, and mac_zeros_loop reimplements list.repeat. The header also claims they mirror hash.kai privates that do not exist.
  - Evidence: core/list provides list_length (list.kai:1089) and `repeat(x, n)` (list.kai:153). hash.kai has no length or pad helper over [Int]. The uses are lines 45, 49 and 70.
  - Copy that stays: stdlib/core/list.kai:153
  - Defence: core list_length and list.repeat(x, n) do the same work without a new import. A scratch stdlib using `list_length(key)` and `list.repeat(0, block_size - n)` reproduced the crypto_hash_basic expected output exactly, and that fixture exercises HMAC. All uses are private to mac.kai (lines 45, 49, 70), the padding is bounded by the block size, and hash.kai has no matching [Int] helpers.
- **Second judge** (remove, net 10, risk low): list_length and list.repeat(0, n) replace the private helpers; n is positive and bounded by the block size. HMAC output matched the baseline. The 'mirror hash.kai privates' header goes with them.

## `stdlib/decimal.kai`

### 430-440  net 11, risk low, duplicate-logic
- **Claim** (P469-6, X1-duplicate, 430-440): dec_find_dot hand-rolls a search for '.' that string.index_of already provides. db_find_dot in decimal_big.kai is a second copy.
  - Evidence: stdlib/core/string.kai:546 index_of(s, needle) returns the byte offset, which pairs with string_slice. The sign at position 0 is never '.', so searching from the start gives the same result.
  - Defence: The only caller is line 350. string.string_find(s, ".") returns the same byte offset or -1, so the call site keeps its shape. A leading sign is never '.'. A scratch run gave offsets 0, 1, 2, -1 and 1 for '.5', '+.5', '-1.5', '5' and '1.2.3'. It is a core module (decimal.kai already uses string.pad_left), so there is no import cycle.
- **Second judge** (remove, net 12, risk low): string_find(s, ".") is byte-indexed like char_at and returns -1 when absent. The skipped prefix is only a sign, so starting at 0 is equivalent. Parse results matched, including malformed and non-ASCII input.

## `stdlib/decimal_big.kai`

### 238-247  net 10, risk low, duplicate-logic
- **Claim** (P469-7, X1-duplicate, 238-247): db_find_dot duplicates dec_find_dot (decimal.kai:430-440) and string.index_of.
  - Evidence: Same left-to-right walk returning -1 when absent. string.index_of is at stdlib/core/string.kai:546.
  - Copy that stays: stdlib/core/string.kai:546
  - Defence: The only caller is line 198. string.string_find has the same -1-when-absent contract and byte offset. decimal_big already uses the string module, and rg shows no other reference to db_find_dot.
- **Second judge** (remove, net 11, risk low): db_find_dot has the same equivalence with string_find as the decimal copy. decimal_big parse results matched the baseline.

## `stdlib/encoding/json_bind.kai`

### 166-189  net 9, risk low, duplicate-logic
- **Claim** (P469-15, X1-duplicate, 166-189): The four json_bind_opt_string/int/real/bool functions repeat the body that the generic json_bind_opt already has.
  - Evidence: Each is 'match v { JNull -> Ok(None); _ -> json_bind_some(leaf(v, path)) }', equal to json_bind_opt (lines 275-282) with the leaf reader as f. The names must stay because stage2/compiler/json_derive.kai:474-477 emits them.
  - Copy that stays: stdlib/encoding/json_bind.kai:275
  - Defence: The public names must stay, since json_derive.kai:474-477 emits them and tests/stdlib/json_test.kai calls them. Each body can delegate to json_bind_opt; a scratch wrapper gave identical results for null and string. The cost is one indirect call through __deep_apply2, a thin kai_deep_apply wrapper.
- **Second judge** (remove, net 10, risk low): Each typed optional reader is json_bind_opt with its leaf reader. The pub names that derive emits remain as forwards. Ok, None and error results matched. The only change is an extra __deep_apply2 indirect call.

### 223-226  net 4, risk low, duplicate-logic
- **Claim** (P469-13, X1-duplicate, 223-226): json_bind_reverse reimplements the builtin list_reverse.
  - Evidence: list_reverse is in tools/kai-builtins.txt:20 and json.kai, json_lex.kai, base64.kai and hex.kai call it without importing anything for it. Callers of the copy are lines 216 and 312.
  - Copy that stays: stdlib/core/list.kai:1095
  - Defence: list_reverse is a builtin (tools/kai-builtins.txt) with the same result on a cons list. A scratch program importing only encoding.json_bind resolved it. The file's note about reduced core loads concerns result.kai, not builtins. Callers are lines 216 and 312.
- **Second judge** (remove, net 5, risk low): json_bind_reverse(acc, []) equals the builtin list_reverse(acc). It is private with two call sites, and it compiled and ran.

### 260-263  net 4, risk low, duplicate-logic
- **Claim** (P469-14, X1-duplicate, 260-263): json_bind_len reimplements the builtin list_length.
  - Evidence: list_length is in tools/kai-builtins.txt:18 (kai_core_list_length). The only caller is line 252.
  - Copy that stays: stdlib/core/list.kai:1089
  - Defence: list_length is a builtin that walks the cons cells the same way. The only caller is line 252. It resolved in a program importing only json_bind.
- **Second judge** (remove, net 5, risk low): json_bind_len(items, 0) equals list_length(items). It is private with one call site.

## `stdlib/math/complex.kai`

### 75-103  net 10, risk low, duplicate-logic
- **Claim** (P472-5, X1-duplicate, 75-103): The Add, Sub, Neg, Mul and Div impls for Complex repeat the bodies of the named add, sub, neg, mul and div functions above them. The impls could delegate, as BigInt's impls do.
  - Evidence: Lines 76-77 match 47-49, 81-82 match 51-53, 86 matches 42, 90-94 match 55-60 and 98-101 match 67-70. bigint.kai lines 423-441 use the delegation form.
  - Defence: Only Add, Sub, Mul and Div can delegate. Neg must stay as written: it uses -x while named neg uses 0.0 - x, and on 0.210.2 1.0/(-z).re is -inf but 1.0/neg(z).re is inf for z = 0. A scratch copy of complex.kai with the four impls delegating (as bigint.kai does) compiled and gave correct results, including a mixed Real add. Net saving is 1+1+4+4 = 10 lines. The impls themselves are public surface and stay.
- **Second judge** (remove, net 10, risk low): Add, Sub, Mul and Div impls can delegate to the named functions, as BigInt does; output matched on native and C. Neg must stay as is: the named neg uses 0.0 - x and the impl uses -x, which differ on signed zero.

## `stdlib/net/http.kai`

### 73-85  net 10, risk low, duplicate-logic
- **Claim** (P475-5, X1-duplicate, 73-85): http_string_to_bytes_loop re-implements the byte walk that core string.bytes already does. string_to_bytes could map byte_to_int over string.bytes(s).
  - Evidence: stdlib/core/string.kai:240 `pub fn bytes(s) : [Byte] = string_to_byte_list(s)` (runtime builds it in one pass). The http version goes through char_at, which is byte-at in core_parse.h:63-83, so the values are the same. The loop is referenced only by itself and string_to_bytes.
  - Copy that stays: stdlib/core/string.kai:240
  - Defence: Ran it: http.string_to_bytes on a multibyte string equals list.map(string.bytes(s), byte_to_int). The pub string_to_bytes must stay and is tested; only the loop goes. The core string module is already reached from http.kai, so no cycle.
- **Second judge** (remove, net 10, risk low): list.map(string.bytes(s), byte_to_int) gives the same 0-255 values; the None arm of the loop is unreachable. Output matched for non-ASCII input. The pub string_to_bytes remains.

### 87-99  net 8, risk low, duplicate-logic
- **Claim** (P475-6, X1-duplicate, 87-99): http_bytes_fill plus bytes_to_string re-implement string.from_bytes, adding only an Int-to-Byte mask.
  - Evidence: stdlib/core/string.kai:301-304 `from_bytes` does array_make, fill, bytes_get_string. http's version differs only by bin.byte(bit_and(b,255)), which can be a list.map before string.from_bytes.
  - Copy that stays: stdlib/core/string.kai:301
  - Defence: Same array_make, fill and bytes_get_string shape as string.from_bytes. The 255 mask can be a list.map with bin.byte before it, at the cost of one intermediate list. The pub bytes_to_string stays.
- **Second judge** (remove, net 8, risk low): bytes_to_string can be string.from_bytes over list.map(bs, masked bin.byte), with the same unchecked byte copy. Keep the pub function. The extra intermediate list is minor, since only examples and tests call it, and http_wire_test covers the round trip.

## `stdlib/protocols.kai`

### 853-865  net 4, risk medium, duplicate-logic
- **Claim** (P475-23, X1-duplicate, 853-865): range_map_foldl repeats the body of range_step_map_foldl with step 1. The sum and product pairs already delegate to one loop.
  - Evidence: Lines 860-864 and 876-880 are identical except for `from + 1` against `from + step`. The compiler references both names (core_refs.kai), so both functions stay and only the body delegates.
  - Copy that stays: stdlib/protocols.kai:869
  - Defence: Bodies are identical apart from step 1, and both are in the same module. Both pub names stay (core_refs.kai emits them); only the body delegates. This is a fused hot loop with an extra argument after delegating, so check the perceus 1134/1180 gates.
- **Second judge** (remove, net 5, risk medium): The body equals range_step_map_foldl with step 1, with the same evaluation order. Keep the pub name and delegate, because core_refs emits it by name. It is a pipe-fusion target, so it now passes one extra argument.

## `stdlib/regexp/engine.kai`

### 149-161  net 3, risk low, duplicate-logic
- **Claim** (P478-13, X1-duplicate, 149-161): cs_missing and cs_lost are the same panic with the same message, differing only in return type.
  - Evidence: Lines 149 and 160 both panic with 'regexp: compile task found no fragment'. One generic helper would serve both.
  - Copy that stays: stdlib/regexp/engine.kai:160
  - Defence: Same panic message. A generic `fn lost[a]() : a = panic(..)` compiles and serves two result types (checked with installed kai); both are private.
- **Claim** (P478-14, C3-bloat, 156-157): Repeats the work-stack rationale already given a few lines above, and 'compile_run is the only recursive function' is false for the file as written.
  - Evidence: Lines 125-129 state 'nesting depth costs list cells, not stack frames'; nb_fill, nb_collect and rx_states_parts are also recursive.
  - Copy that stays: stdlib/regexp/engine.kai:125
  - Defence: The second sentence repeats lines 125-126 and is false, since nb_fill, nb_collect and rx_states_parts are also recursive. Keep 'The machine state after one task'.
- **Second judge** (remove, net 3, risk low): One generic cs_lost[a]() : a replaces both panics; a probe with the installed kai on the C backend accepted this form. Drop only the 'only recursive function' sentence, which is false for the file, and keep the CSt description.

### 350-378  net 11, risk low, duplicate-logic
- **Claim** (P478-16, X1-duplicate, 350-378): rx_states_show/rx_states_parts and rx_transitions_show/rx_transitions_parts hand-write map-then-concat and intersperse.
  - Evidence: core string.join(xs, sep) exists (stdlib/core/string.kai:176); each pair reduces to a list map plus join. Check that the list pipe is stack-safe on large NFAs before changing.
  - Copy that stays: stdlib/core/string.kai:176
  - Defence: string.join has the same separator semantics and needs no new import. list map is extern C (kai_core_map), so it does not add stack depth; examples/fiber-stack and regexp_test pin the dump output.
- **Second judge** (remove, net 11, risk low): list.map plus string_concat_all, and string.join with ", ", give identical output, including for empty lists. kai_core_map is iterative, so the fiber-stack show fixtures stay safe. regexp_test pins the nfa_show text.

## `stdlib/regexp/syntax.kai`

### 654-662  net 6, risk low, duplicate-logic
- **Claim** (P478-17, X1-duplicate, 654-662): ranges_show/rx_ranges_parts hand-write intersperse-with-comma and concat.
  - Evidence: Equivalent to string.join over the mapped rx_range_show (stdlib/core/string.kai:176).
  - Copy that stays: stdlib/core/string.kai:176
  - Defence: ranges_show stays pub with the same output; only the private rx_ranges_parts goes, replaced by map plus string.join with ','. Core join is iterative C.
- **Second judge** (remove, net 6, risk low): ranges_show equals string.join(list.map(rs, rx_range_show), ","), with the same output and stack-safe builtins. The pub ranges_show stays.

## `stdlib/time.kai`

### 180-243  net 18, risk low, duplicate-logic
- **Claim** (P478-36, X1-duplicate, 180-243): The seconds/nanos borrow normalisation is written four times: nanos_to_duration, instant_of_nanos, instant_add_duration and walltime_add_duration.
  - Evidence: Lines 181-187, 200-206 and 236-242 repeat lines 127-133. instant_add_duration can be instant_of_nanos(instant_to_nanos(t) + duration_to_nanos(d)); the others can build from nanos_to_duration's fields.
  - Copy that stays: stdlib/time.kai:126
  - Defence: All four borrow normalisations are arithmetically identical and in one module, with priv Instant fields accessible there. Signatures stay; the only cost is a temporary Duration allocation.
- **Claim** (X-dups-tools-6, X1-duplicate, 199-206): instant_add_duration re-implements instant_of_nanos' seconds/nanos normalisation.
  - Evidence: Lines 200-206 equal 181-187 with `total` for `ns`. The body can be `instant_of_nanos(t.secs * 1_000_000_000 + t.nanos + duration_to_nanos(d))`.
  - Copy that stays: stdlib/time.kai:180
  - Defence: Same arithmetic as instant_of_nanos in the same file. The public signature stays.
- **Second judge** (remove, net 18, risk low): All copies do the same Int arithmetic. instant_add_duration can call instant_of_nanos. instant_of_nanos and walltime_add_duration can call nanos_to_duration and rebuild the record from secs and nanos, in the same module.

## `stdlib/uuid.kai`

### 43-66  net 22, risk low, duplicate-logic
- **Claim** (P481-1, X1-duplicate, 43-66): uuid_byte_and and uuid_byte_or hand-roll bit AND/OR with div and mod; stdlib math.bits already provides bit_and and bit_or as intrinsics. The banner 'Done without bitops' and the 'generic fallback' arm, which returns b unmasked, go with them.
  - Evidence: stdlib/math/bits.kai documents bit_and and bit_or; stdlib/math/bigint*.kai already `import math.bits`. The only calls are uuid.kai:26 and :33 with constants 15/64 and 63/128. No import cycle, since bits declares no bodies.
  - Defence: The only callers are uuid.kai:26 and :33 (masks 15/63, flags 64/128), and both helpers are private. math.bits bit_and/bit_or are intrinsics with the same results on byte values. Nets the import line. examples/stdlib/uuid_basic.kai exercises v4.
- **Second judge** (remove, net 23, risk low): For bytes 0-255 and masks 15, 63, 64 and 128, the intrinsics bit_and and bit_or give identical results and need no import. The banner and the unused fallback arm go too. uuid_basic covers uuid.

### 130-144  net 12, risk medium, duplicate-logic
- **Claim** (P481-3, X1-duplicate, 130-144): uuid_hex_slice and uuid_hex_digit re-implement hex encoding. format can slice hex.encode(bs) at 8/12/16/20.
  - Evidence: hex.encode emits two lowercase digits per byte with the same alphabet. The copies differ on out-of-range input: hex.encode reduces with (v % 256 + 256) % 256, while uuid_hex_slice can pass a negative index to string_slice.
  - Copy that stays: stdlib/encoding/hex.kai:23
  - Defence: Private helpers with one caller, format. hex.encode gives identical output for 0..255. Out-of-range bytes would change (today a malformed string, then mod 256), and format is public. No test or doc relies on the malformed output.
- **Second judge** (remove, net 14, risk medium): Slicing hex.encode(bs) gives the same text for bytes 0-255 and for values above 255. For negative Ints, which are not bytes, output differs: the old code clamps to 0 and hex.encode wraps modulo 256. hex has no import cycle. Net includes the new import.

### 175-215  net 32, risk medium, duplicate-logic
- **Claim** (P481-2, X1-duplicate, 175-214): uuid_parse_bytes and uuid_hex_value re-implement hex decoding. parse can drop the dashes from the validated string and call encoding.hex.decode.
  - Evidence: uuid_hex_value (204-214) is line for line hex_char_value in encoding/hex.kai:33-43, and decode_loop there performs the same two-character walk. A third copy is json_hex_char_value in encoding/json_lex.kai:213. The canonical dash and length check must stay.
  - Copy that stays: stdlib/encoding/hex.kai:33
  - Defence: hex_char_value and decode_loop match the uuid copies. Trap for the fix: do not strip every dash (a 36-char input with 6 dashes would decode to 15 bytes). Slice the five canonical segments, or also require 16 bytes. Dashes inside a segment then fail decode as they do now.
- **Claim** (X-dups-tools-5, X1-duplicate, 204-215): uuid_hex_value is a third copy of the hex digit decoder.
  - Evidence: Body identical to hex_char_value. Used only at uuid.kai:185 and 189. The count includes one added import line.
  - Copy that stays: stdlib/encoding/hex.kai:34
  - Defence: Body is identical. Scratch uuid.kai importing encoding.hex compiled and uuid.is_valid accepted a mixed-case UUID, with a user fn named encode present. Depends on the same pub(pkg) change as X-4.
- **Claim** (X-identical-kai-2, X1-duplicate, 204-214): uuid_hex_value copies hex_char_value
  - Evidence: Identical bodies; needs the hex helper exported or moved.
  - Copy that stays: stdlib/encoding/hex.kai:33
  - Defence: Identical to hex_char_value. Written self-contained in cf20a0d8; no constraint found. Needs a pub(pkg) export and a new uuid to encoding.hex import. No string or tool references.
- **Second judge** (remove, net 36, risk medium): Same digit decoding as hex.decode. Slice at the fixed offsets (0,8), (9,4), (14,4), (19,4), (24,12), then decode. Do not strip every dash: extra dashes would then decode to fewer than 16 bytes and return Some.
