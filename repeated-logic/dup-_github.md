# dup: .github

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `.github/workflows/main-cache-prune.yml`

### 44-53  net 3, risk low, duplicate-logic
- **Claim** (P265-16, X1-duplicate, 44-53): Three case arms have the identical body `echo "${1%-*}"`, and the comment about ordering the longer prefixes first has no effect.
  - Evidence: Lines 48-50 all echo ${1%-*}, and kaic2-c-* already matches kaic2-c-obj-*. One pattern list is equivalent. Ordering matters only in the `limit` case at line 63.
  - Defence: All three arms echo ${1%-*}, and kaic2-c-* and kaic2-native-* already match the -obj- keys, so one pattern list is equivalent and the ordering comment has no effect. The `limit` case below does depend on order and must stay as is.
- **Claim** (X-gates-ci-10, A1-speculative, 44-52): family() has three case arms with the identical body `echo "${1%-*}"`, plus a comment saying their order matters. One arm `cmodular-selfhost-*|kaic2-c-*|kaic2-native-*` is enough.
  - Evidence: Lines 48-50 have identical bodies, and kaic2-c-* already matches kaic2-c-obj-*, so order changes nothing inside family(). The per-family limit is decided by the separate case below.
  - Defence: The three arms have identical bodies and their globs give the same output in any order. The ordering that matters is in the separate limit case. A single arm with the same three patterns behaves the same. The ordering comment is misleading for family().
- **Second judge** (remove, net 3, risk low): All three arms run echo "${1%-*}", and kaic2-c-*/kaic2-native-* already match the obj keys. The keep limit is chosen by a separate case, so one arm does the same and the ordering sentence in the comment goes.

## `.github/workflows/release.yml`

### 64-464  net 36, risk medium, duplicate-logic
- **Claim** (P265-20, X1-duplicate, 64-464): The 'Resolve tag' step is copied five times. A workflow-level env such as TAG: ${{ inputs.tag || github.ref_name }} replaces all of them.
  - Evidence: Steps at lines 64, 173, 262, 380 and 455 compute the same value from event_name, inputs.tag and GITHUB_REF (line 380 also strips the v).
  - Defence: The five steps compute the same value, and workflow-level env can use `inputs` and `github.ref_name`. The only in-repo reader of release.yml, tools/test-release-platforms.sh, extracts just os_name and arch. The tap job still needs a small step to strip the v. A release workflow is only exercised on a tag, hence medium risk.
- **Claim** (X-gates-ci-6, C4-false-comment, 201-204): The comment says a platform whose build failed is simply absent from latest.json and the release. In fact any failed matrix leg skips the whole release job, so nothing is published.
  - Evidence: The `release` job has `needs: build` and no `if:`, so the implicit success() requires every leg of the build matrix.
  - Defence: The release job has needs: build and no if, so a failed leg skips the whole job. The last sentence about an absent platform is false. The first part (manifest generated from the same dist and uploaded in the same call) is a true invariant and should stay.
- **Second judge** (remove, net 36, risk medium): A workflow env TAG = inputs.tag || github.ref_name is equivalent, because the dispatch tag input is required and ref_name is the tag on a tag push. update-tap still needs a small version step. The comment at 201-204 is false: release has needs: build with no if, so one failed leg skips the release. Only a real release run exercises this.

## `.github/workflows/tier1-native.yml`

### 312-385  net 55, risk medium, duplicate-logic
- **Claim** (P268-3, X1-duplicate, 312-385): The bootstrap-native steps (toolchain, cache fingerprint, release boot, chain cache, boot objects, build, mtime touch, P2 assert), comments included, repeat build-native. Move them into a composite action or a matrix over hops.
  - Evidence: diff of lines 204-277 against 312-385 differs only by one trailing blank line. The jobs differ in env KAIC_BOOT_HOPS=2 and in build-native's extra bin/kai and upload steps. There is no .github/actions directory yet. tier1-mn-corpus.yml build-native holds a third variant.
  - Copy that stays: .github/workflows/tier1-native.yml:204
  - Defence: diff of 204-277 against 312-385 shows no meaningful difference; only HOPS differs, through job env. A matrix over hops would not do, because consumers need build-native and must not wait for the two-hop chain. A composite action works. Net is after the action header, shell: lines and two call sites. The keep-equal cache key has to stay identical across the consumers.
- **Second judge** (remove, net 50, risk medium): bootstrap-native's steps from toolchain install through the P2 assert match build-native exactly. They differ only by the job env KAIC_BOOT_HOPS, so a composite action needs no flags. The figure counts the action file and both call sites. Every run step needs shell: bash.
- **Second judge** (remove, net 55, risk medium): A diff of the two jobs shows the shared steps are identical; only the job-level KAIC_BOOT_HOPS=2 differs, and a composite action inherits it through env. Use a composite action, not a matrix: the native consumers need only build-native, and a matrix would make them wait for the two-hop chain and rename the job the aggregator reads. The count includes the action header and a shell line per run step. build-native keeps its bin/kai and artifact upload steps. Caveats: this cannot be verified locally (cache post step, hashFiles inside a composite action). The CI scope regexes that name tier1-native.yml would also need the new action path. The tier1-mn-corpus copy differs (no object cache) and is not included.
- **Second judge** (remove, net 60, risk medium): A diff of the two jobs shows the steps after checkout are identical, about 73 lines. They differ only through job-level KAIC_BOOT_HOPS, so a composite action needs no flags. Count: 146 lines become about 73 plus 5 header lines, 6 `shell: bash` lines and 2 calls, with checkout kept in each job. Do not use a matrix: consumers that need build-native would wait on the two-hop leg, and the aggregator reads bootstrap-native.result. The changed-path filters that match tier1-native.yml must also match the new action file, and this can only be verified in CI.

### 413-1048  net 45, risk low, duplicate-logic
- **Claim** (P268-6, X1-duplicate, 413-1048): The 'Restore artifact mtimes' block (chmod of three binaries plus ci-touch-build.sh) is repeated in every consumer job. Move the chmod into tools/ci-touch-build.sh and make each step a one-line run.
  - Evidence: Identical blocks start at 413, 454, 497, 550, 593, 634, 729 and 1045. ci-touch-build.sh already does chmod for bin/kai.
  - Defence: All eight blocks are identical and ci-touch-build.sh already does chmod for bin/kai. Add the chmod after its missing-member check. Leave the pkg-cost-ab base step alone: it runs the base commit's copy of the script. tier1-mn-corpus.yml and rc-detector.yml also call it.
- **Claim** (P268-7, X1-duplicate, 429-761): The 'Working tree clean check' shell block is copied per job and differs only in the job name. Use one script taking the name.
  - Evidence: Blocks start at 429, 468, 519, 568, 610, 672 and 757 with the same `git status --porcelain` test.
  - Defence: Seven blocks differ only in the job name; native-selfhost-gate also removes its sample file first, which must stay. No tool reads these blocks. Net is after a small shared script.
- **Claim** (P268-17, C4-false-comment, 711-714): 'This job is the only one that reads' the native leak-ledger column is false.
  - Evidence: native-shard-1b (lines 600-607) runs rc-leak-gate-native with KAI_LEAK_SHARD=2/2. This job runs only shard 1/2.
  - Defence: native-shard-1b runs rc-leak-gate-native shard 2/2, so 'the only one that reads' is false. The rest of the comment, about why extra gates ride this job, is worth keeping.
- **Claim** (P268-5, X1-duplicate, 1018-1041): The pinned wasi-sdk, wasmtime and binaryen fetch steps are copied between native-wasm and tier1-wasm, including the version and checksum env block at 1002-1008. Move them to one script.
  - Evidence: diff of tier1-native 1018-1041 against tier1.yml 916-940 differs only by the extra `WASI_SDK=` export line in tier1.yml.
  - Copy that stays: .github/workflows/tier1.yml:916
  - Defence: The only difference from tier1.yml is the extra WASI_SDK export. test-backend-parity needs it for the C wasm path, and it looks harmless to the native job (gen-runtime-bc.sh prefers KAI_WASI_SDK). No fetch script exists in the tree. The version and checksum env must move with the script. docs/build-system.md:443 says the pin lives in tier1.yml and would need an edit.
- **Second judge** (remove, net 45, risk low): The chmod can move into ci-touch-build.sh after its missing-member check. The clean-tree check differs only by job name. The wasi-sdk, wasmtime and binaryen fetches duplicate tier1.yml, which also exports WASI_SDK. The 'only one that reads' comment is false, since native-shard-1b runs the second half of the ledger. The figure is net of the helper scripts.

## `.github/workflows/tier1.yml`

### 337-379  net 20, risk medium, duplicate-logic
- **Claim** (P268-9, X1-duplicate, 337-379): The bootstrap job repeats build's cache fingerprint, release-boot resolution, chain cache and boot-object restore steps with their comment blocks. Share them through a composite action.
  - Evidence: Lines 337-371 and 228-262 are the same comments, step bodies, path list and key expression. Lines 372-379 match 263-270.
  - Copy that stays: .github/workflows/tier1.yml:228
  - Defence: diff of 228-270 against 337-379 is empty. A composite action can share them, but it must expose cache-hit as an output because build publishes boot-objects from it. It also needs shell: on run steps. No constraint found against this.
- **Second judge** (remove, net 20, risk medium): The fingerprint, boot-resolve, chain-cache and boot-object restore steps are identical in build and bootstrap, with hops coming from env. A composite action needs outputs for the fingerprint id and cache-hit, which later steps read, so the net is well below the claim.

### 459-947  net 41, risk low, duplicate-logic
- **Claim** (P268-10, X1-duplicate, 459-947): The same chmod plus ci-touch-build.sh 'Restore artifact mtimes' block is repeated in every consumer job.
  - Evidence: Identical blocks start at 459, 512, 547, 593, 622, 650, 686, 736, 764, 809, 843, 868 and 944. Folding the chmod into ci-touch-build.sh leaves a one-line run.
  - Defence: Thirteen identical blocks in the cited range, two more at 985 and 1034 to check. Same fix as P268-6; the one line added to the script is counted there.
- **Claim** (P268-11, X1-duplicate, 492-883): The 'Working tree clean check' block is copied per job, differing only in the name.
  - Evidence: Blocks start at 492, 568, 599, 628, 656, 713, 742, 775, 815 and 877 with the same porcelain test.
  - Defence: Porcelain blocks differ only in name and message suffix. No script or audit depends on the inline form. Reuses the script from P268-7.
- **Claim** (P268-18, C4-false-comment, 519-523): The tier0 comment lists heap-ceiling among its gates and says tier0 re-runs selfhost. It does neither.
  - Evidence: tier0 runs kaic2-gates-rest, -demos and -symid. test-heap-limit is in KAIC2_GATES_SUBJECT, run by tier1-shard-1. Selfhost runs in the selfhost-fixed-point job.
  - Defence: test-heap-limit is in KAIC2_GATES_SUBJECT, run by shard 1, and tier0 does not run selfhost. Only 'heap-ceiling' and the selfhost parenthetical are wrong; the group balancing sentence stays.
- **Claim** (P268-19, C4-false-comment, 610-611): The shard-2 timeout comment cites 'the demos slice' timing out. Shard 2 runs no demos, and the sentence is incident history.
  - Evidence: The Makefile tier1-shard-2 recipe runs a light slice, the namespace-collision C axes, the namespace matrix and field-types 2/8. demos-no-regression runs in tier0 group a.
  - Defence: The sentence is incident history (added in 6552247fa). The claim that shard 2 runs no demos is not established: light slices are cost-planned and include test-demos-core in one of them. Keep a short note that headroom covers slow runners.
- **Claim** (P268-24, C2-history, 674-675): The timeout comment narrates past incidents ('Twice killed at its ceiling'). Keep only that headroom covers slow runners.
  - Evidence: Lines 674-675 record events, not current behaviour.
  - Defence: Narrates past kills. One line saying the headroom covers slow runners is enough.
- **Claim** (P268-22, C4-false-comment, 782-789): The comment describes 'Shards 7 and 8' and 'both shards', but the job is a matrix of five shards (7-11).
  - Evidence: matrix: shard: [7, 8, 9, 10, 11]. Shards 9, 10 and 11 run kai CLI scripts, cache identity and rebuild scripts.
  - Defence: The matrix is 7-11, so 'Shards 7 and 8' and 'both shards' are stale. Keep the paragraph on why the fmt thirds are not gated on compiler-touch, which is an invariant.
- **Claim** (P268-23, C4-false-comment, 822-825): An orphaned and false tier1-asan comment sits above tier1-gcc15. Remove it, or move a corrected version to tier1-asan.
  - Evidence: The next job (829) is tier1-gcc15, described by lines 826-828. tier1-asan at 850 has matrix [a, b, c], not two shards. The comment says it is not a required check, but the tier1 aggregator needs tier1-asan and fails on it when asan is in scope.
  - Defence: The comment sits above tier1-gcc15, says two shards where there are three, and says not required although the tier1 aggregator fails on tier1-asan. Move the still-true note (sanitizers instrument fixtures, not kaic2, so the shared build serves) to tier1-asan.
- **Claim** (X-gates-ci-5, C4-false-comment, 822-825): This comment about tier1-asan is stranded above tier1-gcc15. It says the ASAN run is sharded in two and is not a required check. The matrix has three shards, and the `tier1` aggregator gates on it when in scope.
  - Evidence: tier1-asan has `shard: [a, b, c]`. The aggregator fails when asan == true and the tier1-asan result is not success.
  - Defence: False: there are three shards and the tier1 aggregator fails when asan is in scope and tier1-asan is not success. One sentence is true and useful (sanitizers instrument the fixture binaries, not kaic2, so the shared build serves). Move a corrected 2-line version above tier1-asan, net 2.
- **Second judge** (remove, net 45, risk low): Same mechanical mtime and clean-tree blocks as K2128, sharing its scripts. The comments are wrong: the tier0 CI matrix omits the subject group that holds heap-limit and runs no selfhost, and 'Shards 7 and 8' describes a 7-11 matrix. The incident history can be trimmed.

### 1160-1187  net 6, risk low, duplicate-logic
- **Claim** (P271-35, X1-duplicate, 1160-1187): cost-ab repeats cost-ab-base's checkout, pick-base-commit, head checkout and toolchain block with identical comments; the base sha could be a job output and the comments kept once.
  - Evidence: Lines 1160-1187 match lines 1080-1107.
  - Copy that stays: .github/workflows/tier1.yml:1080
  - Defence: The checkout and toolchain steps are needed on both runners (separate jobs, and cost-ab needs the base tree for --base-tree). Only the duplicated comments, and at most part of the base-pick script via a job output, can go; 14 is overstated.
- **Second judge** (remove, net 6, risk low): cost-ab repeats cost-ab-base's checkout comments verbatim, so replacing them with a one-line pointer is safe. Passing the base sha as a job output saves little more and is optional.
