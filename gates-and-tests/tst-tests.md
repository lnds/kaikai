# tst: tests

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tests/bin_memo.sh`

### 18-28  net 0, risk low, repeated-test-recipe
- **Claim** (P481-4, X1-duplicate, 18-28): The scratch-repo symlink layout used to shim kaic2 is copied verbatim across several test scripts.
  - Evidence: The same `lay="$work/root"` block with two symlink loops is in tests/run_memo.sh:21-31, guard_memo.sh:19-29, kai_test_jobs.sh:19-29, bin_memo.sh:18-28, build_memo.sh:21-31, and a variant in header_digest.sh:12.
  - Copy that stays: one sourced helper under tests/
  - Defence: Verified identical in run_memo, guard_memo, kai_test_jobs, bin_memo and build_memo; header_digest differs. No sourced helper exists yet, so one must be created. Nothing I found depends on the block being inline.
- **Second judge** (remove, net 0, risk low): The layout block is byte-identical in five scripts (same md5). This copy moves into the sourced helper, which saves nothing here; the savings are counted on the other copies. Makefile names each script, so a tests/lib helper is not run as a test.

## `tests/build_memo.sh`

### 21-31  net 9, risk low, repeated-test-recipe
- **Claim** (P481-5, X1-duplicate, 21-31): Another copy of the shim layout block.
  - Evidence: Lines 21-31 are identical to bin_memo.sh:18-28.
  - Copy that stays: tests/bin_memo.sh:18
  - Defence: Byte-identical to bin_memo.sh:18-28. The survivor is a new sourced helper, not bin_memo itself.
- **Claim** (X-dups-tools-31, X1-duplicate, 21-31): Shim dev-layout setup (symlink the root and stage2 except kaic2) copied from bin_memo.sh. Move it to a sourced tests helper.
  - Evidence: The same block appears in bin_memo, build_memo, guard_memo, kai_test_jobs and run_memo. The helper cost is charged on this finding. header_digest.sh:12-25 is a variant with another exclusion list.
  - Copy that stays: tests/bin_memo.sh:18
  - Defence: Layout loops are identical across the five scripts; header_digest is a real variant and stays apart. Each script is run by the Makefile and can source a helper. With the helper cost charged here the net is small; put it under tests/lib.
- **Second judge** (remove, net 9, risk low): build_memo's layout block is byte-identical to bin_memo's and needs no parameter beyond the target directory. Source the shared helper and keep the local kaic2 shim.

## `tests/fmt_fixtures.sh`

### 92-136  net 45, risk low, repeated-test-recipe
- **Claim** (P482-1, T4-redundant-test, 92-136): The roundtrip pass over examples/minimal, three quickstart files and phase4 is a strict subset of tests/fmt_property.sh.
  - Evidence: fmt_property walks every examples/**/*.kai and asserts fmt succeeds, output re-parses, AST is equal, idempotency and identifier retention, with --path stdlib. Both gates run in tier1 (test-fmt in shard 5, test-fmt-property split over three shards).
  - Copy that stays: tests/fmt_property.sh:588
  - Defence: fmt_property covers these files with --ast re-parse, AST equality and idempotency; this pass only lexes (--tokens) and checks idempotency. fmt_tree also requires these tracked files to be fmt-identical. None of those directories has .err.expected or .fmt-class that would reclassify a failure.
- **Second judge** (remove, net 46, risk low): fmt_property.sh sweeps all examples/*.kai with exit 0, AST re-parse and equality, and idempotency, which is stronger than --tokens. It skips 'kai fmt:' refusals the same way. No .err.expected exists in minimal, quickstart or phase4, so no parse failure there is silently excused. Both gates run in tier1. Update the header comment.

## `tests/fmt_help_scope.sh`

### 40-55  net 16, risk low, repeated-test-recipe
- **Claim** (P482-5, T4-redundant-test, 40-55): Assertion 1 (help_scope.input.kai formats and is idempotent) is already covered, more strongly, by fmt_fixtures and fmt_property.
  - Evidence: examples/fmt/help_scope.expected.kai exists, so fmt_fixtures checks exact output and idempotency; fmt_property also walks the file. Both run in tier1 alongside this gate.
  - Copy that stays: tests/fmt_fixtures.sh:34
  - Defence: help_scope.expected.kai exists, so fmt_fixtures pins exact output and fmt(expected)==expected on the same input, in the same tier1 shard. The header comment, the pass count and the now-unused KAIC2 setup need matching edits.
- **Second judge** (remove, net 22, risk low): fmt_fixtures.sh formats help_scope.input.kai against its expected.kai and reformats the expected file, which is stronger, in the same shard 5. Keep assertion 2 (the help text) and fix the header and the pass count.

## `tests/fmt_property.sh`

### 408-414  net 7, risk medium, masked-gate
- **Claim** (P483-1, H1-masked-gate, 408-414): A formatter panic is recorded as R (documented refusal) and does not fail the gate.
  - Evidence: `grep -q "kai fmt:" "$b.err"` matches panic messages such as 'kai fmt: field pun outside a record literal' (fmt_expr.kai:392). R is only counted in the summary at line 603 and never affects the exit status. No non-panic 'kai fmt:' refusal exists in stage2/compiler.
  - Defence: No non-panic 'kai fmt:' refusal exists, so the R branch can only absorb panics. fmt_tree would still fail on a non-exempt tracked example, which limits the damage but does not justify the branch.
- **Second judge** (remove, net 7, risk medium): Every 'kai fmt:' emitter found in the compiler is a panic (broken invariant), so the R branch only hides formatter panics. Drop the branch and the refused counter. The full gate was not run, so a corpus file that panics today would start failing.

## `tests/fmt_selfhost.sh`

### 1-91  net 91, risk medium, repeated-test-recipe
- **Claim** (P483-11, T4-redundant-test, 1-91): The whole gate is subsumed by tests/fmt_tree.sh, which requires each file in the same trees to be byte-identical to its fmt output. That implies fmt succeeds and is idempotent.
  - Evidence: fmt_tree covers stdlib, stage2/compiler and tools/kai; all entries in fmt_tree_exempt.txt are under examples/. Both run on PRs (test-fmt-tree in tier0 kaic2-gates-rest, test-fmt-selfhost in tier1 shard 5). The only difference is find versus git ls-files, which matters only for untracked files. The Makefile target and doc references go too.
  - Copy that stays: tests/fmt_tree.sh:34
  - Defence: fmt_tree requires fmt(f)==f over the same three trees, which implies success and idempotency, and no exempt entry sits in them that I saw. CI runs it in tier0 on full scope. Caveat: local 'make tier1' runs selfhost but not test-fmt-tree, so add it there, and update the doc and script references.
- **Second judge** (remove, net 95, risk medium): fmt_tree.sh requires fmt(x)==x for tracked files in stdlib, stage2/compiler and tools/kai, with no exempt entries there; that implies success and idempotency. It runs in tier0 rather than tier1 shard 5, under the same CI condition, and the tier1 aggregator requires tier0. Local `make tier1` does not list it. Edit the Makefile lists and comments that name the old gate.
- **Second judge** (remove, net 98, risk low): test-fmt-tree (kaic2-gates-rest, the CI tier0 job, under the same scope condition as shard 5) requires every tracked file in stdlib, stage2/compiler and tools/kai to equal its fmt output. tests/fmt_tree_exempt.txt has no entry under those trees, so any refusal or non-idempotence fmt_selfhost would catch also fails fmt_tree. Delete the script (91) and the Makefile target with its comment (about 8), and edit the list mentions, fmt_property.sh comment and docs. Local 'make tier1' does not include test-fmt-tree, so swap it into the list.
- **Second judge** (remove, net 94, risk low): fmt_tree.sh requires every tracked .kai in stdlib, stage2/compiler and tools/kai to equal its fmt output, which implies fmt succeeds and is idempotent. fmt_tree_exempt.txt has no entry in those three trees. test-fmt-tree runs in the tier0 CI job (kaic2-gates-rest) under the same scope condition as shard 5, and the required tier1 check depends on it. Also remove the Make target and its tier1 and shard-5 entries, and update the comments and docs that name it. Losses: local `make tier1` alone no longer checks this, and a future exemption for a compiler or stdlib file would also waive idempotency.

## `tests/fmt_width.sh`

### 107-126  net 20, risk low, test-cannot-fail
- **Claim** (P483-12, T4-redundant-test, 107-126): The per-fixture control assertions cannot fail unless the global soft==0 and collapse==0 assertion also fails.
  - Evidence: already_narrow and unbreakable_atoms are part of the same *.input.kai corpus whose summed soft and collapse must be zero at lines 142-145.
  - Copy that stays: tests/fmt_width.sh:142
  - Defence: Both controls are read from the same table and collapse file whose sums must be zero, so they only add a more specific message. The header and docs/fmt-width.md:212 mention them and need an edit.
- **Second judge** (remove, net 24, risk low): soft and collapse totals are non-negative sums over the same files, so any control failure also trips the unconditional soft==0 and collapse==0 check. The collapse.txt write and header paragraph go with it; the failure path still prints the per-file table.

### 128-140  net 13, risk medium, test-cannot-fail
- **Claim** (P483-13, A1-speculative, 128-140): The baseline ratchet repeats the absolute zero assertion that follows it.
  - Evidence: tools/fmt-width-baseline.txt pins soft, soft_max and collapse at 0 and says they stay zero; lines 142-145 fail on any nonzero soft or collapse, and soft_max is nonzero only if soft is.
  - Defence: With all pinned values at 0, the ratchet fails exactly when the absolute check fails (soft_max is nonzero only with soft). The baseline file is still needed for budget, and its header and docs/fmt-width.md describe the pinning.
- **Second judge** (remove, net 13, risk medium): The baseline pins soft, soft_max and collapse at 0. soft_max counts only soft lines, so any ratchet failure also trips the soft/collapse zero assertion in the same script. Remove the base_* reads and ratchet calls, and update the header and baseline file text. The budget line stays, since fmt_ledger.sh reads it too.

## `tests/guard_memo.sh`

### 19-29  net 8, risk low, repeated-test-recipe
- **Claim** (X-dups-tools-32, X1-duplicate, 19-29): Third copy of the shim dev-layout setup.
  - Evidence: Identical lines to bin_memo.sh:18-28.
  - Copy that stays: tests/bin_memo.sh:18
  - Defence: Identical layout block. No reason found beyond self-contained scripts.
- **Second judge** (remove, net 8, risk low): guard_memo's layout block is byte-identical to the others. The shared helper replaces it; net is reduced for part of the helper's own lines.

## `tests/intra_pkg_cycles/pos/mutual_fns/even.kai`

### 1-3  net 3, risk medium, redundant-fixture
- **Claim** (X-identical-fixtures-68, T4-redundant-test, 1-3): Module of the redundant mutual_fns package.
  - Evidence: Goes with its main.kai.
  - Copy that stays: tests/intra_pkg_cycles/pos/tail_calls/even.kai:1
  - Defence: Identical module; goes with the mutual_fns package.
- **Second judge** (remove, net 3, risk medium): Identical to tail_calls/even.kai. Remove only with the whole package and after repointing intra_pkg_cycles.sh:38.

## `tests/intra_pkg_cycles/pos/mutual_fns/main.kai`

### 1-6  net 6, risk medium, redundant-fixture
- **Claim** (X-identical-fixtures-67, T4-redundant-test, 1-6): mutual_fns is tail_calls with small arguments (10/7 against 100000000).
  - Evidence: even/odd identical, main differs only in literals; intra_pkg_cycles.sh and native_pkg.sh loop over every pos/ package with the same backends. Repoint the cache-edit block (pkg=.../pos/mutual_fns) at tail_calls.
  - Copy that stays: tests/intra_pkg_cycles/pos/tail_calls/main.kai:1
  - Defence: tail_calls has identical modules and runs in both loops. Required: repoint the cache-edit block in tests/intra_pkg_cycles.sh:38 (even.kai is identical, so the edit works unchanged).
- **Second judge** (remove, net 9, risk medium): tail_calls has byte-identical even.kai and odd.kai and runs on the same backends in intra_pkg_cycles.sh and native_pkg.sh. The cache scenario at intra_pkg_cycles.sh:38 names pos/mutual_fns and must be repointed to tail_calls. The count includes kai.toml and expect.out.

## `tests/intra_pkg_cycles/pos/mutual_fns/odd.kai`

### 1-3  net 3, risk medium, redundant-fixture
- **Claim** (X-identical-fixtures-69, T4-redundant-test, 1-3): Module of the redundant mutual_fns package.
  - Evidence: Goes with its main.kai.
  - Copy that stays: tests/intra_pkg_cycles/pos/tail_calls/odd.kai:1
  - Defence: Identical module; goes with the mutual_fns package.
- **Second judge** (remove, net 3, risk medium): Identical to tail_calls/odd.kai. Remove only with the whole package and after repointing intra_pkg_cycles.sh:38.

## `tests/kai_test_jobs.sh`

### 19-30  net 8, risk low, repeated-test-recipe
- **Claim** (P484-2, X1-duplicate, 19-30): Same dev-layout block as guard_memo.sh.
  - Evidence: Lines 19-30 are identical to guard_memo.sh:19-30 (lay, mkdir, two symlink loops, cp bin/kai).
  - Copy that stays: tests/guard_memo.sh:19
  - Defence: The block matches guard_memo.sh:19-30. The only local rule, that bin/kai must be copied rather than linked (comment at 17-18), can move to the helper.
- **Claim** (X-dups-tools-33, X1-duplicate, 19-29): Fourth copy of the shim dev-layout setup.
  - Evidence: Identical lines to bin_memo.sh:18-28.
  - Copy that stays: tests/bin_memo.sh:18
  - Defence: Identical layout block.
- **Second judge** (remove, net 8, risk low): kai_test_jobs' layout block is byte-identical to the others. The shared helper replaces it; the local shim stays.

## `tests/migrate_fixtures.sh`

### 78-83  net 6, risk low, test-cannot-fail
- **Claim** (P484-7, T1-cant-fail, 78-83): Step 3, 'the migrated output re-parses', cannot fail after steps 1 and 2 pass. It also only lexes.
  - Evidence: Step 1 requires out.kai == expected. Step 2 already ran --migrate on expected, which parses it. --tokens is mode MTokens (driver_load.kai:138), which dumps tokens and halts with the lex status, with no parse. Fixtures with .once skip step 3 altogether (line 65), so it adds nothing for them either. Header line 8 should change with it.
  - Defence: driver_load.kai:138-141 shows MTokens only dumps tokens and halts with the lex status. Step 1 makes out.kai identical to expected, and step 2 already runs --migrate, which parses it. .once fixtures never reach step 3. Header line 8 changes too.
- **Second judge** (remove, net 7, risk low): Step 3 runs only after out equals expected and `--migrate` on expected succeeded (.once fixtures skip both). That run already lexes and parses the text and halts on errors, while --tokens only lexes.

## `tests/run_memo.sh`

### 21-40  net 8, risk low, repeated-test-recipe
- **Claim** (X-dups-tools-34, X1-duplicate, 21-31): Fifth copy of the shim dev-layout setup.
  - Evidence: Identical lines to bin_memo.sh:18-28.
  - Copy that stays: tests/bin_memo.sh:18
  - Defence: Identical layout block.
- **Claim** (P484-1, X1-duplicate, 29-40): The throwaway dev layout (symlink every root and stage2 entry except kaic2, copy bin/kai) is copied across test scripts. A shared sourced helper would leave only the kaic2 shim in each.
  - Evidence: grep for 'ln -s "$e" "$lay/' hits run_memo.sh, guard_memo.sh, kai_test_jobs.sh, header_digest.sh, bin_memo.sh and build_memo.sh. run_memo.sh:29-40 matches guard_memo.sh:19-30 line for line.
  - Copy that stays: tests/guard_memo.sh:19
  - Defence: Searched the six scripts that build the layout (grep for the ln -s loop) and tools/lib. The link and copy block has the same behaviour as guard_memo.sh:19-30, and only the shim differs. Nothing prevents a sourced helper (tools/lib already holds shared shell files). The net gain depends on adding that helper once.
- **Second judge** (remove, net 8, risk low): run_memo's layout block is byte-identical to the others. The shared helper replaces it and only the kaic2 shim stays in the script.

### 72-94  net 20, risk low, repeated-test-recipe
- **Claim** (P484-4, X1-duplicate, 72-94): scenario(), with its memo-versus-oracle comparison and stale-hit verdicts, rewrites guard_memo.sh's scenario(). Only the nouns (builds/checks) and messages differ.
  - Evidence: run_memo.sh:75-94 and guard_memo.sh:69-89 have the same cmp of .out and .rc, the same 'min -eq 0 && n -ne 0' and 'n -lt min' branches and the same ok line.
  - Copy that stays: tests/guard_memo.sh:69
  - Defence: The scenario() bodies call run() the same way and apply the same four verdicts. Only the nouns in the messages differ. A helper needs a noun parameter and keeps each script's own run().
- **Claim** (X-dups-tools-35, X1-duplicate, 72-94): The memo-versus-oracle `scenario` function is copied from bin_memo.sh.
  - Evidence: run_memo.sh:75-94 is identical to bin_memo.sh:66-85. Share it in the same sourced helper as the layout.
  - Copy that stays: tests/bin_memo.sh:64
  - Defence: diff shows the scenario function is identical to bin_memo.sh; only the comment above differs.
- **Second judge** (remove, net 20, risk low): run_memo's scenario() body is byte-identical to bin_memo's (same md5) and calls the script's own run(). Put one copy in the shared helper and keep run_memo's signature comment. guard_memo's differs in wording and stays.

## `tests/stdlib/core_text_properties_test.kai`

### 29-51  net 23, risk low, repeated-test-recipe
- **Claim** (P487-15, T4-redundant-test, 29-51): The two ASCII checks sample what char_test verifies exhaustively.
  - Evidence: tests/stdlib/char_test.kai:1-21 asserts is_digit/lower/upper/alpha/alnum/space and the exact to_lower/to_upper results for all 128 codepoints. Exact mappings imply the idempotence and cross-folding identities at lines 43-50. The runners differ (`kai test` against `kai check --backend=c`, Makefile:1422 and 1426), but the functions under test are the same.
  - Copy that stays: tests/stdlib/char_test.kai:19
  - Defence: char_test.kai asserts all six classes and both exact mappings for all 128 codepoints, which implies both properties. The Char generator is also used by stage2/tests/test_chars.kai and the Bool generator by check_shrinking.kai. No script names these checks. tests/stdlib/README.md:29 says 12 properties and would need updating.
- **Second judge** (remove, net 23, risk low): char_test.kai checks every codepoint 0..127 for all classes and exact case mappings. The check generator for Char is printable ASCII only (harness_extra.h), so both properties are implied. test-stdlib-values and test-core-text run together in shard 3.

## `tests/stdlib/crypto_legacy_test.kai`

### 47-47  net 1, risk low, repeated-test-recipe
- **Claim** (P487-4, T4-redundant-test, 47-47): md5_hex([]) repeats the assertion already made as md5_hex(ascii("")).
  - Evidence: Line 26 asserts the same digest for the same input, since ascii("") is [].
  - Defence: ascii("") is [], so line 26 asserts the same digest for the same value.
- **Second judge** (remove, net 1, risk low): ascii("") evaluates to [], and the RFC 1321 test already asserts the same md5 hex for it.

### 50-56  net 7, risk low, repeated-test-recipe
- **Claim** (P487-5, T4-redundant-test, 50-56): The 'digest lengths' test is implied by the exact hex vectors.
  - Evidence: Lines 46-47 compare the full 40- and 32-digit digests of [], and lines 57-83 do so for many sizes. A wrong output length fails those exact comparisons.
  - Defence: Exact full-width hex comparisons at many sizes already fail on any wrong output length. The 255-byte input adds no length behaviour, and all byte values are pinned at lines 79-80.
- **Second judge** (remove, net 8, risk low): The exact hex vectors for empty and multi-block inputs fix the digest lengths at 20 and 16 bytes.

### 91-95  net 5, risk low, repeated-test-recipe
- **Claim** (P487-6, T4-redundant-test, 91-95): 'digests differ per input' is implied by the exact vectors.
  - Evidence: Dozens of distinct inputs are pinned to distinct exact digests (lines 25-83). A constant or input-ignoring hash fails them all.
  - Defence: Distinct inputs are pinned to distinct exact digests, so an input-ignoring hash fails them.
- **Second judge** (remove, net 6, risk low): The exact vectors over many different inputs, including runs differing only in length, fail for any digest that ignores part of its input.

## `tests/stdlib/http_loopback_test.kai`

### 88-135  net 15, risk low, repeated-test-recipe
- **Claim** (P487-10, X1-duplicate, 88-135): Three tests repeat the same listen/nursery/serve-one-reply/http.get scaffold.
  - Evidence: Lines 89-101, 105-117 and 121-134 differ only in the reply string and the assertions. A helper `get_once(reply) : Response` covers all three.
  - Defence: The three tests differ only in the reply and the asserts. The count is lower than claimed: a helper needs a listen-failure branch returning a Response (about 13 lines) and each test still needs 5-6 lines.
- **Second judge** (remove, net 15, risk low): The three tests share the listen, serve one reply and http.get scaffold. A get_once(reply) helper keeps the http.get path and every assertion. On listen failure it must return a Response that fails them, such as status 0.

### 224-237  net 8, risk low, repeated-test-recipe
- **Claim** (P487-11, X1-duplicate, 224-237): This test re-inlines the follow_case helper.
  - Evidence: follow_case (lines 167-176) does the same listen, nursery, serve_all and http.follow, and returns (result, seen). Its replies do not depend on the port.
  - Copy that stays: tests/stdlib/http_loopback_test.kai:167
  - Defence: follow_case (167-176) has the same scaffold and is in the same file. On listen failure it returns Err, so end_of still makes the assert fail.
- **Second judge** (remove, net 8, risk low): follow_case(replies, get_req, default policy) is the same scaffold. On listen failure it yields an ERR value and an empty list, so both assertions still fail.

### 239-255  net 8, risk low, repeated-test-recipe
- **Claim** (P487-12, X1-duplicate, 239-255): check_rewrite re-inlines follow_case.
  - Evidence: Same scaffold as lines 167-176, with post_req and the default policy.
  - Copy that stays: tests/stdlib/http_loopback_test.kai:167
  - Defence: Same scaffold as follow_case with post_req and the default policy; the effect row is compatible. Roughly 8 net lines after the call.
- **Second judge** (remove, net 8, risk low): check_rewrite repeats follow_case with post_req and the default policy, with matching effects. All assertions stay unchanged.

## `tests/stdlib/json_text_test.kai`

### 25-49  net 25, risk low, repeated-test-recipe
- **Claim** (P487-20, T4-redundant-test, 25-49): The encode scalar, array and object tests duplicate json_test.
  - Evidence: Same json_encode, same `kai test tests/stdlib` binary. Survivors are json_test.kai 360-370, 386-395 and 427-433 (scalars and escapes) and 435-452 (arrays and objects). Tuple syntax at 44-46 is only Pair sugar, and line 185 also uses it.
  - Copy that stays: tests/stdlib/json_test.kai:360
  - Defence: Compared assert by assert with json_test.kai's encode tests: the same branches are covered, including the mixed escape and verbatim runs. Both files build into the same kai test tests/stdlib binary. Nothing names json_text_test elsewhere.
- **Second judge** (remove, net 26, risk low): json_test.kai's encode tests call the same json_encode, run in the same tests/stdlib binary on both backends, and cover every scalar, escape, array and object shape asserted here.

### 73-80  net 7, risk low, repeated-test-recipe
- **Claim** (P487-21, T4-redundant-test, 73-80): The malformed-document rejections are covered by json_test.
  - Evidence: json_test.kai 30-39, 82-101, 131-137, 250-264 and 279-301 reject the same classes. Only "1.2.3" is unique, and one line is left out of the count for it.
  - Copy that stays: tests/stdlib/json_test.kai:250
  - Defence: "nope" looked unique, but json_report_test.kai:58 rejects "nulx" through the same json_scan and literal matcher. "1.2.3" takes the trailing-characters branch already covered ("1-", "0x10"). The others are covered in json_test.
- **Second judge** (remove, net 8, risk low): Same binary (tests/stdlib). json_test.kai has [1,] (255), { (280), unterminated strings (132), trailing garbage '1 2' (100) and bad literals ('nul', 30-39). '1.2.3' fails by the same trailing-text check as '1 2'.

### 102-108  net 5, risk low, repeated-test-recipe
- **Claim** (P487-22, T4-redundant-test, 102-108): The malformed-real rejections are covered by json_test.
  - Evidence: json_test.kai 82-101 rejects 1., 1e, 1e+ and .5. Only 1.2.3 differs.
  - Copy that stays: tests/stdlib/json_test.kai:82
  - Defence: These run followed by '}', unlike json_test's end-of-input cases. json_report_test covers the non-digit follower after an exponent or a dot ("1.5ex", "1.e5", "[1.]"), so the same branches are exercised.
- **Second judge** (remove, net 8, risk low): json_test.kai:82-101 rejects '1.', '1e', '1e+' and '.5' through the same number scanner. '1.2.3' inside an object fails at the expected-',' check, covered by the object rejections such as {"a":1 "b":2}. The number() helper stays in use.

### 153-177  net 24, risk low, repeated-test-recipe
- **Claim** (P487-23, T4-redundant-test, 153-177): The lone-surrogate and unknown-escape rejections, the UTF-8 width escapes and the surrogate pair tests repeat json_test cases.
  - Evidence: Survivors: json_test.kai 121-137 (escapes, open string), 193-205 (surrogates), 139-151 (widths), 184-191 (pairs) and 232-236 (raw UTF-8). Same decoder and runner.
  - Copy that stays: tests/stdlib/json_test.kai:184
  - Defence: Each assert maps to a branch covered in json_test or json_report_test (escapes, open string, lone surrogates, UTF-8 widths, pair bounds, raw UTF-8). Differences are only sample values such as D834 or \q.
- **Second judge** (remove, net 25, risk low): json_test.kai covers lone surrogates (193-205), unknown escapes (121-129), the open string (132), each UTF-8 width (139-151), surrogate pairs including both range ends (184-191) and raw non-ASCII (233-235). \q takes the same default escape arm.

### 190-198  net 8, risk low, repeated-test-recipe
- **Claim** (P487-24, T4-redundant-test, 190-198): 'decode rejects every malformed surrogate sequence' is nearly a subset of json_test's lone-surrogate test.
  - Evidence: json_test.kai 193-205 covers \uD83D, \uDC00, \uD83D\u0041, a doubled high surrogate, \uD83D\n and \uD83Dx. Only the unterminated "\uD83D at line 196 is unique and is left out of the count.
  - Copy that stays: tests/stdlib/json_test.kai:193
  - Defence: All asserts but the unterminated "\uD83D appear in json_test's lone-surrogate test. Move that one into json_test.kai (not into the block P487-23 deletes).
- **Second judge** (remove, net 10, risk low): Five inputs appear in json_test.kai:193-205. The unterminated "\uD83D takes the same branch of json_surrogate_pair (i+6 past the end returns None) as "\uD83Dx", which json_test asserts.

## `tests/stdlib/map_test.kai`

### 62-63  net 2, risk low, repeated-test-recipe
- **Claim** (P490-5, T4-redundant-test, 62-63): Binding registry["alice"] to a let and asserting it again repeats line 59.
  - Evidence: Line 59 asserts registry["alice"] == Some(10) on the same map.
  - Copy that stays: tests/stdlib/map_test.kai:59
  - Defence: Same map and key as line 59. Binding to an unannotated let exercises no other index path that I can identify; the assertion at 59 already infers the indexed expression.
- **Second judge** (remove, net 2, risk low): Same indexing expression and expected value as line 59, only bound to a let first.

## `tests/stdlib/path_test.kai`

### 14-14  net 1, risk low, repeated-test-recipe
- **Claim** (P490-3, T4-redundant-test, 14-14): path.join("", "x") repeats the empty-left branch already asserted by path.join("", "b") at line 7.
  - Evidence: Same function and branch in the same test block.
  - Copy that stays: tests/stdlib/path_test.kai:7
  - Defence: path.join returns b as soon as a is empty (stdlib/path.kai:165), so this takes the same branch as line 7. The literal 'x' adds nothing.
- **Second judge** (remove, net 1, risk low): Same empty-left branch of path.join as line 7, with a different letter.

### 46-47  net 2, risk low, repeated-test-recipe
- **Claim** (P490-4, T4-redundant-test, 46-47): ext("a.b/c") and ext("noext") repeat the cases ext("a.b/foo") and ext("foo").
  - Evidence: Lines 40 and 43 take the same branches in the same block.
  - Copy that stays: tests/stdlib/path_test.kai:43
  - Defence: path.ext works on the basename, and path_last_dot returns -1 for 'c' and 'noext' just as for 'foo'. Same branches as lines 40 and 43; no length threshold in the implementation.
- **Second judge** (remove, net 2, risk low): ext("a.b/c") and ext("noext") are the same shapes as lines 43 and 40.

## `tests/stdlib/regexp_ops_test.kai`

### 1-108  net 98, risk low, redundant-fixture
- **Claim** (P490-1, T4-redundant-test, 1-108): The file exercises the same public regexp surface (find, captures, find_all, replace, split, boundaries, bracket escapes, unknown escapes) as regexp_test.kai in the same test binary. The unknown-escape block (101-108) repeats exactly the pattern/error pairs of regexp_test.kai:458-463. The rest mostly differs only in literals. A few inputs are unique and could move across first (boundary replacement cases such as \Bb and 'a\b' on 'a_ a-').
  - Evidence: Both files are in the tests/stdlib package run by make test-stdlib-values with the same flags. docs/stdlib-roadmap.md:104 says regexp_test.kai pins every public function with no surviving non-equivalent mutant. docs/stdlib-regex-design.md and docs/stdlib-layout.md:649 name regexp_ops_test.kai and would need updating.
  - Copy that stays: tests/stdlib/regexp_test.kai:458
  - Defence: Searched tests, Makefile, CI, docs, tools and git log. The file is golden programs moved into test blocks (4d0e4d66f). The mutation sweep for regexp is credited to regexp_test.kai alone, which covers each API function, the error list and the Unicode boundaries. Keep by moving the \Bb and 'a_ a-' cases; optionally [\d\.] inside a class. The unqualified `Regex` use is incidental. docs/stdlib-layout.md:649 and docs/stdlib-regex-design.md need updating.
- **Second judge** (unsure, net 0, risk medium): Not a whole-file subset. Several assertions have no exact survivor in regexp_test.kai: Unicode \b replacements (81-83), \Bb and a\b marking (86-87), split with leading and trailing whitespace (75), $$ pattern replace (69) and \f\v. Only the unknown-escape block (101-108) is an exact repeat of regexp_test.kai:458-463 and could go on its own.
- **Second judge** (remove, net 105, risk low): Both files run in one 'kai test tests/stdlib' binary. Every feature asserted in regexp_ops_test has a counterpart in regexp_test (find, captures, find_all, replace, split, boundaries including non-ASCII, class escapes, identical unknown-escape errors). The few unique literals (\Bb, a\b on 'a-', [\d\.]) take the same parser and matcher paths (rx_escape_char's punctuation arm, the \b assertion). docs/stdlib-roadmap.md records a mutation sweep with regexp_test leaving no surviving non-equivalent mutant. Moving a few inputs first costs about 3 lines. Also update the two docs that name the file.
- **Second judge** (remove, net 98, risk low): regexp_test.kai is in the same test-stdlib-values binary on both backends and covers find, captures, find_all, replace, split, boundaries and bracket escapes, mostly more strictly. The unknown-escape block repeats its six pattern/error pairs. Before deleting, move the inputs it lacks: `[\d\.]+` on "v1.25x", the `\.\/\-` match, `\Bb` on "bb b", `a\b` succeeding on "a-", and `\f\v` not matching "a" (about 10 lines, already deducted). Nothing refers to the file by name.

## `tests/stdlib/regexp_test.kai`

### 527-531  net 5, risk low, repeated-test-recipe
- **Claim** (P491-1, T4-redundant-test, 527-531): 'compile_or_panic returns the same regex as compile' only matches one input with each. compile_or_panic already backs the re() helper used by nearly every test in the file, and compile is exercised by err_of.
  - Evidence: re() at line 5 calls regexp.compile_or_panic; err_of at lines 7-10 calls regexp.compile.
  - Copy that stays: tests/stdlib/regexp_test.kai:5
  - Defence: compile_or_panic is a match over compile (stdlib/regexp.kai:585-588). The re() helper runs its Ok arm in nearly every test, so compile's Ok payload stays exercised even if regexp_ops_test goes.
- **Second judge** (remove, net 6, risk low): compile_or_panic is a match on compile (regexp.kai:585-588), so every re() call in the file already uses compile's Ok payload, and compile_or_panic itself.

## `tests/stdlib/string_ops_test.kai`

### 33-57  net 19, risk low, repeated-test-recipe
- **Claim** (P491-3, T4-redundant-test, 33-57): The is_empty/reverse/case, drop_prefix and drop_suffix blocks repeat cases string_test.kai already covers with multibyte inputs through the same functions.
  - Evidence: string_test.kai:130-145 covers drop_prefix and drop_suffix for match, empty affix, whole string and miss. Lines 5-6 and 217-225 cover is_empty, reverse, to_upper and to_lower. Both files are in the same test binary.
  - Copy that stays: tests/stdlib/string_test.kai:130
  - Defence: drop_prefix and drop_suffix delegate to starts_with and ends_with, and the longer-affix miss is covered there. Match, empty, whole and miss are in string_test.kai:137-144. ASCII non-letter casing, absent from string_test, is covered by the property at core_text_properties_test.kai:128-135, run by test-core-text. The string mutation oracle in tests/stdlib/README.md does not include string_ops_test.
- **Second judge** (remove, net 19, risk low): PARTIAL. Remove drop_prefix and drop_suffix (41-57) and lines 34-36; string_test.kai:130-145 and 218-220 cover them. KEEP lines 37-38: they are the only asserts in tests/stdlib that string.to_upper/to_lower leave digits, space and punctuation unchanged.

### 76-106  net 28, risk low, repeated-test-recipe
- **Claim** (P491-4, T4-redundant-test, 76-106): The last_index_of/char_last_index_of and is_blank blocks re-test what string_test.kai tests. Several assertions are textually identical (lines 77-80 and 96).
  - Evidence: Lines 77-80 equal string_test.kai:261, 265, 266 and 267. char_last_index_of is covered at string_test.kai:272-280 and is_blank at 168-173 and 184-187. The long-input case at line 92 is the only one worth moving.
  - Copy that stays: tests/stdlib/string_test.kai:258
  - Defence: Nearly all duplicates string_test, string_boundaries and the inline is_blank test. Two assertions should move first, not one: line 84 (needle equal to the haystack, the m == n edge of kai_str_rfind, found nowhere else) as well as line 92. kai_str_rfind has no length threshold, so line 92 is only a longer scan.
- **Second judge** (remove, net 31, risk low): string_test.kai:258-280 covers overlap, empty needle, misses and multibyte byte vs codepoint offsets; is_blank is covered at string_test.kai:168-187 plus check_whitespace. kai_str_rfind is a plain byte loop, so the 70-byte input at line 92 exercises no special path.

### 160-172  net 13, risk low, repeated-test-recipe
- **Claim** (P491-5, T4-redundant-test, 160-172): The pad_left/pad_right block repeats padding behaviour covered by the width sweep in string_boundaries_test.kai and the multibyte cases in string_test.kai.
  - Evidence: string_boundaries_test.kai:25-39 compares pad_left and pad_right against concat for every width from -2 to len+2. string_test.kai:208-211 covers multibyte and too-narrow widths.
  - Copy that stays: tests/stdlib/string_boundaries_test.kai:25
  - Defence: pad_left and pad_right are a width comparison plus concat and repeat. The width grid at string_boundaries_test.kai:25-39 and string_test.kai:208-211 cover them, and line 171 (concat with repeat) is covered at string_test.kai:203 and 206.
- **Second judge** (remove, net 14, risk low): check_padding (string_boundaries_test.kai:25-39) sweeps widths below, at and above the length, including the empty string, and string_test.kai:208-211 uses another fill character. Line 171 repeats concat and repeat cases.

## `tests/stdlib/string_test.kai`

### 184-187  net 4, risk low, repeated-test-recipe
- **Claim** (P492-1, T4-redundant-test, 184-187): is_blank on each single whitespace character is already covered by the check_whitespace grid.
  - Evidence: string_boundaries_test.kai:41-63 asserts is_blank for 0..4 repetitions of space, tab, CR, LF and their mix.
  - Copy that stays: tests/stdlib/string_boundaries_test.kai:47
  - Defence: check_whitespace (string_boundaries_test.kai:41-63) asserts is_blank for space, tab, CR and LF at 0 to 4 repetitions, and that file is in the string mutation oracle.
- **Second judge** (remove, net 4, risk low): check_whitespace (boundaries test, 41-63) asserts is_blank on repeat(ws, 1) for space, tab, CR and LF, in the same test binary.

## `tests/stdlib/toml_test.kai`

### 139-156  net 9, risk low, repeated-test-recipe
- **Claim** (P492-3, T4-redundant-test, 139-156): The repeated/conflicting table and array-of-tables rejections repeat inputs from toml_structure_test.kai, which asserts the exact error line. Here they only assert that decode returns None.
  - Evidence: '[a]\nx = 1\nx = 2\n' matches toml_structure_test.kai:46, '[p]\nx = 1\n[[p]]\n' matches line 77, 'p = 1\n[[p]]\n' line 79, '[[p]]\nn = 1\n[p]\nx = 1\n' line 80 and the '[t]\n[t]' case line 99. '[a]\n[a.b]\n[a.b]\n' and '[[p]\n' are the unique inputs to keep.
  - Copy that stays: tests/stdlib/toml_structure_test.kai:41
  - Defence: Lines 140-144, 146 and 152-154 reach branches that toml_structure_test (lines 42-53, 77-80, 99) asserts with exact error lines, or that toml_test 196-197 already does. Keep 145 and 155. Caveat: 143, 144, 152 and 154 have no other copy inside toml_test.kai, the file credited with the mutation sweep, so a per-file mutate run would lose them. The suite that CI runs would not.
- **Second judge** (remove, net 12, risk low): PARTIAL. Remove the test at 139-147 and lines 152-154; toml_structure_test.kai (41-55, 73, 76-81, 99) and toml_test.kai:351 reject the same shapes with exact error lines. KEEP line 155 ("[[p]"), which has no survivor, and the enc asserts 150-151.

### 185-189  net 5, risk low, repeated-test-recipe
- **Claim** (P492-4, T4-redundant-test, 185-189): The 40-level nesting round-trip is contained in the 100000-level round_trip test in the same file. Both are past the driver switch.
  - Evidence: Lines 383-386 assert toml.round_trip(src) == Some(src) on the same array-nesting shape with n=100000.
  - Copy that stays: tests/stdlib/toml_test.kai:383
  - Defence: toml_array_loop is a single tail-recursive driver for every depth, so no cutoff remains. The depth-100000 round_trip at lines 383-386 uses the same source shape and contains depth 40.
- **Second judge** (remove, net 6, risk low): The test at 383-386 runs the same round_trip identity on the same nested-array shape at depth 100000, past the same driver switch.

### 340-347  net 4, risk low, repeated-test-recipe
- **Claim** (P492-5, T4-redundant-test, 340-347): Most of 'headers over literal values' repeats toml_structure_test.kai's inline-table and literal-array header tests with the same inputs and outputs.
  - Evidence: Line 341 matches toml_structure_test.kai:98, line 342 lines 90-91 and line 346 line 86. Only the [t.u] case (343) and the two-element [[p]] append (345) add coverage.
  - Copy that stays: tests/stdlib/toml_structure_test.kai:83
  - Defence: Lines 341, 342, 344 and 346 duplicate toml_structure_test.kai 98, 90, 84 and 86; the claim missed that 344 also matches. Keep 343 ([t.u]) and 345 (two-element literal append).
- **Second judge** (remove, net 4, risk low): PARTIAL. Remove lines 341, 342, 344 and 346, which match toml_structure_test.kai:98, 90, 84 and 86. KEEP 343 (sub-table header under an inline table) and 345 (two-element literal extension), which have no survivor.
