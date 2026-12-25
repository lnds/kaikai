# sml: stdlib

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stdlib/core/list.kai`

### 153-161  net 2, risk low, pointless-wrapper
- **Claim** (P463-19, W1-passthrough, 153-161): pub repeat only forwards to the private list_repeat_loop with the same arguments. The recursion can live in repeat.
  - Evidence: list_repeat_loop's only callers are repeat (153) and itself (159).
  - Defence: git history (removed comment, 174f1fd21) says the helper avoided a bare-name clash with loop.repeat, so I tested that. With recursion inside repeat and import loop plus core.string, list.repeat works for Int and String on native and C. A bare repeat call under import loop gives the same error before and after the change.
- **Second judge** (remove, net 2, risk low): repeat passes the same arguments to a private loop with no accumulator or extra check. Other pub list functions such as take and drop already recurse directly. The public signature and doc are unchanged.

## `stdlib/crypto/hash.kai`

### 170-190  net 8, risk low, impossible-case
- **Claim** (P466-21, D1-impossible, 170-190): sha_shl64 has an `n == 0` arm that no caller can reach, plus a separate `n == 32` arm that the general high-half case already computes.
  - Evidence: The only caller is sha_rotr64 (line 199) with 64 - n, where n is in {1,8,14,18,19,28,34,39,41,61}, so the argument is never 0. The comment states n in [1, 63]. For n = 32, k = 0 gives sha_lo32(xlo) = xlo, the same result as the special arm.
  - Defence: The only caller is sha_rotr64 (line 198), called with n in {1,8,14,18,19,28,34,39,41,61}. So 64-n is never 0 and never 32. The n==32 arm is also equal to the general arm with k=0. The stated contract is n in [1,63], so the n==0 arm guards nothing inside it. It is private crypto code exercised by crypto_hash_basic. This rests on reading; the edit itself was not run.
- **Second judge** (remove, net 8, risk low): Callers pass 64-n with n from constant rotations, so n is never 0. The n<32 path would also be right for 0, and the high-half path gives the same result for n=32 (xlo shifted by 0).

## `stdlib/decimal_big.kai`

### 225-228  net 3, risk low, pointless-wrapper
- **Claim** (P469-8, W1-passthrough, 225-228): db_int_part adds nothing over db_digits.
  - Evidence: db_int_part returns Some(bigint.zero()) on empty and otherwise db_digits(s). db_digits (lines 231-237) already returns Some(bigint.zero()) on empty. Callers are only lines 200 and 207.
  - Defence: db_digits already returns Some(bigint.zero()) for an empty string, so db_int_part is identical to it. It is private, with callers only at lines 200 and 207. The '.5' note can be folded into the db_digits comment.
- **Second judge** (remove, net 3, risk low): db_digits already returns Some(zero) for the empty string, so db_int_part behaves identically. Its two call sites can call db_digits; the '.5' note moves to the db_digits comment.

## `stdlib/encoding/json.kai`

### 309-311  net 3, risk low, pointless-wrapper
- **Claim** (P469-12, W1-passthrough, 309-311): json_finish is a one-expression helper with a single caller.
  - Evidence: grep in the file shows only json_decode (line 306) calling it. The body 'if json_complete(s, r) { Some(r.v) } else { None }' can sit in the Ok arm, as json_decode_report does at line 325.
  - Defence: Private, with one caller at line 306. json_decode_report already writes the same check inline at line 324. git log -S shows no reason for the separate helper.
- **Second judge** (remove, net 3, risk low): json_finish has one caller (json_decode). json_decode_report already writes the same json_complete test inline, so inlining `if json_complete(s, r) { Some(r.v) } else { None }` into the Ok arm behaves the same.

## `stdlib/net/url.kai`

### 149-151  net 3, risk low, pointless-wrapper
- **Claim** (P475-10, W1-passthrough, 149-151): url_slice_opt only wraps Some(url_range(s, from, to)) and has a single caller.
  - Evidence: grep finds two occurrences: the definition and the call in url_component (url.kai:159).
  - Defence: Single caller at url.kai:159, private, only wraps Some(url_range). git log shows it arrived with the module (fff78e30e) with no stated reason; nothing else in the tree names it.
- **Second judge** (remove, net 3, risk low): url_slice_opt is private with one call site. `Ok(Some(url_range(s, at + 1, stop)))` is identical.

## `stdlib/path.kai`

### 177-179  net 2, risk low, impossible-case
- **Claim** (P475-15, D1-impossible, 177-179): The `string_length(a3) == 0` branch in join can never be taken.
  - Evidence: an > 0 at this point. If a2 is empty then a was all slashes, so ts > 0 and line 176 sets a3 to "/". If a2 is non-empty then a3 = a2. So a3 is never empty.
  - Defence: an > 0 there. a2 is empty only if ts > 0, and then a3 is "/"; otherwise a3 = a2 is non-empty. So the a3-empty branch is unreachable.
- **Second judge** (remove, net 2, risk low): In this branch a is non-empty, so a2 is empty only when a was all slashes (ts > 0), and then a3 is "/". a3 is therefore never empty.
