# sml: stage0

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage0/parser.c`

### 103-112  net 2, risk low, impossible-case
- **Claim** (P439-3, D1-impossible, 103-112): The negative-sign handling in decode_int (neg flag, leading '-' test, negation) can never trigger.
  - Evidence: lex_number (lexer.c) starts TK_INT at a digit and never includes '-'. The only callers are parser_expr.c:310 and :752, both passing TK_INT spans, and :752 negates the result itself.
  - Defence: TK_INT is pushed only by lex_number, entered on a digit. The only callers are parser_expr.c:310 and :752, both on TK_INT spans, and :752 negates itself. The size_t i = 0 line stays.
- **Second judge** (remove, net 2, risk low): decode_int has two callers. parser_expr.c:310 passes a TK_INT token, which lex_number starts on a digit. parser_expr.c:752 passes the TK_INT after TK_MINUS and negates it itself. The leading '-' can never reach it.

### 509-517  net 4, risk low, impossible-case
- **Claim** (P439-5, D1-impossible, 509-517): save / skip_newlines / restore around looks_like_sum_ahead, and the second skip_newlines in the is_sum arm, are no-ops.
  - Evidence: Line 500 already ran skip_newlines and at(p, TK_LBRACE) does not advance, so p->i is never on a newline at lines 512 or 517.
  - Defence: Line 500 already skipped newlines and a failed at(TK_LBRACE) does not advance. looks_like_sum_ahead only reads p->i (it scans with a local j). So save, both skips and the restore are no-ops. Keep the lookahead comment.
- **Second judge** (remove, net 4, risk low): skip_newlines(p) already runs right after the TK_EQ expect and nothing consumes a token on the alias/sum path before looks_like_sum_ahead (which does not advance). save/skip/restore and the second skip are no-ops.

## `stage0/runtime.h`

### 3487-3524  net 3, risk low, impossible-case
- **Claim** (P444-9, D1-impossible, 3487-3524): The kai_slotmask_register calls at 3487, 3511 and 3524 are no-ops: line 3477 already registered the same tag and registration is first-wins.
  - Evidence: kai_slotmask_register (1554) writes only if !kai_slotmask_seen[tag].
  - Defence: Line 3477 registers the same tag unconditionally and registration is first-wins. Caveat: variant_tag is uint16, so the calls would differ only for tags above 65535, where name lookup would already be broken.
- **Second judge** (remove, net 3, risk low): kai_variant_u registers (tag, mask) before every path, and kai_slotmask_register is first-wins. The later calls use the same tag (variant_tag = tag), so they do nothing.

### 3525-3529  net 3, risk low, impossible-case
- **Claim** (P444-8, D1-impossible, 3525-3529): Empty else branch, and an n > 0 guard around a loop that already does nothing for n <= 0.
  - Evidence: Lines 3527-3528 are '} else {' followed by '}'.
  - Defence: Empty else, and n is a signed int so the loop already skips n<=0.
- **Second judge** (remove, net 3, risk low): The else branch is empty and the for loop already runs zero times for n <= 0, so only the loop line is needed.

### 10324-10327  net 4, risk low, impossible-case
- **Claim** (P448-27, A1-speculative, 10324-10327): File-pool worker handles a shutdown sentinel that nothing enqueues.
  - Evidence: The comment says it is not exercised and the runtime never tears down; the only enqueue (around 10470-10481) is for real work items.
  - Defence: Line numbers corrected from 10314-10317. The only item producer is kai_reactor_run_in_pool (item.work = work at 10609), and the header never tears the pool down. It has no purpose beyond symmetry.
- **Second judge** (remove, net 4, risk low): item->work is set only in kai_reactor_run_in_pool, and all seven callers pass a named thunk, so the NULL shutdown sentinel is never enqueued.
