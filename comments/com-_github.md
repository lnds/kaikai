# com: .github

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `.github/workflows/daily.yml`

### 134-136  net 1, risk low, history-comment
- **Claim** (P265-7, C2-history, 134-136): Comment narrates a dated past failure.
  - Evidence: Lines 135-136: 'which is exactly what silently broke the 2026-06-16 failure run'. The durable fact is that --label only attaches an existing label.
  - Defence: Only the dated anecdote goes. The fact that `--label` needs an existing label explains the `gh label create` and must stay.
- **Second judge** (remove, net 1, risk low): Keep that --label requires an existing label; drop the dated failure.

### 153-155  net 2, risk low, false-comment
- **Claim** (P265-8, C4-false-comment, 153-155): The failure-issue body quotes CLAUDE.md with a sentence that CLAUDE.md does not contain.
  - Evidence: grep for 'jam velocity' and 'daily.*lane' over CLAUDE.md and docs/*.md finds no such sentence. CLAUDE.md:100 only says failures are diagnostics, not blockers.
  - Defence: grep over CLAUDE.md and docs finds no such sentence. CLAUDE.md:100 only says failures are diagnostics, not blockers, and testing-tiers.md:627 has a different wording. Keep the first sentence of the issue body and drop the attributed quote.
- **Second judge** (remove, net 2, risk low): Issue-body text rather than a comment: the quoted sentence is not in CLAUDE.md. Keep 'diagnostics, not blockers'.

## `.github/workflows/main-cache-prune.yml`

### 4-9  net 1, risk low, false-comment
- **Claim** (P265-15, C4-false-comment, 4-9): Rationale cites a weekly cache warmer and a release that boots libLLVM from the cache. Neither exists.
  - Evidence: grep for 'warmer' finds only this comment. No actions/cache step stores libLLVM, and release.yml fetches it as a release asset (scripts/llvm-prebuilt.sh fetch).
  - Defence: The only mention of a warmer in the tree is this comment; its workflow went away when libLLVM became a release asset (6992ee714). The rationale about the 10 GB ceiling and the cost-ab chain exception must stay.
- **Second judge** (remove, net 1, risk low): No weekly warmer exists and release fetches a prebuilt libLLVM. Keep the reasons for pruning and for retaining the newest chains.

## `.github/workflows/release.yml`

### 467-473  net 1, risk low, history-comment
- **Claim** (P265-21, C2-history, 467-473): Outage narration in the persist-credentials comment.
  - Evidence: Lines 472-473: 'broke this job for 8 consecutive releases (v0.63.0 → v0.68.1)'. The extraheader-overrides-PAT reason must stay.
  - Defence: Only the 'broke this job for 8 releases' clause is history. The extraheader-overrides-PAT explanation is a real trap and stays.
- **Second judge** (remove, net 2, risk low): Keep the persist-credentials/extraheader 403 trap; drop the release-outage clause.

### 514-521  net 1, risk low, history-comment
- **Claim** (P265-22, C2-history, 514-521): Outage narration in the workflow-strip comment.
  - Evidence: Lines 520-521: '(broke v0.74.x → v0.79.x consecutively before this strip landed)'. The missing workflow PAT scope is the durable reason.
  - Defence: Only the parenthetical about v0.74.x to v0.79.x goes. The missing workflow PAT scope is the durable reason.
- **Claim** (X-comments-history-127, C2-history, 517-521): 'internal-lane-report reference'; 521 'before this strip landed'
  - Evidence: history
  - Defence: 492-493 describes what the sed step does and stays; only the 'broke v0.74-v0.79' history at 519-521 goes.
- **Second judge** (remove, net 2, risk low): Keep the reason (the PAT lacks workflow scope); drop the version-range outage.

### 531-540  net 3, risk low, history-comment
- **Claim** (P265-23, C2-history, 531-540): Orphan-snapshot comment narrates a past manual recovery and names only the darwin-arm64 tarball as the release artifact.
  - Evidence: Lines 535-536 'This matches what the integrator did by hand to recover from the 8-release outage at v0.68.1'. Line 538 says darwin-arm64, but the matrix ships darwin-arm64, linux-x86_64 and linux-aarch64.
  - Defence: The manual-recovery sentence is history, and 'darwin-arm64 tarball' is wrong for a three-platform matrix. Keep that the mirror is history-free by design, with main and the tag on one commit.
- **Second judge** (remove, net 3, risk low): Keep the history-free single-commit invariant; drop the manual recovery story and the single-tarball mention.

## `.github/workflows/tier1-macos-mn.yml`

### 72-77  net 1, risk low, false-comment
- **Claim** (P265-26, C4-false-comment, 72-77): Timeout and run-timeout comments say the ceiling covers the worst case of 3 fixtures x N in {4,8} x repeats. The script is far larger.
  - Evidence: tools/run-mn-determinism.sh lists 17 to 18 fixtures, two ARMS, N in default/4/8 (line 184) and 3 repeats, and keeps going after a hang (line 193). At 30 s per hang the worst case is far above 40 minutes.
  - Defence: run-mn-determinism.sh lists 18 fixtures, 2 arms, N in default/4/8 and 3 or 10 repeats, and keeps going after a hang, so 40 minutes does not cover the worst case. Keep a short note that MN_RUN_TIMEOUT bounds each wedged run.
- **Second judge** (remove, net 1, risk low): The harness lists many more than 3 fixtures (N also includes default), so the worst-case claim is wrong. Keep that timeout covers bootstrap and MN_RUN_TIMEOUT bounds a wedged run.

## `.github/workflows/tier1-mn-corpus.yml`

### 5-10  net 3, risk low, history-comment
- **Claim** (P265-27, C2-history, 5-10): Header narrates the old KAI_THREADS=1 default and the ship decision, and gives a stale fixture count (~9).
  - Evidence: Lines 7-10 'while the KAI_THREADS default was 1... raising it was blocked'. tools/run-mn-determinism.sh now lists about 17 fixtures.
  - Defence: The past KAI_THREADS=1 default is history and '~9' is stale against 18. Keep the durable point: ordinary programs must print the same at N=4 as at N=1.
- **Second judge** (remove, net 3, risk low): Condense to the question the gate asks (ordinary programs, N=1 vs N>1); drop the default-change story and stale count.

### 23-26  net 0, risk low, history-comment
- **Claim** (P265-28, C2-history, 23-26): Says the sweep is not in `make daily` because that target overran its budget once.
  - Evidence: Line 26: 'that target has a 30-min budget it has already overrun once'.
  - Defence: Only 'already overrun once' is history. Keep that the deep sweep does not fit a PR and is kept out of `make daily` for time.
- **Second judge** (remove, net 0, risk low): Keep the 30-min budget reason; drop 'already overrun once'.

## `.github/workflows/tier1-native.yml`

### 3-12  net 2, risk low, history-comment
- **Claim** (P268-12, C2-history, 3-12): The header narrates plan labels ('KIR Lane 1.2', 'since the Lane 1.5 flip'). State only that native is the default backend and what the workflow gates.
  - Evidence: Lines 3-4 and 10-11 name lanes of docs/kir-design.md's plan. CLAUDE.md bans lane names in comments.
  - Defence: CLAUDE.md bans lane names in comments, and 'KIR Lane 1.2' and 'Lane 1.5 flip' are lane names. Keep the facts that native is the default backend, the gate is always on, and the pointer to docs/kir-design.md section 7.2.
- **Second judge** (remove, net 2, risk low): Drop KIR lane labels; keep that native is the default, hence an always-on gate.

### 14-23  net 6, risk low, bloated-comment
- **Claim** (P268-14, C4-false-comment, 14-23): The structure summary describes the native self-host gate as 'a fourth parallel consumer' beside three shards and omits most consumers. Condense to what build-native publishes and who consumes it.
  - Evidence: The artifact is downloaded by native-selfhost-gate, native-fixtures, native-parity (3), native-shard-1 (2), 1b, 2, native-rc-leak-gate, mn-corpus, rc-detector, pkg-cost-ab and native-wasm.
  - Defence: The summary omits most consumers of the artifact and calls the self-host gate 'a fourth' consumer. The reason for keeping that gate outside build-native is repeated above the native-selfhost-gate job. Keep the pointer to docs/ci-time-analysis.md.
- **Second judge** (remove, net 6, risk low): The structure essay restates the jobs and omits consumers; keep that build-native publishes a shared artifact and shards are disjoint.

## `.github/workflows/tier1.yml`

### 1065-1068  net 4, risk low, false-comment
- **Claim** (P271-34, C4-false-comment, 1065-1068): Comment says cost-ab 'informs, never blocks', but the step is declared required and fails. The block is also misplaced above cost-ab-base and duplicated by lines 1069-1071.
  - Evidence: Line 1204 says 'Required: ... up by more than 1% fails the PR' and line 1224 is `exit $rc`; the posted comment says the same.
  - Defence: docs/build-system.md:312 calls cost-ab a required job and the step says it fails the PR, so 'informs, never blocks' is false. The block also sits above cost-ab-base and repeats lines 1069-1071. A one-line note that it is outside the aggregator's needs is worth keeping.
- **Claim** (X-gates-ci-4, C4-false-comment, 1065-1068): This orphaned comment block describes cost-ab but sits above cost-ab-base, which has its own comment. It says the job 'informs, never blocks', but cost-ab fails the PR and is documented as a required check.
  - Evidence: The step comment at line 1204 says 'Required: ... fails the PR', and the script ends with `exit $rc`. CLAUDE.md:95 and docs/build-system.md:312 list cost-ab as required.
  - Defence: 'informs, never blocks' is false: the job ends with exit $rc, and CLAUDE.md and docs/build-system.md list cost-ab as required. The rest (base from the bootstrap cache) is repeated in the next comment block. Only 'not in the aggregator's needs' is true.
- **Second judge** (remove, net 4, risk low): cost-ab is a required check, so 'never blocks' is false; 1069-1071 already documents cost-ab-base.
