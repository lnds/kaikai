# dup: tests

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tests/stdlib/crypto_legacy_test.kai`

### 5-12  net 6, risk low, duplicate-logic
- **Claim** (P487-2, X1-duplicate, 5-12): ascii_loop/ascii hand-roll the string-to-byte-list conversion.
  - Evidence: `string.bytes(s) | byte_to_int(.)` (the idiom at tests/stdlib/json_text_test.kai:21) gives the same list. Every input here is ASCII. http.string_to_bytes is a third copy of the same operation.
  - Defence: string.bytes(s) | byte_to_int(.) is already used in json_text_test.kai:21 and yields the same list for these ASCII inputs. It is a core module, so there is no cycle.
- **Second judge** (remove, net 6, risk low): list.map(string.bytes(s), byte_to_int) gives the same list for these ASCII inputs and resolves without new imports. The digest vectors would fail if the conversion were wrong.

### 14-17  net 3, risk low, duplicate-logic
- **Claim** (P487-3, X1-duplicate, 14-17): repeat_loop/repeat_byte re-implement list.repeat.
  - Evidence: stdlib/core/list.kai:153 `pub fn repeat(x: a, n: Int) : [a]` returns [] for n <= 0 and n copies otherwise.
  - Defence: list.repeat (stdlib/core/list.kai) returns n copies, and only non-negative n is passed. The only reference is this file.
- **Second judge** (remove, net 3, risk low): list.repeat(b, n) builds the same list for the constant non-negative counts used (at most 4000).

## `tests/stdlib/http_loopback_test.kai`

### 263-278  net 8, risk low, duplicate-logic
- **Claim** (P487-13, X1-duplicate, 263-278): check_preserve re-inlines follow_case.
  - Evidence: Same scaffold as check_rewrite and follow_case. Only the assertions differ.
  - Copy that stays: tests/stdlib/http_loopback_test.kai:167
  - Defence: Same scaffold as follow_case; only the assertions differ.
- **Second judge** (remove, net 8, risk low): check_preserve is exactly follow_case(replies, post_req, default_redirect_policy()) followed by the asserts. A listen failure still fails the test, because follow_case returns Err and the end_of assert fails.

## `tests/stdlib/json_report_test.kai`

### 26-28  net 3, risk low, duplicate-logic
- **Claim** (P487-16, X1-duplicate, 26-28): repeat_str re-implements string.repeat.
  - Evidence: stdlib/core/string.kai:173 `pub fn repeat(s, n)`. All calls here pass acc = "". The same helper is copied in json_test.kai:21-22.
  - Defence: Both calls (lines 245 and 258) pass an empty acc, so string.repeat gives the same result. It is core, with no cycle.
- **Second judge** (remove, net 3, risk low): string.repeat yields the same string for n >= 0, and only constant non-negative counts are passed (500 and 2000). It is tail recursive and reachable without an import. Both call sites drop the accumulator argument.

## `tests/stdlib/json_test.kai`

### 21-23  net 3, risk low, duplicate-logic
- **Claim** (P487-17, X1-duplicate, 21-23): repeat_str re-implements string.repeat.
  - Evidence: stdlib/core/string.kai:173. The one call with a non-empty acc (line 341) is misordered (see the T2 finding) and becomes `string.repeat(..) ++ "1"`.
  - Defence: string.repeat is equivalent for every call with an empty acc. The one non-empty acc call (line 341) becomes repeat(..) ++ "1", or the corrected order.
- **Second judge** (remove, net 3, risk low): Same as K3367. The stress sizes (50000 and 20000) stay; only the builder changes, and string.repeat is tail recursive with a single concat_all. Update every call site.

## `tests/stdlib/utf8_test.kai`

### 206-209  net 4, risk low, duplicate-logic
- **Claim** (P493-14, X1-duplicate, 206-209): Local is_ok helper re-implements the stdlib's result.is_ok.
  - Evidence: stdlib/core/result.kai:11 `pub fn is_ok(r: Result[a, e]) : Bool`; the only use is line 199.
  - Copy that stays: stdlib/core/result.kai:11
  - Defence: result.is_ok is pub in core and behaves identically. A scratch program using `r |> result.is_ok` with no import built and printed yes with the installed kai. The only use, line 199, needs the qualified name.
- **Second judge** (remove, net 4, risk low): result.is_ok has an identical body. I checked that `|> result.is_ok` compiles and passes in a standalone test without an import.
