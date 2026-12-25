# com: stdlib

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stdlib/array.kai`

### 93-96  net 4, risk low, false-comment
- **Claim** (P463-6, C4-false-comment, 93-96): The 'Trap' comment says array_set inside a test block is a silent runtime no-op, so tests cannot be written as test blocks. This is false.
  - Evidence: With installed kai 0.210.2, a test block doing array_set then assert a[0] == 7 passes on both the native and C backends. tests/stdlib/array_test.kai:16 also mutates inside tests.
  - Defence: I appended a test block doing array_set and assert to a scratch copy of array.kai. It passes on native and C, so the no-op trap does not reproduce. git log -S shows the text dates from the module's introduction (dddeacd55).
- **Second judge** (remove, net 4, risk low): Probed with kai 0.210.2: array_set inside a test block takes effect and the assert passes.

## `stdlib/bin.kai`

### 4-29  net 20, risk low, false-comment
- **Claim** (P463-7, C4-false-comment, 4-29): The module doc lists a 'canonical-only' public surface that includes list_to_bytes, list_from_bytes_loop, list_from_bytes, option_to_bytes and option_from_bytes, which bin does not export. It omits put_uint_* and get_uint_*. It also narrates the split from the 'legacy' surface.
  - Evidence: Compiling bin.list_to_bytes fails with: module 'bin' does not export 'list_to_bytes'; available exports: byte, byte_at, int_to_bytes, bytes_to_int, write_len4, char_to_bytes, char_from_bytes, put_uint_be, put_uint_le, get_uint_be, get_uint_le.
  - Defence: The pub fn list of bin.kai has no list_* or option_* functions and does have put_uint_* and get_uint_*. The delegation sentence is true (they forward to bin_put_uint_* and bin_get_uint_* in protocols), but it needs one line at most. Keep the synopsis line, which #[doc] requires.
- **Second judge** (remove, net 23, risk low): The surface list names functions bin does not export, omits put_uint_* and get_uint_*, and narrates the split. Keep the synopsis and where the implementation lives.

## `stdlib/collections/hashmap.kai`

### 23-28  net 3, risk low, false-comment
- **Claim** (P463-8, C4-false-comment, 23-28): The doc says record keys are unsupported and that hash(key) panics even with #[derive(Hash)]. Record keys work.
  - Evidence: With kai 0.210.2, a #[derive(Eq, Hash)] record used as HashMap key gives size 2 and contains == true for two distinct keys, with no panic.
  - Defence: A #[derive(Eq, Hash)] record used as a key through a generic function works on native and C. A record WITHOUT the derive still panics ('no impl of Hash.hash for runtime head 0'). Rewrite to say keys need Hash and Eq; do not delete the constraint.
- **Second judge** (remove, net 5, risk low): Probed: a derive(Hash) record key works with hashmap put and get. Replace with one line saying keys need Hash and Eq.

## `stdlib/collections/hashset.kai`

### 25-30  net 3, risk low, false-comment
- **Claim** (P463-9, C4-false-comment, 25-30): The same false 'NOT records, hash(x) panics even with derive(Hash)' claim is copied into the HashSet doc.
  - Evidence: hashset.from([R{a:1}, R{a:1}]) with #[derive(Eq, Hash)] runs and has size 1.
  - Defence: hashset.from of derived records collapses duplicates correctly on native and C. Underived records still panic, so shorten the paragraph to the Hash and Eq requirement instead of dropping it.
- **Second judge** (remove, net 5, risk low): Same false record restriction copied into HashSet; only hashmap was probed. Replace with one line on Hash and Eq.

## `stdlib/core/list.kai`

### 433-434  net 2, risk low, false-comment
- **Claim** (P463-16, C4-false-comment, 433-434): Orphaned comment about map, filter, foldl and foreach carrying an open row variable. It sits above length, which has no effect row.
  - Evidence: The next declaration is pub fn length(xs: [a]) : Int (437). The named functions are declared at 456, 459, 467 and 538.
  - Defence: It sits above length, which has no effect row. The named functions are declared further down and their signatures and docs already show the row variable.
- **Second judge** (remove, net 2, risk low): Orphaned above length, which has no effect row. The signatures already show the row variables.

### 452-454  net 3, risk low, false-comment
- **Claim** (P463-17, C4-false-comment, 452-454): Orphaned comment explaining an accumulate-then-reverse implementation of map that is no longer in this file: map is now an extern runtime function.
  - Evidence: Line 456 is extern "kai"("kai_core_map") pub fn map, so there is no accumulate or reverse code under the comment.
  - Defence: map is extern kai_core_map (implemented in C in runtime/core_collections.h), so no accumulate-then-reverse code is here. The left-to-right guarantee is already in the #[doc] on the next line.
- **Second judge** (remove, net 3, risk low): map is now an extern runtime function, so the accumulate-then-reverse note describes code that is not here.

## `stdlib/core/string.kai`

### 178-180  net 3, risk low, false-comment
- **Claim** (P466-12, C4-false-comment, 178-180): "Helpers below are byte-indexed and ASCII-aware" is false for many helpers below it. Only the pad_left/pad_right byte-count note is worth keeping.
  - Evidence: Below the comment are chars, from_chars, char_count, char_slice, char_indices and to_upper_unicode, all codepoint-based (lines 242-539).
  - Defence: The first sentence is false for the codepoint helpers below. The byte-count note is already in the #[doc] of pad_left and pad_right ("at least `width` bytes"), so the whole comment and its blank line can go.
- **Second judge** (remove, net 3, risk low): The blanket byte-indexed claim is false, since chars decodes codepoints. The pad_left and pad_right docs already say widths are in bytes.

### 256-258  net 2, risk low, false-comment
- **Claim** (P466-13, C4-false-comment, 256-258): The comment says `"#{c}"` interpolation of a Char escapes bytes outside printable ASCII. It does not.
  - Evidence: protocols.kai:126 `impl Show for Char` is char_to_string(x), and runtime core_basic.h:274 kai_char_to_string returns raw UTF-8. A run with kai 0.210.2 showed pad_left("x", 3, c) emitting a raw tab, é and newline through `"#{fill}"`.
  - Defence: False today. `impl Show for Char` in the clone (protocols.kai:126) is char_to_string, and a run on kai 0.210.2 showed `"#{c}"`, char_to_string and from_chars giving identical raw bytes for tab, newline, é and other codepoints. git log shows commit ff73d0097 changed Show[Char] and left this comment stale. These 3 lines are not counted in P466-14.
- **Second judge** (remove, net 2, risk low): Probed: Char interpolation does not escape non-ASCII or control characters. A one-line 'UTF-8 encode one codepoint byte by byte' remains.

## `stdlib/crypto/hash.kai`

### 156-158  net 2, risk low, false-comment
- **Claim** (P466-20, C4-false-comment, 156-158): The comment announces "Three-, four-, five-, and six-operand wrappers". There is no six-operand wrapper, and the rest narrates how inlining "obscured" the math.
  - Evidence: Lines 159-166 define only sha_add64_3, _4 and _5.
  - Defence: No six-operand wrapper exists (lines 159-165 have 3, 4 and 5), and the rest is narrative. No invariant is carried. One line can remain, or none.
- **Second judge** (remove, net 3, risk low): There is no six-operand wrapper, and the rest is narration about code that is self-evident.

## `stdlib/date.kai`

### 194-198  net 5, risk low, bloated-comment
- **Claim** (P469-1, C3-bloat, 194-198): The private comment block under the Periods banner restates what the file already says twice.
  - Evidence: 'no fixed length... never converts', 'time.Duration is the exact counterpart', componentwise addition and clamping on apply are in the module doc (lines 27-42) and the Period type doc (lines 205-210).
  - Defence: Only the first paragraph is redundant. No fixed length, the need for a base date and the time.Duration boundary are already in the module doc (lines 26-42) and the Period doc. Lines 199-202 are needed: componentwise addition being associative, commutative and invertible, and why shift and between are functions rather than operators on dates, are not stated in either doc.
- **Second judge** (remove, net 5, risk low): The module doc and the Period doc already say this. The following paragraph on clamping stays.

## `stdlib/decimal.kai`

### 60-61  net 1, risk medium, false-comment
- **Claim** (P469-4, C4-false-comment, 60-61): The comment claims the Int128.MIN * -1 corner is caught by the division inverse check. It is caught only when x is MIN, not when x is -1.
  - Evidence: With x=-1 and y=MIN, r wraps to MIN and r / x is MIN (stage2/runtime/core_ops_io.h:67 maps y == -1 to negation), which equals y, so checked_raw_mul returns Some(MIN). The implementation is wrong; see P469-B4.
  - Defence: The comment is false. A run shows checked_mul(-1, MIN) returns Some(MIN), while checked_mul(MIN, -1) returns None. Line 60 starts with 'overflow.', which closes the previous sentence, so the net is 1 line. The proper fix adds a guard (P469-B4).
- **Second judge** (remove, net 1, risk medium): With x = -1 and y = MIN, the wrapped quotient would pass the inverse check, so the corner claim is wrong. Remove the sentence; the possible overflow bug deserves a separate fix.

## `stdlib/decimal_big.kai`

### 76-77  net 1, risk low, false-comment
- **Claim** (P469-9, C4-false-comment, 76-77): from_parts doc says it is 'The single low-level constructor every other path routes through'. Nothing routes through it.
  - Evidence: zero, from_int, from_big, add, neg, mul, div, db_rescale and db_combine all build DecimalBig { ... } directly (lines 44, 46, 66, 70, 73, 88, 92, 99, 112, 222).
  - Defence: rg finds no use of from_parts inside decimal_big.kai beyond its definition, and the other constructors and operations build the record directly. Only the false sentence goes; from_parts itself is public API and stays.
- **Second judge** (remove, net 1, risk low): Every other constructor builds DecimalBig directly. Keep the raw / 10^scale description.

## `stdlib/encoding/json.kai`

### 32-38  net 7, risk low, false-comment
- **Claim** (P469-10, C4-false-comment, 32-38): The 'Public surface' list names four functions and omits most of the public API.
  - Evidence: The same file also exports get (506), at (518), as_string, as_int, as_real, as_bool (534-555) and type JsonParseError (346). Each already has its own #[doc], so the hand list can go.
  - Defence: The hand list names four functions. The file also exports get, at, as_string, as_int, as_real, as_bool and JsonParseError. I found no golden or tool that depends on the list. Keep the sentence on lines 39-40 about json_decode_report.
- **Second judge** (remove, net 7, risk low): The list omits get, at, the as_* accessors and others. The json_decode_report sentence below stays.

## `stdlib/encoding/json_lex.kai`

### 41-44  net 4, risk low, restating-comment
- **Claim** (P469-16, C1-restates, 41-44): The private comment above json_parse_number repeats the #[doc] directly below it.
  - Evidence: The doc on line 45 says an integer, or a real when a fraction or exponent follows. The comment on lines 59-60 of json_number_value says it again.
  - Defence: The #[doc] just below and the comment on json_number_value already say integer versus real. The optional '-' and the grammar are RFC 8259, named in the doc. No trap or invariant is lost.
- **Second judge** (remove, net 4, risk low): The #[doc] directly below says the same, and the code shows JInt versus JReal.

## `stdlib/encoding/toml.kai`

### 416-417  net 1, risk low, false-comment
- **Claim** (P472-2, C4-false-comment, 416-417): The comment names `install_kv`, a function that does not exist.
  - Evidence: grep for install_kv over stdlib and stage2 finds only line 417. The insertion is now the inline wt_edit call in toml_parse_kv (lines 393-412).
  - Defence: A grep of the whole tree finds install_kv only in this comment. git log -S shows it went stale when single-use helpers were inlined (1af7de617). Keep 'Returns Pair(state-after-value, value)' and drop only the caller sentence.
- **Second judge** (remove, net 2, risk low): install_kv does not exist, and the rest is visible in the Pair[TomlSt, TomlValue] signature.

### 620-621  net 1, risk low, false-comment
- **Claim** (P472-1, C4-false-comment, 620-621): The comment says nested tables become inline tables because the parser only accepts one section level. The parser accepts dotted headers at any depth, and the inline form chosen for deeper nesting is one the parser rejects (see P472-B1).
  - Evidence: The module doc (lines 11-13) and toml_parse_key_path (lines 309-322) accept `[a.b]` and nest. toml_parse_inline_value (lines 547-553) rejects nested `{` and `[`.
  - Defence: The parenthetical 'the parser only accepts one section level deep' is false. The module doc and toml_parse_key_path accept dotted headers at any depth. On 0.210.2, decoding [a.b.c] succeeds and the re-encoded inline form is rejected. Keep the true half ('inside a [section], nested tables become inline tables'), which fits on one line.
- **Second judge** (remove, net 1, risk low): The parser accepts dotted headers, so the parenthetical reason is false. Keep the flat-scalars and inline-tables behaviour on one line.

## `stdlib/fs/file.kai`

### 62-65  net 4, risk low, false-comment
- **Claim** (P472-4, C4-false-comment, 62-65): The comment says the wrappers call the `file_`-prefixed core builtins and discusses short names not shadowing them. The code calls the `__file_`-prefixed externs.
  - Evidence: Lines 69, 73 and 77 call __file_exists, __file_delete and __file_rename, declared as in `extern "kai"("kai_core_file_exists") pub fn __file_exists` (stdlib/effects.kai:359). The bare `file_exists` names are only listed as replaced operations in stage2/compiler/file_ops.kai.
  - Defence: The wrappers call the __file_ externs (stdlib/effects.kai:359-367), so the remark about file_-prefixed builtins and short names not shadowing them is obsolete. The bare file_exists names appear only as replaced operations in file_ops.kai. It is a private # comment with no other invariant. The 4 lines are 3 comment lines plus the blank.
- **Second judge** (remove, net 4, risk low): The code calls __file_* externs, not file_* builtins, and no shadowing concern remains.

## `stdlib/math/bigint_limbs.kai`

### 53-54  net 1, risk low, false-comment
- **Claim** (P472-9, C4-false-comment, 53-54): The take_limbs doc says it is used to trim trailing zero limbs into a canonical magnitude, but nothing calls it. bigint.make keeps the untrimmed array.
  - Evidence: A tree-wide word grep for take_limbs finds only its definition at line 55. make (bigint.kai:78-88) builds Big(sign, mag) with the original mag. The function is pub in stdlib, so only the usage claim is reported, not the function.
  - Defence: take_limbs has no caller in the tree, and the commit that added it (a2e5287f0) contains only its definition. make keeps the untrimmed array. The 'Used to trim...' sentence is therefore unsupported. The pub function and its synopsis (the first sentence of the doc) must stay.
- **Second judge** (remove, net 1, risk low): Nothing calls take_limbs for trimming. Keep the synopsis sentences of the pub doc.

## `stdlib/net/http.kai`

### 14-18  net 2, risk low, false-comment
- **Claim** (P475-1, C4-false-comment, 14-18): The module doc says the NetTcp default handler is fully blocking and a Cancel raised mid-call cannot interrupt a syscall, so the row is only forward-compatible.
  - Evidence: stage2/runtime/net_handlers.h sets sockets O_NONBLOCK and parks the fiber on connect (EINPROGRESS, lines 107-159), accept, send (313-333) and recv (349-362); the comment at 301 mentions a cancel-yield check on resume. unix.kai:8-9 says blocking ops park the fiber.
  - Defence: False as written: net_handlers.h uses O_NONBLOCK sockets with reactor parking, and kai_reactor_detach_fiber (mn_boot.h) pulls a cancelled fiber off the socket waiter lists. getaddrinfo is still blocking, so keep the hostname sentence and any short caveat about DNS. The fix is a rewrite of the doc.
- **Second judge** (remove, net 2, risk low): net_handlers.h uses non-blocking sockets that park the fiber and check cancel on resume. Keep the effect row and the getaddrinfo host note.

## `stdlib/os/process.kai`

### 183-185  net 1, risk low, false-comment
- **Claim** (P388-8, C4-false-comment, 183-185): Public doc of os.process.exit says stdio buffers are NOT flushed and tells callers to print everything before calling. The default handler flushes stdout.
  - Evidence: Line 184: '`_exit(code)` (NOT `exit(3)`), so stdio buffers are NOT flushed'. stage2/runtime/signal_process.h:614 calls kai_flush_stdout() before _exit, and stage2/runtime/core_ops_io.h:449 says 'os.process.exit flushes stdout but skips atexit'.
  - Defence: The public doc is false for stdout; I ran it with installed kai 0.210.2 (see B1). The #[doc] itself must stay. Rewrite it to say stdout is flushed while atexit and Cancel handlers do not run. Other C stdio buffers, for example from FFI code, are not covered by that flush.
- **Second judge** (remove, net 1, risk low): The default handler calls kai_flush_stdout before _exit. Correct to say stdout is flushed, and keep the note that Cancel handlers do not run.

## `stdlib/protocols.kai`

### 27-30  net 1, risk low, history-comment
- **Claim** (P475-16, C2-history, 27-30): The comment carries the plan label 'numeric lane A' and a sentence about why the impls were grouped here.
  - Evidence: '# Fixed-width integer protocols (numeric lane A). ... Grouped here so the primitive protocol surface stays in one place.' The repo rules ban lane names in comments. The Show/Eq/Hash lowering note is the durable part.
  - Defence: 'numeric lane A' is a plan label banned by repo comment rules, and 'Grouped here...' adds no invariant. Keep the Show/Eq/Ord/Hash lowering note.
- **Second judge** (remove, net 1, risk low): Drop the lane label and the grouping sentence. Keep the Show, Eq, Ord and Hash behaviour.

### 321-326  net 2, risk low, false-comment
- **Claim** (P475-17, C4-false-comment, 321-326): The comment says the type-prefixed siblings int_min and real_max remain available, and that list max/min are `pub fn max(xs: [Int])`.
  - Evidence: grep -rnw 'int_min|real_max' over stage2/compiler, tools/kai-builtins.txt, stdlib and examples finds only this comment. stdlib/core/list.kai:267,286 are `max[t: Ord](xs: [t]) : Option[t]` and the matching min.
  - Defence: No int_min/real_max exists as a builtin or stdlib function (only historical lane docs and compiler-internal ival_int_min). list.max/min are now generic [t: Ord] returning Option. Keep the arity-dispatch trap, drop the siblings sentence and fix the signatures.
- **Second judge** (remove, net 3, risk low): int_min and real_max do not exist, and list.max is generic returning Option. Keep the arity-based resolution trap.

### 569-570  net 2, risk low, false-comment
- **Claim** (P475-18, C4-false-comment, 569-570): The comment says BinCursor is a local record so this file does not depend on core/tuple.kai.
  - Evidence: The same file declares impls for Pair, Triple and Quad (lines 167-179, 259-273, 387-434, 504-518), so it depends on those types.
  - Defence: protocols.kai declares impls for Pair, Triple and Quad, so the stated non-dependency on core/tuple.kai does not hold. The BinCursor doc already describes the type.
- **Second judge** (remove, net 2, risk low): protocols.kai already uses Pair, so the stated independence from core/tuple is false.

### 579-583  net 5, risk low, false-comment
- **Claim** (P475-19, C4-false-comment, 579-583): The 'Mutable masking' note says no helper below ever receives the output buffer as a parameter.
  - Evidence: bin_fill/bin_fill_loop (680-696) take `dst`, bin_write_len4 (834) takes `buf` and declares / Mutable, bin_fill_back takes `dst`, and the bin_buf_* writers ride Mutable.
  - Defence: False: bin_fill, bin_write_len4 and others take the output buffer and declare / Mutable. The real masking trap is already recorded at lines 677-679.
- **Second judge** (remove, net 5, risk low): bin_fill and bin_fill_back receive the output buffer. The real masking trap is documented above bin_fill.

### 702-703  net 2, risk low, false-comment
- **Claim** (P475-22, C4-false-comment, 702-703): The comment says the `% 256` arithmetic mirrors bin_int_to_bytes, but that function no longer does any arithmetic.
  - Evidence: bin_int_to_bytes (763-766) is `bytes_put_le(buf, 0, n, 8)`, a runtime primitive.
  - Defence: bin_int_to_bytes is now a bytes_put_le call with no `% 256` arithmetic, so there is nothing to mirror.
- **Second judge** (remove, net 2, risk low): bin_int_to_bytes now calls bytes_put_le and does no % 256 arithmetic.

### 1099-1103  net 4, risk low, false-comment
- **Claim** (P475-24, C4-false-comment, 1099-1103): The doc for bin_list_from_bytes is attached to bin_list_from_bytes_loop.
  - Evidence: The doc text starts with `bin_list_from_bytes(buf, pos, dec)` and says it reads the 4-byte length. The next declaration is bin_list_from_bytes_loop, which takes `remaining` and `acc` and reads no length. The real function at 1129 has its own doc.
  - Defence: The doc describes bin_list_from_bytes, which has its own doc; the loop reads no length. The loop is pub, so replace with a one-line #[doc] rather than deleting it.
- **Second judge** (remove, net 4, risk low): This doc describes bin_list_from_bytes, which has its own. Replace with a one-line #[doc] for the pub loop helper.

## `stdlib/rational.kai`

### 221-221  net 1, risk low, false-comment
- **Claim** (P478-3, C4-false-comment, 221-221): Orphaned note `# `Div` traps on a zero divisor.` sits above `impl Show`.
  - Evidence: Line 222 is `impl Show for Rational`; `impl Div` is at line 254, and op_div's doc already states the trap.
  - Defence: Orphan `#` note above impl Show. op_div's doc already states the trap.
- **Second judge** (remove, net 1, risk low): Orphaned above impl Show. The division operator doc already states the zero-divisor trap.

## `stdlib/regexp.kai`

### 399-402  net 2, risk low, false-comment
- **Claim** (P478-5, C4-false-comment, 399-402): The comment says 'The lowercase name is the public surface'. The public type is `Regex`, and no lowercase name exists.
  - Evidence: Line 405 `pub type Regex = R(Nfa)`; the doc at line 404 already says it wraps an NFA.
  - Defence: The type is Regex and no lowercase name is visible. The only useful remainder is that parser and NFA types are exported for power users, which now live in their own documented modules.
- **Second judge** (remove, net 2, risk low): No lowercase public name exists and the Regex doc covers the carrier. One line on the exported internals can stay.

## `stdlib/regexp/engine.kai`

### 64-65  net 2, risk low, bloated-comment
- **Claim** (P478-10, C4-false-comment, 64-65): Orphaned caret annotation `^start ^accept` points at nothing.
  - Evidence: Line 63 is `pub type NfaFrag = NF(Int, Int)` followed by a blank line, then the comment; the NfaFrag doc already says entry then accept state.
  - Defence: Orphan caret annotation separated from the type by a blank line. The NfaFrag doc already says entry state then accept state.
- **Second judge** (remove, net 2, risk low): The caret annotation loosely marks the NF fields, which the doc above already names in order.

### 121-122  net 1, risk low, false-comment
- **Claim** (P478-11, C4-false-comment, 121-122): The comment says kaikai-minimal has no tuple types, hence the one-variant wrapper. The language has tuples, and this file already uses Pair.
  - Evidence: Line 53 `edges: [Pair[Int, NfaTransition]]`; stage2/compiler/migrate.kai:388 uses tuple literals.
  - Defence: Tuples work (ran a (Int, String) return with installed kai 0.210.2). Keep the first sentence, drop the tuple claim.
- **Second judge** (remove, net 1, risk low): The language has tuples or records such as Pair. Keep 'Builder + fragment pair returned by compile_frag'.

### 336-337  net 1, risk low, history-comment
- **Claim** (P478-15, C2-history, 336-337): Plan narration: 'pin compilation shape before the simulator lands'.
  - Evidence: The simulator already exists in stdlib/regexp.kai.
  - Defence: Plan narration; the simulator exists.
- **Second judge** (remove, net 3, risk low): Plan narration, and the #[doc] on nfa_show already says it is the debug and fixture dump.

## `stdlib/string_builder.kai`

### 55-57  net 3, risk low, restating-comment
- **Claim** (P478-23, C3-bloat, 55-57): The comment above append repeats its doc string and the code.
  - Evidence: The #[doc] on line 58 already says it mutates the shared array in place and rides Mutable; lines 463-468 show the doubling.
  - Copy that stays: stdlib/string_builder.kai:58
  - Defence: The #[doc] already states the in-place mutation and Mutable row; the doubling is visible in the code and in the module doc.
- **Second judge** (remove, net 3, risk low): The #[doc] states the in-place mutation and Mutable row, and the code shows the doubling.

## `stdlib/text.kai`

### 24-24  net 1, risk low, restating-comment
- **Claim** (P478-24, C1-restates, 24-24): `in_range(cp, lo, hi)` inclusive interval test restates the one-line signature and body.
  - Evidence: Line 25: `fn in_range(..) = cp >= lo and cp <= hi`.
  - Defence: Private helper; the comment restates the signature and body.
- **Second judge** (remove, net 1, risk low): Restates a one-line private function.

## `stdlib/time.kai`

### 49-52  net 4, risk low, bloated-comment
- **Claim** (P478-35, C3-bloat, 49-52): Design debate about a `sleep_until` op that does not exist.
  - Evidence: Explains why an absent op was not added; deadline_in's own doc already describes the helper.
  - Defence: Rationale for an op that does not exist; it states no invariant of the existing effect. The trap on lines 46-47 stays.
- **Second judge** (remove, net 4, risk low): Design debate about an op that does not exist. The deadline_in helper stands on its own, and the Cancel trap above stays.

### 144-149  net 5, risk low, false-comment
- **Claim** (P478-33, C4-false-comment, 144-149): The duration_lt doc says 'earlier or equal' and warns about comparing WallTime with Instant. The function is a strict `<` on two Durations.
  - Evidence: Line 150-151: `duration_to_nanos(a) < duration_to_nanos(b)` with both parameters typed Duration.
  - Defence: The doc is wrong (strict <, two Durations). duration_lt is pub, so it needs a one-line synopsis in place of the six-line block.
- **Second judge** (remove, net 5, risk low): The function is a strict < on two Durations. Replace with a one-line doc, 'True iff a is strictly shorter than b'.
