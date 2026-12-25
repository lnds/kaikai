# tst: stdlib

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stdlib/core/option.kai`

### 278-282  net 5, risk low, repeated-test-recipe
- **Claim** (P466-6, T4-redundant-test, 278-282): "unwrap_or_else does not call f on Some" repeats "unwrap_or_else returns inner on Some" (269-272) with other literals, and cannot detect a call to f.
  - Evidence: Both assert that unwrap_or_else(Some(n), pure thunk) == n. An eager call with a discarded result passes both. To keep the claim, replace it with a panicking thunk instead.
  - Copy that stays: stdlib/core/option.kai:269
  - Defence: The test at 269-271 makes the same call shape and assertion with other literals. Any mutation of the Some arm that fails 278 also fails 269. An eager call with a discarded result passes both.
- **Second judge** (remove, net 6, risk low): Same path as 'unwrap_or_else returns inner on Some': both only assert that Some(x) yields x. Neither can observe a call to f beyond the returned value.

## `stdlib/core/result.kai`

### 241-252  net 12, risk low, repeated-test-recipe
- **Claim** (P466-9, T4-redundant-test, 241-252): "map_err identity on Ok" repeats "map_err leaves Ok untouched" (215-226).
  - Evidence: Both call map_err on Ok(n) and assert n. The `Ok(x) -> Ok(x)` arm never calls f, so a different lambda changes nothing.
  - Copy that stays: stdlib/core/result.kai:215
  - Defence: The test at 215-226 covers the same `Ok(x) -> Ok(x)` arm. f is never applied on Ok, so the identity lambda adds no detection.
- **Second judge** (remove, net 13, risk low): 'map_err leaves Ok untouched' exercises the same Ok arm. f is never applied there, so the identity lambda adds nothing.

### 303-307  net 5, risk low, repeated-test-recipe
- **Claim** (P466-10, T4-redundant-test, 303-307): "unwrap_or_else does not call f on Ok" repeats "returns inner on Ok" (293-296) and cannot detect a call to f.
  - Evidence: Both assert unwrap_or_else(Ok(n), e => 0) == n. An eager call with a discarded result passes. To keep the claim, use a panicking f.
  - Copy that stays: stdlib/core/result.kai:293
  - Defence: The test at 293-296 asserts the same Ok arm with the same f (`e => 0`). Neither can detect a discarded eager call.
- **Second judge** (remove, net 6, risk low): Same Ok path and assertion shape as 'unwrap_or_else returns inner on Ok'.

### 343-350  net 8, risk low, repeated-test-recipe
- **Claim** (P466-11, T4-redundant-test, 343-350): "ok and err are disjoint" covers the four cases already tested at 309-341.
  - Evidence: ok on Ok (309), ok on Err (321), err on Err (326) and err on Ok (338) cover the same four match arms with exact values; this test checks only is_some/is_none.
  - Copy that stays: stdlib/core/result.kai:309
  - Defence: Tests at 309, 321, 326 and 338 exercise all four match arms of ok and err with equal or stronger assertions. No mutation fails only this test.
- **Second judge** (remove, net 9, risk low): All four cases (ok on Ok and Err, err on Err and Ok) are asserted by the four tests immediately above, with payload values.

## `stdlib/core/tuple.kai`

### 59-64  net 6, risk low, repeated-test-recipe
- **Claim** (P466-15, T4-redundant-test, 59-64): The Pair literal test only builds a record and reads both fields back.
  - Evidence: This is guaranteed by the type checker and record lowering. The swap, map_fst and map_snd tests (100-119) build the same literal and read its fields.
  - Copy that stays: stdlib/core/tuple.kai:100
  - Defence: The swap, map_fst and map_snd tests build the same `Pair { fst, snd }` literal with mixed types, and record literals and field reads are used throughout the tree. The comment at 57-58 still holds because those tests use the literal form.
- **Second judge** (remove, net 7, risk low): The 'swap' and 'map_fst' tests in tuple.kai build Pair record literals with mixed Int and String fields and read them back through fst and snd.
