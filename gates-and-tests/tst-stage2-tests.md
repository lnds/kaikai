# tst: stage2-tests

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage2/tests/link_runtime_test.c`

### 95-95  net 1, risk low, test-cannot-fail
- **Claim** (P262-18, T1-cant-fail, 95-95): check("re-propagate harmless", failed == 0) says nothing about the two terminate calls before it; it only repeats whether an earlier check already failed.
  - Evidence: check() only sets failed when cond is false, so this line can never turn a passing run red. A crash in terminate would fail without it.
  - Defence: check() only sets failed when cond is false, and cond is failed == 0, so it can never turn a passing run red. The terminate calls stay.
- **Second judge** (remove, net 1, risk low): check("re-propagate harmless", failed == 0) only sets failed=1 when it is already 1, so it cannot change the result. Keep the two terminate() calls, where a crash would be caught.

## `stage2/tests/test_intervals.kai`

### 18-26  net 9, risk low, repeated-test-recipe
- **Claim** (P262-29, T4-redundant-test, 18-26): 'ival_const yields a singleton range' is one instance of the property check at lines 194-199.
  - Evidence: check 'ival_const(n) produces an Ival(n, n)' asserts the same match on the same function for generated n, under the same runner.
  - Defence: The stated reason is wrong: 'kai test' does not run check blocks (ran a failing check under installed kai; it passed 1/1), and the Makefile only runs 'kai test'. The test is still redundant: a broken ival_const fails 'ival_join of bot with x is x' and 'ival_intersect of top with x is x', which assert lo == 4 and hi == 4.
- **Second judge** (remove, net 10, risk low): 'ival_join of bot with x is x' (same file and target) asserts lo==4 and hi==4 from ival_const, as does 'ival_intersect of top with x is x'. A broken ival_const fails them. The `check` block is not the survivor relied on: the target runs `kai test`.

### 28-41  net 14, risk low, repeated-test-recipe
- **Claim** (P262-30, T3-frozen-output, 28-41): Tests that ival_top() is ITop and ival_bot() is IBot restate one-line constant definitions.
  - Evidence: intervals.kai:91-93: ival_top() = ITop and ival_bot() = IBot. Both values are exercised by the join and intersect tests that follow.
  - Defence: One-line constants. A swapped ival_top or ival_bot would fail the join and intersect top/bot tests, which do run under kai test.
- **Second judge** (remove, net 15, risk low): The join and intersect tests use ival_top() and ival_bot() and assert results that change if either returns the wrong constructor.
