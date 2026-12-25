# single-corrections

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. These save no lines; confirmed by the reader and one defender.

## `.github/workflows/daily.yml`

- **24-26** (P265-5, C4-false-comment): Comment says the parts are disjoint and union to `make daily`. Neither holds.
  - Evidence: test-doc-blocks is a `tier1` prerequisite (Makefile:623) that no shard, tier1-unsharded or daily-tail runs (Makefile:686 calls it the exception). rc-leak-gate runs as two halves in shards 4 and 5 and again whole in tier1-unsharded.
  - Defence: Fix the text, do not remove it. The Makefile says test-doc-blocks is the exception that no shard runs, and tier1-unsharded and daily-tail do not list it either, although `tier1` requires it. rc-leak-gate appears in shards 4 and 5 and again whole in unsharded. So the parts are neither disjoint nor equal to `make daily`.

- **134-136** (X-comments-history-126, C2-history): Tags here and '2026-06-16 failure run' at 136
  - Evidence: dated incident
  - Defence: Only the dated 2026-06-16 incident is history; the label-must-exist trap stays.

## `.github/workflows/doc-blocks-main.yml`

- **71-72** (P265-12, C4-false-comment): The header promises that a failure opens an issue, but `if: failure()` skips the step when the job times out (reported as cancelled).
  - Evidence: Lines 3-5 and line 72. The sibling workflows use `failure() || cancelled()` (daily.yml:127, main-full-notify.yml) for this reason. Job timeout-minutes is 60.
  - Defence: Confirmed by reading. The job has timeout-minutes: 60 and the step is `if: failure()`, so a timeout (cancelled) files nothing. The fix is `failure() || cancelled()`, as the sibling workflows do; nothing is removed.

## `.github/workflows/linux-aarch64.yml`

- **3-6** (P265-13, C4-false-comment): Claims every other aarch64 job runs macOS, so this is the one place aarch64 Linux is exercised.
  - Evidence: release.yml:51-53 and llvm-prebuilt.yml build and verify on ubuntu-24.04-arm, and this file's own tarball and install jobs do too. Only the narrower claim (C backend under system GCC) may hold.
  - Defence: llvm-prebuilt.yml and release.yml have ubuntu-24.04-arm matrix entries, and this file's tarball and install jobs run there too. The sentence needs narrowing to the C backend under system GCC with the runtime gates. The comment itself is worth keeping.

## `.github/workflows/rc-detector.yml`

- **8-13** (P265-19, C4-false-comment): Says the detector is NOT a per-PR merge gate, but the required tier1-native check gates on it when the path filter matches.
  - Evidence: tier1-native.yml:762-769: 'RC self-host detector on the shared native build, path-gated; the `tier1-native` aggregator gates on it when it runs'.
  - Defence: The tier1-native aggregator fails when rcdet is true and the rc-detector result is not success, and tier1-native is a required check. 'NOT a per-PR merge gate' is false. Reword to 'path-gated'; the rest of the comment is useful.

## `.github/workflows/tier1-native.yml`

- **3-23** (X-comments-history-128, C2-history): 'KIR Lane 1.2', 'since the Lane 1.5 flip'
  - Evidence: plan labels
  - Defence: Lane 1.2/1.5 labels; the always-on rationale stays.

- **200-201** (P268-15, C4-false-comment): The timeout comment says the release boot compiles the whole compiler twice, but this job takes one hop.
  - Evidence: The workflow env at line 61 sets KAIC_BOOT_HOPS: 1, and build-native does not override it. tools/kaic-boot.sh says HOPS=1 makes a kaic2-class boot emit the output C itself, one hop. The sentence is true only for bootstrap-native (HOPS 2).
  - Defence: With KAIC_BOOT_HOPS 1, tools/kaic-boot.sh emits the C in one hop, so only the 'twice' clause is false for build-native. Keep the invariant that the timeout equals tier1-mn-corpus's scheduled build-native.

## `.github/workflows/tier1.yml`

- **219-220** (P268-16, C4-false-comment): The build job's comment says the release boot compiles the whole compiler twice, but build runs with one hop.
  - Evidence: The workflow env sets KAIC_BOOT_HOPS: 1 and build does not override it; only bootstrap sets 2. See the hop description in tools/kaic-boot.sh.
  - Defence: tier1.yml's workflow env sets KAIC_BOOT_HOPS: 1 and only bootstrap and some consumers override it, so 'twice' is false for build. Keep the headroom sentence, which explains the ceiling.

- **654-654** (P268-20, C4-false-comment): The shard-3 step name claims it runs the namespace-collision C-modular axes. It does not.
  - Evidence: The Makefile tier1-shard-3 recipe has no namespace-collision target. test-namespace-collisions-modular-axes is run by tier1-shard-7. The Makefile comment above tier1-shard-2 is equally stale.
  - Defence: The Makefile tier1-shard-3 recipe has no namespace-collision target; test-namespace-collisions-modular-axes runs in shard 7. No tool reads the step name.

- **663-669** (P268-21, C4-false-comment): The shard-4 comment says that with TIER1_SELFHOSTS=0 'only the light slice runs'.
  - Evidence: The Makefile tier1-shard-4 recipe skips only the modular self-host and escape gate under ifneq. rc-leak-gate 1/2 and field-types 1/8 and 4/8 still run. The flag also gates shard 10, which the comment at 118-120 and the echo at 136 omit.
  - Defence: With TIER1_SELFHOSTS=0 shard 4 still runs rc-leak-gate and field-types, so 'only the light slice runs' is false. Reword rather than delete: the warning that a job-level if would hang the required check is a real trap.

- **1226-1237** (P271-36, C4-false-comment): The aggregator comment and step name list what gates tier1 but omit tier1-gcc15 (the comment also omits doc-blocks).
  - Evidence: needs at line 1232 includes tier1-gcc15 and doc-blocks, and lines 1273-1275 fail on gcc15.
  - Defence: needs includes doc-blocks and tier1-gcc15 and both fail the aggregator. The comment omits both and the step name omits gcc15.

## `.gitignore`

- **16-17** (X-comments-history-125, C2-history): 3 tagged lines
  - Evidence: tag match
  - Defence: Issue tags in .gitignore; pattern explanations stay.

## `Makefile`

- **70-934** (X-comments-history-83, C2-history): 15 tagged blocks
  - Evidence: e.g. 'issue #233', 'PR #236 contract'
  - Defence: Issue tags in root Makefile comments; 'lane' used as ordinary workflow wording should stay.

- **344-345** (P271-22, C4-false-comment): The parenthetical '(daily)' for prune-differential-combos has no implementing line in daily.
  - Evidence: daily-tail (line 1630) does not list it. It runs only through the prune-differential.yml workflow (set: combos). docs/build-system.md:343 also claims daily-tail.
  - Defence: daily-tail does not list prune-differential-combos. docs/build-system.md:343 repeats the false claim and needs the same fix.

- **625-625** (P271-7, C4-false-comment): The tier1 OK message claims a canonical-only alias audit that tier1 does not run, and '240 fixtures' for the RC leak ledger.
  - Evidence: test-canonical-aliases is not a tier1 prerequisite (only in FAST_GATES). tools/baselines/rc-leak/ holds 474 files.
  - Defence: The message is on line 624 (line 625 is blank). test-canonical-aliases is not in the tier1 prerequisites, and tools/baselines/rc-leak holds 474 files, not 240.

- **721-722** (P271-10, C4-false-comment): Says the C-modular namespace-collision axes run on shard 3. They run on shard 7.
  - Evidence: test-namespace-collisions-modular-axes is invoked at line 774 in tier1-shard-7. Shard 3 does not run it.
  - Defence: test-namespace-collisions-modular-axes is invoked in tier1-shard-7, not shard 3. The rest of the comment (ratchet status is read per runner) is valid.

- **813-815** (P271-11, C4-false-comment): 'kai info smoke (no kaic2 required)' contradicts the target's kaic2 prerequisite and the script's use of bin/kai.
  - Evidence: Line 816 is `test-info: kaic2`. tools/test-info.sh sets KAI="$ROOT/bin/kai".
  - Defence: test-info depends on kaic2 and tools/test-info.sh runs bin/kai, so 'no kaic2 required' is false.

- **969-972** (P271-5, C4-false-comment): The catch-all walker comment sits above test-diag-channel-audit, but it describes test-walker-catchall-audit at line 986 (move it).
  - Evidence: tools/walker-catchall-audit.sh is the ExprKind/Decl catch-all ratchet with --self-test. The diag-channel recipe has no self-test.
  - Defence: The text describes the ExprKind/Decl catch-all ratchet with --self-test (tools/walker-catchall-audit.sh header). diag-channel-audit checks diagnostic printing and its recipe has no self-test. Move the comment and give diag-channel its own.

- **989-1002** (P271-6, C4-false-comment): The KAI_HOT_ONLY / thread-local hoist comment sits above test-asan-switch-gate, but it describes test-tls-hoist-gate at line 1007 (move it).
  - Evidence: It talks about --owner, gen-runtime-bc.sh in the middle and the .bc file, all of which are in the tls recipe. asan-switch-gate.sh checks swapcontext ASan annotations.
  - Defence: The comment describes --owner, the generator in the middle and the .bc file, all in test-tls-hoist-gate. asan-switch-gate.sh checks ASan annotations on stack switches. The content is a real invariant: move it, do not delete it.

- **1039-1040** (P271-12, C4-false-comment): Says the fmt width gate runs over 18 fixtures. There are 44.
  - Evidence: ls examples/fmt/width/*.kai | wc -l = 44.
  - Defence: examples/fmt/width has 44 .kai files. Drop the number.

- **1044-1674** (X-comments-history-84, C2-history): 15 tagged blocks (23 lines)
  - Evidence: e.g. 'Option E audit... closed 2026-05-17'
  - Defence: Issue tags and dated notes; keep usage instructions such as 'run before and after'.

- **1203-1204** (P271-14, C4-false-comment): test-check header says four result lines and '4/4 checks passed'. The recipe requires 5 and '5/5'.
  - Evidence: Lines 1213 and 1217 test for 5 OK lines and '^5/5 checks passed$'.
  - Defence: The recipe requires 5 OK lines and '5/5 checks passed'; the header says four and 4/4.

- **1624-1628** (P271-19, C4-false-comment): The daily comment says seven tier1 shards, and the daily OK message claims an RC budget that it does not run.
  - Evidence: daily.yml runs tier1-shard-1..11. test-rc-budget is in neither the tier1 prerequisites nor daily-tail (line 1630).
  - Defence: daily.yml runs shards 1-11, not seven. `make daily` is tier1 plus daily-tail and neither includes test-rc-budget. Nuance: the CI daily does run it through shard 1's kaic2-gates-subject, but that path never prints this message.

## `benchmarks/hashmap/hashmap_vs_map.kai`

- **3-5** (P274-8, C2-history): The header cites an issue number and the task it asked for.
  - Evidence: 'Issue #374: compare ... and document the crossover.' The repo CLAUDE.md bans issue numbers in comments.
  - Defence: Issue number in a comment, which CLAUDE.md line 130 bans. The comparison description and N sweep are durable, so reword the lines.

## `benchmarks/rb-tree/run.sh`

- **19-19** (P274-5, C4-false-comment): The usage line says median of 5.
  - Evidence: Line 38 sets RUNS=7, and README.md says median of 7.
  - Defence: Line 19 says median of 5, while RUNS=7 and the README says 7. Fix the number.

- **24-24** (P274-6, C2-history): Process narration: 'that is the number the perf lanes gate on'.
  - Evidence: Lanes are workflow context. The durable fact is that callgrind gives a host-independent count.
  - Defence: Only the clause 'that is the number the perf lanes gate on' is process narration. The callgrind pointer on lines 22-24 is durable. Grep of CI and Makefiles found no callgrind gate on this script.

## `demos/9d9l/weather/main.kai`

- **11-14** (P274-24, C4-false-comment): Says the default cities keep the demo usable under `make -C demos verify`.
  - Evidence: demos/Makefile discovers only */main.kai, so demos/9d9l/weather is not included. It runs under `make -C demos/9d9l verify`.
  - Defence: demos/Makefile globs */main.kai only, so `make -C demos verify` never includes 9d9l/weather. Fix the path to demos/9d9l.

## `demos/blackjack/main.kai`

- **1-1** (P274-26, C4-false-comment): Says the dealer plays to 17. No dealer play exists.
  - Evidence: deal() takes two cards each and prints them. dealer_min is discarded.
  - Defence: Read the whole file: two cards each are dealt and printed, with no dealer play. Fix the comment.

## `demos/collatz/main.kai`

- **1-2** (P274-30, C2-history): Milestone id 'm12.6 —' in the comment. Reword it without the label.
  - Evidence: A plan label; the sentence about the requires clause is current.
  - Defence: Milestone label only; reword it. The requires explanation stays.

## `demos/concurrent/main.kai`

- **1-29** (X-comments-history-161, C2-history): About 25 demo headers carry milestone/issue tags; line 29 cites absent project_stage0_bugs.md (also examples/effects/m8_7_actor_self_send.kai:8, m8_9_supervision_pattern.kai:26)
  - Evidence: basename check; tagged_comments.txt
  - Defence: Milestone tags and an absent project_stage0_bugs.md; keep the closure-capture workaround explanation.

## `demos/vs/java/main.kai`

- **1-13** (P277-26, C4-false-comment): Header promises units of measure and `Money<USD> where >= 0` in the type, but the demo uses plain Int and declares no unit.
  - Evidence: Line 43 `balance: Int where >= 0`; no Money or USD anywhere outside comments.
  - Defence: The code uses plain Int with no unit, so the Money<USD> claim is false. requires, ensures and refinements are present, so only that part needs rewording.

## `docs/formal/Naming.lean`

- **255-256** (P277-8, C4-false-comment): The comment says transitivity 'would be the thing to fail. It does not', then says the rule is not transitive.
  - Evidence: The theorem below (257-261) is slotCompat_is_not_transitive, so transitivity does fail.
  - Defence: The comment says transitivity does not fail and in the next clause says the rule is not transitive, which the theorem below proves. Needs a reword.

## `examples/actors/dual_actor_send_only.kai`

- **19-22** (P277-34, C4-false-comment): Comment says the inner Actor[Reply] handler wraps the outer Actor[Request] handler; the nesting is the reverse.
  - Evidence: Lines 23-28: the first with_mailbox (Request pid) encloses the second (Reply pid).
  - Defence: The Request with_mailbox encloses the Reply one, so the comment states the nesting backwards.

## `examples/actors/receive_timeout_none.kai`

- **1-1** (P277-35, C2-history): Issue number in the fixture header.
  - Evidence: '# issue #638 — receive_timeout on an empty mailbox ...'
  - Defence: Issue number in a comment, banned by the repo CLAUDE.md. Drop the prefix and keep the description.

## `examples/actors/receive_timeout_race_deadline.kai`

- **1-1** (P277-36, C2-history): Issue number in the fixture header.
  - Evidence: '# issue #638 — deadline-before-message race'
  - Defence: Issue number prefix only; the rest of the header carries the use-after-free invariant and stays.

## `examples/actors/receive_timeout_race_message.kai`

- **1-1** (P277-37, C2-history): Issue number in the fixture header.
  - Evidence: '# issue #638 — message-before-deadline race'
  - Defence: Issue number prefix only; keep the description.

## `examples/actors/receive_timeout_some.kai`

- **1-1** (P277-38, C2-history): Issue number in the fixture header.
  - Evidence: '# issue #638 — receive_timeout returns Some(msg)'
  - Defence: Issue number prefix only; keep the description.

## `examples/cache/corec_cold_warm_identical.sh`

- **12-13** (P280-25, C4-false-comment): The comments state 12 core blobs (also at lines 52 and 70), but the core module set is 16.
  - Evidence: core_module_files() in stage2/compiler/modules_paths.kai lists 16 files. The script only checks n != 0.
  - Defence: core_module_files() lists 16 files. Lines 52 and 70 repeat the stale 12. The script only checks that the count is not zero.

## `examples/cache/corec_corrupt_blob.sh`

- **6-10** (P280-23, C4-false-comment): The header and the comment at lines 32-35 say the header still validates after truncation and only the AST decoder catches it. The header carries a payload checksum, so truncation is rejected by the header check.
  - Evidence: cache_read_header (stage2/compiler/cache.kai) returns None when the stored sum differs from ck_sum_hex over the payload.
  - Defence: False as claimed: the header is 92 bytes and carries a payload checksum, so a blob truncated to 100 bytes is rejected by cache_read_header, not by the AST decoder. Rewrite this and lines 32-35.

## `examples/cache/corec_version_bump.sh`

- **4-7** (P280-24, C4-false-comment): The header says a brew upgrade that bumps the kaikai version invalidates every core blob through the header's version field. That field is a constant.
  - Evidence: stage2/compiler/cache.kai: `fn cache_kaikai_version_hash() : Int = 2`, not derived from the release version.
  - Defence: cache_kaikai_version_hash() is the constant 2 and nothing in the tree derives it from the release. Upgrades are separated by the toolchain-id cache directory, not this field. Rewrite the comment.

## `examples/cache/typedc_cut_native_entry_copy.sh`

- **2-16** (P280-26, C4-false-comment): The header says the typed cut must reach the native build path and that the native backends compile a copy of the entry from a scratch directory. The script only emits C, and the wrapper's native paths pass the user's source path.
  - Evidence: tools/kai/cli_native.kai:191 and the emit_whole function pass p.job.src to kaic2; no entry copy exists there. No --emit=native anywhere in the script, so a native-path caching regression passes (T2).
  - Defence: cli_native.kai passes p.job.src in both native paths, so the header's 'native backends compile a copy' is stale, and the script never emits native. The gate itself should stay: cli_group compile_in still builds a generated entry outside the source directory, where --user-cache-dir matters. Fix the comment only.

## `examples/cache/typedc_iface_hash_gates.sh`

- **2-2** (P283-11, C2-history): Issue number in the header.
  - Evidence: '(issue #1428)'; repo CLAUDE.md bans issue numbers in comments.
  - Defence: Issue number in a comment, banned by the repo rules. Reword in place.

## `examples/cache/userb_cold_warm_identical.sh`

- **2-2** (P283-12, C2-history): 'Phase B' plan label.
  - Evidence: '# Phase B user-cache POSITIVE differential fixture'.
  - Defence: 'Phase B' is a plan label. Keep the rest of the header.

## `examples/cache/userb_corrupt_blob.sh`

- **2-2** (P283-13, C2-history): 'Phase B' plan label and fixture numbering.
  - Evidence: 'Phase B user-cache invalidation fixture #5'.
  - Defence: Plan label and fixture numbering; nothing consumes them.

## `examples/cache/userb_edit_source.sh`

- **2-2** (P283-14, C2-history): 'Phase B' plan label and fixture numbering.
  - Evidence: 'Phase B user-cache invalidation fixture #1'.
  - Defence: Plan label and fixture numbering; nothing consumes them.

## `examples/cache/userb_edit_transitive.sh`

- **2-2** (P283-15, C2-history): 'Phase B' plan label and fixture numbering.
  - Evidence: 'Phase B user-cache invalidation fixture #3'.
  - Defence: Plan label and fixture numbering; nothing consumes them.

## `examples/cache/userb_version_bump.sh`

- **2-2** (P283-16, C2-history): 'Phase B' plan label and fixture numbering.
  - Evidence: 'Phase B user-cache invalidation fixture #4'.
  - Defence: Plan label and fixture numbering; nothing consumes them.

## `examples/diagnostics/m11_t4_ok_correct_arity.kai`

- **1-4** (P285-1, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1.x Template 4 regression'.
  - Defence: Milestone and template label; the numbering is defined only in a lane-experience doc. Keep the description.

## `examples/diagnostics/m11_t4_too_few_args.kai`

- **1-1** (P285-2, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1.x Template 4'.
  - Defence: Milestone label. Reword in place so diagnostic line numbers do not move.

## `examples/diagnostics/m11_t4_too_many_args.kai`

- **1-1** (P285-3, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1.x Template 4'.
  - Defence: Milestone label. Reword in place.

## `examples/diagnostics/m11_t4_zero_args_to_unary.kai`

- **1-1** (P285-4, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1.x Template 4'.
  - Defence: Milestone label. Reword in place.

## `examples/diagnostics/m11_t5_multi_missing_effect.kai`

- **1-5** (P285-5, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1.x Template 5', 'same m11 v1 shape'.
  - Defence: Milestone label and 'm11 v1 shape'. Keep the once-per-missing-effect statement.

## `examples/diagnostics/m11_t5_ok_effect_declared.kai`

- **1-1** (P285-6, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1.x Template 5 regression'.
  - Defence: Milestone label.

## `examples/diagnostics/m11_t5_partial_row_missing.kai`

- **1-1** (P285-7, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1.x Template 5'.
  - Defence: Milestone label.

## `examples/diagnostics/m11_t5_single_missing_effect.kai`

- **1-1** (P285-8, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1.x Template 5'.
  - Defence: Milestone label.

## `examples/diagnostics/m11_v1_match_wildcard_ok.kai`

- **1-1** (P285-9, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1 Template 2 regression'.
  - Defence: Milestone label.

## `examples/diagnostics/m11_v1_nonexhaustive_match.kai`

- **1-1** (P285-10, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1 Template 2'.
  - Defence: Milestone label.

## `examples/diagnostics/m11_v1_type_mismatch.kai`

- **1-1** (P285-11, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1 Template 1'.
  - Defence: Milestone label.

## `examples/diagnostics/m11_v1_unbound_name.kai`

- **1-1** (P285-12, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1 Template 3'.
  - Defence: Milestone label.

## `examples/diagnostics/m11_v1_unbound_no_match.kai`

- **1-1** (P285-13, C2-history): Milestone and template plan label.
  - Evidence: 'm11 v1 Template 3 regression'.
  - Defence: Milestone label.

## `examples/doc/doc_holes.kai`

- **1-1** (P284-16, C2-history): Issue number in the fixture header.
  - Evidence: '(issue #681)'.
  - Defence: Issue number. Edit in place so line positions do not move.

## `examples/editions/edition_hanga_roa_pipe/box.kai`

- **1-3** (P284-12, C2-history): Issue numbers in the comment.
  - Evidence: 'Issue #603 fixture support', '(#594)'.
  - Defence: Issue numbers only; reword, keeping the description.

## `examples/editions/edition_hanga_roa_pipe/main.kai`

- **1-3** (P284-13, C2-history): Issue numbers in the header.
  - Evidence: 'Issue #603', '#594'.
  - Defence: Issue numbers in the header.

## `examples/editions/edition_missing_field/main.kai`

- **1-3** (P284-10, C4-false-comment): Says the repo EDITION value is tongariki today.
  - Evidence: The EDITION file contains hanga-roa.
  - Defence: EDITION contains hanga-roa (flipped in 7989f22a3); the comment says tongariki.

## `examples/editions/edition_tongariki_pipe/main.kai`

- **1-4** (P284-14, C2-history): Issue numbers in the header.
  - Evidence: 'Issue #603', '(#594)'.
  - Defence: Issue numbers in the header.

## `examples/editions/edition_unknown_error/main.kai`

- **1-1** (P284-15, C2-history): Issue number in the header.
  - Evidence: '# Issue #603'.
  - Defence: Issue number; the .err.expected does not depend on it.

## `examples/effects/alias_hardcoded_row.kai`

- **1-3** (X-comments-history-152, C2-history): Fixture headers with issue/milestone/lane tags: 181 files, 184 blocks, 257 lines in examples/effects
  - Evidence: mechanical, not individually read; <tmp>
  - Defence: Sampled headers are issue/milestone provenance; strip in place, as some .err.expected files pin line numbers.

## `examples/effects/array_local_masks_mutable.kai`

- **1-1** (P286-21, C2-history): Issue number in the comment header.
  - Evidence: '# issue #252'; the repo bans issue numbers in comments.
  - Defence: Banned issue number; drop only the prefix, keep the masking description.

## `examples/effects/array_mutable_explicit.kai`

- **1-1** (P286-22, C2-history): Issue number in the comment header.
  - Evidence: '# issue #251'.
  - Defence: Banned issue number; keep the rest of the line. Stdout golden unaffected.

## `examples/effects/array_mutable_required.kai`

- **1-1** (P286-23, C2-history): Issue number in the comment header.
  - Evidence: '# issue #251'.
  - Defence: Banned issue number; keep the rest. The .err.expected holds no line numbers.

## `examples/effects/array_read_only_no_mutable.kai`

- **1-1** (P286-24, C2-history): Issue number in the comment header.
  - Evidence: '# issue #251'.
  - Defence: Banned issue number; keep the rest.

## `examples/effects/file_stream_open_missing.kai`

- **1-1** (P286-40, C2-history): Issue number and phase label.
  - Evidence: '# Issue #771 Phase 1'.
  - Defence: Banned issue number and phase label; keep 'negative path' text.

## `examples/effects/file_stream_roundtrip.kai`

- **1-1** (P286-41, C2-history): Issue number and phase label.
  - Evidence: '# Issue #771 Phase 1'.
  - Defence: Banned issue number and phase label; keep the rest.

## `examples/effects/finally_discard_bracket.kai`

- **1-4** (P286-43, C2-history): 'before finally its release was unreachable' narration.
  - Evidence: The present-tense fact is that the discard longjmps over the producer frame.
  - Defence: Only 'before finally ... was unreachable' is historical; the rationale (discard longjmps over the producer frame) is needed. Reword to 'without finally'; no net lines.

## `examples/effects/foreign_prelude.kai`

- **1-1** (P286-44, C2-history): Issue number header.
  - Evidence: '# Issue #80 regression'.
  - Defence: Only the 'Issue #80 regression' prefix is banned; the rest of the header explains why two distinct instantiations are needed and stays.

## `examples/effects/foreign_prelude_lib.kai`

- **20-23** (P286-46, C2-history): Refers to the 'R1 fix' instead of just stating the implicit type parameter rule.
  - Evidence: 'The R1 fix promotes lowercase names ...'.
  - Defence: 'R1 fix' label only. The implicit type parameter rule and its failure mode are durable; rephrase in place.

- **34-41** (P286-47, C4-false-comment): Comments name the type parameters [T, S] while the declarations use [t, s].
  - Evidence: Lines 37 and 43 declare ask_then[t, s] and with_reader[t, s].
  - Defence: Comments say [T, S] and Reader[T] but declarations use [t, s] and Reader[t]. Fix the case, keep the content.

## `examples/effects/issue_1067_trap_in_fiber_contained.kai`

- **1-10** (P289-46, C2-history): Issue number in header; rewrite without it.
  - Evidence: 'Regression for issue #1067.'
  - Defence: Issue number only; reword. No sidecar or gate reads it.

## `examples/effects/issue_1093_div_by_zero_traps.kai`

- **1-4** (P289-49, C2-history): Issue number in comment.
  - Evidence: 'Regression for issue #1093.'
  - Defence: Issue number only; keep the trap-not-UB text.

## `examples/effects/issue_1093_div_normal_ok.kai`

- **1-3** (P289-50, C2-history): Issue number in comment.
  - Evidence: 'Regression for issue #1093.'
  - Defence: Issue number only.

## `examples/effects/issue_1093_div_overflow_traps.kai`

- **1-3** (P289-51, C2-history): Issue number in comment.
  - Evidence: 'Regression for issue #1093.'
  - Defence: Issue number only.

## `examples/effects/issue_1093_mod_by_zero_traps.kai`

- **1-2** (P289-52, C2-history): Issue number in comment.
  - Evidence: 'Regression for issue #1093.'
  - Defence: Issue number only.

## `examples/effects/issue_141_log_default.kai`

- **1-8** (P289-54, C2-history): Issue number in header.
  - Evidence: 'Issue #141'.
  - Defence: Issue number only; the test-log-asan note stays.

## `examples/effects/issue_1565_handler_alias_shadow.kai`

- **1-4** (P289-58, C2-history): Issue number in header.
  - Evidence: 'issue #1565'.
  - Defence: Issue number only.

## `examples/effects/issue_1970_cancel_raise_direct_handler.kai`

- **1-3** (P289-80, C2-history): 'Case B' plan label.
  - Evidence: Line 1.
  - Defence: Plan label; reword.

## `examples/effects/issue_1970_nursery_reraise_handler_nested.kai`

- **1-4** (P289-81, C2-history): 'Case C' plan label.
  - Evidence: Line 1.
  - Defence: Plan label; reword.

## `examples/effects/issue_1970_nursery_reraise_handler_root.kai`

- **1-5** (P289-82, C2-history): 'Case A' plan label.
  - Evidence: Line 1.
  - Defence: Plan label; reword.

## `examples/effects/issue_308_stdlib_log_unchanged.kai`

- **1-6** (P289-59, C2-history): Issue number in header.
  - Evidence: 'Issue #308'.
  - Defence: Issue number only.

## `examples/effects/issue_501_handler_no_resume_string.kai`

- **1-4** (P289-62, C2-history): Issue number in header.
  - Evidence: 'issue #501'.
  - Defence: Issue number only.

## `examples/effects/issue_501_handler_no_resume_unused.kai`

- **1-3** (P289-63, C2-history): Issue number and 'the volatile fix'.
  - Evidence: Lines 1-3.
  - Defence: Issue number; reword 'volatile fix' as the volatile qualifier.

## `examples/effects/issue_763_spawn_actor_policy_block_sender.kai`

- **1-14** (P289-70, C2-history): Issue number in header.
  - Evidence: 'Issue #763'.
  - Defence: Issue number only; the happens-before explanation stays.

## `examples/effects/issue_997_spawn_cell_transitive_rejected.kai`

- **1-4** (P289-75, C2-history): Issue number in comment.
  - Evidence: '#997'.
  - Defence: Issue number only.

## `examples/effects/issue_997_spawn_cell_write_rejected.kai`

- **1-4** (P289-76, C2-history): Issue number in comment.
  - Evidence: '#997'.
  - Defence: Issue number only.

## `examples/effects/issue_997_spawn_inner_cell_ok.kai`

- **1-4** (P289-77, C2-history): Issue number and 'the fix' wording.
  - Evidence: '#997 control'.
  - Defence: Issue number and 'the fix' wording.

## `examples/effects/issue_997_spawn_no_cell_ok.kai`

- **1-3** (P289-78, C2-history): Issue number in comment.
  - Evidence: '#997 control'.
  - Defence: Issue number only.

## `examples/effects/issue_997_spawn_shadowed_cell_ok.kai`

- **1-4** (P289-79, C2-history): Issue number in comment.
  - Evidence: '#997 control'.
  - Defence: Issue number only.

## `examples/effects/m7a_6e_discard_resume.kai`

- **1-11** (P289-90, C2-history): m7a #6e milestone labels.
  - Evidence: Lines 1 and 3.
  - Defence: Milestone labels only; the discard semantics stay.

## `examples/effects/m7a_6f_clause_typed.kai`

- **1-5** (P289-91, C2-history): Milestone label and 'now type-check'.
  - Evidence: Lines 1-2.
  - Defence: Milestone label and 'now'.

## `examples/effects/m7a_7_default_env.kai`

- **1-5** (P289-93, C2-history): 'm7a #7' label.
  - Evidence: Line 1.
  - Defence: Milestone label only.

## `examples/effects/m7a_7_default_stdin.kai`

- **1-4** (P289-94, C2-history): 'm7a #7' label.
  - Evidence: Line 1.
  - Defence: Milestone label only.

## `examples/effects/m7b_11_followup_arity_error.kai`

- **1-3** (P289-95, C2-history): 'm7b #11j' label.
  - Evidence: Line 1.
  - Defence: Milestone label only; sidecar has no line numbers.

## `examples/effects/m7b_11_followup_diag_type_args.kai`

- **1-5** (P289-96, C2-history): 'm7b #11k' label.
  - Evidence: Line 1.
  - Defence: Milestone label only.

## `examples/effects/m7b_11_followup_resume_type.kai`

- **1-4** (P289-97, C2-history): 'm7b #11l' label.
  - Evidence: Line 1.
  - Defence: Milestone label only.

## `examples/effects/m7b_11_writer_basic.kai`

- **1-5** (P289-99, C2-history): Milestone label and 'The brief asks' task context.
  - Evidence: Lines 1 and 4.
  - Defence: Label and 'The brief asks'.

## `examples/effects/net_udp_localhost.kai`

- **1-4** (P295-2, C2-history): The header opens with a milestone tag and issue number (net-udp-v1, issue #354).
  - Evidence: The repo rules ban issue numbers in comments. The spec pointer and the description can stay.
  - Defence: Milestone tag and issue number are banned in comments. Rewording keeps the spec and runtime pointers, so about no net lines. Searched the name across the tree: only docs and wasm-parity-baseline refer to it, by path.

## `examples/effects/process_basic.kai`

- **1-1** (P295-9, C2-history): Issue number in the header (Issue #126).
  - Evidence: The repo rules ban issue numbers in comments. Reword the line without it.
  - Defence: Issue number in a header. The rest of the header holds a real fork/stdio-buffering trap (referenced by process_piped_capture) and must stay.

## `examples/effects/process_piped_big.kai`

- **1-1** (P295-10, C2-history): Issue number in the header (#1591).
  - Evidence: Tracker id. The description stands without it.
  - Defence: Tracker id only. The pipe-capacity and close_stdin invariants stay. No consumer reads the header.

## `examples/effects/process_piped_capture.kai`

- **1-1** (P295-11, C2-history): Issue number in the header (#1591).
  - Evidence: Tracker id.
  - Defence: Tracker id only. The rest of the header stays.

## `examples/effects/process_piped_pager.kai`

- **1-1** (P295-12, C2-history): Issue number in the header (#1591).
  - Evidence: Tracker id.
  - Defence: Tracker id only. The pclose-shaped wait explanation stays.

## `examples/effects/rc_trace_callsite.kai`

- **1-1** (P296-5, C2-history): Issue number in the header (#296).
  - Evidence: Tracker id.
  - Defence: Issue number only. Lines 9-12 are also stale: test-rc-trace-callsite (test-registry.txt) does gate the per-site report.

## `examples/effects/row_match_higher_order.kai`

- **1-5** (P296-8, C2-history): Milestone label 'm7a #2' in the header.
  - Evidence: Plan label.
  - Defence: Plan label only; rewording saves no line. The rest states what the test checks.

## `examples/effects/stream_early_stop.kai`

- **1-1** (P296-11, C2-history): 'Issue #801 — S1' tracker and plan label.
  - Evidence: Tracker id.
  - Defence: Tracker and plan label. The gate greps program output only.

## `examples/effects/trace_prefix.kai`

- **5-6** (P297-7, C2-history): Plan label '(m8 #12)' inside the header.
  - Evidence: Plan id. Reword without it.
  - Defence: Plan label '(m8 #12)' only. The delegate-to-outer explanation stays; the runtime field is actually in_dispatch_node.

## `examples/ffi/extern_c_char.kai`

- **1-1** (P298-7, C2-history): Issue number in the fixture header.
  - Evidence: '# Issue #934 — the `Char` FFI boundary type marshals as `int32_t`'
  - Defence: Issue number banned by the repo's comment rules. Reword only; the fixture stays.

## `examples/ffi/extern_c_name_override.kai`

- **1-1** (P298-8, C2-history): Issue number in the fixture header.
  - Evidence: '# Issue #261 — `extern "C"("real_symbol") fn nice_name(...)`'
  - Defence: Issue number in the header. Reword only; the fixture stays.

## `examples/ffi/extern_c_old_syntax.err.kai`

- **1-4** (P298-6, C2-history): Issue number and rename narrative ('hard rename, not a deprecated alias'). Keep the statement that the old form is rejected.
  - Evidence: The golden holds only the diagnostic message with no line numbers, so editing the header is safe.
  - Defence: Issue number and rename narrative. The gate greps only the first line of the golden, which has no line numbers, and the file is fmt_tree exempt. The fixture stays; only the comment is reworded.

## `examples/ffi/scalar_shim.c`

- **1-1** (P298-9, C2-history): Issue numbers in the shim header.
  - Evidence: 'C shim for the FFI scalar regression fixtures (#933 / #934).'
  - Defence: Read the header: it carries (#933 / #934). Reword only; the shim stays.

## `examples/ffi/v2_opaque_handle.kai`

- **1-1** (P298-10, C2-history): Issue number in the fixture header.
  - Evidence: '# FFI v2 (#417) — opaque handles across the C boundary.'
  - Defence: Issue number #417. Reword only; the fixture stays.

## `examples/ffi/v2_struct_native_shim.c`

- **2-2** (P298-11, C2-history): Issue number in the shim header.
  - Evidence: 'on the NATIVE backend (issue #1030)'
  - Defence: Issue number #1030. The rest of the header explains why this shim differs and should stay.

## `examples/ffi/v2_struct_shim.c`

- **5-5** (P298-12, C2-history): Issue number in the shim header.
  - Evidence: '(issue #924)'
  - Defence: Read the header: line 5 carries (issue #924). Reword only; the contract text stays.

## `examples/fmt/width/call_args.input.kai`

- **1-1** (P301-36, C4-false-comment): Says the author wrapped an argument list over two lines; no argument list is wrapped, only the `=` body. The collapse metric therefore never tests argument-list wrapping. The same header is in call_args.expected.kai.
  - Evidence: Lines 2-6: each call, with all its arguments, is on one line under its `fn ... =`.
  - Defence: Only the `=` body is wrapped; no argument list spans lines. Edit input and expected together. A same-length header does not affect the width collapse metric.

## `examples/fmt/width/generics_bounds.input.kai`

- **1-1** (P301-37, C4-false-comment): 'plus a return row', but the signature declares no effect row. The same header is in generics_bounds.expected.kai.
  - Evidence: Line 6: `... sep: String) : String =`, with no `/ Effect`.
  - Defence: The signature has a return type and no effect row. Edit input and expected together.

## `examples/fmt/width/let_chain.input.kai`

- **1-1** (P301-38, C4-false-comment): Says each let right-hand side overflows; `joined` does not. The same header is in let_chain.expected.kai.
  - Evidence: Line 3: `let joined = string_join(rows, sep)` is 37 columns.
  - Defence: `let joined = ...` is 37 columns against a budget of 100, so not every right-hand side overflows. Edit input and expected together.

## `examples/intervals/call_site_literal.kai`

- **1-7** (P301-4, C2-history): Issue and sub-case label plus 'out of scope for this lane'. Rewrite in place with the same line count, because the golden records line:col.
  - Evidence: call_site_literal.out.expected has @11:31, @13:27 and @15:27.
  - Defence: Issue label and lane scope note. Rewrite with the same line count, because the golden records line:col. The note that the callee-body assert is unaffected is worth keeping in present tense.

## `examples/intervals/call_site_refined.kai`

- **1-7** (P301-5, C2-history): 'Issue #83 sub-case 3b' label. Rewrite keeping the line count, because the golden records line:col.
  - Evidence: call_site_refined.out.expected has @13:43, @15:45 and @17:50.
  - Defence: Issue sub-case label on line 1. The explanation of substitution is valid; reword only the label and keep the line count for the golden positions.

## `examples/intervals/call_site_too_loose.kai`

- **1-12** (P301-6, C2-history): Issue label plus narration of the CI wiring. Rewrite keeping the line count, because the golden quotes line 16.
  - Evidence: call_site_too_loose.err.expected points at :16:45. Lines 10-12 restate the test-call-elision-neg recipe.
  - Defence: Issue label, and lines 10-12 restate the test-call-elision-neg recipe. The golden quotes 16:45, so keep the line count.

## `examples/intervals/call_site_unproven.kai`

- **1-7** (P301-7, C2-history): 'Issue #83 sub-case 3c' label. Rewrite keeping the line count, because the golden records line:col.
  - Evidence: call_site_unproven.out.expected has @11:34.
  - Defence: Issue sub-case label. Rewrite that line only; the golden records 11:34.

## `examples/kir/effects.kai`

- **1-5** (P301-19, C2-history): 'NOT a ret (), the Lane 0 gap' refers to a past lane. Rewrite keeping the line count, because the golden's clause symbol embeds the source line.
  - Evidence: effects.kir.fns names _kaiu_main__clause_17_greet.
  - Defence: 'the Lane 0 gap' is history. Keep the line count because the clause symbol _kaiu_main__clause_17_greet embeds the line.

## `examples/library_mode/diags_t1_type_mismatch.kai`

- **1-3** (P301-23, C2-history): 'Issue #487 fixture — Template 1' label. Keep the line count, because the golden records positions.
  - Evidence: The golden points at line 8.
  - Defence: Issue label. Rewrite in place; the golden records line 8.

## `examples/library_mode/diags_t2_non_exhaustive.kai`

- **1-4** (P301-24, C2-history): 'Issue #487 fixture — Template 2' label. Keep the line count.
  - Evidence: The golden points at line 8.
  - Defence: Issue label. Rewrite in place; the golden records line 8.

## `examples/library_mode/diags_t3_unbound_name.kai`

- **1-4** (P301-25, C2-history): 'Issue #487 fixture — Template 3' label. Keep the line count.
  - Evidence: The golden points at line 7.
  - Defence: Issue label. Keep the explanation of why there is no did-you-mean help, and keep the line count (golden line 7).

## `examples/library_mode/diags_t4_wrong_arity.kai`

- **1-5** (P301-26, C2-history): 'Issue #487 fixture — Template 4' label. Keep the line count.
  - Evidence: The golden points at line 10.
  - Defence: Issue label. The preflight explanation is a useful invariant; keep the line count (golden line 10).

## `examples/library_mode/diags_t5_missing_effect.kai`

- **1-5** (P301-22, C4-false-comment): Promises three remediation help lines; the collected diagnostic has one. Rewrite without shifting line numbers.
  - Evidence: diags_t5_missing_effect.diags.expected has three `note:` entries and a single `help:`. scope_row_help (infer_handle_walk.kai:1060-1066) returns one string. The header also carries 'Issue #487'.
  - Defence: The golden has one help entry and scope_row_help returns a single string. Fix the wording and issue label without shifting line 8.

## `examples/lint/dead_code_unused_priv_negative.kai`

- **1-9** (P301-32, C4-false-comment): Claims coverage of a call nested in a match arm, and of a function referenced only by another unused function. Neither exists.
  - Evidence: There is no match in the file, and `pinger`, the only caller of `pinged`, is called by main, so the non-transitive rule is not exercised.
  - Defence: The file has no match, and pinger is called by main, so neither the match-arm call nor the non-transitive case is exercised.

## `examples/lint/effect_over_declared_negative.kai`

- **1-10** (P301-29, C4-false-comment): The header lists a case 3, a body that handles the effect locally, that no function implements. Add the case or drop the claim; dropping it shifts no golden because the expected output is empty.
  - Evidence: The file has only direct, through_call, open_row and main; there is no `handle`.
  - Defence: No `handle` exists in the file, so case 3 is not implemented. Adding the case is preferable to dropping the claim.

## `examples/lint/point_free_nudge_negative.kai`

- **1-8** (P301-30, C4-false-comment): Case 2 claims a lambda using its parameter as a method argument (c.cmp(c)); the code is `c + c`, so that shape is untested.
  - Evidence: Line 14: `fn cmp_self(ns: [Int]) : [Int] = ns | (c => c + c)`. That is a computing body, the same class as case 1.
  - Defence: cmp_self is `c + c`; no method-argument use exists in the file. Add the shape or fix case 2.

## `examples/lint/redundant_match_catchall_negative.kai`

- **1-11** (P301-31, C4-false-comment): Case 2 claims a single guarded arm must not fire, but `guarded` has two arms, so the single-guarded-arm path is not exercised.
  - Evidence: Lines 18-21: arms `x if x > 0 -> x` and `_ -> 0`; this is covered by the multi-arm case.
  - Defence: `guarded` has two arms, so the single guarded arm described in lint_redundant.kai is not exercised here.

## `examples/literals/escape_unicode.kai`

- **3-4** (P304-14, C2-history): Issue number in the comment. Reword to keep the one-byte invariant.
  - Evidence: 'The escape from issue #1720'.
  - Defence: Issue number banned by CLAUDE.md. Reword and keep the one-byte ESC invariant.

## `examples/loop/main.kai`

- **3-5** (P304-20, C2-history): Plan labels in the comment.
  - Evidence: '(m7b #3)' and '(m7b #12)'.
  - Defence: m7b plan labels in a comment. The row propagation explanation stays.

## `examples/lsp/signature_help.lsp.py`

- **48-50** (P304-32, C4-false-comment): The comment says column 25 is just past `add(`, but it is the position of the '(' itself.
  - Evidence: In 0-indexed line 4, '  print(int_to_string(add(3, 4)))', the '(' after add is at index 25 and '3' is at 26.
  - Defence: Checked: index 25 of line 4 is the '(' itself, not the position past 'add('. Minor wording fix; the rest of the comment is useful.

## `examples/match/list_spread_bare.kai`

- **1-3** (P304-38, C2-history): Issue number and editorial wording.
  - Evidence: 'Issue #328 ... no editorial noise'.
  - Defence: Issue number; reword only.

## `examples/match/list_spread_named.kai`

- **1-3** (P304-39, C2-history): Issue number in the header.
  - Evidence: 'Issue #328'.
  - Defence: Issue number; reword only.

## `examples/match/list_spread_wildcard.kai`

- **1-3** (P304-40, C2-history): Issue number in the header.
  - Evidence: 'Issue #328'.
  - Defence: Issue number; reword only.

## `examples/match/multi_arg_arity_mismatch.kai`

- **1-4** (P304-41, C2-history): Issue number. The .err.expected pins line 8, so keep the line count if rewording.
  - Evidence: 'Issue #129'.
  - Defence: Issue number. The .err.expected pins :8, so keep the line count.

## `examples/match/multi_arg_too_many_scruts.kai`

- **1-3** (P304-42, C2-history): Issue number. The .err.expected pins line 5, so keep the line count.
  - Evidence: 'Issue #129'.
  - Defence: Issue number. The .err.expected pins :5, so keep the line count.

## `examples/match/range_pattern_clause_block.kai`

- **1-3** (P304-43, C2-history): Issue number in the header.
  - Evidence: 'issue #1137'.
  - Defence: Issue number; reword only.

## `examples/match/range_pattern_non_numeric.kai`

- **1-3** (P304-44, C2-history): Issue number in the header.
  - Evidence: 'issue #1137 negative'.
  - Defence: Issue number; the explanation of the desugaring stays.

## `examples/match/range_pattern_nonliteral_bound.kai`

- **1-3** (P304-45, C2-history): Issue number in the header.
  - Evidence: 'issue #1137 negative'.
  - Defence: Issue number; the exhaustiveness rationale stays.

## `examples/migrate/array_sentinel.input.kai`

- **1-5** (P304-46, C2-history): Release and issue narrative. The expected file must change together with it.
  - Evidence: 'dropped their default sentinel argument in Orongo (#1015)'.
  - Defence: Issue number and release narrative. The manual-report invariant stays. array_sentinel.report.expected pins lines 7 and 8, so keep the line count and edit the expected file too.

## `examples/modules-path/main.kai`

- **1-3** (P304-59, C2-history): Plan label M6.2.
  - Evidence: '# Module-search-path smoke test (M6.2)'.
  - Defence: M6.2 plan label only; the --path explanation stays.

## `examples/modules-qualified/alias/main.kai`

- **1-4** (P304-55, C2-history): Plan label m6.2. The same label heads basic/main.kai and local_shadow/main.kai.
  - Evidence: '# m6.2 qualified-call with alias'.
  - Defence: Plan label only; the alias rule stays.

## `examples/modules-qualified/protocol_dispatch_home/alpha.kai`

- **1-3** (P304-58, C2-history): Refers to an unnamed issue's repro.
  - Evidence: 'One half of the issue's exact repro'.
  - Defence: Refers to an unnamed issue; the collision invariant stays.

## `examples/modules-qualified/qualified_type_in_signature/main.kai`

- **1-6** (P304-53, C2-history): Issue number in the header (also in helper.kai and qualified_type_negative).
  - Evidence: 'Issue #232'.
  - Defence: Issue number; the rest of the header is durable.

## `examples/multi-module/home-tu-partition/main.kai`

- **2-12** (P307-16, C4-false-comment): False claims: a cross-module spec 'homes to defining module (widget.c)' and the root symbol is 'kai_main__badge'. Mono specs go to the root TU, the symbol prefix is kaiu_, and the module stem is lib_widget.
  - Evidence: Commit efcfb2aab: 'Route every mono instance to the root TU in the c-modular partition'. The stage2/Makefile comment says the spec is in __root__.c and asserts ^int64_t kaiu_main__badge. kcg_stem joins `lib.widget` with '_'.
  - Defence: Partly true, rewrite only. The symbol is kaiu_main__badge, not kai_main__badge, the stem is lib_widget, and in this program the imported fns are inlined. The claim that specs go to the root TU is wrong at HEAD: non-inlined user-module specs are emitted in the defining module's TU (see P307-19).

## `examples/namespace-collisions/type_transitive_four_layers/main.kai`

- **4-6** (P316-5, C4-false-comment): The comment says four homes contest the name and four modules prove the walk does not drift. Only three modules declare `Cfg`.
  - Evidence: l1.kai, l2.kai and l3.kai declare `Cfg`; main.kai declares none; the directory has no other module.
  - Defence: Partly true: only l1, l2 and l3 declare `Cfg`, so 'four homes contesting' is false. 'Four modules' can count main. Reword; the fixture stays.

## `examples/native/effect_discard.kai`

- **8-8** (P316-12, C2-history): Review attribution `(asu review)`.
  - Evidence: 'guards (asu review).'
  - Defence: `(asu review)` is review attribution; drop the parenthesis.

## `examples/native/effect_state.kai`

- **1-2** (P316-13, C2-history): Plan label `KIR Lane 1.2 Parte B, effects subset 2b`; rewrite without it.
  - Evidence: Line 1.
  - Defence: Plan label; reword the line.

## `examples/native/stdout_multi.kai`

- **1-1** (P317-12, C2-history): Lane label `KIR Lane 1.2`.
  - Evidence: Line 1.
  - Defence: Lane label; reword.

## `examples/native/test_runner_parity.kai`

- **1-1** (P317-13, C2-history): Issue number in the header.
  - Evidence: 'Regression fixture for #950'.
  - Defence: Issue number; reword without changing the line count, since the Makefile runs this file against a golden.

## `examples/negative/actor_row/receive_no_actor_row.kai`

- **1-1** (P317-17, C2-history): Issue number.
  - Evidence: '(#511 / actor row contract)'
  - Defence: Issue number; reword.

## `examples/negative/borrow/borrow_caret_expr_neg_1127.kai`

- **1-1** (P317-18, C2-history): Issue number in the comment (also in the file name).
  - Evidence: 'Negative (#1127)'
  - Defence: Issue number in comment; reword.

## `examples/negative/borrow/borrow_caret_lambda_neg_1127.kai`

- **1-1** (P317-19, C2-history): Issue number in the comment.
  - Evidence: 'Negative (#1127)'
  - Defence: Issue number in comment; reword.

## `examples/negative/derive/derive_binserialize_sum_payload.kai`

- **1-1** (P317-20, C2-history): Issue number.
  - Evidence: '(#511 / derive contract)'
  - Defence: Issue number; reword.

## `examples/negative/derive/derive_eq_no_field_eq.kai`

- **1-1** (P317-22, C2-history): Issue number.
  - Evidence: '(#511 / derive contract)'
  - Defence: Issue number; reword.

## `examples/negative/derive/derive_show_no_field_show.kai`

- **1-1** (P317-23, C2-history): Issue number.
  - Evidence: '(#511 / derive contract)'
  - Defence: Issue number; reword.

## `examples/negative/diagnostic_quality/effect_help_text.kai`

- **1-1** (P317-26, C2-history): Issue and category label.
  - Evidence: '(#520 / category 7)'
  - Defence: Issue/category label; reword at the same line count (golden pins :9).

## `examples/negative/diagnostic_quality/missing_variant_help.kai`

- **1-1** (P318-1, C2-history): Issue and category label.
  - Evidence: '(#520 / category 7)'
  - Defence: Issue/category label; reword at the same line count (golden pins :8).

## `examples/negative/doc/dup_item_doc.kai`

- **1-3** (P318-4, C4-false-comment): Says the error points at line 7; the second attribute is on line 6 and the golden pins no line. Also carries an issue number.
  - Evidence: Lines 5-6 hold the attributes, line 7 is `pub fn`.
  - Defence: The second attribute is on line 6, not 7; reword.

## `examples/negative/doc/second_module_doc.kai`

- **1-3** (P318-5, C4-false-comment): Says the second module doc is on line 8; it is on line 7 and the golden pins no line. Also carries an issue number.
  - Evidence: Line 7 is `#[doc("""module doc two""")]`.
  - Defence: The second module doc is on line 7, not 8; reword.

## `examples/negative/effects_phase2/args_helper_no_row.kai`

- **1-1** (P318-10, C2-history): Issue and phase label.
  - Evidence: '(#537 / effects phase 2)'
  - Defence: Issue/phase label; reword.

- **1-10** (X-comments-history-158, C2-history): examples/negative/*: about 115 files with tags (effects_phase2 20, ffi 9, modules 9, parser_syntax 9, handle_leak 8, mutable 8, others 1-7)
  - Evidence: mechanical; tagged_comments.txt; .err.expected may pin line numbers
  - Defence: Sampled: issue tags; in-line edits only so pinned diagnostics keep their lines.

## `examples/negative/effects_phase2/cancel_unknown_op.kai`

- **1-1** (P318-11, C2-history): Issue and phase label.
  - Evidence: '(#520 / effects phase 2)'
  - Defence: Issue/phase label; reword.

## `examples/negative/effects_phase2/extern_handler_outside_default.kai`

- **1-1** (P318-16, C2-history): Issue and stage label.
  - Evidence: 'Issue #556 (Stage A)'
  - Defence: Issue/stage label; reword.

## `examples/negative/effects_phase2/handle_unknown_clause.kai`

- **1-1** (P318-17, C2-history): Plan label.
  - Evidence: 'm7a #4e'
  - Defence: Plan label; reword.

## `examples/negative/effects_phase2/handle_with_undeclared_effect.kai`

- **1-1** (P318-18, C2-history): Issue and phase label.
  - Evidence: '(#520 / effects phase 2)'
  - Defence: Issue/phase label; reword.

## `examples/negative/effects_phase2/m7b_12_row_var_two_vars.kai`

- **1-1** (P318-20, C2-history): Plan label.
  - Evidence: 'm7b #12'
  - Defence: Plan label; reword.

## `examples/negative/effects_phase2/m7b_12_row_var_uppercase.kai`

- **1-1** (P318-21, C2-history): Plan label.
  - Evidence: 'm7b #12'
  - Defence: Plan label; reword.

## `examples/negative/effects_phase2/m7b_12_row_var_var_first.kai`

- **1-1** (P318-22, C2-history): Plan label.
  - Evidence: 'm7b #12'
  - Defence: Plan label; reword.

## `examples/negative/effects_phase2/m7b_1_alias_cycle.kai`

- **1-1** (P318-23, C2-history): Plan label.
  - Evidence: 'm7b #1'
  - Defence: Plan label; reword.

## `examples/negative/effects_phase2/m7b_1_alias_non_effect.kai`

- **1-1** (P318-24, C2-history): Plan label.
  - Evidence: 'm7b #1'
  - Defence: Plan label; reword.

## `examples/negative/effects_phase2/netdns_no_socket_cap.kai`

- **1-1** (P318-26, C2-history): Issue number.
  - Evidence: '(issue #352)'
  - Defence: Issue number; reword.

## `examples/negative/effects_phase2/op_call_unknown_op.kai`

- **1-1** (P318-27, C2-history): Plan label.
  - Evidence: 'm7a #4a'
  - Defence: Plan label; reword.

## `examples/negative/effects_phase2/op_call_wrong_arg.kai`

- **1-1** (P318-28, C2-history): Plan label.
  - Evidence: 'm7a #4a'
  - Defence: Plan label; reword.

## `examples/negative/effects_phase2/pid_escape_from_spawn.kai`

- **1-1** (P318-30, C2-history): Issue and phase label.
  - Evidence: '(#520 / effects phase 2)'
  - Defence: Issue/phase label; reword.

## `examples/negative/effects_phase2/row_op_call_undeclared.kai`

- **1-1** (P319-46, C2-history): Plan label 'm7a #4c'.
  - Evidence: Repo rule bans lane and plan labels.
  - Defence: Plan label.

## `examples/negative/ffi/extern_array_kaikai_type.kai`

- **1-1** (P319-49, C2-history): Issue number #536 in header.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/ffi/extern_lowercase_abi.kai`

- **1-1** (P319-51, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/ffi/extern_missing_ffi_capability.kai`

- **1-1** (P319-52, C2-history): Issue number #536.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/ffi/extern_no_return_type.kai`

- **1-1** (P319-53, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/ffi/extern_param_kaikai_type.kai`

- **1-1** (P319-50, C2-history): Issue number #536 in header.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/ffi/extern_pub_qualifier.kai`

- **1-1** (P319-55, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/ffi/legacy_extern_c_axiom.kai`

- **1-2** (P319-45, C2-history): Issue numbers in the header; rewrite without them.
  - Evidence: '#511' and 'removed in issue #260'.
  - Defence: Issue numbers in the header, banned by CLAUDE.md; reword.

## `examples/negative/ffi/non_c_abi.kai`

- **1-1** (P319-54, C2-history): Issue number #511.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/handle_leak/handle_partial_with_other_effect.kai`

- **4-4** (X-comments-history-63, C4-false-comment): 'Today stage 2 compiles cleanly'
  - Evidence: .err.expected: effect not handled: Log
  - Defence: 'Today compiles cleanly' is false; line 4 also ends the previous sentence, so it is a rewording.

## `examples/negative/handle_leak/op_arg_type_mismatch.kai`

- **1-1** (P319-57, C2-history): Issue number #511.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/handle_leak/op_in_pure_fn.kai`

- **1-1** (P319-56, C2-history): Issue number #511.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/modules/import_keyword_name.kai`

- **1-1** (P319-59, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/modules/missing_import.kai`

- **1-1** (P319-58, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/modules/qualified_missing_export/main.kai`

- **1-1** (P319-60, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/mutable/field_array_write_no_row.kai`

- **1-3** (P319-63, C2-history): Issue numbers #511 and #251.
  - Evidence: grep
  - Defence: Issue numbers.

## `examples/negative/mutable/mutable_param_write_pure_row.kai`

- **4-5** (X-comments-history-67, C4-false-comment): 'is silently accepted today'
  - Evidence: .err.expected: effect not handled: Mutable
  - Defence: 'silently accepted today' is false; reword in place.

## `examples/negative/mutable/mutable_through_field.kai`

- **4-4** (X-comments-history-65, C4-false-comment): 'yet the typer accepts'
  - Evidence: .err.expected: effect not handled: Mutable
  - Defence: 'the typer accepts' is contradicted by .err.expected; reword in place.

## `examples/negative/mutable/param_array_write_no_row.kai`

- **1-2** (P319-62, C2-history): Issue numbers #511 and #251.
  - Evidence: grep
  - Defence: Issue numbers on lines 1-2.

## `examples/negative/mutable/param_array_write_other_row.kai`

- **1-1** (P319-61, C2-history): Issue number #511.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/mutable/raw_array_set_no_row.kai`

- **1-3** (P319-64, C2-history): Issue numbers #511 and #251.
  - Evidence: grep
  - Defence: Issue numbers.

## `examples/negative/parser_syntax/binop_leading.kai`

- **1-1** (P319-67, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/parser_syntax/fn_named_fn.kai`

- **1-1** (P319-66, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/parser_syntax/handle_bad_no_with.kai`

- **1-1** (P319-47, C2-history): Plan label 'm7a #4b'.
  - Evidence: Repo rule bans plan labels.
  - Defence: Plan label.

## `examples/negative/parser_syntax/let_keyword_pattern.kai`

- **1-1** (P319-68, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/parser_syntax/let_no_name.kai`

- **1-1** (P319-69, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/parser_syntax/parse_effect_bad_no_ret.kai`

- **1-1** (P319-48, C2-history): Plan label 'm7a #3a'.
  - Evidence: Repo rule bans plan labels.
  - Defence: Plan label.

## `examples/negative/parser_syntax/unterminated_string.kai`

- **1-1** (P319-65, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/patterns/arm_type_mismatch.kai`

- **1-1** (P319-71, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/patterns/constructor_wrong_arity.kai`

- **1-1** (P319-70, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/patterns/guard_not_bool.kai`

- **1-1** (P319-73, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/patterns/non_exhaustive_match.kai`

- **1-1** (P319-72, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/patterns/pattern_duplicate_binding.kai`

- **1-1** (P319-74, C2-history): Issue number #534.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/patterns/pattern_duplicate_literal_arm.kai`

- **1-1** (P319-75, C2-history): Issue number #534.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/patterns/pattern_duplicate_variant_arm.kai`

- **1-1** (P319-76, C2-history): Issue number #534.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pipes/pipe_no_map/box.kai`

- **1-1** (P319-80, C2-history): Issue number #594.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pipes/pipe_no_map/main.kai`

- **1-1** (P319-81, C2-history): Issue number #594.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pipes/pipe_no_module.kai`

- **1-1** (P319-77, C2-history): Issue number #594.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pipes/pipe_wrong_signature/badbox.kai`

- **1-1** (P319-78, C2-history): Issue number #594.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pipes/pipe_wrong_signature/main.kai`

- **1-1** (P319-79, C2-history): Issue number #594.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/protocols/call_proto_no_impl.kai`

- **1-1** (P319-86, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/protocols/derive_then_impl.kai`

- **1-1** (P319-87, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/protocols/impl_double_same_unit.kai`

- **1-1** (P319-85, C2-history): Issue number #520.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/protocols/impl_method_arity_mismatch.kai`

- **1-1** (P319-84, C2-history): Issue number #535.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/protocols/impl_method_signature_mismatch.kai`

- **1-1** (P319-83, C2-history): Issue number #535.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/protocols/impl_missing_required_method.kai`

- **1-1** (P319-82, C2-history): Issue number #535.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pub_effect/pub_fn_match_arm_effect.kai`

- **1-1** (P319-89, C2-history): Issue number #511.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pub_effect/pub_fn_mutable_unannotated.kai`

- **1-1** (P319-90, C2-history): Issue number #511.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pub_effect/pub_fn_unannotated_effect.kai`

- **1-1** (P319-88, C2-history): Issue number #511.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pub_effect/pub_fn_unit_leak_stdout.kai`

- **1-1** (P319-91, C2-history): Issue number #511.
  - Evidence: grep
  - Defence: Issue number.

## `examples/negative/pub_enforcement/violation_constructor/lib.kai`

- **1-1** (P319-92, C2-history): Issue numbers #511 and #510.
  - Evidence: grep
  - Defence: Issue numbers.

## `examples/negative/pub_enforcement/violation_import/lib.kai`

- **1-1** (P319-93, C2-history): Issue numbers #511 and #510.
  - Evidence: grep
  - Defence: Issue numbers.

## `examples/negative/stage1_rejections/effect_decl.kai`

- **1-1** (P322-12, C2-history): #511 tag; the same tag is on line 1 of impl_decl.kai and protocol_decl.kai.
  - Evidence: Issue numbers are banned in comments.
  - Defence: Drop '#511'. Keep that effect, impl and protocol are stage-2-only and kaic1 must reject them cleanly.

## `examples/negative/subsumption/effectful_to_pure_rejected.kai`

- **1-1** (P322-13, C2-history): `issue #645` tag.
  - Evidence: Issue numbers are banned in comments.
  - Defence: Drop 'issue #645'. Keep the invariant that pure lifts to effectful but effectful never drops to pure.

## `examples/negative/type_invariants/apply_non_function.kai`

- **1-1** (P322-9, C2-history): Issue number #520 in the header. The same tag opens arith_string.kai, call_arg_type.kai, cyclic_type_alias.kai, let_annotation_mismatch.kai and return_type_mismatch.kai (line 1 of each). Drop the tag.
  - Evidence: CLAUDE.md bans issue numbers in comments.
  - Defence: CLAUDE.md line 130 bans issue numbers. Drop only the '#520' tag; keep the statement of what is rejected.

## `examples/negative/type_invariants/unbound_tyvar_in_signature.kai`

- **1-1** (P322-10, C2-history): `Issue #534 shape 4` tracker reference.
  - Evidence: Tracker id in a comment. The rest of the header states the rule without it.
  - Defence: Drop 'Issue #534 shape 4'. Keep the rule that a return-only type variable must be rejected as unbound.

## `examples/numeric/bigint_literal.kai`

- **1-2** (P322-20, C2-history): `including values past i64 that would once have wrapped`.
  - Evidence: Refers to earlier behaviour; reword to present tense.
  - Defence: Reword 'would once have wrapped' to 'past i64'. Keep that the n suffix folds digits exactly.

## `examples/numeric/ffi_fixed_shim.c`

- **1-1** (P322-16, C2-history): `(numeric lane A)` lane label.
  - Evidence: Lane names are banned in comments.
  - Defence: Lane label only. Keep the rest, which explains what the shim reveals.

## `examples/numeric/int128_overflow.kai`

- **1-2** (P322-17, C2-history): `numeric lane A, the fintech blocker of #514` lane and issue reference.
  - Evidence: Plan context that carries no fact about the program.
  - Defence: Lane and issue reference. Keep the i64 vs Int128 ranges and what the first line tests.

## `examples/numeric/kind_mismatch.err.kai`

- **1-1** (P322-18, C2-history): `(numeric lane A)` lane label.
  - Evidence: Lane names are banned in comments.
  - Defence: Lane label only. Keep that fixed-width integers are kind-distinct from Int.

## `examples/packages/add_failure/check.sh`

- **2-3** (P323-12, C2-history): `(issue #418)` reference.
  - Evidence: Issue numbers are banned in comments.
  - Defence: Drop '(issue #418)'. Keep the atomicity contract listed below it.

## `examples/packages/auto_install/check.sh`

- **2-2** (P323-11, C2-history): `regression guard for #512` issue reference.
  - Evidence: Issue numbers are banned in comments.
  - Defence: Drop '#512'. Keep that a clean repo must auto-install on first build.

## `examples/packages/init_invalid_names/check.sh`

- **3-3** (P324-2, C2-history): `(issue #419)` reference.
  - Evidence: Issue numbers are banned in comments.
  - Defence: Drop '(issue #419)'. Keep the name grammar.

## `examples/packages/install_binary/check.sh`

- **2-3** (P324-3, C2-history): `(issue #1724)` reference.
  - Evidence: Issue numbers are banned in comments.
  - Defence: Drop '(issue #1724)'. Keep the description and arm list.

## `examples/packages/install_completions/check.sh`

- **2-3** (P324-4, C2-history): `(issue #1817)` reference. Line 30 also says `the layout the issue describes`.
  - Evidence: Tracker references in comments.
  - Defence: Drop '(issue #1817)' and 'the layout the issue describes'. Keep the description.

## `examples/packages/local_path/app/main.kai`

- **6-6** (P325-21, C2-history): '(issue #405)' in comment.
  - Evidence: Repo rule bans issue numbers; the docs/packages.md pointer can stay.
  - Defence: Drop the issue number; keep the docs/packages.md pointer.

## `examples/packages/lockfile_reproducibility/check.sh`

- **38-38** (P325-19, C2-history): 'Issue #421:' prefix in comment.
  - Evidence: Repo rule bans issue numbers; the rest of the sentence is a live invariant.
  - Defence: Drop the 'Issue #421:' prefix; keep the content-addressed cache invariant.

## `examples/packages/manifest_parse_error/check.sh`

- **3-3** (P325-18, C2-history): Issue number in comment '(issue #420)'.
  - Evidence: Repo rule bans issue numbers in comments.
  - Defence: Issue number in a comment, banned by CLAUDE.md. Edit only.

## `examples/packages/simple_dep/main.kai`

- **2-2** (P325-22, C2-history): '(issue #405)' in comment.
  - Evidence: Repo rule bans issue numbers.
  - Defence: Issue number in a comment. Keep the spec pointer.

## `examples/packages/transitive/main.kai`

- **7-7** (P325-10, C4-false-comment): Setup step says `bin/kai install   # in this directory` to resolve dependencies; `install` now builds and installs a binary, resolution is `kai fetch`.
  - Evidence: tools/kai/main.kai:83-84 routes fetch to kai-pkg install and install to cli_install.install_verb.
  - Defence: `kai install --help` says it builds a package and installs its binary into ~/.kaikai/bin. It would resolve deps on the way, but with that side effect; `kai fetch` is the resolution step. Edit the line.

## `examples/packages/upgrade_preserves_installed/check.sh`

- **3-3** (P325-20, C2-history): Issue number '(#1724)' in header.
  - Evidence: Repo rule bans issue numbers.
  - Defence: Issue number in the header, banned by CLAUDE.md. Edit only.

## `examples/perceus/array_borrow_read_1120.kai`

- **1-22** (X-comments-history-153, C2-history): examples/perceus: 146 files, 153 blocks, 213 tagged lines
  - Evidence: mechanical; tagged_comments.txt
  - Defence: Sampled: issue tags prefixing real bug-shape descriptions; strip tags only.

## `examples/perceus/borrow_tco_descent_1127.kai`

- **1-1** (P328-17, C2-history): Issue number in the header; reword without it.
  - Evidence: Repo CLAUDE.md bans issue numbers in comments.
  - Defence: Issue number in the header, banned by CLAUDE.md:130. Reword only.

## `examples/perceus/closure_spec_1205.kai`

- **1-1** (P329-8, C2-history): Issue number in the header.
  - Evidence: Repo rule bans issue numbers in comments.
  - Defence: Issue number in the header. Reword only; the recipe at Makefile:6396 does not depend on the text.

## `examples/perceus/fixed_vec_inline_1454.kai`

- **1-1** (P330-9, C2-history): Issue number in the header.
  - Evidence: Repo rule bans issue numbers in comments.
  - Defence: Issue number in the header, banned by CLAUDE.md:130. Reword only.

## `examples/perceus/heap_limit_runaway_878.kai`

- **15-16** (P331-3, C4-false-comment): Claims the gate ALWAYS runs the program under a cap and a timeout.
  - Evidence: test-heap-limit runs it a third time with no KAI_MAX_HEAP ('un=0; $(TIMEOUT) 60 ./build/s2-878hl'), with a timeout only.
  - Defence: False. Makefile line 8345 runs it with no KAI_MAX_HEAP, and stage0/runtime.h says unset means no cap. Only the timeout applies to that run.

## `examples/perceus/int_cache_reuse_bump.kai`

- **3-19** (P331-5, C4-false-comment): Cites a nonexistent benchmark doc, says values 0..~10010 are all outside [-128,127], and says the alloc/reuse profile is verified in honesty targets.
  - Evidence: docs/benchmarks/perceus_promise_2026-05-29.md does not exist. Values 0..127 are inside the old window. No Make target checks allocs or reuse for this file.
  - Defence: The cited benchmark doc is not in docs/benchmarks. Values 0..127 are inside the old window. No Make target asserts int allocs or reuse for this file.

## `examples/perceus/int_field_inline.kai`

- **76-80** (P331-9, C4-false-comment): Page line numbers aside, the RBox comment (file lines 77-80) names PBindRaw, which does not exist.
  - Evidence: grep for PBindRaw over stage2 compiler sources finds nothing. The same name appears at file lines 74-76.
  - Defence: git grep -w PBindRaw finds only this file. Reword; the warning about non-Int slot kinds is still useful. The relevant lines are 76-80, not 579-580.

## `examples/perceus/issue_779_block_raw_tail.kai`

- **4-6** (P331-12, C4-false-comment): Names emit_kind_raw, which does not exist.
  - Evidence: grep -rlw emit_kind_raw over stage2/compiler, runtime headers and stage1 finds nothing.
  - Defence: emit_kind_raw appears only in this file and lane docs; no compiler source defines it.

## `examples/perceus/issue_82_leak_audit.kai`

- **23-28** (P331-14, C4-false-comment): Says block 3 matches a record-shaped variant and exercises emit_pat_test_record_fields, but MkPair(Int, Int) is positional.
  - Evidence: Line 42 declares 'type Pair = MkPair(Int, Int)' and arms at 45-46 are positional. emit_pat_test_record_fields exists only in stage1/compiler.kai. Lines 66-67 repeat the claim, so the named field-read path is not tested here.
  - Defence: MkPair(Int, Int) is positional, and emit_pat_test_record_fields exists only in stage1, which does not compile this fixture through stage2 gates. Lines 66-67 repeat the false claim.

## `examples/perceus/llvm_rc_nested_match.kai`

- **18-21** (P331-21, C4-false-comment): Claims it is linked under ASan with leak detection and must report zero leaks. No runner does that.
  - Evidence: No ASAN or LLVM target in stage2/Makefile or gate-variants.txt names this file. It runs only through corpus walks, and tools/baselines/rc-leak/llvm_rc_nested_match pins 3:3, not zero. llvm_arm_top_reuse_shared lines 15-16 likewise claim ASAN-clean with no ASAN runner.
  - Defence: No Makefile, gate-variants, rc-detector-corpus or workflow ASAN leg names llvm_rc_nested_match or llvm_arm_top_reuse_shared. The rc-leak baseline is 3:3, not zero.

## `examples/perceus/match_backtrack_unify.kai`

- **52-54** (P331-24, C4-false-comment): Says label is used at two types in one body, forcing re-instantiation.
  - Evidence: label's idr and dup calls are only on tag: Int, and val: t is never read.
  - Defence: label calls idr and dup only on tag: Int, and val is never read, so nothing is used at two types.

## `examples/perceus/match_pbind_catchall_raw.kai`

- **12-12** (P331-28, C4-false-comment): The header says the second output line is 201. It is 200.
  - Evidence: classify_raw_literal_path has x = 1, which hits '1 -> 200'. match_pbind_catchall_raw.out.expected reads 42, 200, 8.
  - Defence: The header says 201; x = 1 hits '1 -> 200' and the golden reads 200. The line's removal is already counted under P331-27.

## `examples/perceus/native_int_unbox_arith.kai`

- **13-14** (P331-41, C4-false-comment): Cites conditions 'mix == 0' and 'i < n' that are not in the code.
  - Evidence: The code has 'if i == 0' in mix and 'if i < 1' in mod_sum.
  - Defence: The code has 'i == 0' in mix and 'i < 1' in mod_sum; 'mix == 0' and 'i < n' do not exist.

## `examples/perceus/nested_pattern_reuse_balance.kai`

- **8-9** (P331-54, C4-false-comment): Names rv_nested_binds and rv_inner_decision, which do not exist.
  - Evidence: grep over stage2/compiler, the runtime headers and stage1 finds neither.
  - Defence: git grep finds rv_nested_binds and rv_inner_decision only in fixtures and a lane doc, not in any compiler source.

## `examples/perceus/rb_tree_bench_c.c`

- **14-16** (P334-40, C4-false-comment): Calls std::set<int> a 'hash-randomised RB tree'; std::set is not hash-randomised and the code uses std::set<int64_t>.
  - Evidence: Line 168: std::set<int64_t> s; std::set is ordered by std::less.
  - Defence: std::set is ordered, not hash-randomised, and the code uses int64_t. Rewrite in place.

## `examples/perceus/tagged_compare_1160.kai`

- **1-1** (P338-2, C2-history): Plan-stage label and issue number ('De-opaque stage 3 (issue #1160)').
  - Evidence: Line 1. The rest of the header states the durable slow-path contract.
  - Defence: Line 1 carries a stage label and issue number next to durable text. Reword; no line goes.

## `examples/perceus/tail_read_borrowed_local_1328.kai`

- **1-1** (P338-3, C2-history): The comment opens with an issue number ('Issue #1328's repro shape'). Rewrite it without the tracker id.
  - Evidence: Line 1. The repo rules ban issue numbers in comments.
  - Defence: Issue number in the comment; the rest of the header is a current invariant. Reword only.

## `examples/perceus/unbox_phase2_arith_real.kai`

- **1-10** (P340-17, C2-history): Lane name 'Tongariki' and 'in v1' wording in the header.
  - Evidence: 'Real-arith fixture (Tongariki Real-unboxing)', 'keeps boxed in v1'.
  - Defence: Lane name and 'v1' wording. The note that Real `%` stays boxed is worth keeping, so this is a rewording with no real line saving.

## `examples/perceus/unbox_phase2_cond_real.kai`

- **1-1** (P340-18, C2-history): Lane name 'Tongariki' in the header.
  - Evidence: '# Unboxing Phase 2 — Real-cond fixture (Tongariki Real-unboxing).'
  - Defence: Lane name only; drop the parenthetical.

## `examples/perceus/unbox_phase2_match.kai`

- **1-9** (P340-9, C4-false-comment): Header says running prints `ok`, but the program prints 200.
  - Evidence: n = 3 selects the `3 -> 200` arm and main prints int_to_string. Built and run with installed kai: 200.
  - Defence: Built and ran: prints 200, not ok. Only the expected-output line is wrong.

## `examples/perceus/variant_full_mask_1157.kai`

- **1-1** (P340-21, C2-history): Issue number in the header.
  - Evidence: '(issue #1157)'.
  - Defence: Issue number in a private comment; the rest of the header stays.

## `examples/perceus/variant_intern_saturation.kai`

- **1-4** (P340-29, C4-false-comment): Says there are 17^4 Px payloads. c_of yields only 16 constructors (C0..C15) and Cx is never built, so there are 16^4.
  - Evidence: c_of matches n % 16 with `_ -> C15`; no Cx construction in the file.
  - Defence: c_of matches n % 16 and never builds Cx, so there are 16^4 payloads, not 17^4. Correct the number; keep the comment.

## `examples/perceus/variant_poly_frontier_1136.kai`

- **1-2** (P340-22, C2-history): Issue number in the header.
  - Evidence: '(issue #1136)'.
  - Defence: Issue number only.

## `examples/perceus/variant_raw_rebuild_1136.kai`

- **1-1** (P340-23, C2-history): Issue number in the header.
  - Evidence: '(issue #1136)'.
  - Defence: Issue number only.

## `examples/perceus/variant_raw_widen_1156.kai`

- **1-1** (P340-24, C2-history): Issue number in the header.
  - Evidence: '(issue #1156)'.
  - Defence: Issue number only.

## `examples/perceus/variant_static_match_1136.kai`

- **1-1** (P340-25, C2-history): Issue number in the header.
  - Evidence: '(issue #1136)'.
  - Defence: Issue number only.

## `examples/perceus/variant_tag_inline_1160.kai`

- **1-2** (P340-26, C2-history): Plan stage label and issue number in the header.
  - Evidence: 'De-opaque stage 1 (issue #1160)'.
  - Defence: Stage label and issue number. The description of the inline tag read stays.

## `examples/perceus/vec_push_growth_stress_1151.kai`

- **1-6** (P340-3, C4-false-comment): Says the module-call regime is 'shared at every push, so every append is a copy-on-write clone'. The forwarder is inlined and the vec stays unique, so the 100k stress does not cover CoW growth.
  - Evidence: vec_module_surface_1153.kai lines 1-6 and its gate require vec_cow=0 for vec.push loops. The sibling vec_push_growth_1151 measured vec_cow=0 with installed kai.
  - Defence: Comment is false: the run gives vec_inplace=200000 vec_cow=0 on both backends. The growth-at-scale test itself stays; only the header needs rewriting.

## `examples/phase4/collatz.kai`

- **1-1** (P340-48, C2-history): Porting history that cites demos/collatz.kai, a path that no longer exists.
  - Evidence: Only demos/collatz/main.kai exists and it is a different program.
  - Defence: Porting note citing demos/collatz.kai, which no longer exists. The description below stays.

## `examples/pipes/leading_op_arith.kai`

- **1-1** (P340-34, C2-history): Issue number in the header.
  - Evidence: 'Issue #1585'.
  - Defence: Issue number only; the explanation of why - and % are excluded stays.

- **1-4** (X-comments-history-159, C2-history): examples/pipes 18, shadowing 18, multi-module 17, native 17, refinements 16, match 13, ffi 11, attributes 9, oracle 9 files with tags
  - Evidence: mechanical; tagged_comments.txt
  - Defence: Sampled pipes and match headers: issue tags; strip in place.

## `examples/pipes/leading_op_cmp.kai`

- **1-1** (P340-35, C2-history): Issue number in the header.
  - Evidence: 'Issue #1585'.
  - Defence: Issue number only.

## `examples/pipes/leading_op_logical.kai`

- **1-2** (P340-36, C2-history): Issue number in the header.
  - Evidence: 'Issue #1585'.
  - Defence: Issue number only.

## `examples/pipes/leading_op_minus_paren.kai`

- **1-1** (P340-37, C2-history): Issue number in a negative fixture header. Keep the line count so .err.expected positions hold.
  - Evidence: 'Issue #1585'.
  - Defence: Issue number only. Edit in place so diagnostic positions do not move; the file is already fmt-exempt.

## `examples/pipes/leading_op_minus_stays_unary.kai`

- **1-3** (P340-39, C2-history): Issue number and 'pre-existing semantics' wording.
  - Evidence: 'Issue #1585 ... Pins the pre-existing semantics.'
  - Defence: Issue number and 'pre-existing' wording; the unary-minus rule stays.

## `examples/pipes/leading_op_percent_paren.kai`

- **1-1** (P340-38, C2-history): Issue number in a negative fixture header. Keep the line count.
  - Evidence: 'Issue #1585'.
  - Defence: Issue number only. Edit in place to keep the line count.

## `examples/pipes/leading_pipe_apply.kai`

- **1-3** (P340-33, C2-history): Issue number in the header.
  - Evidence: '# issue #130'.
  - Defence: Issue number only; the parser behaviour described stays.

## `examples/pipes/pipe_chained.kai`

- **1-1** (P340-44, C2-history): Issue number in the header.
  - Evidence: 'Issue #594'.
  - Defence: Issue number only.

## `examples/pipes/pipe_list_filter.kai`

- **1-2** (P340-45, C2-history): Issue number in the header.
  - Evidence: 'Issue #594 baseline regression guard'.
  - Defence: Issue number only.

## `examples/pipes/pipe_list_flat_map.kai`

- **1-3** (P340-46, C2-history): Issue number and reference to the removed hardcoded compiler entry.
  - Evidence: 'Issue #594 ... without a hardcoded compiler entry'.
  - Defence: Issue number and reference to a removed entry; reword in place.

## `examples/protocols/add_user_record.kai`

- **1-5** (P343-29, C2-history): Issue number in header.
  - Evidence: '# Issue #246 — ...'
  - Defence: Issue number; drop the label only.

- **1-5** (X-comments-history-156, C2-history): examples/protocols: 37 files, 53 tagged lines
  - Evidence: mechanical; tagged_comments.txt
  - Defence: Sampled: issue/phase tags; strip in place.

## `examples/protocols/default_basic.kai`

- **1-5** (P343-31, C2-history): Issue number and 'v1' label in header.
  - Evidence: '# Issue #258 — ... so v1 single-dispatch'
  - Defence: Issue number and v1 label; the Self-in-return explanation stays.

## `examples/protocols/derive_ord_sum_basic.kai`

- **1-4** (P343-33, C2-history): Milestone label m12.8.z.
  - Evidence: '# m12.8.z: enum-style sum'
  - Defence: Milestone label only.

## `examples/protocols/derive_show_record.kai`

- **1-2** (P343-34, C2-history): Milestone label.
  - Evidence: '# m12.8:'
  - Defence: Milestone label only.

## `examples/protocols/derive_show_sum.kai`

- **1-2** (P343-35, C2-history): Milestone label.
  - Evidence: '# m12.8:'
  - Defence: Milestone label only.

## `examples/protocols/dup_impl_neg.kai`

- **1-2** (P343-36, C2-history): Milestone label.
  - Evidence: '# m12.8:'
  - Defence: Milestone label only.

## `examples/protocols/eq_record.kai`

- **1-1** (P343-37, C2-history): Milestone label.
  - Evidence: '# m12.8: protocol Eq dispatched ...'
  - Defence: Milestone label only.

## `examples/protocols/free_fn_bound_generic_forward.kai`

- **1-5** (P343-39, C2-history): Issue number in header.
  - Evidence: 'Issue #1099'
  - Defence: Issue number label.

## `examples/protocols/free_fn_bound_satisfied.kai`

- **1-4** (P343-40, C2-history): Issue number in header.
  - Evidence: 'Issue #1099'
  - Defence: Issue number label.

## `examples/protocols/free_fn_bound_transitive.kai`

- **1-5** (P343-41, C2-history): Issue number in header.
  - Evidence: 'Issue #1099'
  - Defence: Issue number label.

## `examples/protocols/free_fn_default_return.kai`

- **1-5** (P343-43, C2-history): Issue number and 'Form 1' plan label.
  - Evidence: 'Issue #877 — composes with Form 1'
  - Defence: Issue number and plan label.

## `examples/protocols/free_fn_eq_bound.kai`

- **1-4** (P343-44, C2-history): Issue number in header.
  - Evidence: 'Issue #877'
  - Defence: Issue number label.

## `examples/protocols/free_fn_eq_bound_wrapper.kai`

- **1-6** (P343-45, C2-history): Issue numbers in header.
  - Evidence: 'Issue #877', '(#174)'
  - Defence: Issue numbers; the ordering invariant (witness collapse before the validator) must stay.

## `examples/protocols/free_fn_interp_mono_collision.kai`

- **1-13** (P343-46, C2-history): Issue number and fix phrasing in header.
  - Evidence: 'Issue #895', 'The fix disambiguates'
  - Defence: Issue number and fix phrasing; the position-collision explanation is a real invariant and stays.

## `examples/protocols/free_fn_ord_bound.kai`

- **1-6** (P343-47, C2-history): Issue number and 'Form 2 added' plan wording.
  - Evidence: 'Issue #877', 'the path Form 2 added'
  - Defence: Issue number and 'Form 2' plan wording.

## `examples/protocols/free_fn_ord_missing.kai`

- **1-5** (P343-48, C2-history): Issue numbers in header.
  - Evidence: 'Issue #877', '(#174)'
  - Defence: Issue numbers only.

## `examples/protocols/m12_8_x_derive_eq_sum_basic.kai`

- **1-2** (P343-54, C2-history): Milestone label.
  - Evidence: '# m12.8.x:'
  - Defence: Milestone label only.

## `examples/protocols/m12_8_x_derive_eq_sum_nested.kai`

- **1-3** (P343-55, C2-history): Milestone label.
  - Evidence: '# m12.8.x:'
  - Defence: Milestone label only.

## `examples/protocols/m12_8_x_derive_eq_sum_no_impl.kai`

- **1-3** (P343-56, C2-history): Milestone label.
  - Evidence: '# m12.8.x:'
  - Defence: Milestone label only.

## `examples/protocols/m12_8_x_derive_hash_sum_basic.kai`

- **1-4** (P343-57, C2-history): Milestone label.
  - Evidence: '# m12.8.x:'
  - Defence: Milestone label only.

## `examples/protocols/m12_8_x_derive_hash_sum_consistent.kai`

- **1-4** (P343-58, C2-history): Milestone label.
  - Evidence: '# m12.8.x:'
  - Defence: Milestone label only.

## `examples/protocols/m12_8_y_interp_show.kai`

- **1-6** (P343-59, C2-history): Phase and bug labels, 'now' wording.
  - Evidence: 'm12.8.x phase 2 (Bug 4): `#{x}` interpolation now dispatches'
  - Defence: Phase/bug labels and 'now' wording.

## `examples/protocols/multi_proto_op_arity_disambig.kai`

- **1-6** (P343-62, C2-history): Issue number in header.
  - Evidence: 'Issue #893'
  - Defence: Issue number; the arity-suffix explanation stays.

## `examples/protocols/multi_proto_op_no_impl.kai`

- **1-5** (P343-63, C2-history): Issue number in header.
  - Evidence: 'Issue #893'
  - Defence: Issue number only.

## `examples/protocols/multi_proto_op_ring.kai`

- **1-5** (P343-65, C2-history): Issue numbers in header.
  - Evidence: 'Issue #893 / unblocks #891'
  - Defence: Issue numbers only.

## `examples/protocols/orphan_neg.kai`

- **1-4** (P343-66, C2-history): Milestone label.
  - Evidence: '# m12.8:'
  - Defence: Milestone label only.

## `examples/protocols/proto_pa_currency.kai`

- **1-4** (P343-68, C2-history): Issue number in header.
  - Evidence: 'Issue #180'
  - Defence: Issue number only.

## `examples/protocols/proto_pa_self_inference.kai`

- **1-5** (P343-69, C2-history): Issue number in header.
  - Evidence: 'Issue #180'
  - Defence: Issue number only.

## `examples/protocols/rem_basic.kai`

- **1-5** (P343-70, C2-history): Plan label 'Wave Op-1'.
  - Evidence: '# Wave Op-1 — ...'
  - Defence: Plan label only.

## `examples/records/spread_all_overridden.kai`

- **1-6** (P343-78, C2-history): Issue number in header.
  - Evidence: 'Issue #326'
  - Defence: Issue number only.

## `examples/records/spread_basic.kai`

- **1-4** (P343-79, C2-history): Issue number in header.
  - Evidence: 'Issue #326'
  - Defence: Issue number only.

## `examples/records/spread_must_be_first.kai`

- **1-3** (P343-80, C2-history): Issue number and 'v1' label.
  - Evidence: 'Issue #326', 'v1 admits a single, leading spread'.
  - Defence: Issue number and v1 label.

## `examples/records/spread_no_override.kai`

- **1-4** (P343-81, C2-history): Issue number in header.
  - Evidence: 'Issue #326'
  - Defence: Issue number only.

## `examples/records/spread_pun_rejected.kai`

- **1-4** (P343-82, C2-history): Issue number in header.
  - Evidence: 'Issue #326'
  - Defence: Issue number only.

## `examples/records/spread_type_mismatch.kai`

- **1-5** (P343-83, C2-history): Issue number in header.
  - Evidence: 'Issue #326'
  - Defence: Issue number only.

## `examples/refinements/alias_passed_to_base.kai`

- **1-7** (P343-76, C2-history): Issue number in header.
  - Evidence: 'Issue #449'
  - Defence: Issue number only.

## `examples/refinements/ensures_violation_diagnostic.kai`

- **1-5** (P343-77, C2-history): Issue number and version label.
  - Evidence: 'Issue #86 v2'
  - Defence: Issue number and version label. Edit in place only: the .run.err.expected pins 'line 8, col 18', so no line may be removed.

## `examples/refinements/refine_generic_explicit_map.kai`

- **1-2** (P343-13, C4-false-comment): Says the refined container is reached 'by call, method or pipe', but no method form is exercised.
  - Evidence: Lines 10-14 use a call, `|` and `|>` only.
  - Defence: 'method' is wrong: kaikai has no methods and lines 10-14 use a call, | and |> only. Drop the word.

## `examples/refinements/requires_pipe_discharged.kai`

- **1-3** (P346-5, C4-false-comment): The header claims method calls are covered and that `10.div(6)` reaches this `div`. No method call exists in the file and the language no longer has them.
  - Evidence: Lines 29-30 are `10 |> div(6)` and `60 |> div(6)`. Commit 432c4f0d5 rewrote `10.div(6)` and left the header; 850f4e628 removed UFCS.
  - Defence: False: the file has no method call, and 432c4f0d5 changed 10.div(6) to a pipe without touching the header. Reword, keeping the fact that the piped value is the first argument. The golden is .out.expected, so line shifts do not matter.

## `examples/runtime/fiber_stack_sized.kai`

- **2-2** (P388-4, C2-history): 'both past the old 64 KiB stack' narrates an earlier implementation. Rewrite to state only that the depth needs more than a small stack.
  - Evidence: The header line reads 'handle that keeps its continuation, both past the old 64 KiB stack.' The current runtime sizes stacks from KAI_FIBER_STACK_SIZE (stage2/runtime/sched_base.h:240-263).
  - Defence: 'the old 64 KiB stack' narrates an earlier implementation, which the repo's comment rule bans. The useful fact, that the depth needs more than a small stack, should be kept in a rewrite.

## `examples/sequence/pipe_chained.kai`

- **1-2** (P415-3, C2-history): Header starts with an issue number; keep the description and drop 'issue #201'.
  - Evidence: '# issue #201 — mixed `|` / `||` chain.' The repo bans issue numbers in comments.
  - Defence: CLAUDE.md (Comments section) bans issue numbers in code comments and gives no exemption for fixtures. Only 'issue #201 —' goes; the description of the mixed `|` / `||` chain stays. Run fixture, so line numbers do not matter.

## `examples/sequence/pipe_flat_map_basic.kai`

- **1-5** (P415-4, C2-history): Issue number and 'the new operator' wording in the header.
  - Evidence: '# issue #201 — `||` flat-map-pipe' and 'pipeline of the new operator'. The operator is no longer new.
  - Defence: Same CLAUDE.md rule against issue numbers and narrative. Drop 'issue #201' and the word 'new' ('pipeline of the new operator'), and keep what the fixture covers. Run fixture, so no golden depends on line numbers.

## `examples/sequence/pipe_no_dispatch_for_head.kai`

- **1-9** (P415-5, C2-history): Header cites '#201 Constraint #2, refined by issue #594'. Keep the rule about unclaimed head types and drop the tracker and plan references.
  - Evidence: Lines 1-3 of the fixture.
  - Defence: Only the tracker and 'Constraint #2' references on lines 1-2 go. The rule about an unclaimed head type is needed, and HLNone still exists in infer_head_dispatch.kai. Trap: pipe_no_dispatch_for_head.err.expected pins 'pipe_no_dispatch_for_head.kai:14:13', so the rewritten header must keep the same number of lines or the golden breaks.

## `examples/shadowing/prelude_integrity.kai`

- **1-1** (P415-8, C2-history): Issue number in the header.
  - Evidence: '# Issue #644 — prelude integrity sanity.'
  - Defence: CLAUDE.md bans issue numbers in comments. Only 'Issue #644 —' goes; 'prelude integrity sanity' and the explanation after it stay.

## `examples/shadowing/user_pub_fn_arity_diff_vs_core.kai`

- **1-1** (P415-9, C2-history): Issue number in the header.
  - Evidence: '# Issue #2023 — a root-file `pub fn` with the SAME bare name...'
  - Defence: CLAUDE.md bans issue numbers in comments. Remove only 'Issue #2023 —'. The rest of the header explains the separate-compilation symbol-collision trap and is needed.

## `examples/shadowing/user_pub_fn_same_arity_shadows_core.kai`

- **1-1** (P415-10, C2-history): Issue number in the header.
  - Evidence: '# Issue #2023 — a root-file `pub fn` with the SAME bare name AND arity'
  - Defence: CLAUDE.md bans issue numbers in comments. Remove only 'Issue #2023 —'. The rest of the header records the invariant that a root shadow must not leak into the core's own call, and is needed.

## `examples/shadowing/user_redeclares_private_after_import_other.kai`

- **1-1** (P415-11, C2-history): Issue number in the header.
  - Evidence: '# Issue #643 — verifies that the variant-arity discriminator'
  - Defence: CLAUDE.md bans issue numbers in comments. Remove only 'Issue #643 —'. The description of what survives a separate import stays.

## `examples/shadowing/user_response_annotated_construction.kai`

- **1-4** (P418-12, C2-history): Issue number in the header.
  - Evidence: '# Issue #644 — annotation-driven ctor disambiguation.'
  - Defence: Only the issue number goes. The rule text stays.

## `examples/shadowing/user_response_match_arm_disambig.kai`

- **1-5** (P418-11, C2-history): Issue number in the header.
  - Evidence: '# Issue #644 — match-arm scrutinee-driven disambiguation.'
  - Defence: Only the issue number goes. The rest of the header states the disambiguation rule.

## `examples/stdlib/aggregate_numeric_ring.kai`

- **1-8** (X-comments-history-155, C2-history): examples/stdlib: 70 files, 87 tagged lines
  - Evidence: mechanical; tagged_comments.txt
  - Defence: Sampled: issue tags; 'old limit' style matches are not all history.

## `examples/stdlib/aggregate_overload_arity.kai`

- **1-4** (P418-19, C2-history): Issue number and 'after list.max/min generalise' time-relative wording.
  - Evidence: 'Regression smoke test for the generalised aggregates (#891)... after list.max/min generalise to [T:Ord].'
  - Defence: Issue number and time-relative wording. Keep that the arity-1 max and arity-2 min coexist bare.

## `examples/stdlib/bench_basic.kai`

- **1-1** (P418-22, C2-history): Version label and issue numbers in the header.
  - Evidence: '# bench v1.x (issues #40 + #437)'.
  - Defence: Version label and issue numbers. The rest of the header is usage documentation.

## `examples/stdlib/binserialize_no_impl.kai`

- **1-1** (P419-5, C2-history): Issue number in the header.
  - Evidence: '# Issue #459: `#derive(BinSerialize)` requires...'.
  - Defence: Issue number only.

## `examples/stdlib/binserialize_recursive.kai`

- **1-1** (P419-8, C2-history): Issue number in the header.
  - Evidence: '# Issue #459: round-trip a recursive sum'.
  - Defence: Issue number only.

## `examples/stdlib/byte_arithmetic.kai`

- **1-1** (P419-11, C2-history): Lane label and issue number.
  - Evidence: '# Lane 4 (#473) — `Byte` wrapping arithmetic.'
  - Defence: Lane label and issue number only.

## `examples/stdlib/byte_basic.kai`

- **1-1** (P419-12, C2-history): Lane label and issue number.
  - Evidence: '# Lane 4 (#473) — `Byte` nominal primitive surface.'
  - Defence: Lane label and issue number only.

## `examples/stdlib/check_shrinking.kai`

- **1-1** (P419-16, C2-history): Version label and issue number.
  - Evidence: '# check v1.x (issue #438)'.
  - Defence: Version label and issue number only.

## `examples/stdlib/complex_operator.kai`

- **1-4** (P420-3, C2-history): Issue number in the header.
  - Evidence: '# Issue #246 — `+`, `-`, `*` on Complex'.
  - Defence: Issue number only. The reason for pinning it beside complex_basic stays.

## `examples/stdlib/decimal_int128_scale.kai`

- **1-22** (P420-4, C2-history): Comments compare against the removed 64-bit carrier (lines 2, 15, 22).
  - Evidence: 'magnitudes that overflowed the old 64-bit carrier', '9.2e18 was the old limit'.
  - Defence: Rephrase to say the magnitudes exceed the i64 range, without 'old carrier' or 'old limit'. The rationale itself stays.

## `examples/stdlib/fs_basic.kai`

- **1-57** (P420-6, C4-false-comment): If the file is kept: the header says exists/delete are not wired yet, and comments call append a read-concat-write polyfill. Both are false (lines 1-24, 43-44, 53-56). Lines are counted under P420-5.
  - Evidence: stdlib/fs/file.kai:31-38 appends with O_APPEND, and fs_delete.kai uses file.delete and file.exists.
  - Defence: file.append is documented as O_APPEND (stdlib/fs/file.kai), not a polyfill, and fs_delete exercises delete and exists. The header and comments are false. Moot if P420-5 is applied.

## `examples/stdlib/fs_delete.kai`

- **1-1** (P420-7, C2-history): Issue number in the header.
  - Evidence: '# Issue #345: smoke test'.
  - Defence: Issue number only.

## `examples/stdlib/fs_dir_basic.kai`

- **1-1** (P420-8, C2-history): Issue number in the header.
  - Evidence: '# Issue #344: end-to-end smoke'.
  - Defence: Issue number only.

## `examples/stdlib/fs_dir_create_existing.kai`

- **1-1** (P420-9, C2-history): Issue number in the header.
  - Evidence: '# Issue #344: create_dir on an existing path'.
  - Defence: Issue number only.

## `examples/stdlib/fs_dir_list_nonexistent.kai`

- **1-1** (P421-18, C2-history): Issue number in the comment; drop the prefix and keep the contract.
  - Evidence: '# Issue #344: list_dir on a non-existent path returns the empty list'.
  - Defence: Issue-number prefix banned by CLAUDE.md. The contract sentence stays.

## `examples/stdlib/fs_dir_remove_nonempty.kai`

- **1-1** (P421-19, C2-history): Issue number in the comment.
  - Evidence: '# Issue #344: remove_dir on a non-empty directory fails'.
  - Defence: Issue-number prefix only; the contract stays.

## `examples/stdlib/int_real_convert_basic.kai`

- **1-1** (P421-22, C2-history): 'Phase A' plan label in the header.
  - Evidence: '# int_to_real / real_to_int — Phase A runtime conversions.'
  - Defence: 'Phase A' is a plan label.

## `examples/stdlib/log_basic.kai`

- **1-3** (P421-35, C2-history): Tier label and issue number in the header.
  - Evidence: '(Tier S2 #7, issue #141)'.
  - Defence: Tier label and issue number only.

## `examples/stdlib/m12_5_uom_decimal_unit_mismatch.kai`

- **1-1** (P421-41, C2-history): Issue number in the header.
  - Evidence: '# issue #162 — currency mismatch'.
  - Defence: Issue prefix only; the golden has no line numbers, so it is unaffected.

## `examples/stdlib/m12_5_uom_real_decimal_disjoint.kai`

- **1-1** (P421-42, C2-history): Issue number in the header.
  - Evidence: '# issue #162 — `Real<u>` and `Decimal<u>` are disjoint.'
  - Defence: Issue prefix only; the golden is matched by substring.

## `examples/stdlib/os_env_mutate.kai`

- **1-2** (P421-48, C4-false-comment): Names an Env.var operation (and an issue number); the code uses Env.get.
  - Evidence: '`Env.set_var` / `Env.var` / `Env.unset_var` round-trip', while read_back calls Env.get (line 24).
  - Defence: There is no Env.var: the code uses Env.get (line 24) and effects.kai declares set_var/unset_var. Fix the name and drop the issue number.

## `examples/stdlib/poly_eq_containers.kai`

- **1-1** (P424-77, C2-history): Issue number in header.
  - Evidence: 'Issue #175'.
  - Defence: Issue number only.

## `examples/stdlib/poly_ord_containers.kai`

- **1-1** (P424-78, C2-history): Issue number in header.
  - Evidence: 'Issue #175'.
  - Defence: Issue number only.

## `examples/stdlib/poly_show_containers.kai`

- **1-1** (P424-79, C2-history): Issue number in header.
  - Evidence: 'Issue #175'.
  - Defence: Issue number only.

## `examples/stdlib/real_libm_basic.kai`

- **1-1** (P424-80, C2-history): Issue number in header.
  - Evidence: 'issue #343'.
  - Defence: Issue number only.

## `examples/stdlib/real_rem_basic.kai`

- **1-1** (P424-81, C2-history): Issue number in header.
  - Evidence: 'issue #364'.
  - Defence: Issue number only.

## `examples/stdlib/regex_anchors_repetition.kai`

- **1-1** (P424-75, C2-history): Issue number in header.
  - Evidence: 'Issue #161'.
  - Defence: Issue number only.

## `examples/stdlib/regex_predicate_unterminated.kai`

- **1-1** (P424-74, C2-history): Milestone label.
  - Evidence: 'm12.6.x #7'.
  - Defence: Milestone label only.

## `examples/stdlib/regex_subsume_basic.kai`

- **7-9** (P424-31, C4-false-comment): Places regex_pred_subsumed in stage2/compiler.kai.
  - Evidence: It is at stage2/compiler/refine_entail.kai:97.
  - Defence: regex_pred_subsumed is in stage2/compiler/refine_entail.kai:97. Fix the path.

## `examples/stdlib/set_scale.kai`

- **12-12** (P424-27, C4-false-comment): Describes 'Ascending [lo .. hi]' on `iota(n)`, which has no lo or hi and yields 0..n-1.
  - Evidence: Line 13: `fn iota(n: Int) : [Int] = iota_down(0, n - 1, [])`.
  - Defence: iota(n) has no lo/hi and yields 0..n-1. Keep the note about avoiding the kai_range builtin name.

## `examples/stdlib/stdin_read_bytes.kai`

- **1-1** (P424-82, C2-history): Issue number in header.
  - Evidence: 'Issue #453'.
  - Defence: Issue number only.

- **12-12** (P424-28, C4-false-comment): Says the stdin input is 26 bytes; it is 27.
  - Evidence: wc -c stdin_read_bytes.in gives 27, and the golden shows tail_len=16 = 27 - 11.
  - Defence: wc -c of the .in file is 27 and the golden shows tail_len=16.

## `examples/stdlib/time_clock_default.kai`

- **1-1** (P424-83, C2-history): Plan label 'Tier S1 #4'.
  - Evidence: Plan label.
  - Defence: Plan label only.

## `examples/stdlib/uuid_basic.kai`

- **115-115** (P424-26, C4-false-comment): The position arithmetic '(ends at 23 - 1 = 22 here)' is garbled.
  - Evidence: The input on line 116 is 36 chars with a space at index 18.
  - Defence: The space is at index 18; the parenthetical arithmetic adds nothing and is garbled.

- **139-139** (P424-25, C4-false-comment): Tells the reader to blame PCG32 on a collision, but v4 draws from SecureRandom.
  - Evidence: stdlib/uuid.kai: v4_bytes calls SecureRandom.bytes(16).
  - Defence: uuid.v4_bytes draws SecureRandom.bytes(16), not PCG32. Reword.

## `examples/string/char_slice_codepoints.kai`

- **1-2** (P424-18, C4-false-comment): The header says `string.slice` indexes codepoints. It is byte-indexed; the file tests `string.char_slice`.
  - Evidence: stdlib/core/string.kai doc for slice sends codepoint users to char_slice, and slice_inside_char_traps shows slice trapping inside é.
  - Defence: stdlib/core/string.kai slice is byte-indexed and points to char_slice for codepoints. Header should name char_slice.

## `examples/string/string_build_linear.kai`

- **14-37** (P424-20, C4-false-comment): Section comments list cases that are absent: multibyte case folding, an empty repeat piece, a no-op replace, and exact or empty padding.
  - Evidence: Lines 15-17 use only ASCII and empty input. Lines 20-23 have no empty piece. Lines 33-35 are all matching replaces. Lines 38-40 have no exact-width or empty input.
  - Defence: Read the file: multibyte fold, empty repeat piece, no-op replace and exact or empty padding are absent. Multibyte fold is covered in case_fold_multibyte. Fix the comments or add the cases.

## `examples/string/string_qualified_call_works.kai`

- **6-7** (P424-91, C2-history): Issue numbers in the header.
  - Evidence: 'the wrappers added in #332 ... and #336'.
  - Defence: Strip issue numbers; keep that the wrappers must not shadow the flat primitives.

## `examples/string/trim_sided.kai`

- **25-25** (P424-19, C4-false-comment): 'only ASCII whitespace goes' is false.
  - Evidence: Lines 2-3 of the same file and the #[doc] of trim/trim_left in stdlib/core/string.kai say Unicode White_Space.
  - Defence: trim_left and trim_right use Unicode White_Space per their #[doc]. Only the ASCII clause needs rewording.

## `examples/sugars/array_index_basic.kai`

- **1-4** (X-comments-history-154, C2-history): examples/sugars: 98 files, 116 tagged lines
  - Evidence: mechanical; tagged_comments.txt
  - Defence: Sampled: issue and milestone tags; some 'legacy' matches describe current behaviour and stay.

## `examples/sugars/array_index_call_lhs.kai`

- **1-1** (P424-51, C2-history): Plan label 'm7b #6'.
  - Evidence: Milestone label.
  - Defence: Milestone label only.

## `examples/sugars/array_index_field_path.kai`

- **1-1** (P424-52, C2-history): Plan label 'm7b #6'.
  - Evidence: Milestone label.
  - Defence: Milestone label only.

## `examples/sugars/block_lambda_pattern_binder.kai`

- **1-16** (P424-53, C2-history): 'Issue #970' and '(no regression)'.
  - Evidence: Issue number at line 1, work framing at line 16.
  - Defence: Issue number and 'no regression' framing; the content stays.

## `examples/sugars/block_lambda_pattern_refutable.kai`

- **1-1** (P424-54, C2-history): Issue number in header.
  - Evidence: 'Issue #970'.
  - Defence: Issue number; err.expected carries no line numbers, so editing is safe.

## `examples/sugars/block_no_arrow_neg.kai`

- **1-1** (P424-50, C2-history): Plan label 'm7b #3b'.
  - Evidence: Milestone label.
  - Defence: Milestone label only.

## `examples/sugars/case_block_mixed_stmt.kai`

- **1-1** (P424-55, C2-history): Issue number in header.
  - Evidence: 'Issue #415'.
  - Defence: Issue number only.

## `examples/sugars/case_block_non_exhaustive.kai`

- **1-1** (P424-56, C2-history): Issue number in header.
  - Evidence: 'Issue #415'.
  - Defence: Issue number only.

## `examples/sugars/case_block_single_arg.kai`

- **1-1** (P424-57, C2-history): Issue number in header.
  - Evidence: 'Issue #415'.
  - Defence: Issue number only.

## `examples/sugars/case_block_with_guard.kai`

- **1-1** (P424-58, C2-history): Issue number in header.
  - Evidence: 'Issue #415'.
  - Defence: Issue number only.

## `examples/sugars/complex_literal_basic.kai`

- **1-1** (P424-59, C2-history): 'Phase 1 of #267'.
  - Evidence: Plan label and issue number.
  - Defence: Phase label and issue number.

## `examples/sugars/complex_literal_ident_i.kai`

- **1-5** (P424-61, C2-history): 'Phase 1 of #267' label.
  - Evidence: Plan label and issue number.
  - Defence: Phase label and issue number; the adjacency rule stays.

## `examples/sugars/double_trailing_lambda.kai`

- **1-31** (P424-49, C2-history): Plan labels m7b #3c, §5 and 'm7b §5 Type-check rule' at lines 1, 14 and 30.
  - Evidence: Milestone labels, banned by CLAUDE.md.
  - Defence: Milestone and section labels, banned by CLAUDE.md. Strip the labels, keep the grammar explanation.

## `examples/sugars/filter_pipe_bare_name.kai`

- **1-1** (P424-62, C2-history): Issue number in header.
  - Evidence: 'issue #412'.
  - Defence: Issue number only.

## `examples/sugars/filter_pipe_block_lambda.kai`

- **1-1** (P424-63, C2-history): Issue number in header.
  - Evidence: 'issue #412'.
  - Defence: Issue number only.

## `examples/sugars/filter_pipe_chained.kai`

- **1-1** (P424-64, C2-history): Issue number in header.
  - Evidence: 'issue #412'.
  - Defence: Issue number only.

## `examples/sugars/filter_pipe_placeholder.kai`

- **1-2** (P424-65, C2-history): Issue numbers and plan label.
  - Evidence: 'issue #412', 'issue #385 / m7f §19'.
  - Defence: Issue numbers and plan label.

## `examples/sugars/filter_pipe_with_effect.kai`

- **1-1** (P424-66, C2-history): Issue number in header.
  - Evidence: 'issue #412'.
  - Defence: Issue number only.

## `examples/sugars/if_cond_record_lit_delimited.kai`

- **1-1** (P424-48, C2-history): 'No-regression:' framing.
  - Evidence: Work-history label; the rest of the header is durable.
  - Defence: 'No-regression:' is work framing; the rest of the header is durable.

## `examples/sugars/import_hole_bare.kai`

- **1-1** (P424-67, C2-history): Plan label 'm7f §7'.
  - Evidence: Milestone label.
  - Defence: Milestone label only.

## `examples/sugars/kinds_alias_unit_param.kai`

- **1-3** (P427-58, C2-history): Tracker and milestone labels prefix many fixture headers on these pages (`issue #N`, `m7b #N`, `m7d/m7e §N`, `m12.6.x #N`, `m7f §N`), which the repo comment rule bans. Drop the labels and keep the sentences. This entry stands for the whole set; the cited file itself is clean.
  - Evidence: Examples: kinds_qualified.kai:1, kinds_ambiguous_err.kai:1, kinds_isolation_err.kai:1, kinds_layout_fields.kai:1, map_pipe_*.kai:1, match_guard_simple.kai:1, placeholder_*.kai:1, positional_record_*.kai:1, m7e_13_bang_*.kai:1, m7d_*.kai:1, ref_*.kai:1, method_ref_*.kai:1, row_hole_*.kai:1.
  - Defence: CLAUDE.md 'Comments' bans issue and PR numbers and narrative. Editing within a line removes nothing net and keeps diagnostic line numbers stable. `§N` design-doc section references are not clearly covered by the ban, so drop only tracker and milestone labels. The cited file itself is clean; no fix is needed there.

## `examples/time/main.kai`

- **5-6** (P431-1, C2-history): Milestone label (m8.x) in the comment.
  - Evidence: 'A real Clock handler bridges to OS clocks (m8.x).'
  - Defence: Milestone label only. Reword in place.

## `examples/typer/unused_let.kai`

- **1-3** (P431-2, C2-history): Issue number in the header. Rewrite in place, since the .warn.expected pins line 5.
  - Evidence: '# issue #381 — ...'; unused_let.warn.expected cites unused_let.kai:5:7.
  - Defence: Issue number. The warn golden pins line 5 and the stderr diff is exact, so keep the line count.

## `examples/typer/unused_let_silent.kai`

- **1-3** (P431-3, C2-history): Issue number in the header.
  - Evidence: '# issue #381'
  - Defence: Issue number. The rest of the header is durable.

## `examples/typer/unused_param_silent.kai`

- **1-3** (P431-4, C2-history): Issue number and 'the issue body's principle table' in the header.
  - Evidence: '# issue #381 ... (the issue body's principle table)'
  - Defence: Issue number and a pointer to the issue body. Keep the reason unused params are silent.

## `examples/typer/unused_pattern.kai`

- **1-3** (P431-5, C2-history): Issue number in the header. Rewrite in place, since the golden pins line 6.
  - Evidence: unused_pattern.warn.expected cites unused_pattern.kai:6:10.
  - Defence: Issue number. The golden pins line 6, so rewrite in place.

## `examples/typer/unused_pattern_silent.kai`

- **1-3** (P431-6, C2-history): Issue number in the header.
  - Evidence: '# issue #381'
  - Defence: Issue number only.

## `examples/types/alias_function_type.kai`

- **1-3** (P431-8, C2-history): Issue number in the header.
  - Evidence: '# issue #376'
  - Defence: Issue number only.

## `examples/types/sum_nullary_parens_rejected.kai`

- **1-3** (P431-12, C2-history): Narrates the former `X()` spelling.
  - Evidence: '`X()` used to be the only way to spell a one-member sum'
  - Defence: 'Used to be' history. The rule that nullary variants take no parentheses stays.

## `examples/unions/d2_collision.kai`

- **1-10** (P432-6, C2-history): Issue and phase labels in a long header.
  - Evidence: '# issue #187 phase 2'
  - Defence: Only the issue/phase label on line 1 is history. The rest explains the D2 rule and should stay, so reword in place.

- **1-10** (X-comments-history-157, C2-history): examples/unions: 28 files, 44 tagged lines
  - Evidence: mechanical; tagged_comments.txt
  - Defence: Sampled: issue/phase tags; strip in place.

## `examples/unions/d2_no_collision.kai`

- **1-7** (P432-7, C2-history): Issue and phase labels.
  - Evidence: '# issue #187 phase 2'
  - Defence: Only the label is history. The pre-declare escape hatch text is durable.

## `examples/unions/ddd_ledger_demo.kai`

- **1-1** (P432-8, C2-history): Issue number in the header.
  - Evidence: '# issue #187 — DDD/ledger end-to-end demo.'
  - Defence: Issue number only.

## `examples/unions/diagnostic_d3_mismatch.kai`

- **1-6** (P432-9, C2-history): Issue number in the header.
  - Evidence: '# issue #199'
  - Defence: Issue number only. The rest says which diagnostic branch is exercised.

## `examples/unions/issue_436_mixed_arms.kai`

- **1-4** (P432-22, C2-history): Issue number in the header.
  - Evidence: '# issue #436'
  - Defence: Issue number only.

## `examples/unions/issue_436_partial_enumeration.kai`

- **1-5** (P432-23, C2-history): Issue number in the header.
  - Evidence: '# issue #436'
  - Defence: Issue number only.

## `examples/unions/match_nonexhaustive.kai`

- **1-6** (P432-25, C2-history): Issue and phase labels.
  - Evidence: '# issue #187 phase 3'
  - Defence: Labels only. The explanation stays.

## `examples/unions/upcast_no_chain.kai`

- **1-1** (P432-28, C2-history): Issue and phase label.
  - Evidence: '# issue #187 phase 4'
  - Defence: Label only.

## `examples/units/m12_5_alias.kai`

- **1-2** (P432-33, C2-history): Milestone label m12.5 in the comment.
  - Evidence: '# m12.5: alias declaration'
  - Defence: Milestone label.

## `examples/units/m12_5_arith_err_currency.kai`

- **1-1** (P432-34, C2-history): Milestone label. Rewrite in place, since the golden pins line numbers.
  - Evidence: '# m12.5:'
  - Defence: Milestone label. The golden pins line numbers, so reword in place.

## `examples/units/m12_5_arith_err_dimensionless.kai`

- **1-1** (P432-35, C2-history): Milestone label. Rewrite in place, since the golden pins line numbers.
  - Evidence: '# m12.5:'
  - Defence: Milestone label. The golden pins line numbers, so reword in place.

## `examples/units/m12_5_arith_ok.kai`

- **1-1** (P432-36, C2-history): Milestone label.
  - Evidence: '# m12.5:'
  - Defence: Milestone label.

## `examples/units/m12_5_canonicalisation.kai`

- **1-1** (P432-37, C2-history): Milestone label.
  - Evidence: '# m12.5:'
  - Defence: Milestone label. The canonicalisation explanation stays.

## `examples/units/m12_5_generic_unit.kai`

- **1-1** (P432-38, C2-history): Milestone label.
  - Evidence: '# m12.5:'
  - Defence: Milestone label.

## `examples/units/m12_5_int_unit.kai`

- **1-1** (P432-39, C2-history): Milestone label.
  - Evidence: '# m12.5:'
  - Defence: Milestone label.

## `extensions/vscode/package.json`

- **4-4** (P433-2, C4-false-comment): The description says 'hover via kai lsp (issue #447)'; rewrite without the hover-only claim and the issue number.
  - Evidence: Same server capabilities as tools/kai-lsp/main.kai:711-715.
  - Defence: The description field must stay, but its hover-only wording and issue number are stale. It is a rewrite in place; docs/lsp.md depends only on the package name and version.

## `scripts/build-release.sh`

- **14-33** (P433-9, C4-false-comment): The header's outputs and tarball layout are incomplete: it omits kai-pkg, kai-lsp, plugins/kai-upgrade, wasi/switch.wat and runtime_llvm.c/.bc, and the seed's llvm/ and runtime_llvm.c. It lists a LICENSE that is never copied.
  - Evidence: Compare with lines 161-163, 201-207, 227, 247-259, 281 and 286.
  - Defence: The header omits kai-pkg, kai-lsp, kai-upgrade, switch.wat, the runtime_llvm files and the seed's llvm/ directory, and lists a LICENSE that is never copied. It needs a rewrite, not removal.

- **79-375** (X-comments-history-85, C2-history): 6 tagged blocks (Lane 1.5 flip, #512, #513)
  - Evidence: tagged list
  - Defence: Lane 1.5 and issue tags; failure-mode explanations stay.

## `stage2/Makefile`

- **34-2308** (X-comments-history-78, C2-history): 40 gate headers opening with issue/lane/milestone tags
  - Evidence: tagged_comments.txt
  - Defence: Sampled headers open with issue/lane tags that CLAUDE.md bans; keep the gate description.

- **102-102** (P1-33, C4-false-comment): Points to 'Makefile §LLVM_CMAKE_TARGETS', but that variable lives in mk/llvm.mk.
  - Evidence: grep LLVM_CMAKE_TARGETS matches only mk/llvm.mk:42,66,145 and this comment.
  - Defence: Finding holds: LLVM_CMAKE_TARGETS is defined in mk/llvm.mk only. Correct the pointer.

- **162-253** (P1-26, C2-history): Issue and lane tags (Issue #677 modularisation, Hanga Roa, Lane 1.5 capability line).
  - Evidence: Lines 162, 172 and 253.
  - Defence: Only the tags at 162, 172 and 253 go. The surrounding text explains package layout, STDLIB_ABS and the banner and must stay.

- **574-577** (P1-17, C4-false-comment): test-modules says a compile through each backend must produce the output. The recipe runs the C backend only.
  - Evidence: Lines 580-587 emit C, cc it and diff, with no native leg.
  - Defence: Finding holds: the recipe is C only, and examples/modules/main.kai has no gate-variants row and is not in the parity corpus. Reword.

- **765-765** (P1-18, C4-false-comment): The transitive-privacy comment says the fixture must match on both backends. Only C is run.
  - Evidence: Recipe lines 772-779 are C only.
  - Defence: Finding holds: only C runs, and no native gate names transitive_import_privacy. Reword.

- **1019-1020** (P1-19, C4-false-comment): test-modules-path says both backends must produce identical output. Only C is run.
  - Evidence: Recipe lines 1031-1037 are C only.
  - Defence: Finding holds: only the C backend is compiled and run for modules-path.

- **1167-1171** (P1-15, C4-false-comment): The header says `[<extern_c>]` axiom lowers to a direct call. The fixture uses `extern "C" fn`, and the axiom form is rejected.
  - Evidence: examples/effects/ffi_extern_c_basic.kai:14-16 uses extern "C" fn. stage2/Makefile:2076-2078 says the `[<extern_c>] axiom` form is rejected with a migration error.
  - Defence: Finding holds: the fixture uses extern "C" fn, and the [<extern_c>] axiom form is rejected by the 260/261 gate. Reword; the libc-only note stays.

- **1181-1255** (P1-29, C2-history): 'Numeric lane A/B/D' and issue tags in the numeric gate headers.
  - Evidence: Lines 1181, 1211 and 1251.
  - Defence: Only the lane and issue tags on 1181, 1211 and 1251 go. The range is mostly live recipes.

- **1186-1187** (P1-13, C4-false-comment): The comment says native parity for the fixed-width numeric fixtures is covered by the backend-parity harness. It is not.
  - Evidence: KAI_CORPUS_DEFAULT_DIRS (tools/lib/corpus.sh) has no examples/numeric, CI adds only examples/web or examples/wasi, and no gate-variants row names int128_overflow, fixed_width_protocols or ffi_fixed_honest.
  - Defence: Finding holds: examples/numeric is not in KAI_CORPUS_DEFAULT_DIRS, CI adds only web or wasi, and no gate-variants row or script names these three fixtures. Fix the comment or add native coverage.

- **1435-1437** (P1-14, C4-false-comment): The comment says the opaque-handle fixture is gated on native by the native-vs-C parity ratchet. No native gate runs it.
  - Evidence: examples/ffi is absent from the parity corpus and from BACKEND_PARITY_DIRS in tier1.yml and tier1-native.yml. v2_opaque_handle appears only in this C-only target.
  - Defence: Finding holds: v2_opaque_handle appears only in this C and ASAN target, and examples/ffi is not in the parity corpus.

- **1664-1672** (P1-21, C4-false-comment): The header for native separate compilation (test-native-modular) is orphaned above the MN_INVARIANT_ITERS knobs. The target at 1713 has no header of its own.
  - Evidence: Lines 1673-1712 define iteration variables and the M:N soundness targets. test-native-modular starts at 1713. Move the block there.
  - Defence: Finding holds: the header describes test-native-modular but is separated from it by the MN iteration variables. Move it, do not delete it.

- **2219-2219** (P1-20, C4-false-comment): The 1214 header says the gate runs a native+C parity diff. The recipe has none.
  - Evidence: The recipe (2220-2242) only compiles with cc, diffs the golden, and inspects KIR and C text.
  - Defence: Finding holds: the recipe has no native leg. sugars/loop/FIXTURES is 'backends: c', and the parity corpus takes only flat files at depth 1 and main.kai below, so no harness gives native parity.

- **2320-6267** (X-comments-history-79, C2-history): 40 tagged gate headers (52 lines)
  - Evidence: e.g. 'Issue #78 regression'
  - Defence: Sampled: tag prefixes; keep bodies.

- **2682-2684** (P388-6, C4-false-comment): The test-free-deep comment says the fixture runs at the default 8 MB stack. main runs on the runtime's own fixed budget of 32 MiB.
  - Evidence: stage2/runtime/host.h:89-90 defines KAI_MAIN_STACK_SIZE as 32 * 1024 * 1024 when KAI_HOST_FIBERS. The recipe builds with CPPFLAGS_CORE (-I .), so it uses that runtime.
  - Defence: The statement is false. The recipe uses the stage2 runtime (CPPFLAGS_CORE has -I .), where main runs on KAI_MAIN_STACK_SIZE = 32 MiB by default (host.h:89-90, sched_base.h:494-520); 8 MiB is only the floor if the reservation is refused. The text predates commit 8f61e59c9. Keep the no-recursion invariant. A recursive free over about 3M cells would likely still overflow 32 MiB (estimate, not run).

- **2683-2685** (P4-20, C4-false-comment): Says test-free-deep runs at the default 8 MB stack.
  - Evidence: Lines 2638-2639 and stage2/runtime/host.h:90: main has a 32 MiB budget whatever ulimit says, and the recipe sets no override.
  - Defence: runtime/host.h gives main a 32 MiB budget and the recipe sets no override, so '8 MB' is false. Whether 1M levels still overflows 32 MiB is a separate question for the test.

- **2787-2788** (P4-18, C4-false-comment): Refers to `emit_handle` in compiler.kai; neither that function nor stage2/compiler.kai exists.
  - Evidence: ls stage2/compiler.kai fails; the only emit_handle-like name is llvm_emit_handle in compiler/emit_native_fx.kai.
  - Defence: No emit_handle or stage2/compiler.kai exists. The volatile-on-_discard invariant is worth keeping; only fix the name.

- **3341-3344** (P4-10, C4-false-comment): Comment says bit ops lower to kaix_core_bit_* intrinsics, but the check below fails if the emitted C calls any kaix_core_bit_* entry.
  - Evidence: Lines 3350-3353: 'raw operands still call a kaix_core_bit_* entry' is the failure; lines 3357-3362 require inline raw operators.
  - Defence: The first sentence says ops lower to kaix_core_bit_* while the check at 3350-3353 fails on exactly that for raw operands. Rewrite it; the rest about inline operators is right.

- **3439-3446** (P4-14, C4-false-comment): The typed-holes comment sits above test-explain but describes test-holes, and claims holes compile clean through both backends.
  - Evidence: test-explain (3447) runs --explain only; test-holes (3457-3483) compiles with the C backend only. Move it and drop the 'both backends' claim.
  - Defence: The comment sits above test-explain and describes test-holes, which compiles with the C backend only. test-hole-panic-parity-native runs a different directory (holes_panic). Move it and fix item (d).

- **3488-3502** (P4-15, C4-false-comment): The test-driver-holes comment is separated from its target by the bin-kai comment and rule.
  - Evidence: Lines 3503-3506 (bin-kai) sit between this block and test-driver-holes at 3508.
  - Defence: The bin-kai comment and rule sit between this block and test-driver-holes. The content is needed; only move it.

- **6285-8103** (X-comments-history-80, C2-history): 40 tagged gate headers
  - Evidence: e.g. 'Issue #1134'
  - Defence: Sampled: tag prefixes; keep bodies.

- **6660-6667** (P7-30, C4-false-comment): The comment describes entries positionally ('first two', 'third', 'last two write a vector its holder hands over') but the list has since grown to 17, so 'last two' points at unrelated fixtures. Rewrite by fixture name.
  - Evidence: PERCEUS_VEC_LEND_FIXTURES (6668-6671) ends with vec_own_dead_closure and vec_own_pattern_nested.
  - Defence: Confirmed stale: the list now has 17 entries and 'the last two' no longer names var_loop_write and in_ctor_write. Rewrite by fixture name; keep the lend and counter contract.

- **7975-7978** (P10-22, C4-false-comment): It says the fixed locals emit `KaiFixedVec_*` typedefs and `.a[k]` field loads.
  - Evidence: The recipe (7984-7987) requires `__builtin_alloca(3 * sizeof(double))` and a `((double *)r_v_N)[0]` cast load. `KaiFixedVec_` appears in compiler sources only in comments.
  - Defence: The recipe asserts __builtin_alloca and a cast load. KaiFixedVec_ appears in the compiler only in comments. Rewrite, keeping the no-dynamic-vec rule.

- **8123-9396** (X-comments-history-81, C2-history): 40 tagged gate headers
  - Evidence: tagged_comments.txt
  - Defence: Sampled: tag prefixes; keep bodies.

- **8782-8784** (P10-24, C4-false-comment): The comment says the escaping var 'must keep its dispatched State handler'; the recipe asserts the opposite.
  - Evidence: 8795-8798 fails if `install State` is present in main and requires `kaix_core_ref_make` (a Ref cell).
  - Defence: The recipe fails if `install State` appears in main and requires kaix_core_ref_make. The comment should say the var stays a Ref cell; the stale-memory reason is still worth keeping.

- **8859-11008** (P13-24, C2-history): Umbrella for tracker ids and plan labels in comment headers that carry an otherwise valid description: issue numbers, 'Eje 1', 'Phase 1.A', 'Tier S1 lane'. Rewrite to drop the ids; narrative blocks with removable lines are listed separately.
  - Evidence: Examples: 8921, 8930, 8962 ('Eje 1'), 8991, 9093, 9125, 9203, 9298, 10408, 10519, 10678, 10808, 10831, 10901, 10929. The repo CLAUDE.md bans issue numbers and lane names in comments.
  - Defence: CLAUDE.md line 130 bans issue numbers and lane names in code comments. This is a rewrite with no net lines; target and fixture names that contain issue numbers are not comments and stay.

- **9407-11639** (X-comments-history-82, C2-history): 37 tagged gate headers (60 lines)
  - Evidence: tagged_comments.txt
  - Defence: Sampled: tag prefixes; keep bodies.

- **10102-10109** (P13-14, C4-false-comment): The issue-1067 trap-isolation comment is stranded above test-issue-1331-op-arg-release; its target comes later with no comment. Move it.
  - Evidence: 10102-10109 describe trap containment; 10110 starts the #1331 block and target; test-issue-1067-fiber-trap-isolation is at 10133.
  - Defence: The comment is misplaced above the #1331 block; its target is later and uncommented. The text is useful, so move it, not delete it.

- **10320-10327** (P13-43, C2-history): Frames the fixture as gaps that survived a past milestone.
  - Evidence: 'discipline gaps that survived the m5.x flip'.
  - Defence: Only the phrase 'survived the m5.x flip' is history; the four gaps and the ASAN note are the coverage list and stay, so no net line is saved.

- **11516-11524** (P16-4, C2-history): Issue and phase labels in the user-cache gate comment ('Issue #455 Phase B'), repeated in the recipe's success echo.
  - Evidence: Line 11516 '# Issue #455 Phase B'; line 11529 echoes '(Phase B invalidation + ...)'.
  - Defence: 'Issue #455 Phase B' is a tracker and phase label, repeated in the echo at 11528; a grep outside docs found no consumer of 'Phase B invalidation'. The fix is an in-place edit. The rest of the comment (why it is a hard gate) is durable, so net removal is about zero, not 2.

- **11537-11544** (P16-5, C4-false-comment): The core-cache gate comment is orphaned: it sits above test-core-ops while test-core-cache is about 30 lines below, after six unrelated targets. Move it above CORE_CACHE_FIXTURES and drop the issue number.
  - Evidence: '# Issue #825 — core (auto-loaded stdlib) post-parse cache invalidation gate' is followed by the '# Pruning reaches a protocol' comment and test-core-ops (11547); CORE_CACHE_FIXTURES and test-core-cache are at 11572-11576.
  - Defence: Read the file: the core-cache comment starts at 11537 and is followed by the protocol-pruning comment and test-core-ops (11547); CORE_CACHE_FIXTURES is at 11572. It is orphaned. Move it and drop the issue number; the content itself is needed.

- **11584-11592** (P16-6, C2-history): Plan labels in KIR comments ('KIR Lane 0', 'Risk 2 determinism'); the same kind of label appears at 11614 ('(#962)') and 11638 ('#962 Lane 4').
  - Evidence: Lines 11584, 11592 (Risk 2), 11614, 11638.
  - Defence: 'KIR Lane 0', 'Risk 2', '(#962)' and '#962 Lane 4' are plan and issue labels. The surrounding goldens and determinism explanation is needed, so only the labels are edited in place; no whole lines go.

## `stage2/bench/bench_perform_resume.c`

- **1-19** (X-comments-history-130, C2-history): 2 tagged lines
  - Evidence: tag match
  - Defence: m7a #9 tags only; the benchmark description and run instructions stay.

## `stage2/bench/m5_unused_lets.kai`

- **1-38** (X-comments-history-87, C2-history): 1 block with 9 tagged lines
  - Evidence: tagged list
  - Defence: Milestone tags (m5 #3) in a bench header; strip in place.

## `stage2/compiler/ast.kai`

- **65-72** (P16-18, C4-false-comment): Comments name an EVar node that no longer exists in ExprKind (the parser produces EName). The same stale name is at line 324.
  - Evidence: Line 66 '`EVar` is what the parser produces'; line 324 'lhs an `EVar`'; ExprKind has EName(Written) and no EVar.
  - Defence: ExprKind has EName and no EVar; the comments at 66 and 324 are stale. Rename in place; the ESym invariant itself must stay.

- **136-141** (P16-19, C4-false-comment): The EHandle comment describes a 'SymId after the name'; the constructor carries a DeclRef there.
  - Evidence: Line 142: EHandle(Expr, DeclRef, [TypeExpr], ...); ast_ids.kai:39: DeclRef = DrWritten(...) | DrSym(SymId).
  - Defence: The field is a DeclRef (DrWritten or DrSym), not a bare SymId, and 'sym_none() until settled' no longer describes it. Reword; the reason for resolving the effect head by identity stays.

- **188-189** (P16-20, C4-false-comment): EMark's comment says it is declared last on purpose, but it is not last.
  - Evidence: ELocal (193), EOp (195) and ERegionBlk (198) follow it.
  - Defence: 'Declared last' is false (ELocal, EOp and ERegionBlk follow). But the second half is a real trap: inserting a constructor mid-list renumbers later tags. Reword to 'append new constructors at the end' rather than deleting the 2 lines.

- **271-275** (P16-23, C4-false-comment): The PSurface header sits above MMArm instead of PatSurface, mixed with the MMArm comment.
  - Evidence: '# Surface forms in pattern position, wrapped by `PSurface`' is followed by '# One arm of a multi-scrutinee match' and then type MMArm (278); PatSurface starts at 281.
  - Defence: The PSurface header sits above MMArm, while PatSurface starts at 281. It is a move, not a removal.

- **471-478** (X-comments-history-119, C2-history): 'numeric lane A' (also 'Tier 2.5' at line 10 citing absent unboxing-phase2-design.md)
  - Evidence: tags
  - Defence: 'numeric lane A' label and a docs/unboxing-phase2-design.md reference that does not exist; rest stays.

- **539-542** (P16-21, C4-false-comment): TyShapeApp's comment says it is placed last so it does not renumber tags, but TyNothing follows it.
  - Evidence: Line 543 TyShapeApp(Int, Ty), line 546 TyNothing.
  - Defence: TyNothing follows TyShapeApp, so 'placed LAST' is false. The warning that the native backend derives slot masks from variant tags must be kept when rewording.

## `stage2/compiler/borrow_infer.kai`

- **22-24** (P19-23, C4-false-comment): Header says a parameter in CALLEE position stays borrowable; the code rejects it.
  - Evidence: Lines 92-97: `p(x)` is call_ind which consumes the closure, so `ELocal(c)` equal to nm returns false. Lines 185-186 repeat the stale claim.
  - Defence: The code returns false for ELocal(c) equal to nm in callee position, so the header's claim is false. Fix the wording here and at 185-186.

## `stage2/compiler/builtins.kai`

- **215-215** (P22-4, C4-false-comment): Doc says intrinsic_of_name inverts intrinsic_name except for the coverage probe, but InConstOnce is not inverted either
  - Evidence: intrinsic_name maps InConstOnce(_) to "__const_once" (line 211); intrinsic_of_name (217-231) has no such arm and yields InUnknown.
  - Defence: InConstOnce is synthesized only in const_pattern.kai and has no arm in intrinsic_of_name, so the 'save for a coverage probe' wording is incomplete. Fix the doc; the doc itself must stay.

## `stage2/compiler/cache_delta.kai`

- **141-141** (P22-10, C4-false-comment): VarRemap says seen ids are stored reversed; they are stored in appearance order
  - Evidence: vr_index appends with list_append(seen, [id]) (line 158), and the comments at 135-138 and 150-151 say first-appearance order.
  - Defence: vr_index appends with list_append, so ids are in appearance order. The '(reversed)' comment is false; fix it.

## `stage2/compiler/cache_delta_test.kai`

- **239-239** (P23-5, C4-false-comment): Comment about schemes id and pair sits above empty_row, not above the schemes
  - Evidence: Line 239 describes `id[a]` and `pair[a,b]`; line 240 is fn empty_row, and scheme_id/scheme_pair start at 242.
  - Defence: The comment describes scheme_id and scheme_pair but sits above empty_row. Move it, do not delete it.

## `stage2/compiler/cell_promote.kai`

- **338-339** (P24-2, C4-false-comment): Comment on cp_rw_block refers to `nm`, which does not exist
  - Evidence: The function takes `slot: Binder` and tests cp_stmt_binds(s, slot).
  - Defence: The shadowing invariant is worth keeping, but `nm` no longer exists (the parameter is slot). Rename in the comment.

## `stage2/compiler/closure_spec.kai`

- **50-53** (P25-2, C4-false-comment): The termination argument is a garbled sentence: 'every spec's chain of ancestors is / never repeats an origin'. Rewrite it.
  - Evidence: Lines 51-52 as written do not parse as a sentence.
  - Defence: Lines 51-52 are ungrammatical ('every spec's chain of ancestors is never repeats an origin'). The invariant is real and also stated at SpecChain, so reword rather than delete.

- **271-275** (P25-3, C4-false-comment): Says a spec is named for its lambda's body position and that derived bodies collide for that reason. Specs are keyed by node id plus host symbol, not position.
  - Evidence: closure_disc (closure_spec_emit.kai:301-309) builds 'L<site>_<host>'; the pass renumbers sites first (closure_spec.kai:43). Whether derived bodies still need excluding should be rechecked; only the stated reason is shown to be stale.
  - Defence: Only the wording is condemned. The key is now callee id plus lambda node id plus host id (closure_disc), and site_renumber_decl gives fresh ids, so 'named for its lambda's body position' is stale. git log shows the key moved off position and names. The derived-body exclusion itself is not shown removable and must stay: lifted lambdas are still position-named according to the emit file, and derived bodies share positions.

## `stage2/compiler/closure_spec_emit.kai`

- **59-59** (X-comments-history-31, C4-false-comment): Cites absent closure_spec_ast.kai; same class: emit_shared_proto.kai:166 (ffi_v2.kai), kir_syms.kai:279, modules_homes.kai:39, monomorph_pass.kai:325, refinements.kai:166, spec_names.kai:8, rows.kai:16 (parse.kai)
  - Evidence: basename check against git ls-files
  - Defence: closure_spec_ast, ffi_v2, kir_reach, decl_names, mono_front, refine_help, home_spell and parse .kai are all absent; rename in place.

- **65-67** (P25-12, C2-history): Version-plan wording 'the only shapes v1 inlines'.
  - Evidence: 'v1' is a plan label; rewrite as a present-tense limitation.
  - Defence: 'v1' is a plan label, which the repo's comment rules ban. Keep the sentence about empty capture environments and reword only that word.

## `stage2/compiler/desugar_alias.kai`

- **111-111** (P34-21, C4-false-comment): The doc 'Emit-layer entry point expand_aliases_in_decls' is not a synopsis, and the callers are front-end stages, not the emit layer.
  - Evidence: Callers are core_front.kai:142-144 and driver_kinds.kai:300 and 328.
  - Defence: The text is wrong (not a synopsis, and the callers are front-end stages). Rewrite it; the #[doc] on this pub symbol must stay.

## `stage2/compiler/desugar_brand.kai`

- **106-117** (P34-22, C4-false-comment): The expr_brand doc says it recognises a bare EName(name) binding. The code matches ELocal, and also a brand-transparent ESym call that the list omits.
  - Evidence: Line 120 is 'ELocal(l) -> benv_lookup(env, l)' and line 136 handles ESym through transp_call_brand. No EName arm exists.
  - Defence: The code matches ELocal, not EName, and also handles brand-transparent ESym calls that the list omits. Rewrite; the #[doc] must stay. The note on unbranded fallbacks is worth keeping.

- **321-326** (P34-24, C4-false-comment): The doc on type BrandStmtsRes describes the statement walk, which lives in desugar_nursery.kai, not the {env, errs} record.
  - Evidence: Line 327 declares the record type only. The walk that returns it is at desugar_nursery.kai:356.
  - Defence: The doc describes a statement walk that lives in desugar_nursery.kai, not this record type. Rewrite it to describe the record; the #[doc] must stay.

## `stage2/compiler/desugar_escape.kai`

- **14-18** (P34-30, C2-history): The body_escapes doc starts with the plan label 'Trigger 3:'.
  - Evidence: No triggers 1 or 2 are defined in this module.
  - Defence: A grep of docs and stage2 found no definition of triggers 1 or 2; the only 'Trigger 3' hit is this line. Drop the label and keep the #[doc] and the rest of its text.

- **37-73** (P34-31, C4-false-comment): Comments inside body_escapes refer to a 'cell scan' that is not here, use the stale parameter name `name` (the parameter is cell) and contain 'a cell cell'.
  - Evidence: Lines 37, 65, 68 and 72, against the signature body_escapes(cell: LocalId, e: Expr).
  - Defence: Partly refuted: the 'cell scan' is real (compiler/cell_scan.kai has the matching ESym -> false arm). The stale `name` at lines 65 and 68 and 'a cell cell' at line 72 are real errors. Reword only; the range holds live code and useful invariant comments.

## `stage2/compiler/desugar_mangle.kai`

- **1-1** (P34-8, C4-false-comment): The header claims 'operator and index desugaring', but the file has no index desugaring and its operator-call desugaring is dead (P34-1).
  - Evidence: There is no EIndex handling anywhere in the file.
  - Defence: The header is false: there is no index desugaring, and the operator-call desugaring is dead (P34-1). Rewrite the line, do not delete the header.

## `stage2/compiler/desugar_nursery.kai`

- **509-514** (P37-4, C4-false-comment): The comment describes the capability receiver as EField(EName(n), op). The code matches ELocal on the resolved stream.
  - Evidence: nursery_cap_brand, lines 675-678: match base.kind { ELocal(l) -> ... }.
  - Defence: Reword EName to ELocal (nursery_cap_brand matches ELocal). The rest of the comment describes the three cases and should stay.

## `stage2/compiler/desugar_record_lit.kai`

- **261-264** (P37-13, C4-false-comment): The doc says each duplicated name 'is reported once', but the code emits one diagnostic per repeat, so a name listed three times is reported twice.
  - Evidence: Lines 277-287: every FI whose name is already in seen adds a diagnostic and seen is unchanged.
  - Defence: The first sentence is right. 'reported once' is false: each repeat past the first adds a diagnostic. The doc is mandatory, so fix the sentence only.

## `stage2/compiler/diag_type_text.kai`

- **532-533** (P40-22, C2-history): The 'Template 5' plan label prefixes the comment; reword without it.
  - Evidence: Line 532. No template list exists in this file.
  - Defence: 'Template 5' is a label from a lane retro (docs/lane-experience-issue-479-m11x-templates.md), so it is history. Reword only; the '(empty)' note stays.

## `stage2/compiler/doc_attr.kai`

- **28-230** (X-comments-history-28, C4-false-comment): Comments at 28 and 230 cite infer.kai and parse.kai, which do not exist
  - Evidence: no tracked file with those names
  - Defence: git ls-files has no parse.kai or infer.kai; the leaf-module invariant stays, only the names need fixing.

## `stage2/compiler/driver_cli.kai`

- **318-319** (P43-4, C4-false-comment): The CliOptions.core_cache comment (and the --core-cache-dir usage text at line 562) says the cache holds 'emitted-C core TUs'. The compiler writes no such artifact. Rewrite both.
  - Evidence: core_cache_writes (driver_policy.kai:177-183) is false for BkC, BkCModular and BkCOwner. The cache_publish* callers are only user_cache, typed_cut, core_front (decl blobs), guard_iface, ncore_index and import_uses. grep for 'emitted-C' finds only these two driver_cli strings.
  - Defence: core_cache_writes is false for every C backend. The cache_publish callers write decl, typed, guard, ncore-index and import blobs, none of them C TUs. A grep of tools/kai and stage2 found no core C TU writer, and 'emitted-C' occurs only in these two strings. No test diffs the usage text by that phrase. This is a rewrite, not a removal.

## `stage2/compiler/driver_front.kai`

- **545-546** (P46-13, C4-false-comment): The uc_resolve_decls doc says it returns None on a parse failure.
  - Evidence: The return type is UcResolvedDecls and the failure value is UCFailed(diags), line 568.
  - Defence: Reword, not delete. The function returns UCFailed(diags), not None.

- **606-622** (P46-12, C4-false-comment): The ExpandedProgram doc says `errs` is a failure count and the last slot is the import ledger. The count slot is a Verdict, the ledger is second to last and the last slot is the import cycles.
  - Evidence: EP_Mod declares (..., Verdict, ..., ImportLedger, [[String]]) at 624-635; driver_imports.kai:563-574 passes ledger then cycles.
  - Defence: Reword, not delete. The count slot is a Verdict and the ledger is second to last; the last slot is the cycles (checked against driver_imports.kai:563-573).

## `stage2/compiler/driver_lib_query.kai`

- **56-58** (P46-20, C4-false-comment): The doc on type LineColPair describes a parse function.
  - Evidence: It documents `type LineColPair = LC(Int, Int)`; lib_parse_linecol at 61-62 has its own doc. Reword it.
  - Defence: Reword, not delete. The doc describes parsing but sits on the type; lib_parse_linecol has its own doc.

## `stage2/compiler/driver_modes.kai`

- **182-187** (P49-4, C4-false-comment): The comment about the Result order flip sits above run_migrate_respelled, but it describes migrate_flips_types at line 218. It should move there.
  - Evidence: run_migrate_respelled (lines 189-216) does not mention editions or Result. The edition gate it explains is migrate_flips_types, lines 218-221.
  - Defence: The comment describes migrate_flips_types, not run_migrate_respelled. Move it, do not delete it: the positional-rewrite and idempotence reason must survive.

- **415-415** (P49-6, C4-false-comment): The doc on print_lines describes the whole driver entry point (load cores, dispatch mode, return exit code).
  - Evidence: The body is `if xs != [] { print(string_join(xs, "\n")) }` and returns Unit. It needs a one-line synopsis of what it prints.
  - Defence: The doc describes the driver entry point, but the body only prints a list of lines. Replace it with a one-line synopsis; do not just delete it, since pub symbols need #[doc].

## `stage2/compiler/emit_c_dropmask.kai`

- **95-97** (P52-9, C4-false-comment): The comment says the drop mask is looked up by (line, col) during the rewrite.
  - Evidence: TcrDm(Int, DropSet) is keyed by the call-site node id (line 99, f.site at 149), and tail_rewrite.kai:329 compares `s == site`.
  - Defence: TcrDm is keyed by call-site node id (f.site), and tail_rewrite.kai:329 compares ids. '(line, col)' is false. Reword only; the same stale wording is in tail_rewrite.kai above tcrec_lookup_dm.

- **362-364** (P52-10, C2-history): 'keeps today's mask' is time-relative wording. Reword to state the rule: an unseen read leaves the derived mask unchanged.
  - Evidence: Line 364. The widening-only rule is still valid and should stay.
  - Defence: Only the phrase 'keeps today's mask' needs rewording. The widening-only invariant and the interp-string blind spot are real traps and must stay.

## `stage2/compiler/emit_c_tcrec_scan.kai`

- **20-22** (P52-15, C4-false-comment): The documented signature tcrec_has_tail_self_call(body, nm, arity) with 'a fn named nm' is stale.
  - Evidence: The function takes (body, me: SelfRef, arity, cons_ok, tab) at lines 34-40 and matches by identity, not by name.
  - Defence: The signature is now (body, me: SelfRef, arity, cons_ok, tab) and matches by identity. The list of tail-propagation rules below it should stay; dump_decls.kai:223 carries a copy of the stale text.

## `stage2/compiler/emit_native_core.kai`

- **749-750** (P55-2, C4-false-comment): The comment says a cache hit is probed by existence. A hit is now checked against the recorded checksum; only the atomic-publish part is still right and needs rewording.
  - Evidence: nmod_cached (742-745) calls ck_obj_sealed, which compares <obj>.sum with a hash of the object bytes (cache_key.kai:41-47). The comment at 740-741 says the same.
  - Defence: False: ck_obj_sealed (cache_key.kai) reads the object and compares it with the digest in <obj>.sum, so a hit is not probed by existence. Reword and keep the atomic-publish point.

- **790-790** (P55-3, C4-false-comment): The comment sends the reader to emit_native_modkey, a module that does not exist. The key code is in emit_native_def.
  - Evidence: grep finds 'emit_native_modkey' only in this comment; nmodkey_of is at emit_native_def.kai:623.
  - Defence: There is no emit_native_modkey file, and the only mention is this comment. nmodkey_of lives in emit_native_def. Fix the pointer and keep the rest of the comment (the owner folds its text, a leaf does not).

## `stage2/compiler/emit_native_def.kai`

- **378-381** (P55-13, C2-history): The linkage comment explains whole-program linkage as 'byte-id with the pre-modular emitter'.
  - Evidence: No pre-modular emitter exists to compare against; the rest of the sentence on owner and leaf linkage is current and should stay.
  - Defence: 'byte-id with the pre-modular emitter' compares against an emitter that no longer exists. The linkage-per-role explanation is a current invariant and stays; this is a reword with little or no net line change.

## `stage2/compiler/emit_native_ffi.kai`

- **619-619** (P55-20, C2-history): The section banner says '(v1 + fixed-width, unchanged)', which is version and change narration.
  - Evidence: The text refers to a past edit, not to the code below it.
  - Defence: '(v1 + fixed-width, unchanged)' is version and edit narration with no invariant. Keep the section banner and drop the parenthetical.

## `stage2/compiler/emit_native_fn.kai`

- **478-480** (P58-3, C4-false-comment): The comment says raw signatures use `i1` for Bool and that `collect_param_specs` seeds the slot.
  - Evidence: nslot_type (465-471) gives SBool `i32`. No `collect_param_specs` exists in stage2/compiler; the function is `collect_fn_specs`.
  - Defence: nslot_type maps SBool to i32 (the wildcard arm). collect_param_specs appears only in comments and lane docs. Fix the wording.

- **566-976** (P58-9, C2-history): Reviewer-persona references ('asu "risk #1"', 'asu review') in comments at 566 and 976, also at lines 13 and 51. Line 474 carries a plan label 'P3:'. Reword to keep only the RC-corruption invariant.
  - Evidence: grep for 'asu' across emit_native*.kai shows the tag repeated with no definition in the code.
  - Defence: 'asu' is a reviewer tag with no definition in the code, and 'P3:' is a plan label. Reword only; the invariant that handles never ride a list or record must stay.

- **689-690** (P58-4, C4-false-comment): The header says `kaix_str(ptr)` boxes the literal (lines 587-588 say the same), but the code calls `kaix_str_n(ptr, i64)`.
  - Evidence: Lines 693-702 emit "kaix_str_n" with a length; line 691 itself says kaix_str would truncate.
  - Defence: nemit_str_lit calls kaix_str_n with a length (stage0/runtime_llvm.c:96). Fix the header and keep the embedded-NUL note.

- **816-818** (P58-5, C4-false-comment): The comment says a boxed register unbox-borrows via `kaix_take_bool`.
  - Evidence: Line 823 calls nemit_unbox_field(SBool), which emits `kaix_bool_field` (line 208). kaix_take_bool is not in stage0/runtime_llvm.c.
  - Defence: The code calls kaix_bool_field. kaix_take_bool is not in stage0/runtime_llvm.c.

- **933-934** (P58-6, C4-false-comment): Cites `tcrec_emit_drops_masked` (emit_c.kai) as the mirrored code; neither exists. Line 888 likewise cites an oracle `box_wrap` that has no definition.
  - Evidence: stage2/compiler/emit_c.kai is absent. grep finds tcrec_emit_drops_masked and box_wrap only inside comments.
  - Defence: emit_c.kai is gone. tcrec_emit_drops_masked and box_wrap show up only in comments and docs. Drop the references and keep the ordering and raw-scalar invariants.

## `stage2/compiler/emit_native_fx.kai`

- **25-32** (P58-17, C4-false-comment): The setjmp soundness rule claims the native backend does not run mem2reg, so the rule holds by construction.
  - Evidence: stage2/llvm/llvm_codegen.h:614 defaults the pipeline to `default<O2>` and llvm_emit.h runs it, which includes mem2reg and SROA. emit_native_fn.kai:53 also says mem2reg promotes the registers. grep finds no returns_twice or volatile in stage2/llvm. The comment should state the real reason this is safe, or the hazard should be checked.
  - Defence: The claim that mem2reg does not run is false: llvm_codegen.h defaults to default<O2>. Rewrite, do not delete, because the setjmp hazard and the effect_discard.kai guard are a real invariant. I saw no returns_twice in stage2/llvm; I did not check whether the hazard can actually occur.

- **130-131** (P58-21, C4-false-comment): Says this subset has a single perform per effectful fn.
  - Evidence: nfx_reserve_cont's comment (lines 316-320) says a second perform reuses the cont sequentially, and nothing limits the number of performs.
  - Defence: Lines 316-320 say a second perform reuses the cont. The one-cont-per-fn-body fact should stay.

- **222-228** (P58-19, C4-false-comment): Says there are four install-frame allocas (also line 98); the function makes five (Ev, node, env, jmp_buf, discard). The header line 37 also calls the Ev an array of `ptr`, but it is built as `i64` cells.
  - Evidence: Lines 238, 240, 247, 257 and 266 are five allocas; `cell = native_ctx_i64t` types the Ev at line 237.
  - Defence: The function makes five allocas (Ev, node, env, jmp_buf, discard), and the Ev is i64 cells. Fix lines 98 and 37 too.

- **253-255** (P58-20, C4-false-comment): The comment says `alloca i8, i64 %size`, but the code allocates %size elements of i32.
  - Evidence: Line 259 passes native_ctx_i32t as the element type; kai_jmpbuf_size returns sizeof(jmp_buf) in bytes (stage0/runtime_llvm.c:1873). See bug P58-B2.
  - Defence: The comment says i8 and the code passes i32. The code is what is wrong (P58-B2), so fix it together with the comment.

- **386-389** (P58-27, C2-history): '(stateless handlers carry no init, subset 2a unchanged)': plan label. Similar labels are '§6 named instances' at 294 and 406.
  - Evidence: 'subset 2a' has no meaning in the current code.
  - Defence: 'subset 2a' is a plan label. The '§6' tags point to a design section (docs/effects-impl.md mentions it) without naming the document. Reword only.

## `stage2/compiler/emit_native_ops.kai`

- **596-596** (P58-41, C4-false-comment): Points to 'the nemit_push_fields trap', a function that does not exist.
  - Evidence: grep finds nemit_push_fields only in comments.
  - Defence: nemit_push_fields exists only in comments and docs. Drop the parenthetical and keep the handle-binder rule.

- **874-877** (P58-42, C2-history): '(the family's bug)' and, at 208-209, 'the let-binder family's bug' refer to past incidents.
  - Evidence: The durable fact is that raw operands carry no refcount and are never decref'd.
  - Defence: 'The family's bug' refers to past incidents. Keep the no-RC-on-raw-operands fact.

- **1031-1032** (P58-39, C4-false-comment): Says the setjmp result is boxed as an Int.
  - Evidence: Lines 1046-1050 box it as a Bool (kaix_bool_of_i32) and explain that a tagged Int would segfault.
  - Defence: The code boxes with kaix_bool_of_i32. Fix the wording.

## `stage2/compiler/emit_native_ops_calls.kai`

- **28-56** (P61-2, C4-false-comment): Docs of nprim_binop_sym and nprim_unop_sym claim to mirror emit_llvm's llvm_binop_helper and an emit_c op table; emit_llvm and llvm_binop_helper do not exist.
  - Evidence: grep over stage0 and stage2 finds no llvm_binop_helper or emit_llvm; stage2/compiler/emit_llvm.kai and emit_c.kai are absent.
  - Defence: emit_llvm.kai and emit_c.kai are absent and llvm_binop_helper has no definition. Reword: keep the #[doc] synopses (pub symbols), the note that BoConcat has no helper of its own, and that negation is separate from kaix_sub.

- **436-439** (P61-5, C2-history): 'reduces to the legacy buffer' describes the plain boxed call as a former version; reword.
  - Evidence: It is the current live path for frameless, donor-less callees.
  - Defence: Wording only: 'reduces to the legacy buffer' describes a live path. Keep the sentence that the frame pointer is pushed first so it lands in the leading slot.

## `stage2/compiler/emit_native_proto.kai`

- **199-199** (X-comments-history-121, C2-history): 'the pre-lane RC accounting'
  - Evidence: tag
  - Defence: 'pre-lane RC accounting' is reworded; the laziness reason stays.

## `stage2/compiler/emit_native_struct.kai`

- **282-284** (P61-28, C2-history): Cites a past bug value ('the 0xFF404040-for-a-u8 bug'); keep the exact-width warning, drop the anecdote.
  - Evidence: The first two clauses already carry the constraint.
  - Defence: Only the 0xFF404040 anecdote is history. Keep the exact-width load warning.

## `stage2/compiler/emit_native_term.kai`

- **1060-1071** (P64-17, C4-false-comment): Cites emit_c.kai and its emit_fn_thunk as the mirror; that file no longer exists. Lines 405, 783 and 999-1000 cite the same vanished emitter (tcrec_emit_drops_masked).
  - Evidence: ls stage2/compiler has no emit_c.kai (the C backend is kir_c_*); emit_fn_thunk and tcrec_emit_drops_masked appear only in comments.
  - Defence: There is no emit_c.kai, only emit_c_dropmask, shims and tcrec_scan, and grep finds no fn emit_fn_thunk or tcrec_emit_drops_masked anywhere in stage2/compiler. This is a stale citation to rewrite. The thunk ABI explanation around it stays.

## `stage2/compiler/emit_native_trmc.kai`

- **7-9** (P64-20, C4-false-comment): Describes the shape as that of emit_trmc_cons_step in emit_c.kai, a file and function that no longer exist. Lines 170 and 287 similarly name tcrec_emit_drops_masked and trmc_fresh_alloc.
  - Evidence: grep finds those names only in comments, and there is no stage2/compiler/emit_c.kai.
  - Defence: grep finds no fn definition of emit_trmc_cons_step, tcrec_emit_drops_masked or trmc_fresh_alloc, and there is no emit_c.kai. Reword lines 7-9, 170 and 287. kir_lower_calls.kai also cites the old name.

## `stage2/compiler/emit_shared_lams.kai`

- **340-340** (P67-11, C4-false-comment): Doc of lc_record_clauses says the handle is at (hline, hcol), but the function takes a site id.
  - Evidence: The signature at 341-347 has site: Int and no line or column.
  - Defence: The signature takes site: Int, not hline/hcol. Rewrite the doc; do not delete it, since the symbol is pub.

## `stage2/compiler/emit_shared_proto.kai`

- **29-29** (X-comments-history-120, C2-history): 'Numeric lane A'; line 204 'surfaced in release v0.83.x'; fnreg.kai:201 'broke v0.85/0.86 releases'
  - Evidence: tags
  - Defence: Lane and release tags; strip in place.

- **163-167** (P68-3, C4-false-comment): Comment places the registry-aware classifier ffi_kind_of_ty_reg in compiler/ffi_v2.kai.
  - Evidence: It is defined at compiler/extern_type_reg.kai:76.
  - Defence: compiler/ffi_v2.kai does not exist; ffi_kind_of_ty_reg is in extern_type_reg.kai:76. Fix the path, keep the rest of the comment.

- **314-314** (P68-6, C2-history): Doc string of pimpl_row_is_unboxed ends with the tracker label 'issue fix-default-shim'.
  - Evidence: The repo bans issue and lane names in comments.
  - Defence: The trailing 'issue fix-default-shim' is a tracker label; the rest of the doc carries the invariant and stays.

## `stage2/compiler/emit_shared_rows.kai`

- **303-303** (P68-18, C2-history): Doc string starts with 'x phase 2 (Gap 1, partial)' and is truncated with an ellipsis.
  - Evidence: Rewrite it as one complete sentence without the plan label.
  - Defence: Plan label and truncated sentence. Rewrite it; the doc itself is mandatory.

## `stage2/compiler/emit_shared_syms.kai`

- **304-304** (P69-10, C2-history): 'as every ctor did before' refers to earlier behaviour.
  - Evidence: The present-tense fact is that a constructor whose type has no home keys on the bare name.
  - Defence: Drop 'as every ctor did before'; the rest of the comment holds a real tag-stability invariant.

## `stage2/compiler/evidence.kai`

- **603-603** (P70-5, C2-history): The #[doc] string carries the issue number '(#789)'. Drop the reference.
  - Evidence: CLAUDE.md line 130 bans issue numbers in comments and line 134 extends this to #[doc].
  - Defence: The #[doc] carries '(#789)', which CLAUDE.md bans. The synopsis itself stays.

## `stage2/compiler/fmt.kai`

- **158-158** (P73-11, C2-history): Trailing `# FFI v2` is a plan or version label.
  - Evidence: `DExternType(_, _, _, line, _, _) -> line  # FFI v2`.
  - Defence: '# FFI v2' is a version label with no invariant. The Makefile also uses the label, but the code comment explains nothing.

- **661-662** (P73-16, C2-history): `so pre-slot decls format unchanged` is time-relative wording. Reword to say a type without slots prints no list.
  - Evidence: Line 662.
  - Defence: 'pre-slot decls' is time-relative wording. The useful fact (no slots prints no list) stays when reworded.

## `stage2/compiler/import_uses.kai`

- **8-10** (P82-1, C4-false-comment): The header says a word inside a string literal counts as a use. Only code in `#{...}` holes counts.
  - Evidence: Lines 567-569 say 'Only the code in a string literal's `#{...}` holes mentions anything; its text loads nothing', and iu_text_at enters iu_hole only on `#{`. Rewrite the header; the code is the intended side (fixture unused-import-string-text).
  - Defence: The header says a word inside a string literal counts as a use. Lines 567-569 and iu_text_at count only code in #{...} holes. It is a wording fix, not a line removal. The over-approximation note after it should stay.

## `stage2/compiler/infer_apply.kai`

- **214-217** (P82-6, C4-false-comment): Comment names a 'Bool guard' that does not exist.
  - Evidence: unit_to_table_resolved and unit_resolve_to_at guard cycles with `seen: [Int]`; there is no Bool.
  - Defence: No Bool guard exists: cycles are guarded by a seen list of uvar ids. The invariant (a cycle is treated as identity because the occurs check should have caught it) must stay, so this is a rewording with no net removal.

## `stage2/compiler/infer_call_labels.kai`

- **383-385** (P85-21, C4-false-comment): The comment says `RigidWhy` carries the parameter the unification would have bound and what it would be bound to.
  - Evidence: rigid_text (396-413) fills the two strings with the diagnostic message and the help text, and infer_instantiate.kai:456 destructures it as RigidWhy(msg, help).
  - Defence: The two strings are the message and the help text (rigid_text, infer_instantiate:456 and 508-530). Rewrite the second half and keep the 'only rigidity stops unification' sentence.

- **584-587** (P85-23, C2-history): Milestone labels '(M4b)' and '(M4c)' and 'Wider instantiate result' narration.
  - Evidence: M4b and M4c are plan labels, not compiler phases. The facts about the fresh ids remain without them.
  - Defence: M4b and M4c are plan labels, which CLAUDE.md bans (M4c also appears at dump_decls:153). Keep the fact about the fresh ids and drop the labels.

## `stage2/compiler/infer_env_exhaust.kai`

- **973-977** (P91-3, C4-false-comment): The comment about a resolved hole's expected type sits above HoleOwner. It describes ResolvedHole, 11 lines further down.
  - Evidence: Line 980 is `pub type HoleOwner`, line 985 HoleRow, line 988 ResolvedHole. Move it.
  - Defence: Content is true but describes ResolvedHole, with HoleOwner and HoleRow in between. Move it down; delete nothing.

## `stage2/compiler/infer_env_schemes.kai`

- **334-334** (P91-13, C4-false-comment): The comment points to `check_body_row` at 'line ~36939'. That function is in another file at a very different line.
  - Evidence: check_body_row is at infer_decl_check.kai:1261; this file has 1112 lines.
  - Defence: Only the '(line ~36939)' pointer is wrong: check_body_row is at infer_decl_check.kai:1261. The phantom-row soundness rationale around it is needed. Drop the pointer only.

## `stage2/compiler/infer_export.kai`

- **22-22** (P91-30, C4-false-comment): The doc of check_export_shape says it reports a declared row naming an effect with no default handler. It only checks for generics and open rows.
  - Evidence: Lines 31-52: `_ -> st` for every closed row. The default-handler check is check_export_row_handlable (55-82).
  - Defence: check_export_shape only checks generics and open rows; the handler check is check_export_row_handlable. The #[doc] is mandatory on a pub symbol, so reword it, do not remove it.

## `stage2/compiler/infer_fuse_arith.kai`

- **1124-1125** (P94-7, C4-false-comment): The header says patterns are walked because they hold Exprs whose `ty` is read downstream, but finalise_pat visits no Expr.
  - Evidence: finalise_pat (1167-1177) substitutes only the PRecord type and recurses into sub-patterns. PLit(Expr) falls to `k -> k`.
  - Defence: False as written: finalise_pat visits no Expr, and PLit falls to `k -> k`. Patterns are walked for the PRecord type. Rewrite the sentence rather than delete it.

## `stage2/compiler/infer_glue.kai`

- **417-417** (P94-13, C4-false-comment): The doc for the function label_to_rl_zero calls it a 'support type'.
  - Evidence: Line 418 is `pub fn label_to_rl_zero(lab: Label) : RowLabel`.
  - Defence: Calls a function a 'support type'. A pub symbol must keep a #[doc], so the fix is a rewrite, not a removal.

## `stage2/compiler/infer_holes_json.kai`

- **31-38** (P97-20, C4-false-comment): The --holes-json schema in the header omits fields that are emitted: kind, message, remaining and doc.
  - Evidence: json_hole_report (lines 94-123) emits kind, message, remaining and doc.
  - Defence: json_hole_report emits kind, message, remaining and doc, which the header's field list omits. It is a stale list to fix or replace with the pointer to docs/typed-holes.md, not lines to delete.

- **128-130** (P97-22, C4-false-comment): Says 'Triple of JSON fields' with name populated only by ?name; the record has four fields and pattern holes also fill name.
  - Evidence: HoleKindJson = { kind, name, message, remaining } (line 131); the HKPattern arm sets name and remaining.
  - Defence: HoleKindJson has four fields, and the HKPattern arm also fills name. 'Triple' and 'only ?name' are wrong; reword.

- **217-225** (P97-21, C4-false-comment): The --effect-holes-json schema omits the emitted body_row field.
  - Evidence: Lines 274-275 emit "body_row"; examples/sugars/effect_holes_json_basic.kai:12 lists it in the shape.
  - Defence: json_row_hole_report emits body_row, which the 'stable' schema comment omits. The comment should be fixed, not removed.

## `stage2/compiler/infer_ops.kai`

- **707-715** (P103-9, C4-false-comment): The `synth_index` header says Map and HashMap dispatch to their getters and any other container falls back to array_get. The code also handles Vec, dimensioned Vec and fixed-width Vec. The comment needs rewriting.
  - Evidence: Lines 741-753 branch on CtVec and TyDimT before the fallback; index_getter (infer_clause_holes.kai:819) dispatches via core_coll_of.
  - Defence: 'Any other container falls back to array_get' is false: synth_index has Vec and dimensioned-Vec arms, and index_getter covers the rest. Rewrite it, do not delete it. The effect-row note and the rule that `coll` is walked exactly once through a placeholder are real invariants.

## `stage2/compiler/infer_program.kai`

- **985-988** (P106-4, C4-false-comment): The comment describing the scope walk (returns the entry key, `avoid` prevents f(f)) sits on `type ArgMatch` instead of synth_find_arg. Move it.
  - Evidence: Line 990 declares ArgMatch. The function described is at line 995, after env_key_same.
  - Defence: The defect is real: the comment sits above type ArgMatch but describes synth_find_arg. The content (the `avoid` trap) is needed, so move it rather than delete it, and fix 'returns the entry's key' (it returns ArgMatch).

## `stage2/compiler/infer_row_kinds.kai`

- **752-756** (P108-5, C4-false-comment): The comment names check_constructor_uniqueness, which does not exist. The check is validate_constructor_uniqueness_decls.
  - Evidence: grep finds only this comment. The real function is at infer_name_collisions.kai:578 and is called from driver_kinds.kai:262.
  - Defence: check_constructor_uniqueness appears only in this comment. The real function is validate_constructor_uniqueness_decls (driver_kinds.kai:262). Rename it in place; the rest of the comment is useful.

## `stage2/compiler/infer_state.kai`

- **271-273** (P109-9, C4-false-comment): shape_reapply comment says a non-constructor witness passes the argument through unchanged, but the code returns the witness.
  - Evidence: Lines 271-273 vs line 277 `_ -> wit`. A TyCon with non-empty args also returns wit. Either the comment or the arm is wrong.
  - Defence: The last sentence is false: the `_` arm returns wit, not arg. Reword it only. The List/TyListT invariant above must stay. Callers in infer_apply, infer_unify_rows and monomorph_subst pass resolved witnesses.

## `stage2/compiler/infer_synth.kai`

- **341-342** (P109-27, C4-false-comment): Comment says fixed_vec_lit_inferred only re-reads already typed forms; it re-checks the original raw elements.
  - Evidence: check_fixed_vec_lit passes the original `els` (line 302) and line 357 runs check_vec_elems on them again. See bug P109-B1.
  - Defence: False: the raw els are passed and checked a second time, as the B1 repro shows. Fix it together with that bug; the rest of the comment about the lowering stays.

- **1171-1178** (P109-30, C4-false-comment): The `expr!` typer comment sits on synth_region; it belongs to synth_bang.
  - Evidence: synth_region (1179) only types a region block; synth_bang starts at 1189 with no comment. Move it.
  - Defence: The expr! comment sits on synth_region and describes synth_bang. The content is useful; move it, do not delete it.

## `stage2/compiler/infer_tparam_escape.kai`

- **279-280** (P112-3, C4-false-comment): The comment calls `declared` the op scheme's uninstantiated parameter type.
  - Evidence: The value comes from arg_tys of `inst.ty`, where inst = st_instantiate_report(st, sc) (lines 99, 121-126), so it is instantiated and only not yet substituted.
  - Defence: declared comes from inst.ty, which is instantiated but not substituted, so 'uninstantiated' is wrong. Reword only; the generic-slot rationale around it is a real trap and must stay.

- **461-463** (P112-6, C4-false-comment): The header says the function must return Result[U, E] for the same E with no implicit conversion; the body accepts a component of a union E.
  - Evidence: The inline comment at 481-486 says the unifier's upcast arm accepts e_ty <: ret_e_ty when e_ty is a component of the union.
  - Defence: The header says same E with no implicit conversion, but st_unify_flow(ret_e_ty, e_ty) upcasts a union component, as the inline comment in the same function says. Reword only.

## `stage2/compiler/infer_unify_rows.kai`

- **274-281** (P112-17, C4-false-comment): The comment uses 'rigid' for a closed row with a None tail; the code uses rigid for a declared row variable that stays as the tail.
  - Evidence: 'bind the flex tail to a row containing the other side's only labels and a None tail', but bind_flex_to_rigid (334-347) builds tail: Some(rigid_id), and bind_closed_tail handles the None case separately.
  - Defence: bind_flex_to_rigid builds tail Some(rigid_id), not None; the None-tail case is bind_closed_tail. The comment needs rewriting, not deleting.

- **596-597** (P112-19, C4-false-comment): The occurs-check comment sits on occurs_any instead of occurs.
  - Evidence: 'Does TyVarT(v) appear inside `ty`' precedes occurs_any(v, ts: [Ty]); occurs is at 622. Move it.
  - Defence: The comment describes occurs but sits on occurs_any. Move it rather than delete it.

- **944-949** (P112-22, C4-false-comment): The nominal-type and union-upcast comment describes unify_con_head but sits above pid_takes_any.
  - Evidence: pid_takes_any (950-955) has its own two-line comment; unify_con_head starts at 957 with none. Move it.
  - Defence: The nominal-type and upcast comment sits above pid_takes_any and describes unify_con_head. The content is a real invariant, so move it, do not delete it.

- **1067-1071** (P112-24, C4-false-comment): Says labels_args_unify is used by the handler-filter pass.
  - Evidence: The handler filter (filter_labels_loop, infer_tparam_escape.kai:330) uses label_args_dischargeable, whose comment says it is deliberately unlike labels_args_unify.
  - Defence: The handler filter uses label_args_dischargeable. The callers of labels_args_unify are in infer_instantiate, infer_instance_pick, infer_decl_check and the row partition. Reword; keep the 'pure, does not extend the substitution' note.

## `stage2/compiler/infer_unit_habitant.kai`

- **520-523** (P112-32, C4-false-comment): Comment describing the qualified-habitant dispatcher sits on habitant_value_domain.
  - Evidence: It speaks of value-domain, closed-set and other kinds, which is validate_qualified_habitant (589-605). Move it.
  - Defence: It describes validate_qualified_habitant (both domain and closed-set kinds) but sits on habitant_value_domain. Move it.

## `stage2/compiler/infer_unit_tables.kai`

- **397-398** (P115-8, C4-false-comment): Says the pick returns (index_in_vars, var_id, exponent), but UPickVar has only id and exp.
  - Evidence: Line 400: `pub type UPickVar = { id: Int, exp: Int }`.
  - Defence: UPickVar is {id, exp}, and utable_pick_min_var returns no index. Fix the text in place; the statement about None on empty vars is correct.

## `stage2/compiler/json_derive.kai`

- **114-114** (P115-31, C4-false-comment): The doc string describes a `spell` parameter that derive_json_impl does not have.
  - Evidence: The signature at lines 115-122 is (tab, t, body, op, line, col).
  - Defence: The signature has no spell parameter. The #[doc] attribute is required, so only that sentence should be removed.

## `stage2/compiler/kind_resolve.kai`

- **360-364** (P118-9, C2-history): History wording 'exactly as before module scoping' here and 'keeps its pre-scoping spelling and flow' at line 395. Reword to present tense.
  - Evidence: Lines 361 and 395.
  - Defence: Reword 'exactly as before module scoping' and 'pre-scoping spelling'. Keep the rest: value habitants resolve by literal domain, and single-home names are not module-spelled.

## `stage2/compiler/kind_theory.kai`

- **449-449** (P118-13, C2-history): 'Rule 1' here and 'Rules 2 + 3' at line 478 are numbering from an external plan; no rules are numbered in the file. Drop the numbers.
  - Evidence: grep of the file shows no rule list.
  - Defence: grep of the file and the kind docs found no numbered rule list. Drop 'Rule 1' and 'Rules 2 + 3' (line 478) and keep the descriptions.

## `stage2/compiler/kir.kai`

- **210-210** (P120-6, C4-false-comment): PrimOp doc says `kir_prims` holds the spelling the dump prints; there is no such module or symbol.
  - Evidence: grep -rn kir_prims in stage2/compiler returns only this line.
  - Defence: kir_prims appears nowhere else in stage2/compiler. Reword the doc and keep the synopsis, since pub symbols need #[doc].

- **534-534** (P120-9, C2-history): Plan, reviewer and history tags across the file: 'subsumes the old is_handler_thunk' (534), '(asu review ...)' (62-63, 479), '(asu)' (488), 'Risk 7' and 'design §' labels (29-31, 44, 338), 'ex __perceus_*/__kai_*' (280-281, 328-330, 390-393, 406), 'Doc C' (310), 'a separate burn-down' (656), 'replaces the __perceus_borrow wrap' (91-93). Reword to drop the tags.
  - Evidence: Repo rule bans issue numbers, lane names and narrative in comments; is_handler_thunk appears nowhere else.
  - Defence: The review, risk, design-section and is_handler_thunk tags are history. The claim is wrong on the 'ex __perceus_*/__kai_*' labels: those marker names are live (marks.kai) and KIR lowering consumes them, so keep the marker-to-node mapping and only reword 'ex'. Keep the KBorrow fact at 91-93.

## `stage2/compiler/kir_c_ops_calls.kai`

- **96-96** (P121-21, C4-false-comment): The doc of kc_evf_expr says no effect resolves to a default node, but it passes cx.defs, so default-bearing effects do resolve to one. The doc of kc_evf_arg (kir_c_ops.kai:211) repeats the claim.
  - Evidence: Line 99 is `kc_evf_expr_with(cx, cx.defs, callee, f)`. kir_c_prog.kai:46 sets `defs: kp.synth_defaults`, and kc_default_ref emits &_kai_default_node_<eff> for those.
  - Defence: The doc is false: kc_evf_expr passes cx.defs (line 98), which kir_c_prog sets to kp.synth_defaults, and kc_default_ref emits default node addresses for those. The same sentence is on kc_evf_arg. The doc line itself stays, reworded, because pub requires #[doc].

## `stage2/compiler/kir_c_prog_ffi.kai`

- **547-547** (P124-5, C4-false-comment): The doc of kc_ffi_fn says a struct by value and a kai_js: import print a body that aborts at run time. Neither is true in general.
  - Evidence: Lines 555-563: a struct by value aborts only when ffi_is_js(csym); a C struct goes to kcf_shim, which marshals it (kcf_struct_defs, kcf_unbox_s). A js import goes to kcf_js_shim (503-545), which calls the import under __wasm__ and aborts only in the #else branch.
  - Defence: The comment is false as written; rewrite it, do not delete it (pub needs #[doc]). A struct by value aborts only under ffi_is_js; a C struct goes to kcf_shim, which marshals it. A js import goes to kcf_js_shim, which calls the import under __wasm__ and aborts only in the #else branch.

## `stage2/compiler/kir_inline.kai`

- **15-15** (P124-16, C4-false-comment): The section header names a file, compiler/kir_varslot.kai, that does not exist; the pass lives in kir_inline.kai.
  - Evidence: ls stage2/compiler/kir_varslot* finds nothing; the name survives only in this line and in old docs/lane-experience notes.
  - Defence: No kir_varslot.kai exists; the name survives only here and in lane-experience notes. Fix or drop the file name in the header and keep the soundness invariants below it.

## `stage2/compiler/kir_inline_beta.kai`

- **9-121** (X-comments-history-30, C4-false-comment): Comments at 9 and 121 cite kir_uses.kai and kir_inline_clone.kai, absent; also kir_inline.kai:15 (kir_varslot.kai)
  - Evidence: basename check against git ls-files
  - Defence: kir_uses, kir_inline_clone and kir_varslot .kai are absent from git ls-files; keep the section descriptions, drop the filenames.

- **121-122** (P127-2, C4-false-comment): The header names compiler/kir_inline_clone.kai, a file that does not exist. Drop the file name and keep the description.
  - Evidence: stage2/compiler/kir_inline_clone.kai is absent from the directory listing.
  - Defence: kir_inline_clone.kai is absent, a leftover from the same merge. The description of the clone is useful; only the file name should be dropped.

- **455-456** (P127-3, C4-false-comment): A file header for kir_inline_beta.kai sits mid-file, left over from concatenating files. Turn it into a plain section heading without the file name.
  - Evidence: Line 455 '# compiler/kir_inline_beta.kai — indirect-call beta reduction on KIR.' appears 454 lines after the real start of that file.
  - Defence: Mid-file header naming the file it is in. The explanation that follows (beta reduction, borrowed captures) is a real invariant and must stay; only the header wording changes.

## `stage2/compiler/kir_lower_arms.kai`

- **122-123** (P130-25, C4-false-comment): Calls the pending-release ledger a port of the C emitter's EmitCtx.tcpend discipline.
  - Evidence: EmitCtx has no definition anywhere in stage2/compiler.
  - Defence: EmitCtx is defined nowhere. Reword the opening only; the rest of the ledger comment (122-133) holds real under/over-release invariants and stays.

## `stage2/compiler/kir_lower_bind.kai`

- **553-662** (P130-35, C4-false-comment): Cites emit_pat_binds_record as the C backend's behaviour (also at line 553).
  - Evidence: No function emit_pat_binds_record exists in stage2/compiler.
  - Defence: emit_c.kai is gone; emit_pat_binds_record exists only in frozen stage1/compiler.kai:4360, which is not the current C backend. Drop only the two references; the ownership explanation at 658-662 stays.

## `stage2/compiler/kir_lower_calls.kai`

- **39-39** (P133-2, C2-history): The comment carries a review label '(asu review)'; drop the label and keep the sentence.
  - Evidence: '# Materialise an effect handler as a double fork (asu review): a join'.
  - Defence: '(asu review)' is a review label. CLAUDE.md requires timeless comments. Other files use the same label, but that gives no reason to keep it. Reword only.

- **562-570** (P133-5, C4-false-comment): Two orphaned comments sit above lower_seg_handle: the `resume` lowering note (belongs to lower_resume at line ~599) and the deferred resume-tail note (belongs to lower_resume_frame). Move them to their functions.
  - Evidence: Lines 563-571 describe resume and the deferred clause tail; the next declaration (line 573) is lower_seg_handle, whose own comment starts at 571/572.
  - Defence: Lines 562-568 describe resume (lower_resume) and 569-570 the deferred tail (lower_resume_frame). Both sit above lower_seg_handle, whose own comment is 571-572. The content is useful, so move it rather than delete it.

## `stage2/compiler/kir_lower_ctors.kai`

- **179-179** (P133-12, C2-history): 'exactly the old single-body shim's else path' refers to a replaced implementation.
  - Evidence: Comment above lower_reuse_flat_fork.
  - Defence: 'the old single-body shim's else path' points at a replaced lowering. The sentence before it already says what the shared branch does.

## `stage2/compiler/kir_lower_exits.kai`

- **288-290** (P133-22, C4-false-comment): The doc for the join slot sits above raw_if_join; it describes if_join_slot (line 301) and should move there.
  - Evidence: 'The join register's slot of an `if` or `match` ... else `SBoxed`' precedes `fn raw_if_join` (line 293).
  - Defence: This describes if_join_slot but sits above raw_if_join, whose own note is 291-292. Move it.

## `stage2/compiler/kir_lower_fns.kai`

- **340-347** (P136-9, C2-history): The comment carries plan labels: 'P3 raw scalar params' here, 'Risk 2b' on line 314, and '(asu review)' on line 528.
  - Evidence: These labels refer to plans and reviews outside the source. The durable fact is that the unbox pass and these slots read the same raw mask.
  - Defence: 'P3', 'Risk 2b' (line 314) and '(asu review)' are plan or review labels, which the repo CLAUDE.md bans. Removing them is inline editing with no whole lines saved. The shared raw_mask invariant must stay.

## `stage2/compiler/kir_lower_match.kai`

- **18-904** (X-comments-history-29, C4-false-comment): Comments at 18,140,679,788,904 cite kir_lower_ptest_seal/ptest/pat_alias/lit/rec .kai, all absent
  - Evidence: basename check against git ls-files; same names at kir_lower_stmts.kai:495,504 and kir_lower_bind.kai:20,100 (variant, pat_alias)
  - Defence: None of the cited kir_lower_*.kai files exist; the lines act as section headers, so fix the filenames and keep the descriptions.

- **978-979** (P136-38, C4-false-comment): The rec_emit_arm comment calls an arm with 'no literal fields' a catch-all.
  - Evidence: rec_emit_record_arm branches on rec_has_discriminating_field, so variant, list and nested record fields also produce tests.
  - Defence: False wording: rec_emit_record_arm branches on rec_has_discriminating_field, not on literal fields. It should read 'no discriminating fields'.

## `stage2/compiler/kir_lower_raw.kai`

- **66-67** (P139-3, C4-false-comment): Says Real is 'the one scalar this module raw-promotes'. The module also raw-promotes Int, Bool comparisons, Char, Byte and the fixed widths.
  - Evidence: kir_kind_is_raw (230-292) accepts all these families.
  - Defence: False: kir_kind_is_raw also promotes Int, Char, Byte, Bool comparisons and fixed widths. Reword the line.

- **370-370** (P139-8, C4-false-comment): 'Bit-ops stay boxed' is stale.
  - Evidence: kir_is_bit_op (324-331) and builtin_raw_bit lower math.bits calls as raw Int instructions.
  - Defence: Stale: math.bits calls lower to raw Int instructions (builtin_raw_bit, kir_is_bit_op). BinOp bit operators are not what carries them. Drop the sentence and keep the checked-division text.

## `stage2/compiler/kir_lower_reuse.kai`

- **924-927** (P139-17, C2-history): Comment carries '(asu sign-off)', a review-process note.
  - Evidence: Line 927. The technical reason about check_unique should stay.
  - Defence: '(asu sign-off)' is a review note. Delete the parenthesis and keep the check_unique ordering argument.

## `stage2/compiler/kir_lower_scalar.kai`

- **252-256** (P139-27, C4-false-comment): Comment says LamInfo is looked up by (enclosing-fn, line, col) and that a miss is surfaced loudly rather than emitting a bad closure.
  - Evidence: find_lam (emit_shared_fv.kai:113-125) keys on enc_fn and `site`; the None arm (272-282) only eprints and returns KUnitV.
  - Defence: The key is (enc_fn, x.site), not line/col (emit_shared_fv.kai:112-125). The miss path only eprints. Correct the comment; almost no lines to save.

## `stage2/compiler/kir_lower_sig.kai`

- **64-68** (P139-32, C4-false-comment): Comment describing callee symbol mangling and FFI wrappers sits on ls_callee, which does neither; it belongs on c_sym_of_callee_st (line 74).
  - Evidence: ls_callee is `fnx_callee(st.fx, fid)`; the described logic is at 74-82.
  - Defence: The text describes c_sym_of_callee_st (mangling and the __ffi_ wrapper) but sits on ls_callee. Move it; it carries a real FFI invariant, so do not delete it.

- **325-327** (P139-34, C4-false-comment): Says constructors carry their slot kinds so translators never re-derive boxed-vs-i64.
  - Evidence: lower_ctor_slots (369-372) emits SBoxed for every slot, and its comment (367-368) says so.
  - Defence: lower_ctor_slots emits SBoxed for every slot, as its own comment says, so the claim that translators rely on these slots to tell boxed from i64 is misleading. Reword.

## `stage2/compiler/kir_lower_stmts.kai`

- **367-367** (P142-13, C4-false-comment): Says `lower_branch_into` is the boxed-only match variant, but it lowers raw when the join is in `st.rjoins`.
  - Evidence: Line 404: `if any(st.rjoins, j => j == join) { lower_arm_raw(e, st) } else { lower_expr(e, st) }`.
  - Defence: The parenthetical is false: lower_branch_into at line 404 lowers the arm raw when the join is in st.rjoins. Drop or correct that sentence; the rest of the comment is accurate.

- **495-504** (P142-15, C4-false-comment): Comments cite files that do not exist: kir_lower_lit.kai (495, 814), kir_lower_rec.kai (504) and kir_lower_variant (784). The code is in kir_lower_match.kai, kir_lower_bind.kai and this file.
  - Evidence: ls stage2/compiler/kir_lower* lists no _lit, _rec or _variant file.
  - Defence: kir_lower_lit.kai, kir_lower_rec.kai and kir_lower_variant.kai are not in stage2/compiler; the names survive only in history docs, a baseline comment and a stage0 comment. Fix or drop the references at 495, 504, 784 and 814 and keep the invariants around them.

## `stage2/compiler/kir_lower_walk.kai`

- **35-42** (X-comments-history-123, C2-history): 'asu, Camino A', 'other lanes own'; 205 'lane discipline'; kir_lower_raw.kai:91 'np-real lane'
  - Evidence: tags
  - Defence: Lane wording; keep the family-boundary rule.

## `stage2/compiler/lex.kai`

- **486-486** (P148-4, C2-history): Milestone label '(M10)' in the typed-holes comment; reword without it.
  - Evidence: Plan label; the repo bans such labels in comments.
  - Defence: '(M10)' is a milestone label in a private comment, which the repo bans. Reword in place.

## `stage2/compiler/lint_idiom.kai`

- **591-592** (P148-22, C4-false-comment): Comment says RestOf holds a rest binder with the parameter it was split from; it holds only the Binder.
  - Evidence: `type RestOf = RestOf(Binder)`. The one-field wrapper can also be replaced by [Binder].
  - Defence: RestOf(Binder) holds no parameter, and Binder is {id, name}, so the comment is false. Replacing the wrapper with [Binder] is optional.

## `stage2/compiler/modules_paths.kai`

- **94-94** (P154-13, C4-false-comment): The load-order notes call effects.kai 'currently empty (placeholder)' and leave out listed entries (char_unicode, effects/concurrent, effects/os).
  - Evidence: stdlib/effects.kai has 327 non-comment lines. The list at lines 98-114 has the extra entries.
  - Defence: effects.kai declares the builtin effect catalog, so 'currently empty' is false. Rewrite that line and keep the rest of the load-order invariant. Adding the missing entries would not remove lines.

## `stage2/compiler/modules_segments.kai`

- **604-605** (P154-24, C4-false-comment): The comment says strip_import_holes strips every DUse and IkHole DImport, but it keeps DUse.
  - Evidence: Lines 607-617 drop only DImport(IkHole); every other decl, DUse included, is kept by the '_' arm at line 614.
  - Defence: The code drops only DImport(IkHole); DUse is kept by the fallback arm and consumed by later passes. Fix the wording.

## `stage2/compiler/monomorph_pass.kai`

- **466-466** (P157-29, C2-history): A user-facing diagnostic begins with the plan label 'm4c Phase 3 invariant:'.
  - Evidence: mono_leak_diags builds a SevError message with it; grep found no fixture or script matching the message text.
  - Defence: Plan label in an internal-invariant diagnostic. A grep of fixtures, scripts and Makefiles found no consumer of the text, only history docs; rewording is safe.

## `stage2/compiler/mutate.kai`

- **527-530** (P160-12, C4-false-comment): The comment justifying `ESurface(_) -> []` says surface forms are desugared before mutation sites are collected. They are not, so the arm needs to walk surface_children.
  - Evidence: driver_load.kai runs MMutateList and MMutateListJson as early modes on the parsed, unlowered decls. Reproduced, see bug P160-B1.
  - Defence: The comment is false: driver_load.kai:246-262 collects mutation sites on the parsed own_decls, and running kai 0.210.2 showed surface forms get no sites. Only the comment is wrong; the arm itself has to change to walk the children (bug P160-B1), not be deleted.

## `stage2/compiler/native_prims.kai`

- **9-12** (X-comments-history-23, C2-history): 'The spike (lane retro) showed'
  - Evidence: rephrase as present-tense reason
  - Defence: Only 'The spike (lane retro) showed' goes; the reason neither boxed nor FFI path can carry a handle must stay, so it is a rewording.

- **14-17** (P163-14, C4-false-comment): Refers to an emit-C dispatch in `emit_c.kai`, with emit_call_args_raw and box_wrap; that file and dispatch do not exist.
  - Evidence: stage2/compiler/emit_c.kai is absent and emit_call_args_raw has no definition. The raw-row lookup is kc_call_extern / kc_rcore_of in kir_c_ops_calls.kai:146-153, which consults core_raw_native first.
  - Defence: emit_c.kai and emit_call_args_raw do not exist. The raw-row lookup now lives in kc_call_extern (kir_c_ops_calls.kai) and in emit_native_ops_calls.kai. Reword it and keep the lockstep point.

## `stage2/compiler/parse_lexical.kai`

- **668-669** (P169-15, C4-false-comment): The precedence comment says level 1 is 'the four pipes'. There are five.
  - Evidence: bin_level maps TkPipeApply, TkPipe, TkBarBar, TkPipeQuestion and TkPipeEach to 1 (689-693), and the bin_pipe_node doc (line 812) lists five pipes.
  - Defence: bin_level maps five pipe tokens to level 1 and the comment says four. The rest of the comment (associativity, no chaining) is useful, so fix the word only.

## `stage2/compiler/parse_state.kai`

- **224-224** (P169-14, C4-false-comment): The p_too_deep doc says it 'Reports whether the nesting depth passed the limit'. It tests nothing and returns no Bool.
  - Evidence: Line 226: `p_too_deep(p: Parser) : Parser = p_error_here(p, nest_msg())`. It records the nesting error; the depth test is done by the callers (parse_stmt.kai:18).
  - Defence: p_too_deep unconditionally records the nesting error and tests nothing. The callers do the depth test. The doc needs rewording, not deletion, because pub symbols must have one.

- **433-437** (P169-16, C2-history): The PPRResult doc calls the normal pipe behaviour 'the legacy first-arg behaviour'.
  - Evidence: PPRPassthrough leads to the ordinary `EPipe(lhs, rhs)` node (parse_lexical.kai:776), which is the current first-argument semantics of `|>`, not a legacy path. Reword.
  - Defence: PPRPassthrough produces the ordinary EPipe node, which is the current `|>` semantics. The word 'legacy' is historical narrative and misleading. Reword only.

## `stage2/compiler/parse_types.kai`

- **239-239** (P173-1, C4-false-comment): The comment says `Foo[<...>]` is the `[<refinement_pure>]` attribute for the caller. That attribute no longer exists.
  - Evidence: parse_expr.kai:540-559 reject_fn_attribute rejects every `[<name>]` fn attribute with a migration error ('purity is derived from the effect row'). The TkLt guard on line 243 still matters so that diagnostic can fire; only the reason given is stale.
  - Defence: The attribute was removed; reject_fn_attribute (parse_expr.kai:540-559) only emits a migration error. The TkLt guard still carries an invariant (leave `[<` for that diagnostic, called from parse_fns.kai:170), so reword the comment rather than delete it.

- **508-508** (P173-2, C4-false-comment): The comment about theories that admit an `over <Domain>` clause sits on is_known_theory. It describes is_two_domain_theory.
  - Evidence: Lines 509-514 list all known theories (AbelianGroup, Module, Composition, Semilattice and builtins). The `over` restriction is implemented by is_two_domain_theory at line 516. The comment should move there.
  - Defence: The comment sits above is_known_theory, which lists all theories. The two-domain restriction it describes is is_two_domain_theory, a few lines below. Move the comment; do not delete it.

## `stage2/compiler/perceus_arm.kai`

- **492-496** (P175-12, C2-history): The comment keeps history wording ('same regression worked around'), which refers to nothing.
  - Evidence: Lines 494-495: 'would hide that call from tcrec_rewrite_decls and emit a real recursive C call — same regression worked around.'
  - Defence: 'same regression worked around' points to nothing in the surrounding code. The rest of the comment is a live invariant about tcrec_rewrite_decls and stays. This is only a rewording.

## `stage2/compiler/perceus_exit_drops.kai`

- **81-84** (P178-4, C4-false-comment): 'i.e. last-use-in-tail or read-once' contradicts the predicate, which excludes read-once handles.
  - Evidence: Lines 112-114 require a read count of at least 2 and a mention in the tail.
  - Defence: Only 'or read-once' is false. The double-free parenthetical is a real invariant and stays, so this is a rewording with 0-1 lines saved.

- **573-573** (P178-14, C4-false-comment): The comment places ppd_plant in `perceus_plant_drop`, which does not exist. ppd_plant is in this file.
  - Evidence: There is no perceus_plant* file, the only hit for the name in stage2/compiler is this comment, and ppd_plant is at line 292.
  - Defence: perceus_plant_drop appears only in this comment; it is a stale module name from before the module merge, and ppd_plant is in this file. Delete the parenthetical.

## `stage2/compiler/perceus_linear.kai`

- **141-141** (P178-27, C4-false-comment): 'Same as EField: index borrows the array' contradicts the EField arm directly above.
  - Evidence: Line 134 says a raw nm.field releases nm and is a consumer (returns true), while EIndex returns false for a bare nm.
  - Defence: 'Same as EField' is false, but 'index borrows the array' explains why the arm rejects a bare nm. Reword; do not delete.

- **338-340** (P178-32, C4-false-comment): 'condition 4+5' refers to a numbered list that does not exist for this check.
  - Evidence: The only nearby numbered list (53-64) has three conditions and belongs to pcs_branch_aware_skip_params.
  - Defence: The numbering matches a list in docs/lane-experience-issue-1104-l2.md (arm consumes once or not at all, no guard), not anything in the source. Drop 'for condition 4+5' and keep the description of the shape check.

- **586-591** (P178-37, C4-false-comment): 'The `and` variant above demands EVERY tail recurse' points at a function that is not above, or in this file.
  - Evidence: The all-tails variant is ppd_all_tails_self_call in perceus_exit_drops.kai:523. This disappears if P178-16 is applied.
  - Defence: No 'and' variant exists above in this file; it is ppd_all_tails_self_call in perceus_exit_drops. Moot if P178-16 is applied.

- **690-696** (P178-39, C4-false-comment): Claims the function returns true if every path consumes nm 'exactly once'. It only checks that some consuming read exists on every path.
  - Evidence: pcs_consumed_b_expr (259-287) never counts reads; ECall and sequences combine with `or`.
  - Defence: Only 'exactly once' is false (no counting is done). The XAll/XBr/XMsg/deferred explanation is a real invariant and stays; reword.

## `stage2/compiler/perceus_read_walk.kai`

- **188-189** (P181-19, C4-false-comment): The first two sentences describe list-element boxing (prt_arm_cx / prt_list_elems) but sit on prt_boxed, which handles the `return(x)` binder.
  - Evidence: Line 190 alone describes prt_boxed (lines 191-192); prt_arm_cx starts at 194.
  - Defence: prt_boxed is called only for the return binder (line 67). The first two sentences explain the pattern arms in prt_arm_cx. They carry an invariant (variant slot may be raw), so move them there rather than delete.

## `stage2/compiler/perceus_reuse.kai`

- **95-99** (P181-21, C4-false-comment): Says the shape predicate compares `mangle_ty`; the code compares types structurally with prc_same_ty. Lines 207-212 and 244-250 repeat the claim.
  - Evidence: pcs_shape_matches (252-266) calls prc_same_ty; no mangle_ty call exists in the file.
  - Defence: No mangle_ty call exists in the file; pcs_shape_matches uses prc_same_ty. Fix the wording at 97-98, 210 and 246 and keep the same-shape invariant.

- **194-197** (P181-23, C2-history): Plan label 'in v1 scope'.
  - Evidence: Version-plan wording; the durable fact is that only the single-head spine is recognised.
  - Defence: 'in v1 scope' is plan wording. The rest (single-head spine only, others fall back to kai_cons) must stay.

- **333-337** (P181-22, C4-false-comment): Says nested variant sub-patterns are not flat; pcs_sub_is_flat accepts them.
  - Evidence: Line 344: PVariant(_, isubs) -> pcs_all_flat_subs(isubs), with its own comment at 342-343.
  - Defence: Line 344 accepts nested variant sub-patterns, contradicting the parenthetical. Reword to list only record, list and literal.

## `stage2/compiler/perceus_take.kai`

- **148-148** (P181-20, C4-false-comment): 'the whole record, or that field' sits on ptk_is_field, which returns false for the whole record; it describes ptk_covers.
  - Evidence: ptk_is_field: PfWhole -> false (line 150). ptk_covers: PfWhole -> true (line 155).
  - Defence: The comment sits on ptk_is_field, which is false for PfWhole; 'the whole record, or that field' describes ptk_covers below. Move it, do not drop it.

## `stage2/compiler/pipe_fusion.kai`

- **55-56** (P181-25, C2-history): 'v1 fuses map-map only' is plan wording.
  - Evidence: Keep that flat_map/filter are deliberately unmatched and drop the version label.
  - Defence: Only the version label is history; the note that flat_map and filter are deliberately unmatched stays.

- **345-349** (P181-26, C4-false-comment): Claims sum/product over a protocol container fall back to materialising via the model's map+terminal, 'correct, not fused'.
  - Evidence: The arm at line 368 calls map_foldl with only source and stage, with no init or combine, and `Chain |> sum()` fails with an arity error on map_foldl (see P181-B2).
  - Defence: Ran it: sum() and length() after a map over a protocol container fail to type-check on map_foldl, so no materialising fallback exists. The comment should be corrected together with the B2 fix.

## `stage2/compiler/protos_calls.kai`

- **1-3** (P184-19, C4-false-comment): The module doc says the rewrite routes protocol calls to their dispatchers. It does the opposite: it replaces dispatcher calls with impl calls.
  - Evidence: resolve_protocol_calls_kind and try_rewrite_proto_candidates emit ECall(pimpl_ref(p, callee), args_) for callees that pid_bare_disp recognises as dispatchers.
  - Defence: The rewrite emits pimpl_ref calls in place of dispatcher calls, so the module doc states the direction backwards. Rewrite it; the doc itself stays.

- **155-155** (P184-21, C2-history): The doc string carries a lane label: 'the N2 monomorph lane imports this'.
  - Evidence: 'N2 ... lane' is plan narration; the live fact is that monomorph_pass.kai:177 calls it during monomorphisation. Rewrite.
  - Defence: 'N2 monomorph lane' is a lane label, which CLAUDE.md bans. The live fact is that monomorph_pass re-runs this on specialised bodies. A #[doc] must remain.

- **358-362** (P184-20, C4-false-comment): The binop-rewrite comment sits above prc_op_impl, not above prc_rewrite_cmp_binop which it describes.
  - Evidence: prc_op_impl (lines 363-364) only resolves an impl. The described ==, <, + rewrite is at lines 372-402, after prc_ord_blocked.
  - Defence: The text describes prc_rewrite_cmp_binop but sits on prc_op_impl. The content is useful, so move it.

## `stage2/compiler/protos_check.kai`

- **28-28** (P187-10, C2-history): Doc opens with the milestone label 'm12.8.z:'. The same label is at protos_derive.kai:238.
  - Evidence: Plan label with no meaning for the current behaviour; drop the prefix in both places.
  - Defence: 'm12.8.z:' is a milestone label, contrary to the CLAUDE.md timeless-comment rule. The twin is at protos_derive.kai:237 (not 238). The rest of the doc must stay.

- **131-133** (P187-11, C4-false-comment): Comment says derive_ord_impl 'returns None' for aliases.
  - Evidence: derive_ord_impl (protos_derive.kai:255-263) returns `derived_none()`, a Derived record with empty lists, not None.
  - Defence: derive_ord_impl returns derived_none(), an empty Derived, not None. Reword; the point that aliases need no validation here should stay.

## `stage2/compiler/protos_derive.kai`

- **202-203** (P187-14, C4-false-comment): Comment says v1 supports Show, Eq, Hash, Ord and BinSerialize only.
  - Evidence: The match below also handles CpLayout (line 218) and CpJson (line 222).
  - Defence: The match also handles CpLayout and CpJson, so the list is false (and 'v1' is banned by CLAUDE.md). Keep the rest of the comment about the BinSerialize shim.

## `stage2/compiler/protos_derive_binser.kai`

- **261-261** (P187-28, C4-false-comment): Doc says string_to_lower_ascii is 'used by the emitter to fold effect names'.
  - Evidence: grep finds callers only in binser_shim_name (line 253) and protos_derive_check.kai:695,708; no emit*.kai uses it.
  - Defence: Tree-wide grep finds compiler callers only in binser_shim_name and protos_derive_check.kai:695,708, none in an emitter. The stdlib string.kai hit is a runtime builtin with the same name, not this function. The pub(pkg) doc needs a corrected synopsis, not removal.

## `stage2/compiler/protos_derive_binser_decode.kai`

- **530-543** (P187-32, C3-bloat): The filler doc 'Shared with the sibling modules of the same pass.' is pasted on five pub(pkg) functions (lines 240, 394, 530, 536, 540) and says nothing about any of them.
  - Evidence: Replace each with a real one-line synopsis. binser_name also has no caller outside this file, so it need not be pub(pkg).
  - Defence: The filler synopsis says nothing. A doc is mandatory on pub symbols, so replace it rather than delete it. binser_name is used only within this file (lines 378, 448, 538) and can become private.

## `stage2/compiler/protos_derive_check.kai`

- **130-130** (P190-10, C4-false-comment): The doc of derive_builtin_impl says it covers Eq/Show/Ord/Hash over Int/Real/String. The CpOrd arm is true only for fixed-width names.
  - Evidence: Line 139 is CpOrd -> is_fixed_width_name(tname). Int, Real and String have written Ord impls in stdlib/protocols.kai (284, 291, 298).
  - Defence: The CpOrd arm only accepts fixed-width names, while the doc lists Ord over Int/Real/String. This is a wording fix. The #[doc] itself must stay because the symbol is pub(pkg).

## `stage2/compiler/protos_impls.kai`

- **28-29** (P190-18, C4-false-comment): The doc says the dispatcher body panics. The body is EProtoDispatch, which the emitters lower to a runtime impl-table lookup.
  - Evidence: Lines 204-212 of the same file and emit_shared_rows.kai:244-247 describe the lookup. emit_c_shims.kai emit_proto_lookup_shim_c panics unconditionally only for arity 0.
  - Defence: The body is EProtoDispatch, which lowers to a runtime impl-table lookup. It panics unconditionally only for arity 0. Rewrite the sentence and keep the #[doc].

- **410-410** (P190-21, C2-history): The 'Shape 1:' plan label in the check_missing_methods doc should go. It also collides with the Shape carrier concept.
  - Evidence: No matching Shape series exists in the protos modules. The only other 'Shape 1/2' comments are unrelated ones in emit_c_tcrec_scan.kai.
  - Defence: No Shape series exists for impl checks. The only other 'Shape 1/2' comments are in emit_c_tcrec_scan.kai and unrelated. Drop the prefix and keep the sentence.

## `stage2/compiler/protos_registry.kai`

- **499-499** (P193-9, C2-history): 'preserving the pre-existing tolerance' describes history; keep only that argument-free sides match on the head.
  - Evidence: Text at line 499 of the sig_type_matches doc.
  - Defence: 'preserving the pre-existing tolerance' is history. Reword, but keep 'for unresolved variables', which is the actual reason.

## `stage2/compiler/purity.kai`

- **10-13** (P196-2, C4-false-comment): Docs claim PConst maps to C __attribute__((const)) and that both backends read the table (also lines 51 and 59). Only the native backend does.
  - Evidence: grep for '((const))' in stage2/compiler hits only these docs. purity_analyze is called only from emit_native_def.kai:231 and driver_emit.kai:76 (--dump-purity). No emit_c or kir_c file references purity.
  - Defence: The comment is false about C. Grepping stage2/compiler, stage2/*.kai, the runtime headers and stage2/llvm for the purity functions and __const__ / ((const)) found only driver_emit.kai:76 (dump) and emit_native_def.kai:231 (native). Reword lines 10, 51 and 59.

- **19-21** (P196-1, C4-false-comment): Header says purity is a least fixed point from the bottom (PImpure). The code computes a greatest fixed point.
  - Evidence: pty_seed_verdicts_rev (325) seeds PConst for every raw, locally-const candidate and the comment at 310-315 says updates only demote PConst to PImpure. A clean recursive group therefore stays PConst, which a from-bottom iteration could not produce. Line 314 and the doc at 59 repeat 'least fixed point'.
  - Defence: The comment is false. pty_seed_verdicts_rev starts raw, locally-const candidates at PConst and the update only demotes, so this is a greatest fixed point from the top. Reword it, and also the text at lines 59 and 314.

## `stage2/compiler/refine_entail.kai`

- **109-111** (P196-28, C4-false-comment): Comments name `regex_compile_or_panic` (also line 134), but the code matches `regexp.compile_or_panic`.
  - Evidence: Lines 141-142: EModCall with name_is(mod, "regexp") and name_is(fname, "compile_or_panic").
  - Defence: regex_compile_or_panic appears in no code under stage2 or stdlib, only in these comments and old docs. The match is on regexp.compile_or_panic. Reword lines 109 and 134.

## `stage2/compiler/refine_pred.kai`

- **349-349** (P196-30, C4-false-comment): try_eval_int doc says it folds +/-/* and negation, but it also folds / and %.
  - Evidence: eval_int_op lines 367-368: BoDiv -> checked_div, BoMod -> checked_mod.
  - Defence: The doc is incomplete: eval_int_op also folds / and %. It must be reworded, not deleted, since pub symbols need #[doc].

## `stage2/compiler/region_yield.kai`

- **129-129** (P199-21, C4-false-comment): Refers to `lint_effects.effects_in_expr`, which does not exist. The function is effects_in_expr in lint_idiom.kai.
  - Evidence: grep lint_effects finds only lint_effects_per_file in lint.kai. effects_in_expr is defined at lint_idiom.kai:535.
  - Defence: No lint_effects module exists; effects_in_expr lives in lint_idiom.kai. Fix the reference and keep the rest of the comment, which records the lambda-skipping trap.

## `stage2/compiler/resolve_env.kai`

- **32-32** (P199-26, C4-false-comment): Points to `effect_alias_scope`, which does not exist.
  - Evidence: grep over stage2/compiler finds the name only in this comment. The settling uses alias_op_owner and alias_components in effect_alias.kai.
  - Defence: effect_alias_scope appears nowhere else in stage2/compiler. Only the parenthetical needs deleting; the rest of the field comment stays.

- **188-188** (P199-28, C4-false-comment): env_note_alias_head is documented as an effect a handler alias stands for. It records the right-hand side of a bare type alias.
  - Evidence: The only caller is resolve_names.kai:476, under TBAlias(TyName). The field comment (lines 24-28) and unbound_hint agree.
  - Defence: The only caller (resolve_names.kai:476) records the target name of a bare type alias, not a handler effect alias. The doc needs rewording; the #[doc] itself stays.

## `stage2/compiler/resolve_names.kai`

- **521-521** (P202-17, C4-false-comment): The comment on the DMustUse arm says 'doc text only', but DMustUse is the #[must_use] marker.
  - Evidence: ast_decl.kai:189-192: `#[must_use]` on a type, lifted into a standalone marker with the type id and an optional discard message. The line was apparently copied from the DModuleDoc arm above.
  - Defence: ast_decl.kai:189-192 defines DMustUse as the #[must_use] marker, not doc text. Fix the wording to say it binds no names.

- **781-819** (P202-19, C2-history): Plan labels in comments: 'falls through to piece-1' (line 784) and 'the single-ident comparison this lane covers' (line 818). Reword them.
  - Evidence: 'piece-1' and 'this lane' are work-phase labels with no meaning in the code.
  - Defence: 'piece-1' and 'this lane' are work-phase labels that the repo CLAUDE.md bans. 'piece-1' also appears in docs/refinements-and-contracts.md and refinements.kai:167, but it still tells a reader of this file nothing. Reword only.

## `stage2/compiler/resolve_state.kai`

- **1-1** (P202-9, C4-false-comment): The module doc says this file holds the resolution of `use`. It does not; that lives in resolve_use.kai.
  - Evidence: resolve_state.kai holds ResState, UseRes (use sites of names), and ScopeChain. resolve_use.kai:1-3 implements `use Effect`.
  - Defence: use_file and opens appear in resolve_state.kai only as fields and their empty initialisers. The resolution of the `use` declaration lives in resolve_use.kai. The file holds UseRes (use sites), so the doc wording is misleading and should be rewritten, not removed.

## `stage2/compiler/rows.kai`

- **14-18** (P205-10, C4-false-comment): The header says TyRow is produced by the parser and points to `parse.kai`, which does not exist.
  - Evidence: stage2/compiler/parse.kai is absent. The parser producer is parse_types.kai:304, and effect_scope.kai:353 also constructs a TyRow.
  - Defence: Comment is false: stage2/compiler/parse.kai does not exist (the producer is parse_types.kai parse_row_type_arg), and effect_scope.kai es_effect_arg also builds a TyRow.

## `stage2/compiler/scalar_ty.kai`

- **4-8** (P205-17, C4-false-comment): The header claims this is the one place for scalar spellings and that whatever writes a resolved scalar back as a name takes the spelling from here. Several writers keep their own full tables.
  - Evidence: Full TyInt..TyHandle to name tables appear in infer_glue.kai:70-80 and 350-361, desugar_mangle.kai around 723-734, infer_handle_walk.kai around 100-113, infer_unit_tables.kai around 716-727, monomorph_mangle.kai:59-71 and monomorph_polys.kai:243-255. They duplicate scalar_ty_name, so the fix is to make them call it or to narrow the claim.
  - Defence: The claim is false: infer_glue, desugar_mangle, infer_handle_walk, infer_unit_tables, monomorph_mangle and monomorph_polys keep their own scalar name tables with identical spellings. monomorph_polys ty_to_typeexpr writes a resolved scalar back as a name.

## `stage2/compiler/surface_lower.kai`

- **16-16** (P208-19, C4-false-comment): The module doc says SAssign lowers to a `lhs.set(v)` statement, but the code emits a call of the MkCellSet mark.
  - Evidence: Lines 484-486 build ECall(EMark(MkCellSet), [lhs, v]), spelled __cell_set in marks.kai:78 and resolved by chk_cell_set in resolve.kai.
  - Defence: Verified false. SAssign lowers to EMark(MkCellSet), which resolve.kai turns into a cell put for a var cell, and infer_calls.kai:441 otherwise types as ref_set. No `.set` method call is emitted. Fix the line rather than delete the bullet.

## `stage2/compiler/symtab_test.kai`

- **397-397** (P211-9, C4-false-comment): The self-test success line hard-codes `12 gates`, but stt_gates lists many more (about 23).
  - Evidence: The SttGate entries at lines 405-456 number about twice the 12 that the printed text claims. The count should be `list_length` of the gates, or be dropped.
  - Defence: stt_gates lists about 23 gates while the string says 12. A tree-wide grep finds nothing that matches on '12 gates'.

## `stage2/compiler/type_home.kai`

- **338-340** (P216-12, C4-false-comment): The comment on tsh_record names `tsh_home_of`, which does not exist.
  - Evidence: grep -rn tsh_home_of over stage2 matches only this comment (line 340). The uniqueness test now lives in tsh_type_sym through tsh_named. The comment should name that function.
  - Defence: No tsh_home_of exists in the code. Its only other mention is the quoted old code in docs/formal/Naming.lean. The dedup invariant is still real, so reword the comment to point at the contest test (tsh_note_contest and tsh_named) rather than delete it.

## `stage2/compiler/type_scope.kai`

- **414-414** (P217-4, C2-history): Comment ends with 'exactly as before', which narrates an earlier version. Rewrite without it.
  - Evidence: Line 414: 'stay arity-agnostic, exactly as before.' The code on line 416 shows only the current rule.
  - Defence: 'exactly as before' narrates an earlier version, which the repo comment rule bans. The arity rationale in the rest of the comment is a real invariant and must stay; only those words go.

## `stage2/compiler/typed_cut.kai`

- **293-293** (P217-9, C4-false-comment): Comment places typecheck_program_loop in compiler.infer; it lives in compiler.infer_program.
  - Evidence: grep finds typecheck_program_loop only at infer_program.kai:849, and there is no stage2/compiler/infer.kai.
  - Defence: False comment: typecheck_program_loop is defined at infer_program.kai:849 and there is no compiler.infer module. Fix the module name; the rest of the comment (byte-identical fold invariant) stays.

## `stage2/compiler/unwind_operands.kai`

- **10-10** (P223-2, C4-false-comment): The module doc names `resume_anf`, which does not exist. The binding helper is anf_bind_until in compiler.resume_scan.
  - Evidence: grep resume_anf finds only this line and anf_ops.kai:4; there is no resume_anf.kai and no symbol of that name.
  - Defence: `resume_anf` is no symbol or file in the tree. It is named only in this doc, anf_ops.kai:4 and docs/effects-impl.md:2286. The binder used is anf_bind_until. This is a text fix, not a deletion.

## `stage2/compiler/unwind_pend.kai`

- **15-15** (P223-8, C4-false-comment): 'Both emitters read the sites computed here' is imprecise: only the shared KIR lowering modules read them.
  - Evidence: `import compiler.unwind_pend` appears only in kir_lower*.kai.
  - Defence: Only kir_lower*.kai imports unwind_pend. Both backends see the sites through KIR, so this is a wording fix only.

## `stage2/compiler/util.kai`

- **217-218** (P223-30, C4-false-comment): The comment places the json_str alias in infer.kai; it lives in infer_holes_json.kai.
  - Evidence: infer_holes_json.kai:435 `pub fn json_str(s) = json_quote(s)`.
  - Defence: json_str is defined at infer_holes_json.kai:435, not in infer.kai. This is a filename fix.

## `stage2/compiler/vec_raw.kai`

- **7-7** (P223-33, C4-false-comment): 'Both emitters consult THIS verdict' is imprecise: the emitters do not call it; the shared KIR lowering and unbox do.
  - Evidence: The callers of vec_raw's functions are in kir_lower_walk, kir_lower_forms, kir_lower_raw, kir_syms, fn_index and unbox; no emit_native_* or kir_c_* module calls them.
  - Defence: External callers are kir_lower_forms, kir_lower_walk, kir_syms and unbox, not the emitters. This is a wording fix.

## `stage2/gate-variants.txt`

- **36-563** (X-comments-history-86, C2-history): 37 tagged blocks
  - Evidence: tagged list
  - Defence: Issue tags in '#' lines that fixture-gate.sh ignores; keep what each row guards.

## `stage2/llvm/llvm_codegen.h`

- **9-611** (X-comments-history-88, C2-history): 5 tagged blocks (#668, #500, #498)
  - Evidence: 'byte-identical to before this lane' at 464
  - Defence: Issue tags and 'before this lane'; the gating explanation stays.

## `stage2/llvm/llvm_ctx.h`

- **586-590** (P229-12, C2-history): Issue number and bug narrative in the set_internal_linkage comment.
  - Evidence: '(issue #1380: a user `fn read` shadowed POSIX `read`)'.
  - Defence: Only the issue number is history. The fn read shadowing POSIX read example explains why the demotion exists and should stay.

- **615-618** (P229-15, C4-false-comment): Says object emission pins the same LLVMGetDefaultTargetTriple(). Both sites use kai_llvm_target_triple(), which returns a wasm triple for wasm builds.
  - Evidence: Lines 607-613 define the wasm cases, and llvm_emit.h:528 calls kai_llvm_target_triple().
  - Defence: Both sites call kai_llvm_target_triple(), which returns wasm triples for wasm builds. The invariant that both use the same triple holds; only the function named is stale. Reword.

- **633-645** (P229-14, C4-false-comment): The cache-identity comment describing 'unshared' and the split cache sits above kai_llvm_bc_id but documents kai_llvm_backend_tag at line 682. It also claims to cover everything outside the KIR, while the tag has no host CPU or features.
  - Evidence: Lines 646-652 only format mtime-size. The unshared and bitcode logic it describes is at 682-714. llvm_emit.h:421-425 passes the host CPU and features to the TargetMachine, and neither is in the tag format at line 710.
  - Defence: The block sits above kai_llvm_bc_id but describes kai_llvm_backend_tag. Its content is needed, so move it rather than delete it. The host CPU and features are not in the tag, so 'everything OUTSIDE the KIR' overstates.

## `stage2/llvm/llvm_emit.h`

- **155-167** (P229-18, C4-false-comment): The doc block for kai_llvm_link_runtime_bc_modular is orphaned above KAI_LLVM_TRIM_MAX_INSNS and the trim helpers. The function is at line 211.
  - Evidence: Lines 168-171 insert the trim comment and #define right after the modular doc. The described function starts at 211.
  - Defence: The doc is separated from kai_llvm_link_runtime_bc_modular (line 211) by the trim define and helpers. The content carries the state-duplication invariant, so move it, do not delete it.

- **463-467** (P229-19, C4-false-comment): The 'object emission: verify the module, then emit it' comment sits on top of kai_obj_seal's comment. It documents kai_llvm_emit_object_impl at line 503.
  - Evidence: Lines 464-467 are followed by the seal doc (468-471) and kai_obj_seal at 473.
  - Defence: This text describes kai_llvm_emit_object_impl at line 503 but sits above the kai_obj_seal doc. Move it.

- **540-569** (P229-20, C2-history): Plan and issue labels in comments: 'P2:' and 'L4 (issue #498)'. The legacy path narration is repeated here.
  - Evidence: Line 540 '/* P2: link the runtime as bitcode' and line 567 '/* L4 (issue #498)'.
  - Defence: Drop only the 'P2:' and 'L4 (issue #498)' labels. The ordering constraint, the link_runtime values and the optimisation-level note are needed.

- **567-567** (X-comments-history-91, C2-history): 'L4 (issue #498)'
  - Evidence: tag; llvm_stubs.h:142 has '#500'
  - Defence: Pure provenance tag.

## `stage2/llvm/llvm_stubs.h`

- **17-143** (P229-27, C2-history): Plan labels 'Parte B' (lines 17 and 96) and issue number '#500' (line 142) in comments.
  - Evidence: '/* Parte B native-context stubs. */', '/* Parte B generic-walk stubs', '/* DWARF DI stubs (#500)'.
  - Defence: 'Parte B' (lines 17, 96) and '#500' (line 142) are labels. The rest of each comment stays.

## `stage2/runtime.h`

- **18-52** (X-comments-history-92, C2-history): m8.x / 'bit Phase 2 once' / #500 tags
  - Evidence: 3 blocks
  - Defence: Strip m8.x, #500 and 'Phase 2 once' only; the feature-macro trap is essential and 'legacy POSIX layout' is not history.

## `stage2/runtime/alloc.h`

- **59-435** (X-comments-history-93, C2-history): 12 tagged blocks (m8, Phase N, #959)
  - Evidence: tagged list
  - Defence: Sampled: milestone/issue tags; keep bodies.

- **213-227** (P232-5, C4-false-comment): Reactor metadata comment says a parked fiber is on exactly one reactor list (timer wheel, ...) and that one intrusive link suffices. Timers are now a heap indexed by reactor_timer_ix, separate from that link.
  - Evidence: alloc.h:230-233 '1-based slot in the timer heap'; reactor.h:310 'timer heap realloc failed'; reactor.h:18 describes a fiber being on the recv-waiter chain and the timer structure at once.
  - Defence: Stale: timers are a heap indexed by reactor_timer_ix, outside reactor_next. The single-intrusive-link invariant and the field meanings are still useful, so this is a correction, not a deletion.

## `stage2/runtime/core_basic.h`

- **329-866** (X-comments-history-94, C2-history): 8 tagged blocks ('#257 retro left open', Lane 4)
  - Evidence: tagged list
  - Defence: Sampled: lane and issue tags; keep bodies.

- **508-864** (P233-4, C2-history): Issue and lane ids in section headers and comments: 'Issue #447' (508), '(#500)' (528), 'Lane 4 (#473)' (751), 'numeric lane A' (822), 'issue #343' (864).
  - Evidence: The repo CLAUDE.md bans issue numbers and lane names in comments. The technical text around each stays.
  - Defence: Issue and lane ids banned by CLAUDE.md (lines 508, 528, 751, 822, 864). I saw no tool or Makefile rule keyed on these header strings in tools, scripts or the Makefiles. Strip the ids only.

- **555-559** (P233-2, C4-false-comment): Doc comment for kai_panic_backtrace sits on top of kai_shell_squote's comment, orphaned from its function.
  - Evidence: The next declaration is kai_shell_squote (567). kai_panic_backtrace is at 617. The block should move there.
  - Defence: Confirmed misplaced: the kai_panic_backtrace doc sits directly above kai_shell_squote's comment. Move it to the function at line 617; the content (silent when the symboliser is missing) is worth keeping.

## `stage2/runtime/core_collections.h`

- **36-869** (X-comments-history-95, C2-history): Other tagged blocks (#1120, #257, #201)
  - Evidence: excludes ranges reported separately
  - Defence: Sampled: issue tags; keep bodies.

## `stage2/runtime/core_fileio.h`

- **1-900** (X-comments-history-96, C2-history): 5 tagged blocks (8 lines)
  - Evidence: tagged list
  - Defence: Sampled: issue tags; keep bodies.

## `stage2/runtime/core_ops_io.h`

- **4-598** (X-comments-history-97, C2-history): 10 tagged blocks ('m5.x flip Phase 3 closeout (issue #82)' repeated)
  - Evidence: tagged list
  - Defence: Sampled: flip/issue tags; keep the consume conventions.

## `stage2/runtime/core_parse.h`

- **4-493** (X-comments-history-98, C2-history): 6 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue tags; keep bodies.

- **775-778** (P235-21, C4-false-comment): The comment points to core_table() in compiler/core_prims.kai, a file that does not exist.
  - Evidence: stage2/compiler/core_prims.kai is absent. core_table() is at stage2/compiler/core_builtins.kai:502.
  - Defence: compiler/core_prims.kai does not exist; core_table() is at core_builtins.kai:502. Fix the path and keep the thunk invariant. stage0/runtime_llvm.c:409 has the same stale path.

## `stage2/runtime/ctors.h`

- **237-237** (P238-9, C2-history): Milestone tag 'm8.x:' prefixes a comment about releasing the stack. Strip the tag.
  - Evidence: Line 237 reads '/* m8.x: release the private stack.'
  - Defence: Milestone tag only. The rest of the comment (main fiber has no stack_base, spawned stacks must be unmapped) is needed.

- **237-654** (X-comments-history-99, C2-history): 6 tagged blocks ('Lane FIX', '2026-05-29')
  - Evidence: tagged list
  - Defence: Sampled: lane, date and milestone tags; keep bodies.

## `stage2/runtime/effects.h`

- **1-774** (X-comments-history-100, C2-history): 12 tagged blocks (m7a #N, Phase R1-R3)
  - Evidence: tagged list
  - Defence: Sampled: milestone, phase and issue tags; keep bodies.

## `stage2/runtime/evidence.h`

- **86-541** (X-comments-history-101, C2-history): 4 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue tags; keep bodies.

- **170-179** (P238-26, C4-false-comment): The documentation of kai_monitor_propagate_terminate sits above kai_fiber_detach_watchers, stacked on that function's own comment. Move it to line 201.
  - Evidence: Line 180 starts the detach_watchers comment, and kai_monitor_propagate_terminate is defined at 201 with no comment.
  - Defence: Confirmed misplaced: the propagate_terminate text is stacked over detach_watchers' own comment. Move it, do not delete it.

## `stage2/runtime/harness.h`

- **498-513** (X-comments-history-103, C2-history): 'Issue #86 (piece 2)', 'gate the lane'
  - Evidence: tags
  - Defence: Tags and 'gate the lane' wording; the ownership contract must stay.

## `stage2/runtime/heap.h`

- **255-872** (X-comments-history-104, C2-history): 8 tagged blocks ('FAM lane', #118, #120)
  - Evidence: tagged list
  - Defence: Sampled: issue and milestone tags; keep bodies.

## `stage2/runtime/host.h`

- **128-128** (P244-9, C2-history): Include comment carries the issue number (#500).
  - Evidence: Repo rule bans issue numbers in comments.
  - Defence: Only the '(#500)' token goes; the rest of the include comment stays. Nothing parses it.

- **128-357** (X-comments-history-105, C2-history): 4 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue/phase tags; keep bodies.

- **224-225** (P244-3, C4-false-comment): Says every KAI_TLS global is classified in tools/runtime-globals.allow, a file that does not exist.
  - Evidence: ls tools/runtime-globals.allow fails; the classifications live in per-symbol files under tools/baselines/runtime-globals/.
  - Defence: tools/runtime-globals.allow does not exist. The classifications are per-symbol files in tools/baselines/runtime-globals/ (its README names tools/runtime-global-audit.sh). Fix the path; the surrounding TLS comment and the trap note must stay.

## `stage2/runtime/mn_boot.h`

- **281-281** (P244-18, C2-history): 'F2' plan label on the reactor thread comment.
  - Evidence: No F2 concept in the code.
  - Defence: F2 is defined in docs/mn-scheduler-design.md (and used in the runtime-globals README), so the claim's 'no F2 concept' is inaccurate. It is still a phase label. Drop the label; the reactor-thread comment stays.

- **413-416** (P244-13, C4-false-comment): Says at N=1 the run is exactly kai_main() with no fiber spawned and byte-identical. With KAI_MAIN_STACK_SIZE, which host.h defines by default on native fiber hosts, main runs on a mapped stack through swapcontext.
  - Evidence: mn_boot.h:427-429 returns kai_run_main_on_sized_stack(user_main); host.h:89-91 defines KAI_MAIN_STACK_SIZE to 32 MiB.
  - Defence: 'No threads' and 'no fibers spawned' still hold. 'Exactly kai_main()' and 'byte-identical' do not: host.h defines KAI_MAIN_STACK_SIZE on native fiber hosts, so main runs on a mapped stack (kai_run_main_on_sized_stack) and inside the root nursery (kai_main_once). Rewrite rather than delete.

- **452-452** (P244-19, C2-history): 'F2' plan label on the reactor mutex comment.
  - Evidence: No F2 concept in the code.
  - Defence: Same as P244-18: a phase label from mn-scheduler-design.md. The mutex and self-pipe ordering text stays.

- **512-1223** (X-comments-history-106, C2-history): 8 tagged blocks (#679, #959, Phase 3/5)
  - Evidence: tagged list
  - Defence: Sampled: issue/phase tags; keep bodies.

- **580-580** (P244-20, C2-history): 'R4 fix' label on the wrapper allocation comment.
  - Evidence: The ordering rationale that follows is durable; only the label is history.
  - Defence: Only 'R4 fix' goes. The use-after-free ordering rationale that follows is needed.

- **590-590** (P244-21, C2-history): 'Issue #959' in the nursery registration comment.
  - Evidence: Repo rule bans issue numbers.
  - Defence: Issue number only; the nursery ref-count explanation stays.

- **810-810** (P244-22, C2-history): 'Issue #679:' prefix on the reactor detach comment.
  - Evidence: Repo rule bans issue numbers.
  - Defence: Issue number prefix only; the detach contract stays.

- **890-896** (P244-15, C4-false-comment): Trap-exit comment has a 'Tier 2' label and names only 'Normal'/'Crashed'. A trapped peer is reported as 'Trapped'.
  - Evidence: mn_worker.h:706-710: 'DONE -> Normal, trapped -> Trapped, otherwise CANCELLED -> Crashed'.
  - Defence: mn_worker.h and docs/actors.md both give three reasons, including 'Trapped'; the comment names two and carries a 'Tier 2' label. Edit it. The mailbox requirement and fallback sentence must stay.

- **910-910** (P244-23, C2-history): 'Issue #959' on the scope_enter comment.
  - Evidence: Repo rule bans issue numbers.
  - Defence: Issue number only; the scope_enter description stays.

- **1138-1138** (P244-24, C2-history): 'Issue #959' on the scope_exit comment.
  - Evidence: Repo rule bans issue numbers.
  - Defence: Issue number only; the scope_exit description stays.

- **1211-1211** (P244-17, C2-history): 'Phase 5' label on the Link registry header.
  - Evidence: Plan label, not a runtime phase.
  - Defence: 'Phase 5' is a plan label. docs/fibers-impl.md defines it, but as a delivery phase, not a runtime concept. Drop the label only.

## `stage2/runtime/mn_infra.h`

- **104-104** (P247-4, C4-false-comment): Says kai_reactor_parked_count has eight decrement sites.
  - Evidence: grep for kai_reactor_parked_count-- finds ten: mn_boot.h:852, reactor_thread.h:32 and 214, and seven in reactor.h.
  - Defence: False count: there are ten kai_reactor_parked_count-- sites (mn_boot.h:852, reactor_thread.h:32 and 214, seven in reactor.h). The 'single decrement' claim for blocked_fiber_count is true (mn_worker.h:130). Fix the number and keep the trap explanation.

- **187-1032** (X-comments-history-107, C2-history): 22 tagged blocks (m8 #N, Phase 4/R1-R4)
  - Evidence: tagged list
  - Defence: Sampled: milestone/phase tags; keep bodies.

## `stage2/runtime/mn_worker.h`

- **111-112** (P247-10, C4-false-comment): Refers to kai_sched_park_remote_safe 'below'.
  - Evidence: git grep finds the name only in this comment; no such function exists.
  - Defence: git grep finds kai_sched_park_remote_safe only in this comment. Reword to the actual park-commit path; the slot-lock invariant stays.

- **429-821** (X-comments-history-108, C2-history): 4 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue/phase tags; keep bodies.

- **566-569** (P247-11, C4-false-comment): The exit-ledger comment sits on kai_exit_queue_take but describes kai_rc_settle_exit_fibers.
  - Evidence: It talks about releasing unstarted fibers' references and cancel_pad_set; that logic is at 577-608, while kai_exit_queue_take only detaches a list. Move it.
  - Defence: The text is true and carries an invariant (cancel_pad_set marks a started fiber), but it describes kai_rc_settle_exit_fibers, not kai_exit_queue_take. Move it, do not delete it.

- **610-624** (P247-12, C4-false-comment): The trampoline doc comment sits above kai_fiber_uc_link_landing, not kai_fiber_trampoline.
  - Evidence: The comment begins 'Trampoline: the entry point makecontext installs'; kai_fiber_trampoline is at line 660, after the landing and uc_link helpers. Move it.
  - Defence: The trampoline contract (cancel landing, thunk RC rule) is needed, but it sits above kai_fiber_uc_link_landing instead of kai_fiber_trampoline. Move it, do not delete it.

## `stage2/runtime/net_handlers.h`

- **100-957** (X-comments-history-109, C2-history): 8 tagged blocks (Phase R2, #630)
  - Evidence: tagged list
  - Defence: Sampled: Phase R2 and issue tags; keep the non-blocking contracts.

## `stage2/runtime/perceus_vec.h`

- **1-367** (X-comments-history-110, C2-history): 4 tagged blocks ('see lane memory' at 296)
  - Evidence: tagged list
  - Defence: Sampled: issue/wave/phase tags; keep bodies.

## `stage2/runtime/ranges.h`

- **238-858** (X-comments-history-111, C2-history): 7 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue tags; keep bodies.

- **298-300** (P250-18, C4-false-comment): Says mask bit `1 << i` selects pointer or primitive. The mask actually holds 2 bits of slot kind (PTR, INT, REAL, ENUM) per slot. The comment should be rewritten.
  - Evidence: types.h:335-336: kai_var_slot_kind returns (mask >> (2*i)) & 3.
  - Defence: False: kai_var_slot_kind reads (mask >> 2*i) & 3, not one bit per slot. Rewrite it; the information itself matters.

- **478-489** (P250-21, C2-history): The region-constructor comment opens with an issue number and plan phase label.
  - Evidence: 'issue #120 — opt-in Perceus regions (Phase P1)'.
  - Defence: The issue and phase label is banned by the repo CLAUDE.md. The rest of the comment holds arena invariants and stays, so this is a rewording with little or no net removal.

## `stage2/runtime/rc_trace.h`

- **200-416** (X-comments-history-112, C2-history): 6 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue tags; keep bodies.

## `stage2/runtime/reactor.h`

- **14-19** (P253-4, C4-false-comment): The lock-order note says reactor_mu, slot lock and mailbox lock are never nested. kai_sched_commit_park nests the slot lock inside reactor_mu. Rewrite it to state the real order (reactor_mu, then slot).
  - Evidence: reactor_thread.h:313 kai_reactor_lock(); then :315 kai_fiber_slot_lock(f) while still holding it, released at 338 or 349. The note at reactor.h:52-54 ('never nested under reactor_mu') repeats the claim.
  - Defence: The comment is false. commit_park takes the slot lock under reactor_mu (reactor_thread.h:313-315). kai_sched_check_deadlock also takes slot locks via kai_all_deques_empty while holding reactor_mu, and mn_worker.h:152 states 'reactor_mu -> slot order'. The detach and timeout-receive paths I read release one lock before taking the other. Rewrite it, keeping the timeout-receive sentence. The 'never nested' wording at reactor.h:52-55 needs the same fix.

- **225-984** (X-comments-history-113, C2-history): 10 tagged blocks (Phase R1-R4 + issue)
  - Evidence: tagged list
  - Defence: Sampled: phase and issue tags; keep bodies.

## `stage2/runtime/reactor_thread.h`

- **116-542** (X-comments-history-114, C2-history): 5 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue tags; keep bodies.

- **556-560** (P253-15, C4-false-comment): The comment documenting kai_fiber_init_ctx is orphaned above the stack-pool code; the function is at line 782. Lines 428-431, about the ready queue, similarly sit above kai_fiber_pinned_to instead of enqueue/dequeue. Move both.
  - Evidence: Line 561 onwards is a pragma, then KaiStackPool. kai_fiber_init_ctx_sized starts at line 782.
  - Defence: Confirmed misplaced: the text describes kai_fiber_init_ctx but sits above the stack-pool code, while the function is near lines 782-819. The 428-431 ready-queue comment sits above kai_fiber_pinned_to. Move both; the content is worth keeping.

## `stage2/runtime/sched_base.h`

- **332-333** (P256-10, C2-history): Benchmark narrative of a past improvement ('cut a round trip on an M4 from 21.8 ns to 4.9 ns').
  - Evidence: The durable reason (indirect jump and reading through the incoming pointer avoid return-predictor misses) is stated on lines 329-332.
  - Defence: The benchmark sentence is history. The invariant (indirect jump to avoid return-predictor misses) is already stated just above. Line 332 also holds the end of the previous sentence ('sp.'), so the net saving is about zero.

- **796-814** (P256-14, C2-history): 'Issue #620 - Phase R3' and 'Issue #630 - Phase R2' labels on the stdin and socket waiter comments. Remove the labels and keep the text.
  - Evidence: The repo rules ban issue numbers and phase narrative in comments.
  - Defence: Only the issue and phase labels go. The singleton and per-direction waiter explanations stay.

## `stage2/runtime/segments.h`

- **675-847** (X-comments-history-115, C2-history): 7 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue and bug-number tags; keep the skip rules.

## `stage2/runtime/signal_process.h`

- **1-497** (X-comments-history-116, C2-history): Other tagged blocks (#107, #671, #611)
  - Evidence: excludes 258-273
  - Defence: Sampled: issue tags; keep bodies.

- **256-257** (P259-11, C4-false-comment): Comments cite builtin_exit_decl (257) and builtin_process_decl (555), which do not exist in stage2.
  - Evidence: Grep of stage2 and tools finds these names only in these two comments. Line 555 also points at a 'divergence note' there.
  - Defence: builtin_exit_decl and builtin_process_decl appear only in comments, here and in the frozen stage0/runtime.h. No such function exists in stage2. Line 555 has the same stale reference.

- **308-312** (P259-12, C4-false-comment): The argv builder says the vector is freed after execvp returns or does not return. The code spawns with posix_spawnp and always frees afterwards.
  - Evidence: Line 704 calls posix_spawnp and line 731 frees argv.
  - Defence: The code spawns with posix_spawnp and then always calls _kai_process_free_argv. The execvp wording is wrong; reword it and keep the ownership note.

- **490-497** (P259-14, C2-history): The wait() comment carries 'Issue #611 Phase R1'.
  - Evidence: Issue and phase labels are banned. The reactor race explanation stays.
  - Defence: 'Issue #611 Phase R1' is a banned label. Strip it in place; the reap and race explanation stays, so no net line is saved.

## `stage2/runtime/types.h`

- **70-71** (P259-17, C4-false-comment): Says stdlib sums pin head tags 16..19 and user types start at 20. Pair, Triple and Quad take 20-22 and the user base is 23.
  - Evidence: Lines 91-94 define PAIR 20, TRIPLE 21, QUAD 22 and KAI_USER_HEAD_TAG_BASE 23. docs/variant-tags.md agrees with 23.
  - Defence: Pair, Triple and Quad are 20-22 and the user base is 23, which matches user_head_base() = 23 in core_types.kai. The comment is wrong; fix it in place.

- **307-309** (P259-22, C4-false-comment): The KaiVarSlot comment refers to 'the var substructure below', which no longer exists. Line 362 similarly calls the 8-byte header a 'two-word header'.
  - Evidence: struct KaiValue has no 'var' member, and lines 355-358 total 8 bytes.
  - Defence: struct KaiValue has no 'var' member; the slot-kind encoding is documented above kai_var_slot_kind. The 'two-word header' at 363 is also wrong for an 8-byte header. Reword only.

- **684-686** (P259-28, C4-false-comment): Says runtime tracing counters are written unconditionally and only the exit report is env-gated. The writes are gated too.
  - Evidence: KAI_RC_LEDGER_ON() (823-827) returns early from every kai_rc_count_* unless KAI_TRACE_RC is built in or set.
  - Defence: The rc ledger writes return early unless KAI_RC_LEDGER_ON, and the reuse-token counters are under ifdef KAI_TRACE_RC. Arena, mailbox and vec counters are still unconditional, so reword rather than invert. The shared-instance rationale in the same block stays.

## `stage2/runtime/vec_ops.h`

- **374-777** (X-comments-history-118, C2-history): 5 tagged blocks
  - Evidence: tagged list
  - Defence: Sampled: issue tags; keep the borrow contracts.

- **526-526** (P262-4, C2-history): Issue number '(issue #1130)' in the kai_apply_borrow comment; strip the tag.
  - Evidence: The repo rule bans issue numbers in comments.
  - Defence: Issue tag banned by the repo rule. The rest of the comment carries the borrow contract and stays.

- **706-711** (P262-5, C2-history): Comment opens with the plan label 'Phase 2'; drop the label and keep the slot-mask rule.
  - Evidence: 'Phase 2' names a delivery stage, not a runtime phase.
  - Defence: Only the 'Phase 2' label goes. The slot-mask rule is a real invariant.

- **777-777** (P262-7, C2-history): Trailing comment 'Lane 4 (#473)' on the KAI_BYTE case.
  - Evidence: Lane name and issue number.
  - Defence: Lane name and issue number trailing comment with no invariant.

## `stage2/tests/test_chars.kai`

- **1-3** (X-comments-history-132, C2-history): 'issue #677 Phase 1' (same tag in other test_* headers)
  - Evidence: tag
  - Defence: Provenance tags in test headers.

## `stage2/tests/test_diag.kai`

- **1-2** (P262-23, C2-history): Header carries 'extracted under issue #677 Phase 1d'. The same pattern is in test_intervals.kai (finding P262-25).
  - Evidence: Issue number and phase label; rewrite as a one-line description.
  - Defence: Issue and phase label; rewrite as one line.

## `stage2/tests/test_intervals.kai`

- **1-2** (P262-25, C2-history): Header carries 'extracted under issue #677 Phase 1g'.
  - Evidence: Issue number and phase label.
  - Defence: Issue number and phase label.

- **138-138** (P262-31, C4-false-comment): Test name says 'ranges overlap going the other way', but the inputs [5,7] and [1,3] are disjoint.
  - Evidence: ival_lt(ival_range(5,7), ival_range(1,3)) == Some(false). The test below (line 142) is the real overlap case.
  - Defence: [5,7] and [1,3] are disjoint, so the name is wrong. Rename only; the assertion is needed.

## `stdlib/collections/map.kai`

- **9-12** (P463-12, C4-false-comment): The doc says records and sum types used as Map keys panic on the first comparison. With #[derive(Ord)] they work.
  - Evidence: kai_op_lt and kai_op_gt dispatch to the Ord.cmp impl for non-primitives. With kai 0.210.2, maps keyed by a derived-Ord sum type (size 2) and a derived-Ord record (values [1, 2]) both run. set.kai:12 already says sum types deriving Ord work.
  - Defence: Derived-Ord records and sum types work as Map keys on native and C. Without the derive, both records and sum types still fail with 'type mismatch in <'. This is a rewrite ('need Ord'), not a deletion.

## `stdlib/collections/set.kai`

- **11-14** (P463-13, C4-false-comment): The doc says records as Set elements panic on the first comparison. A record deriving Ord compares through the Ord dispatch.
  - Evidence: Set is backed by Map[a, Int], and a Map keyed by a #[derive(Eq, Ord)] record works (checked with kai 0.210.2). kai_op_lt routes to the Ord impl by head tag.
  - Defence: set.from of #[derive(Ord)] records works on native and C. Underived records still fail (checked through Map, which backs Set), so correct the wording to 'records without Ord'.

## `stdlib/core/option.kai`

- **65-65** (P466-3, C2-history): The opt_or doc says "alias stays as `opt_or`". This is naming history and does not say what the function does. Rewrite it to state: returns `o` when Some, else `dflt`.
  - Evidence: Line 65 is the whole doc; the body at 67-71 is a plain fallback, and no alias exists.
  - Defence: The claim stands as a rewrite. A #[doc] is mandatory, so keep a one-line synopsis: returns `o` when Some, else `dflt`. It may keep the note that `or` is reserved. Grep for the string found no golden or tool that depends on it.

- **163-163** (P466-4, C2-history): The test name carries an issue number ("issue #230 — qualified self-reference resolves"). Drop the number.
  - Evidence: The repo CLAUDE.md bans issue numbers in comments and test names; the rest of the name is enough.
  - Defence: Grep finds the test name only in a historical lane doc, and no filter or registry uses it. CLAUDE.md line 130 literally bans issue numbers in code comments, not test names, so this is a weaker case than claimed. Dropping the number is still harmless. Keep the test and the comment above it.

## `stdlib/crypto/legacy.kai`

- **48-49** (P466-23, C4-false-comment): The padding comment sits above lg_push_zeros but describes lg_padded (line 61). Move it there.
  - Evidence: Lines 50-51 only push n zeros; the 0x80 byte, the 56 mod 64 rule and the length field are applied in lg_padded at lines 61-66.
  - Defence: The claim stands as a move, not a deletion. lg_push_zeros only pushes zeros, while the 0x80 byte, the 56 mod 64 rule and the length are applied in lg_padded at 61-66. Keep the text and move it there.

## `stdlib/crypto/mac.kai`

- **6-6** (P466-24, C2-history): The module doc says "flat-prefix until m14 namespaced migration", which is milestone and plan narration.
  - Evidence: Line 6: `Surface (flat-prefix until m14 namespaced migration):`. CLAUDE.md bans plan labels; keep just `Surface:`.
  - Defence: Milestone narration inside the module doc. Grep found no golden or tool matching this header text. Shorten it to `Surface:`.

## `stdlib/decimal.kai`

- **9-9** (P469-2, C2-history): The module doc narrates the removed 64-bit carrier: 'without loss where the old 64-bit carrier silently wrapped'.
  - Evidence: The carrier is Int128 (line 37) and no 64-bit carrier exists. Rewrite the sentence to end at 'without loss'.
  - Defence: History about the removed 64-bit carrier; the present carrier is Int128. Reword only, ending the sentence at 'without loss'. No invariant is lost.

- **27-27** (P469-3, C2-history): 'not just the 18-19 a 64-bit Int held' compares with the previous implementation.
  - Evidence: Present behaviour is fully stated by 'Integer magnitudes up to ~38 digits decode (the carrier width)'.
  - Defence: Compares with the previous implementation. The present limit (about 38 digits, the carrier width) is stated in the same sentence. Reword only.

- **480-480** (P469-5, C4-false-comment): The section header says 'Operator and comparison protocol impls' but the section has no comparison impls.
  - Evidence: grep 'for Decimal' in stdlib finds only Numeric, Add, Sub, Neg, Mul and Div. There is no Eq or Ord impl, unlike decimal_big.kai:255-269.
  - Defence: rg 'for Decimal' finds only Numeric, Add, Sub, Neg, Mul and Div. There is no Eq or Ord impl, so 'and comparison' is wrong. Reword the header.

## `stdlib/math/bigint.kai`

- **114-114** (P472-8, C4-false-comment): The from_literal doc says non-digit characters other than `_` contribute nothing. In fact the first non-digit stops the fold and drops the digits after it.
  - Evidence: digit_run sets bad=true and fold_digits returns at once (bigint_parse.kai lines 21-41). Run on kai 0.210.2, bigint.from_literal("12a3") prints 12, not 123. The lexer validates literals, so only direct callers see it.
  - Defence: The last sentence is false: from_literal("12a3") printed 12 on 0.210.2, because fold_digits stops at the first non-digit. Above 24000 digits the split path (join_halves) returns only the failing half, so it is not 'contribute nothing' there either. The #[doc] is mandatory, so only that sentence is corrected or dropped.

## `stdlib/net/tcp.kai`

- **30-31** (P475-3, C4-false-comment): The effect doc says the default handler bridges each op to the runtime's blocking sockets.
  - Evidence: net_handlers.h uses kai_socket_set_nonblock plus reactor parking on every NetTcp path (lines 251, 287-301, 318-333, 354-362).
  - Defence: 'The runtime's blocking sockets' is wrong: every NetTcp path sets the socket non-blocking and parks. Reword only, no lines go.

## `stdlib/net/udp.kai`

- **59-60** (P475-9, C4-false-comment): The recv doc says 'kaikai has no tuples' to justify returning Pair.
  - Evidence: Tuples exist and are used in the sibling module: stdlib/net/url.kai:507 `: (String, String)` and :525 `pub fn query_pairs(q) : [(String, String)]`.
  - Defence: 'kaikai has no tuples' is false: net/url.kai returns (String, String) and it compiles. Drop the parenthetical clause; keep the note about Pair fst/snd.

## `stdlib/os/args.kai`

- **3-3** (P475-11, C4-false-comment): The module doc says 'Module path: `import args`', but that import does not resolve. The path is os.args.
  - Evidence: The file lives at stdlib/os/args.kai and every in-repo user writes `import os.args` (11 uses, none bare). The sibling case `import env` fails on kai 0.210.2 with 'cannot open module env'.
  - Defence: Ran `import args` on kai 0.210.2: 'cannot open module args'. Correct the text to os.args.

## `stdlib/os/env.kai`

- **2-3** (P475-12, C4-false-comment): The module doc says `import env`, which does not compile.
  - Evidence: Ran a scratch program with `import env` on installed kai 0.210.2: "error: cannot open module 'env' (tried env.kai): no such file". In-repo users write `import os.env` (25 uses).
  - Defence: The module lives at stdlib/os/env.kai and no root resolves bare `env` (same failure mode reproduced with `import args`). Correct to os.env.

## `stdlib/path.kai`

- **13-13** (P475-13, C4-false-comment): The module summary says strip_ext returns the basename without its extension, but it preserves the directory.
  - Evidence: path.kai:141-153 slices the whole `p`; the function doc says 'The dirname is preserved' and `strip_ext("a/b/c.kai") == "a/b/c"`.
  - Defence: strip_ext slices the whole path and its own doc says the dirname is preserved. Fix the summary wording.

- **100-100** (P475-14, C4-false-comment): The dirname doc claims dirname("/") == "", but it returns "/".
  - Evidence: path.kai:106-107 returns "/" when the last slash is at 0. tests/stdlib/path_test.kai:21 asserts dirname("/") == "/". Confirmed by running on kai 0.210.2.
  - Defence: Ran it: dirname("/") returns "/", and path_test.kai:21 asserts that. Fix the example.

## `stdlib/protocols.kai`

- **639-642** (P475-20, C4-false-comment): The bin_byte doc says every call site masks its input, so the panic branch is unreachable.
  - Evidence: bin_byte is pub and re-exported unmasked as bin.byte (stdlib/bin.kai:35), so a caller's bin.byte(300) reaches the panic.
  - Defence: Ran bin.byte(300): it panics with int_to_byte out of range, so the branch is reachable through the public re-export. Rewrite the claim; the pub fn keeps a doc.

## `stdlib/random_secure.kai`

- **17-18** (P478-18, C4-false-comment): The modulo bias is stated as '1 part in 2^63' for any span well under 2^63. It depends on the span, roughly span/2^64.
  - Evidence: The default handler computes `draw % span` on a 64-bit draw (stage0/runtime.h, above kai_default_securerandom_bytes).
  - Defence: The bias of `draw % span` over 64 bits depends on span (up to about span/2^64), so a flat '1 part in 2^63' for any span well under 2^63 is wrong. This is security-facing doc; correct it.

## `stdlib/rational.kai`

- **6-7** (P478-2, C4-false-comment): The module doc says every constructor and operation routes through `make`. zero, one, from_int, from_big, neg and abs build the record directly.
  - Evidence: Lines 79-88, 109 and 112 construct `Rational { .. }` without make. The canonical form still holds, but the claim is false.
  - Defence: False: zero, one, from_int, from_big, neg and abs build the record directly. The canonical-form guarantee still holds; reword, do not delete.

- **140-140** (P478-1, C4-false-comment): The op_div doc tells users to use `checked_div` for the zero case. The function is named `div`.
  - Evidence: grep for checked_div in rational.kai matches only line 140; the checked quotient is `pub fn div` (line 152).
  - Defence: False doc. rational.kai has no checked_div (only hit is line 140); the checked form is pub fn div. Fix the text.

## `stdlib/regexp.kai`

- **7-9** (P478-4, C4-false-comment): The module doc lists only \d \w \s among class escapes and says any other escape is a compile error. \D, \W and \S are supported.
  - Evidence: regexp/syntax.kai rx_escape_class (lines 894-502 region of that file) returns negated classes for 'D', 'W' and 'S'; docs/stdlib-regex-design.md:19 lists them.
  - Defence: False: rx_escape_class returns classes for D, W and S, so these are not compile errors. Add them to the public module doc.

## `stdlib/regexp/engine.kai`

- **19-20** (P478-8, C4-false-comment): The header says the accept state is the last one allocated. That is false for alternation, star, optional and group.
  - Evidence: cs_open_star, cs_open_opt and the RxAlt and RxGroup arms call nb_fresh2 before visiting the children, so the outer accept has a lower id than the child states.
  - Defence: False for alt, star, opt and group: the outer pair is allocated by nb_fresh2 before the children are visited.

- **48-49** (P478-9, C4-false-comment): The NfaBuilder doc says num_groups makes the simulator allocate that many position slots. The simulator never reads num_groups.
  - Evidence: grep num_groups: only engine.kai (including nfa_show), tests/stdlib/regexp_test.kai and one example; regexp.kai has no use.
  - Defence: stdlib/regexp.kai never reads num_groups; a tree grep finds it only in engine.kai, tests and an example. Only the parenthetical about slot allocation is false.

## `stdlib/regexp/syntax.kai`

- **25-26** (P478-6, C4-false-comment): The RxAst doc says `.` desugars to an 'any char except newline' class. It parses to the RxAny variant.
  - Evidence: rx_parse_primary: `Some('.') -> rx_ok(rx_advance(st), RxAny)`; RxAny is a separate constructor of RxAst.
  - Defence: False: rx_parse_primary maps '.' to the RxAny variant, not to an RxClass.

- **61-65** (P478-7, C4-false-comment): The doc describing the parser result (`r`, `err_msg`) is attached to RxParseError instead of PRx, and no `err_msg` field exists.
  - Evidence: Line 66 `pub type RxParseError = { msg: String, pos: Int }`; line 69 `pub type PRx = { st, r, err }` has its own doc at line 68.
  - Defence: The doc describes PRx (and a nonexistent err_msg) but sits on RxParseError. RxParseError is pub and still needs a one-line #[doc], so replace it rather than delete.

## `stdlib/spawn.kai`

- **21-23** (P478-19, C4-false-comment): The select doc says it parks on the head fiber and returns the head's result. The threaded runtime races every candidate.
  - Evidence: stage2/runtime/mn_boot.h kai_default_spawn_select: 'Race. The selector links a node into EVERY candidate's select chain, so whichever terminates first wakes it'. Only the frozen stage0 runtime parks on the head.
  - Defence: False for the stage2 runtime: mn_boot.h links a waiter into every candidate, and examples/effects/issue_1539_select_races pins that. Only the frozen stage0 parks on the head.

## `stdlib/stream.kai`

- **24-24** (P478-20, C4-false-comment): The module surface lists the deprecated `fold` as the sink and omits the canonical `foldl`.
  - Evidence: foldl is defined at line 225; fold (line 238) is documented as a deprecated alias.
  - Defence: The surface lists the deprecated fold and omits foldl.

## `stdlib/string_builder.kai`

- **25-25** (P478-21, C4-false-comment): The module doc says kaikai has no record-update form.
  - Evidence: stdlib/regexp/engine.kai:66 uses `NfaBuilder { ...b, next_id: b.next_id + 1 }`.
  - Defence: Record update `{ ...b, f: v }` exists and engine.kai uses it. Drop only the parenthetical.

## `stdlib/text.kai`

- **34-70** (P478-25, C4-false-comment): The per-range labels in is_zero_width now sit on the line after their range, so each reads as describing the next one.
  - Evidence: '# combining diacritical marks' follows 0x0300-036F and precedes the Cyrillic range. git log shows they were trailing comments until the fmt commit e4b705070.
  - Defence: Labels are displaced to after their range; reproduced by running kai fmt on a small trailing-comment input. The labels are useful: move them above each term, do not delete.

- **77-111** (P478-26, C4-false-comment): The same displacement in is_wide: each block label follows its range instead of annotating it.
  - Evidence: Same pattern as is_zero_width, for example '# Hangul Jamo' after 0x1100-115F and before 0x2E80-2EFF.
  - Defence: Same fmt displacement in is_wide. Reposition the labels, do not delete them.

- **223-223** (P478-28, C2-history): The test name carries an issue number ('issue 745 acceptance cases').
  - Evidence: The repo CLAUDE.md bans issue numbers; rename to describe the cases.
  - Defence: The test name string appears nowhere else in the tree, so renaming is safe. The CLAUDE.md ban is worded for comments and docs, so this is a mild case.

## `stdlib/text/format_spec.kai`

- **63-64** (P478-29, C4-false-comment): The doc examples call `string.fixed`, which does not exist.
  - Evidence: No `pub fn fixed` in stdlib/core/string.kai; the public entries are format_spec.fixed and math.real to_fixed (stdlib/math/real.kai:135).
  - Defence: No string.fixed exists; the public entries are format_spec.fixed and real to_fixed.

## `stdlib/time.kai`

- **13-13** (P478-30, C4-false-comment): The WallTime doc says two WallTimes are subtractable into a Duration. No such operation exists.
  - Evidence: grep for walltime_sub, walltime_diff or `Sub for WallTime` in stdlib finds nothing.
  - Defence: No Sub impl or difference function for WallTime in stdlib.

- **81-81** (P478-31, C4-false-comment): The deadline_in doc shows `monotonic() < deadline`, but Instant has no Ord.
  - Evidence: Instant (line 28) has no derive and there is no impl Ord; the comparison is instant_lt (line 220). Not compile-checked.
  - Defence: Ran it: `time.monotonic() < d` fails with 'cannot order `Instant`: it has no `Ord` impl'. Use instant_lt in the example.

- **114-115** (P478-32, C4-false-comment): The doc says duration_to_nanos saturates on overflow. Int arithmetic wraps.
  - Evidence: Body is `d.secs * 1_000_000_000 + d.nanos`; stage0/runtime.h kai_op_mul multiplies through uint64_t, which wraps.
  - Defence: Ran it: duration_to_nanos(hours(3000000)) returns -7646744073709551616, so it wraps.

- **192-192** (P478-34, C4-false-comment): The instant_to_nanos doc says it saturates on overflow. It wraps.
  - Evidence: `t.secs * 1_000_000_000 + t.nanos` with wrapping Int arithmetic.
  - Defence: Same unchecked multiply-add as duration_to_nanos, which was observed wrapping.

## `stdlib/trace.kai`

- **42-48** (P478-37, C4-false-comment): The TracePrefix doc says handler-clause bodies cannot close over the enclosing fn's locals. They can, so the carrier effect and nested handler are an outdated workaround.
  - Evidence: stdlib/stream.kai clauses capture f (lines 158, 171), p (184) and n (201). TracePrefix is pub, so removing it changes the API.
  - Defence: The capture claim is false: a row-generic Trace handler whose clauses capture `prefix` compiled and printed '[trace] p: hi'. Fix the doc only; TracePrefix is pub, so removing the effect would be an API change needing its own decision.

## `tests/fmt_fixtures.sh`

- **169-202** (X-comments-history-133, C2-history): '#1849 regression' tags
  - Evidence: tags
  - Defence: #1849 tags; the trap description stays.

## `tests/fmt_help_scope.sh`

- **7-8** (X-comments-history-134, C2-history): '#670 filled..., #786 ratcheted it in' history
  - Evidence: tags
  - Defence: Narrative about which issues filled and ratcheted the formatter; what the test guards stays.

## `tests/namespace_matrix.sh`

- **35-36** (P485-6, C4-false-comment): The comment says the thin backlog is 'over a hundred rows'.
  - Evidence: tests/namespace_matrix_thin_baseline.txt is 72, and the gate fails if the thin count exceeds it.
  - Defence: Ran a scratch copy of the matrix: 72 thin cells, matching the baseline of 72. 'over a hundred' is false. Drop the number.

## `tests/qualified_op_test/neg_import/lib_test.kai`

- **3-3** (P486-2, C4-false-comment): The test name, copied from the other two packages, says the imported module's function has Actor and NetUnix in its row. This module has neither.
  - Evidence: neg_import/lib.kai declares effect Cell with State[Int] and 'run() : Int / Stdout'. expect.err is 'ambiguous op-name collision' and 'lib.kai:'.
  - Defence: neg_import/ contains no Actor or NetUnix apart from this test name, and qualified_op_test.sh never matches on the name. Rename it, no lines saved.

## `tests/sigharness.c`

- **1-35** (X-comments-history-136, C2-history): 'Issue #107' tag
  - Evidence: tag
  - Defence: Issue tag only.

## `tests/stdlib/core_text_properties_test.kai`

- **1-1** (P487-14, C2-history): The comment carries a compiler version stamp, 'kai 0.119 generates printable ASCII'. Reword it to state the present generator behaviour.
  - Evidence: The durable reason is that the Char/String generators yield printable ASCII, so Int lists are mapped through a palette. The version number is history.
  - Defence: Reword, keeping the invariant. The generator is still printable ASCII (stage0/runtime.h kai_arbitrary_char, 0x21-0x7E), but CLAUDE.md requires timeless comments and the version stamp is history.

## `tests/stdlib/fs_time_test.kai`

- **15-81** (P487-8, C4-false-comment): Section banners and test names refer to `to_rfc3339` and `parse_rfc3339`, which do not exist. The calls are rfc3339.format and rfc3339.parse.
  - Evidence: grep for to_rfc3339|parse_rfc3339 under stdlib returns nothing. The test bodies call rfc3339.format/parse (module date.rfc3339).
  - Defence: Fix by renaming. grep of stdlib, docs and tests finds to_rfc3339 and parse_rfc3339 only in these banners and test names; the calls are rfc3339.format and rfc3339.parse.

## `tests/stdlib/string_test.kai`

- **228-228** (P492-2, C2-history): The test name 'composes corrected character mappings' refers to an earlier fix. Drop the word 'corrected'.
  - Evidence: The block asserts the current to_lower_unicode and to_upper_unicode results. 'corrected' only has meaning relative to history.
  - Defence: git log -S shows the name arrived with d292fa0e5, 'correct Unicode casing', so 'corrected' is history. A grep found no reference to the test name elsewhere.

## `tools/audit-prelude-private-records.sh`

- **2-22** (X-comments-history-137, C2-history): Issue #648 tags
  - Evidence: tags
  - Defence: #648 tags; the 'Phase 1/2' step labels in the same script are live and stay.

## `tools/audit-prelude-private-types.sh`

- **2-26** (X-comments-history-138, C2-history): Issue #643 tags
  - Evidence: tags
  - Defence: #643 tags; live step labels stay.

## `tools/batch-isolation.sh`

- **2-16** (X-comments-history-149, C2-history): 1-3 tagged lines per script header; same class in bench-phases, compile-alloc-gate, corrective-pass-ratchet, evidence-frame-gate, native-selfhost-link, run-arena-c-fixture, run-mn-c-clang-soundness, run-mn-determinism, run-mn-native-soundness, run-mn-stress, symbolize-rc-trace (all tools/*.sh)
  - Evidence: ranges per file in tagged_comments.txt
  - Defence: Issue tags in script headers; generic 'when a lane wins' wording in ratchet scripts should stay.

## `tools/bench-binserialize-roundtrip.kai`

- **1-32** (X-comments-history-139, C2-history): #489 / PR #487 tags
  - Evidence: 6 tagged lines
  - Defence: Issue/PR tags; harness description stays.

## `tools/binserialize-budget.txt`

- **1-20** (X-comments-history-140, C2-history): #489 history in budget header
  - Evidence: 5 tagged lines
  - Defence: Issue/PR tags; the budget rationale stays.

## `tools/core-homonym-gate.sh`

- **4-4** (P496-5, C4-false-comment): The header says 'Three programs check that' and then lists four: decls, lists, locals and arity.
  - Evidence: Lines 8-19 list four; lines 153 and 188 iterate over gen_decls/lists/locals/arity.
  - Defence: The header says three programs and lists four (decls, lists, locals, arity). Reword.

## `tools/coverage-probe.sh`

- **64-67** (P496-14, C4-false-comment): The slugify comment says any significant word of the heading counts; only the longest word is matched. The header and the failure text also name only examples/effects/, while four directories are searched.
  - Evidence: Line 113 `sort -nr | head -1` picks one word. Line 121 globs effects, holes, sugars and stdlib. Lines 4 and 152 name examples/effects/ only.
  - Defence: The comment says any significant word counts, but line 113 keeps one. The header and failure text name only examples/effects/ while four directories are searched. Reword.

## `tools/decl-symid-survives-gate.sh`

- **36-58** (P496-3, C4-false-comment): The comment says the identity slot is the last argument, and the printed fix example puts `fsym` last. In the current AST the identity is the second argument (DFn's FnId, DConst's SymId); DFn's last slot is the module origin.
  - Evidence: stage2/compiler/ast_decl.kai: `DFn(Bool, FnId, ..., Option[String])`, `DConst(Bool, SymId, TypeExpr, Expr, Option[String], Int, Int, Int, Int)`. parse_fns.kai:197-210 passes fnid_decl(name) second and None last. The regex itself still matches `DFn(p, fnid_none(), ...)`, but not `DFn(p, fnid_decl(sym_none()), ...)` (tried both).
  - Defence: Comment and fix example are false (rewrite). parse_fns.kai passes the identity second in DFn and the last slot is the module origin. The regex does match a second-argument fnid_none(), but not fnid_decl(sym_none()).

## `tools/fixture-dir.sh`

- **46-48** (P497-1, C4-false-comment): The header says native 'supports no marks', but `threads=` is honoured on native and `target=` is silently ignored there; only `test` and `no-stdlib` are rejected.
  - Evidence: Lines 112-113 export KAI_THREADS for either backend. Line 134 rejects only test and no-stdlib. The native compile() on line 137 does not use $tflag.
  - Defence: Comment is false: threads= is exported for both backends, only test and no-stdlib are rejected on native, and target= is ignored. Reword or reject target.

## `tools/gen-runtime-bc.sh`

- **70-73** (P498-3, C4-false-comment): The comment says the bitcode is a pure function of 'these two inputs' used as the staleness key. The hash also covers stage2/llvm/*.h, this script and the clang identity.
  - Evidence: Lines 91-93 in input_hash().
  - Defence: input_hash also covers stage2/llvm/*.h, this script, the clang path and its major. 'These two inputs' is stale. Reword.

## `tools/independence-oracle.sh`

- **1-17** (P498-10, C2-history): Header carries an issue number (#962) and lane plan labels, which the repo rules ban in comments. Rewrite in place.
  - Evidence: Line 3 '(#962's soundness gate)'; lines 16-17 'Lane 1', 'Lane 2'.
  - Defence: '#962' on line 3 is a banned issue number. 'Lane 1/2' are not work-lane labels: they name the oracle's own cases (examples/oracle/lane1, run_lane lane1) and stay.

- **2-29** (X-comments-history-141, C2-history): '#962' tags
  - Evidence: tags; its Lane 1/2 case names are excluded
  - Defence: #962 tags only; lane1/lane2 are real case names used by run_lane and stay.

- **84-89** (P498-11, C4-false-comment): The message says 'SKIP' and 'not a contamination signal', but the branch sets fail=1 and the oracle reports that a user file contaminated core's typecheck.
  - Evidence: Line 85 prints 'oracle SKIP', line 88 sets fail=1, and line 115 prints 'independence-oracle FAILED — a user file contaminated core's typecheck'.
  - Defence: The branch prints SKIP and 'not a contamination signal' but sets fail=1, and the final line says core was contaminated. Failing is right; the wording is wrong. grep found no consumer of 'oracle SKIP'.

## `tools/kai-lsp/main.kai`

- **6-324** (X-comments-history-142, C2-history): 'Issue #447', 'Surface in this lane'
  - Evidence: 2 blocks
  - Defence: Issue tags and 'in this lane'; the supported-surface list stays.

- **188-192** (P499-3, C4-false-comment): The comment says \uXXXX escapes are limited to control characters and surrogate pairs that would be rejected anyway, and that the caller passes them through.
  - Evidence: JSON clients may escape any code point as \uXXXX. Line 176 appends only 'u', so the four hex digits are then copied as text. Nothing rejects anything.
  - Defence: False, confirmed by running the LSP with a fake kaic2: text containing \u00e9\u003c reached the compiler as 'u00e9u003c'. Nothing rejects it. Rewrite the comment or fix the decoder.

- **561-566** (P499-8, C4-false-comment): The brace-matcher comment says it returns the index of the closing brace and that kaic2 never embeds '{' inside string values.
  - Evidence: brace_loop (570-585) tests i >= n before depth == 0, so it returns one past the brace, or -1 when the brace is the last byte. Parser diagnostics contain '{', for example 'expected `{` for ... body' (stage2/compiler/parse_stmt.kai:720).
  - Defence: The comment is false: brace_loop returns one past the brace, and compiler messages do contain braces (running the LSP shows a swallowed second diagnostic). Callers currently tolerate the off-by-one, so correct the comment together with a fix.

- **606-609** (P499-10, C4-false-comment): The tempfile comment describes a session counter threaded by the caller and says collisions are impossible.
  - Evidence: tempfile_path only concatenates '/tmp/kai-lsp-' + tag + '.kai'. There is no counter or pid. The tags 'diags-src' and 'holes-src' are constants shared by every session.
  - Defence: No counter exists and tags such as diags-src are constants, so the 'unique' and 'collisions impossible' claims are false. Replace with a truthful line or fix the names.

## `tools/kai-pkg/main.kai`

- **7-1164** (X-comments-history-143, C2-history): 8 blocks with #405/#418-#421 tags
  - Evidence: tagged list
  - Defence: Issue tags on real invariants; strip tags only.

- **8-1163** (P499-31, C2-history): Comments cite issue numbers throughout; keep the reasons and drop the ids.
  - Evidence: Lines 8 (#405), 26 (#421), 106 (#420), 207 (#419), 577 (#421), 1016 (#421), 1062 (#420), 1159 (#420), 1163 (#418). The repo CLAUDE.md bans issue numbers in comments.
  - Defence: grep confirms issue numbers in comments, which the repo CLAUDE.md bans. Keep the reasons and drop the ids. The '#405' inside the usage() string is user output, not a comment.

## `tools/kai/cli_blocks.kai`

- **369-374** (P502-3, C4-false-comment): The docs say only unreachable `*_test.kai` files get runners (also lines 4-6 and 399). `discovered` also builds runners for imported modules and for every `_test.kai`, reachable or not.
  - Evidence: cli_blocks.kai:354-355: `ends_with(rel, "_test.kai") or (imported |> contains(rel))` yields module_runner. The module doc at lines 8-11 says every file declaring blocks is the root of a runner.
  - Defence: Could not defend it. discovered() builds a runner for every _test.kai and every imported non-entry module that has blocks, with no reachability filter. The module doc lines 8-11 says this, while lines 4-6 and 369-374 say only unreachable *_test.kai. Reword, do not delete (required #[doc]).

## `tools/kai/cli_budget.c`

- **29-29** (P502-4, C4-false-comment): Comment says `jobserver()` returns the read and write ends, or -1. It returns 1 or 0 and stores the ends in the globals jr and jw.
  - Evidence: cli_budget.c:31 `return jr >= 0;`, lines 36/47/54 return 0 or 1.
  - Defence: False: jobserver() returns 0 or 1 and leaves the fds in jr/jw. Fix the wording.

## `tools/kai/cli_build_help.kai`

- **22-22** (P503-3, C2-history): User help narrates history: "legacy file mode (unchanged from earlier versions)".
  - Evidence: The text should only say it is file mode.
  - Defence: '(unchanged from earlier versions)' is history. No test or script matches the string; only build help and cli_usage mention 'legacy file mode'.

- **44-45** (P503-2, C4-false-comment): Help says the default -o is the input basename without .kai. Inside a package the binary is named after the package and placed in the package directory.
  - Evidence: cli_build.kai:166-172 `default_out`: `cli_manifest.package_name(manifest) ?? stem`, prefixed with the manifest dir.
  - Defence: default_out uses the package name and package dir when a kai.toml is found, so the help is incomplete. It is user-facing help, so reword it. grep found no test pinning this text.

## `tools/kai/cli_docjson.kai`

- **4-6** (P504-9, C2-history): Module doc ends with "so a dump reads the same way it always has".
  - Evidence: The clause refers to a former implementation. The durable fact is that the stream is scanned, not parsed.
  - Defence: 'reads the same way it always has' is history. Keep the scanned-not-parsed statement.

## `tools/kai/cli_manifest.kai`

- **48-48** (P505-14, C4-false-comment): The comment says scan_package reads the root table, but it does so only within the first 30 lines.
  - Evidence: Callers pass in_root=false and `root = in_root and ...` stays false until a `[package]` line, so a root-table key is accepted only by the `nr <= 30` path (lines 53-58).
  - Defence: The comment is inaccurate. All callers pass in_root=false, and `root` can only become true after a [package] line, so root-table keys are read only within the first 30 lines. Fix the comment (or the code, see B15) rather than delete it.

## `tools/kai/cli_pkg_help.kai`

- **91-91** (P508-17, C4-false-comment): The kai add help says the cache is $KAIKAI_CACHE or ~/.cache/kai/pkg/. On macOS, and with XDG_CACHE_HOME set, it is elsewhere.
  - Evidence: cli_caches.kai:18-24 uses $XDG_CACHE_HOME/kai, else ~/Library/Caches/kai on Darwin. docs/packages.md:576 documents the macOS path.
  - Defence: The help string is false on macOS and with XDG_CACHE_HOME set (cli_caches.base). Ran `kai add --help` with XDG unset on Darwin and it prints ~/.cache/kai/pkg/. It needs a text fix, not deletion. No test asserts the string.

## `tools/kai/cli_test_help.kai`

- **73-73** (P511-5, C4-false-comment): The `kai test --help` example names demos/poker/poker.kai, which does not exist.
  - Evidence: demos/poker/ contains only main.kai and main.out.expected.
  - Defence: Searched the whole tree: demos/poker/poker.kai appears only in this help line; the directory has main.kai. Fix the path.

- **141-142** (P511-6, C4-false-comment): `kai check --help` names KAI_CHECK_ITERS beside a default as if it were a knob, but it is a compile-time #define with no getenv.
  - Evidence: stage0/runtime.h:7361 and stage2/runtime/harness_extra.h:189 `#define KAI_CHECK_ITERS 100`; runtime_llvm.c:2602 loops on the macro. The neighbouring bench knobs are real env vars.
  - Defence: KAI_CHECK_ITERS is a bare #define 100 with no #ifndef in stage0/ or stage2/runtime, and no getenv. '(default 100)' presents it as tunable when not even -D can change it.

## `tools/kai/cli_tool_help.kai`

- **12-13** (P511-7, C4-false-comment): `kai lint --help` says kai lint always exits 0.
  - Evidence: tools/kai/cli_runners.kai:238 documents that any status but 0 is a front-end failure; lint_spec also dies on a missing input.
  - Defence: lint_spec dies on a missing input, and the lint_verb doc says a non-zero status is a front-end failure. 'Always exits 0' is wrong; only warnings leave it at 0.

- **129-135** (P511-8, C4-false-comment): `kai migrate --help` says --to defaults to the successor of --from; it always defaults to orongo.
  - Evidence: cli_migrate.kai:98 `target_edition` returns "orongo" when --to is empty. KNOWN_EDITIONS is tongariki, hanga-roa, orongo, so tongariki's successor is hanga-roa.
  - Defence: target_edition returns "orongo" whenever --to is empty, while KNOWN_EDITIONS puts hanga-roa after tongariki.

- **210-216** (P505-19, C4-false-comment): `kai mutate --help` lists six operators and omits `return`.
  - Evidence: cli_mutate.kai:20 OPERATORS includes "return", and docs/info/mutate.md:72 documents it.
  - Defence: The help text is stale: OPERATORS includes "return", the compiler emits return sites (my --list run showed one) and docs/info/mutate.md documents it. No test goldens this text. The fix adds a line.

## `tools/kai/cli_usage.kai`

- **83-84** (P511-9, C4-false-comment): Help describes CFLAGS as extra flags passed to CC, but it replaces the default flags.
  - Evidence: cli_toolchain.kai:129 `env_or("CFLAGS", default_cflags())`: setting CFLAGS drops -std=c99, the -Wno flags and the -O level.
  - Defence: env_or("CFLAGS", default_cflags()) replaces the defaults, including the -O level. The KAI_C_OPT help itself says 'when CFLAGS is unset'.

- **130-134** (P511-10, C4-false-comment): Environment help says paths are detected from the script's location and that dev includes come from stage0/.
  - Evidence: `kai` is a compiled binary (tools/kai/Makefile). cli_toolchain.kai:119-122 uses stage0 for `inc` and stage2 for `inc_c`, and KAI_INCLUDE overrides both.
  - Defence: kai is a compiled binary that locates its root from the executable path, not a script. In dev, the C include dir is stage2/ (stage2/runtime.h exists) and inc is stage0/.

## `tools/kaic-boot.sh`

- **5-8** (P514-6, C4-false-comment): The command list in the header (and the final usage string) omits the compat-flags subcommand, which the dispatcher accepts and stage2/Makefile calls.
  - Evidence: Line 422 handles compat-flags; stage2/Makefile:260 and :290 call $(BOOT_SH) compat-flags.
  - Defence: Confirmed: the header list (5-8) and the final usage string omit compat-flags, which line 422 dispatches and stage2/Makefile calls. Moot if P514-5 is applied.

## `tools/km-new-files-gate.sh`

- **15-16** (P514-9, C4-false-comment): Says kimun is pinned by 'the tier0 workflow'. The pin lives in .github/workflows/tier1.yml, as line 22 of the same file says, in the job that runs the source-only audits.
  - Evidence: tier1.yml:468-482 holds the kimun-0.53.0 cache and install steps; there is no tier0 workflow file.
  - Defence: No tier0 workflow exists in .github/workflows; line 22 and tier1.yml hold the pin.

## `tools/lib/corpus.sh`

- **4-7** (P514-10, C4-false-comment): Says two gates walk the corpus. Three scripts call kai_corpus_entry_points.
  - Evidence: Callers: run-mn-corpus-determinism.sh, test-backend-parity.sh and prune-differential.sh.
  - Defence: Three scripts call kai_corpus_entry_points: backend parity, M:N determinism, and prune-differential (wired in Makefile as test-prune-differential/prune-differential). The count is stale; keep the reason for a single shared walk.

## `tools/mn-debug.sh`

- **30-30** (P515-1, C2-history): 'The repro: the F2 I/O+CPU fixture' uses a plan label that means nothing to a later reader.
  - Evidence: No F2 is defined in the script; REPRO is examples/effects/mn_reactor_io_cpu_mix.kai.
  - Defence: F2 is a phase label from docs/mn-scheduler-design.md (multi-scheduler reactor), not defined in the script; the repo bans plan narrative in comments. Reword only.

## `tools/native-selfhost-link.sh`

- **6-6** (P516-4, C2-history): Comment carries an issue number ('Since the #1234 hot/owner split'). State the leaf-only property directly.
  - Evidence: The repo's CLAUDE.md bans issue numbers in comments.
  - Defence: Issue number in a comment; the leaf-only property is stated right after and stands alone.

- **43-43** (P516-3, C4-false-comment): Says the shim TU carries 'ONLY the 88 libLLVM prims'. It defines well over 100 kaix_core_ forwarders. Drop the number.
  - Evidence: grep -c kaix_core_ stage2/runtime_llvm_native_shim.c gives 117 lines, about 116 of them definitions.
  - Defence: 116 kaix_core_ definitions against '88'. All but two are llvm/ctx/di, and those two are also native prims, so only the number is wrong.

## `tools/parity-preserve-native.sh`

- **36-37** (P517-9, C4-false-comment): The comment says llvm-config is resolved 'the same way stage2/Makefile does', including brew --prefix llvm. The Makefile does not do that.
  - Evidence: stage2/Makefile resolves only `command -v $(LLVM_CONFIG)`. brew --prefix there is used for -L on zstd, and in the error text.
  - Defence: False comment: stage2/Makefile:88-90 resolves only 'command -v $(LLVM_CONFIG)'. 'brew --prefix llvm' appears there only in an error message and for library paths. Reword, do not delete the function.

## `tools/progen-diff.sh`

- **6-6** (P517-16, C4-false-comment): The header says stdout and exit code are compared, but stderr is merged into the compared output.
  - Evidence: Lines 92-93 run both binaries with > c.out 2>&1 and > native.out 2>&1.
  - Defence: Lines 92-93 merge stderr into the compared files, while the header says stdout. A one-word fix.

## `tools/progen/model.kai`

- **37-38** (P517-17, C4-false-comment): The doc says the global constants are among local_names, so a binding can shadow them. The list has k0 and k1, while the globals are K0 and K1, so no generated binding ever shadows a global.
  - Evidence: program.kai:69 and :81 declare K0 and K1. local_names() is [..., "k0", "k1", ...].
  - Defence: The record-fields half is true (x, y, z, w in decls.kai). The globals half is false: program.kai declares K0 and K1, while local_names has k0 and k1. The #[doc] must stay; only its text needs correcting (or the names).

## `tools/prune-combos.sh`

- **4-5** (P520-5, C2-history): Comment narrates that the corpus lacked this shape when pruning bugs hid.
  - Evidence: 'a pair puts two routes in one compile, the shape the corpus lacked when pruning bugs hid.' Only the first half describes current behaviour.
  - Defence: Only the clause about the corpus lacking the shape is history. 'A pair puts two routes in one compile' must stay, so the net line change is about zero.

## `tools/rc-selfhost-detector.sh`

- **4-6** (P520-9, C2-history): The header frames the tool around 'the RC bugs that block native self-host', a past project state. Lines 30-33 also use the plan label 'P2'.
  - Evidence: '# The RC bugs that block native self-host are SILENT under the normal build'; '# libm and leaves the runtime uninstrumented' follows 'the P2 self-contained object'.
  - Defence: 'Block native self-host' is past project state, and 'P2' is a plan-phase label (docs/native-codegen-perf-plan.md, also used in stage2/Makefile). The two reasons why the bugs are silent must stay, so this is a rewording.

## `tools/run-mn-c-clang-soundness.sh`

- **99-100** (P520-13, C2-history): Comment cites issue numbers (#1238, #748); so does the SKIP message at line 54.
  - Evidence: '# Both `bin/kai` C link shapes — single-TU program object (#1238) and the modular one (#748)'.
  - Defence: The comment cites #1238 and #748, and the SKIP message at line 54 cites #1238. The names of the link shapes are the durable content. Note that the comment's claim about the single-TU shape is also wrong (P520-B3).

## `tools/symbolize-rc-trace.sh`

- **2-2** (P523-11, C2-history): The header line carries an issue number (`issue #296`).
  - Evidence: The repo rules ban issue numbers in comments.
  - Defence: Issue number in the header comment, banned by the repo rules. The file path is used by publish.sh and release.yml but the comment text is not.

## `tools/symid-census/gate.py`

- **8-9** (P523-8, C4-false-comment): The docstring says the two small ledgers are tab-separated files beside gate.py. All four fact ledgers are directories under tools/baselines; only pending-written.txt is a file beside it.
  - Evidence: ENTRY_KEYS at line 63 lists symid-dual-slots, symid-written-readers, symid-allow and symid-written-mints; the file fallback in ledger() is used only for pending-written.txt (line 92).
  - Defence: All four listed facts are in ENTRY_KEYS as directories under tools/baselines. The only file beside gate.py read by ledger() is pending-written.txt, which is not one of the four.

## `tools/test-backend-parity.sh`

- **459-467** (X-comments-history-147, C2-history): 'Lane 1.5', 'lanes can only move the count DOWN'
  - Evidence: 3 tagged lines
  - Defence: 'Lane 1.5' label; the ratchet rule stays.

## `tools/test-doc.sh`

- **2-106** (X-comments-history-145, C2-history): #807/#774/#976/#1425 tags
  - Evidence: 4 blocks
  - Defence: Issue tags; each case description stays.

- **6-102** (P526-8, C2-history): Comments cite issue numbers and describe past regressions (#807 at lines 6 and 34, #1425 at 12 and 14, #774 at 69, #976 at 102).
  - Evidence: The repo CLAUDE.md bans issue numbers and narrative in comments. The present-tense reasons beside them can stay.
  - Defence: The issue numbers at the cited lines violate the repo comment rule. Strip the references and keep the present-tense reasons beside them.

## `tools/test-effects-goldens.sh`

- **147-148** (P526-5, C2-history): Comment justifies cmp by the history of the gate ('the byte that motivated this gate').
  - Evidence: The durable reason is that a trailing-newline difference must fail; rewrite it in the present tense.
  - Defence: Reword, do not delete: the invariant (cmp because a trailing-newline difference must fail) is worth keeping. Only the 'byte that motivated this gate' history goes.

## `tools/test-info.sh`

- **87-88** (P526-2, C4-false-comment): Comment says `tuple` lives only in syntax's body.
  - Evidence: `grep -ilw tuple docs/info/*.md` lists ffi, idiomatic, lint, match, protocols, syntax and vec.
  - Defence: `git grep -ilw tuple docs/info` matches seven pages, so 'only in syntax' is false. Reword rather than delete: the note that a body search must surface syntax still explains the assertion.

## `tools/test-job-budget.sh`

- **5-8** (P526-9, C4-false-comment): The header enumerates three cases; the script runs four. The fifo-jobserver case, with its own limit of 5 and token-return check, is missing.
  - Evidence: Lines 76-99 run four `check` calls and a token count; the header lists only (1) to (3).
  - Defence: The header lists three cases; the script has four check calls, the fifo jobserver one with limit 5 and a token-return check. Add the case; keep the header.

## `tools/test-kai-cli.sh`

- **36-36** (P526-13, C4-false-comment): The function comment names `status`, but the function is status_of.
  - Evidence: Line 36 '# status <command...>' sits above `status_of()` at line 37.
  - Defence: The comment says `status`, the function is status_of. Rename it in the comment.

- **393-393** (P526-11, C4-false-comment): Comment says greet.kai has 7 sites and helper.kai 2. They have 8 and 3, so `--limit 8` stops exactly at greet.kai's last site and never lists a helper.kai site.
  - Evidence: Line 379 of the same file asserts 'no site 99 (the file has 8)'. Running the installed kai 0.210.2 `mutate --list` on a scratch copy of these two sources gives 8 sites for greet.kai and 3 for helper.kai. A limit of 9 or 10 would exercise the cap crossing modules.
  - Defence: The installed kai 0.210.2 on a scratch copy lists 8 sites for greet.kai and 3 for helper.kai, so the comment's 7 and 2 are wrong. Fix the numbers. The test still discriminates: a per-module cap of 8 would print 11 lines and fail. It just never cuts inside helper.kai.

## `tools/test-native-parity.sh`

- **2-31** (X-comments-history-148, C2-history): 'KIR Lane 1.2', 'Lane 1 (PR #780) validated by hand'
  - Evidence: also test-native-selfhost-gate.sh:2-24 'Milestone status (issue #1021)'
  - Defence: Lane/PR and milestone-status tags; the reason the gate exists stays.

## `tools/test-negative.sh`

- **2-56** (X-comments-history-150, C2-history): '#511' tags; same class in test-cli-flags, test-doc-blocks, test-p2-status, test-release-platforms, test-stdlib-modules, test-upgrade-resolver (tools/*.sh)
  - Evidence: ranges per file in tagged_comments.txt
  - Defence: Issue tags; test-doc-blocks 'lane retros' names an excluded file class and stays.

## `tools/test-packages.sh`

- **2-350** (X-comments-history-146, C2-history): 6 tagged blocks ('decided 2026-05-27', #565/#567/#512)
  - Evidence: tagged list
  - Defence: Issue tags and a decision date; the regression descriptions stay.
