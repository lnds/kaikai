# CI time analysis — where the PR wall-clock goes (2026-06-22)

## Current state

A PR that touches the compiler builds it twice: `tier1.yml` builds the C
`kaic2` and runs against it tier0, the tier1 shards, `tier1-tsan`,
`tier1-gcc15`, `doc-blocks`, `cost-ab` (against the base commit's compiler,
from `cost-ab-base`) and the path-gated `tier1-asan`. Beside the build,
`preflight` runs the checks that need no compiler of the tree (actionlint, the
format of the changed files under the release's formatter, `fast-gates`); the
fan-out needs it, and when it is red it cancels the other two workflows. Shards
and parts share runners (`tier1-group`, and shard 1 on `selfhost-fixed-point`);
`tier1-native.yml` builds the native `kaic2` and runs its shards, the parity
corpus, the native self-host gate, `native-fixtures`, `native-rc-leak-gate`,
`tier1-mn-corpus` and the path-gated `rc-detector` and `pkg-cost-ab`. The critical path is the slower of the two workflows. The wasm, web,
aarch64, tarball and pruning jobs and `cost-ab-release` run on `main`
(`docs/testing-tiers.md` §Jobs that a pull request does not run).

Before those jobs left, a PR that fired every path gate ran about 65 jobs, and
the account runs 40 at once, so what a PR waits for depends on whether another
one is running. The target is the last required check at 20 min (median) and 25 (p75). Measured
from run creation, queueing included: 22.5 and 27.9 over 20 green
first-attempt PRs since 2 December. On 22 December, with warm caches, a
PR alone took 15.2 min, and two that started 2 min apart took 24.2 and 27.1.
The addendum on overlapping PRs has what was changed for that case. The addenda record how
the layout got here; their per-phase numbers describe the layout of their
time.

> **Addendum (2027-01-02).** The account's runners were the limit: a pull
> request asked for more than 60 jobs, and three in flight held them all.
> Short shards and parts now run two to a runner, `bootstrap-native` takes the
> one-hop compiler as its second hop's emitter, and shard 4 carries no light
> slice beside the whole-compiler self-host (`base 4` in
> `tools/tier1-light-costs.txt`; a refresh from warm-store runs lowers it
> again). A job's fixed overhead is 20-60 s, checkout the larger part.
>
> **Addendum (2027-01-01).** A shard ran its fixed work and its light slice
> one after the other, so the three slowest tier1 jobs took 15-17 min while
> their light slices took 3-6: the fmt meaning-preservation thirds (6-10 min
> each), the kai CLI scripts (12 min) and the rebuild scripts (6 min) set the
> wall clock. Those phases now run in twelve `tier1-part` jobs of their own
> (`TIER1_PARTS` in the Makefile): the fmt corpus in parts (three since the sweep reuses the results of unchanged files), the kai CLI
> scripts in three groups, the two halves of the RC leak ledger, the fmt
> fixtures with packages, and the linearity gates; the eight field-types
> parts ride four of them. Six shards carry a light slice alone, and the
> plan puts every shard near 5.5 min.

> **Addendum (2026-07-19).** The baseline below drifted: by mid-July the PR
> critical path had degraded from ~20 to ~36-40 min, and the required checks
> are now `tier1` AND `tier1-native` (five workflows total, plus path-gated
> `tier1-asan`/`tier1-tsan`/`rc-detector`). Measured causes and the fixes
> shipped in response:
>
> - **tier1-native** grew to ~38.5 min: the native self-host gate (~13 min)
>   ran serially inside `build-native`, delaying the artifact the corpus
>   shards wait on. Fixed: the gate is its own job, parallel to the shards.
> - **tier1** grew to ~36 min: shard-1 carried the two whole-compiler
>   modular self-hosts (~15 min combined) on top of the non-light tail while
>   the light slices ran ~18 min each — and the light pool itself doubled in
>   under a month (~15 min total in June, ~36 min by mid-July; watch this).
>   Fixed: the modular self-hosts moved to shard-4, the light pool split
>   three ways (shards 2/3/5).
> - **Timeout-ceiling flakes**: tier0 (16-18 min nominal) ran against a
>   20-min timeout and shard-1 against 35; both died at their ceilings and
>   the resulting re-runs produced 59- and 71-min PR waits. Fixed: headroom.
> - **Main pushes never skipped**: doc merges and `cz bump` commits ran the
>   full gate (~2 h of runner time each). Fixed: push triggers now
>   `paths-ignore` docs/root-md/LICENSE/VERSION/.cz.toml; the PR-side
>   `changes` job is unchanged (required checks must always report).
> - The `build` jobs cache the bootstrap chain on an exact source-hash key
>   (no restore-keys — a near-miss plus the mtime touch would present a
>   stale kaic2 as fresh).
>
> Expected post-fix critical path: ~build + max(shard) ≈ 21-26 min per
> required check (not reached; see *Current state*). The sections below keep the 2026-06-22 measurements as the
> methodology reference; per-phase numbers no longer reflect the current
> layout.

> **Addendum (2026-09-21).** Artifacts do not cross workflows, so every
> gate that ran in its own workflow bootstrapped its own `kaic2`: up to 7
> compiler builds per PR (the two shared builds plus tier1-asan x2,
> tier1-tsan, tier1-mn-corpus's native build, and rc-detector's forced
> native relink). The exact-key bootstrap cache never helped, because the
> workflows start in parallel and all miss together. Fixed: each gate moved
> into the workflow that owns its compiler variant, behind `needs:` on the
> shared build — tier1-asan and tier1-tsan into `tier1.yml` (artifact
> `kaic2-c`), the mn-corpus shards and rc-detector into `tier1-native.yml`
> (artifact `kaic2-native`, via `workflow_call` so the nightly crons keep
> one definition). `make rc-detector` skips its relink when `kaic2` is
> already up to date and native-capable (`tools/kaic2-native-capable.sh`).
> A PR now builds the compiler twice. The required check names are
> unchanged: `tier1-tsan` is a job in `tier1.yml` that always reports, and
> `tier1-mn-corpus` is an aggregator job in `tier1-native.yml`.

> **Addendum (2026-10-03).** The shard split had drifted until four tier1
> shards ran 21-22 min while the two fmt-property halves ran ~10 and tier0
> ~8: the job count was fine, the work was in the wrong jobs. Three causes,
> each measured from the phase timestamps of green runs:
>
> - **The cost table was stale.** Targets had been added daily and the
>   bases no longer matched the shards' fixed work (one was off by 230 s),
>   so the planner balanced numbers that were not the runner's.
> - **The long targets had nowhere to go.** `test-stdlib`, `test-sugars` and
>   `test-effects` are serial loops of 8-13 min each; `make -j` does not
>   shorten them, so a slice ends when its longest target does. Only two
>   shards had little enough fixed work to hold one, and the third pole
>   landed on a shard that already carried 11 min of it.
> - **Three jobs ran half empty.**
>
> Fixed: both fmt-property halves carry a light slice (eight slices, not
> six) plus fixed work moved off the full shards — the CLI/tooling tail on
> shard 7, the demos baseline on shard 8 — and the Perceus RC leak ledger
> runs in the tier0 job after its gates. That leaves three shards with
> little fixed work, one per pole. `tier1-native` got the same treatment by
> moving steps between existing jobs: the curated smoke to the native RC
> leak job, and the tail of shard 2's single-fixture gates to shard 1.
>
> **Keeping it balanced.** Each light target now runs in its own make and
> prints `tier1-light-cost <target> <wall s> <user> <sys>`; each slice and
> each shard print their wall time. Per-target wall time is not additive
> under `make -j`, so the table keeps two numbers per target: CPU seconds
> (user + sys, which do add up across targets sharing a runner) and wall
> seconds (which bound the slice the target is in). The planner models a
> slice as `base + max(total CPU / parallelism, longest wall)`. To refresh,
> feed the logs of one or more green runs of PRs that touch the compiler:
>
> ```sh
> gh run view <run-id> --log > run.log
> tools/tier1-light-costs-refresh.sh run.log    # rewrites tools/tier1-light-costs.txt
> make test-light-partition                     # prints the new plan
> ```
>
> The script rewrites the target rows and the `base` lines (a shard's wall
> minus its slice's) with the median of the samples, and reports each
> slice's utilisation; set `parallelism` near the highest. Runner speed
> varies ~1.5x between hosts for identical work, so several runs beat one
> and no plan removes that spread.
>
> **Addendum (2026-10-04).** With the table refreshed, the floor was the
> three long targets themselves: `test-stdlib`, `test-effects` and
> `test-sugars` were serial loops of 10-17 min, 9-11 min and 8-10 min on the
> runner, so their slices could not finish sooner whatever the plan. Each is
> now a set of per-fixture make targets (`test-stdlib-fixture-%`,
> `test-sugars-fixture-%`, one target per case in `TEST_EFFECTS_CASES`) that
> share the slice's jobserver, so they spread over the runner's cores like
> any other light work. The second floor was shard 7's fixed work (fmt
> meaning-preservation half + CLI tail, ~18 min), which left its slice
> empty: fmt-property now runs in thirds on shards 3, 6 and 8, shard 7 keeps
> the CLI tail, and the unratcheted nohomespell scan moved from shard 2's
> C-axes block into the light pool.
>
> A fanned-out target's measured wall time is its share of a busy runner,
> not a serial floor, so the planner treated it as a pole it was not. The
> cost table lists such targets as `elastic`: the plan counts their CPU
> only and orders every target by the larger of its wall time and its
> CPU / parallelism. `test-protocols` and `test-modular-build` (behind
> `test-modular-identity`), serial loops that stretched to 584 s and 634 s
> in crowded slices, got the same fan-out. The `tier1-asan` shards run
> their `-asan` legs under `make -j` as well.
>
> `tier1-native` ran ~105 single-fixture gates as serial workflow steps on
> shards 1 and 2. They now run as one `make -j` per shard over
> the `native-gates-{1,2}` rows of `stage2/test-registry.txt`. Three gates hide the
> runtime bitcode in `stage0/` while they run, so they stay serial steps.
> The bin/kai native-wrapper targets run on shard 1, the lightest native shard.
>
> On a PR that touches no compiler source, shards 4 and 6 skip their
> self-hosts, and the plan used to give them the same light load anyway.
> The plan now reads `TIER1_SELFHOSTS`, using the `base0` lines of the cost
> table when it is 0. CI passes the same value to every shard, because
> shards that saw different values would compute different slices.
>
> The namespace-collision corpus was shard 2's whole fixed work. Its two
> C-modular axes now run on shard 3, each with its own ratchet. The C axis
> itself cannot be split by fixture index: its ratchet gates a failure
> count over the whole axis, so two halves on two runners could not share
> that budget soundly.

> **Addendum (2026-11-30).** The full re-run on every push to `main`
> competed with PR runs for about 40 concurrent runners. A push now only
> builds what feeds `main`'s caches, and the suite runs on `main` every 4
> hours when it moved (`docs/testing-tiers.md`). Over 12 green push
> runs of each workflow, a full push run summed a mean 278 (`tier1`) and 213
> (`tier1-native`) job-minutes; the jobs a push keeps summed 8.2 and 14.9
> (medians 5.4 and 12.0). From 17 to 30 November, 69 code pushes fell in 26
> four-hour windows, which projects to about 58% fewer runner minutes on
> `main`; from 26 to 30 November, 16 pushes in 9 windows, about 39%. A red
> scheduled run repeats every 4 hours until `main` is green.

> **Addendum (2026-11-30).** Medians over the green first-attempt PR runs of
> 24-30 November (32 `tier1`, 33 `tier1-native`): `native-selfhost-gate`
> 17.1 min and last to finish in most native runs, running the self-host gate
> (8.3 min) and the cache fixtures (8.0 min) in series; `tier1-shard-9` 15.0
> min, `tier1-asan (a)` 14.2 against 11.2 for `(b)`, `tier0 (a)` 13.5 against
> 4.3 for `(b)`.
>
> Fixed: the cache fixtures are their own job, `native-cache-fixtures`, on
> the one-hop artifact (they pass on it); `test-symid-pipeline` runs in
> `tier0 (b)` and the demos baseline in `(a)`; `test-perceus-asan` runs in `tier1-asan (b)`; the three kai
> CLI scripts that rebuild a program many times (`test-kai-cli-rebuilds`,
> ~5 min) run on shard 2; and the cost table was refreshed from six runs,
> after which the planner puts every shard at ~610 s on a compiler PR. The
> release build compiles its scratch hop one translation unit per module.
>
> The path-gated wasm, WASI and web jobs keep starting right after the build.
> Delaying them was measured and rejected: they are not required, auto-merge
> does not wait for them, and replaying the 18 runs where they ran against an
> estimate of the new layout, the last one finishes a median of 4.6 min before
> the required checks, but level with them or later in two runs. A start late
> enough to clear the required fan-out would let PRs merge without their
> result.
>
> Minutes before (median) and after (one compiler-change run that fired every
> path gate; runner speed alone moves a job ~1.5x). That run had `tier0` split
> as `(b)` = symid + demos, and the cost table of five runs.
>
> | | before | after |
> |---|---|---|
> | `tier1` finished at | 26.8 | 22.4 |
> | `tier1-native` finished at | 29.7 | 22.9 |
> | `tier1-mn-corpus` finished at | 21.8 | 26.7 |
> | last required check finished at | 30.7 | 26.7 |
> | `native-selfhost-gate` | 17.1 | 11.1 |
> | `native-cache-fixtures` | - | 7.4 |
> | `tier0` (a) / (b) | 13.5 / 4.3 | 5.4 / 12.3 |
> | `tier1-asan` (a) / (b) | 14.2 / 11.2 | 11.0 / 12.2 |
> | `tier1-shard-9` / `tier1-shard-2` | 15.0 / 8.4 | 15.8 / 13.6 |
> | release `tarball` (aarch64, median of 19) | 37.3 | 35.5 |
>
> `tier1-mn-corpus` ended last because its longest shard (15.7 min of work)
> waited 6.8 min for a runner. In the tarball, `cc` on the scratch hop fell
> from 285 s to 99 s, and the emit and final `cc` that follow went from 684 s
> to 727 s (one run against one run).

> **Addendum (2026-12-21).** Over 11 green `tier1-native` runs of 20-22
> December, `native-shard-1` took a median of 787 s on slice 1 and 326 s on
> slice 2. Every second target went to each slice, so the split followed the
> order of the list: `test-packages`, one serial script of 371 s, started late on
> slice 1 and ran alone on the runner for its last 216 s. The fixed gates on
> the same slice (M:N soundness 33 s, `native-gates-1` 101 s) explain the
> rest, and moving them alone would have left slice 1 about 180 s longer.
>
> Fixed: `tools/tier1-light-plan.sh` splits this pool too, from
> `tools/native-wrapper-costs.txt`, which starts `test-packages` first on
> slice 1; the fixed gates are slice 2's `base`. The planner puts both slices
> at ~470 s of steps, a projection. Slice 2's rows and `test-packages`' CPU
> come from one CI run of the first split; the other rows were measured on a
> 16-core Mac and scaled by the CI/Mac ratio of those (0.61 for `test-dir-*`,
> 1.36 for the rest). `test-packages`' 470 s is an estimate of its wall time
> beside a full slice.
>
> The M:N gates also left the native core object in the cache for the targets
> after them. Without them slice 1 started cold, every job emitted the whole
> core at once, and two targets overran their 60 s budget. `native-core-warm`
> now builds both variants of the object, for programs that open a nursery and
> for the rest, before the fan-out; on the Mac a build takes 4.3 s of CPU cold
> and 0.65 s warm.
>
> The wrapper prints `tier1-light-cost` lines, so a refresh replaces those rows
> with CI times:
>
> ```sh
> gh run view <run-id> --log > run.log
> tools/tier1-light-costs-refresh.sh --native-wrapper run.log
> make test-light-partition
> ```

> **Addendum (2026-12-22).** The wasm and WASI walks no longer build the C
> oracle that another walk of the same workflow builds. In `tier1`, both walks
> of a shard share a job (eight shards instead of four and four), with no
> artifact and no new wait. In `tier1-native`, `native-wasm` waits for
> `native-parity`: over the 17 green runs where both ran, that would have
> delayed its start by a median of 308 s (0 to 738 s). It is not a required
> check, so a PR can merge without its result, and the wait makes that more
> likely: it ended after the last required check in 14 of those runs (median
> 277 s after), and adding the wait makes it 17 (median 591 s, an upper bound
> that leaves out the oracle time each leg saves). No required check waits on
> anything new; `native-parity` pays one extra one-thread run per fixture, and
> only when `native-wasm` is in scope.

> **Addendum (2026-12-22, overlapping PRs).** Two PRs that overlap ask for
> about 130 jobs from a pool of 40 (the busiest instant over 288 runs held
> exactly 40, all labels counted). Minutes from run creation to the last
> required check, warm caches, first attempt except #3674:
>
> | PR | another one started within | last required check | longest wait for a runner |
> |---|---|---|---|
> | #3677 | none | 15.2 | 4.5 |
> | #3674 (second attempt) | 9 min | 17.7 | 1.0 |
> | #3676 | 9 min | 19.4 | 5.5 |
> | #3678 | 2 min | 24.2 | 11.7 |
> | the PR of `item/3663` | 2 min | 27.1 | 13.4 |
> | #3672, older layout | same minute | 31.7 | 15.3 |
> | #3673, older layout | same minute | 26.2 | 14.9 |
>
> *Fewer, fuller jobs do not help by themselves.* A job spends 10 to 45 s on
> checkout, toolchain and artifact, so merging two saves less than a minute of
> runner time. The jobs behind the required checks of #3678 add up to 335
> runner-minutes; two such PRs are 17 min of the whole pool before any build
> or uneven end. The work itself had to shrink, and part of it was waste:
>
> - `native-smoke-asan` compiled the whole compiler again, 303 s and 426 s in
>   two runs, although its artifact carries that binary. It now probes the
>   binary, as the self-host gate does, and `test-selfhost-gate-no-rebuild`
>   holds both to it.
> - The cache fixtures (561 s), the RC detector (343 s) and three native ASAN
>   lists (163, 85 and 38 s) were serial loops on 4 vCPUs. They fan out. The
>   cache fixtures of `tier1-shard-1` (230 s) do too.
> - What is left of `native-smoke-asan` and `native-cache-fixtures` is one job,
>   `native-fixtures`.
>
> *Order.* Runners are handed out roughly in the order jobs are created, with
> later jobs overtaking by some minutes:
>
> - The M:N corpus shards were planned by a 6 s job that waited 3.2 min for a
>   runner in #3678, and only then did its four shards join the queue. The
>   `changes` job plans them now.
> - `tier1-wasm`, eight jobs that no required check waits for, is created when
>   tier0 ends instead of when `tier1-tsan` does. The cost is that more of its
>   results arrive after an auto-merge. In 8 of the 11 runs that had it from 20
>   to 22 December, 6 to 9 of its jobs and `tier1-web` together had ended
>   before the last required check; in the three runs since its walks share
>   eight longer jobs, 0 to 2 had. Its last job ended after that check in 10 of
>   the 11. A PR could already merge without the whole result, so this moves a
>   line that was already crossed; the November addendum rejected the same
>   delay when most of it still arrived in time. `tier1-web` is not delayed.
> - The aggregators stay. In #3678 and the PR beside it they waited 0.1 to
>   0.9 min; the 409 s wait seen before did not recur.
> - Running overlapping PRs one after the other was rejected: the second would
>   wait 15 min before it starts.
>
> | jobs that run on a PR with every path gate | before | after |
> |---|---|---|
> | `tier1` | 35 | 35 |
> | `tier1-native` | 32 | 30 |
> | `tier1-macos-mn` | 2 | 2 |
>
> The numbers after the change are a **projection**, not CI runs: a replay of
> two overlapping pairs with their own job durations, the other jobs that held
> runners in that window, 40 runners, and a queue in creation order with up to
> 6 min of overtaking. Each fan-out is taken as 2x on 4 vCPUs (nine cold ASAN
> fixtures on a 16-core Mac: 86 s with one worker, 24 s with four). For the old
> layout the replay is 4 min late on #3678, 3 min early on #3672, and within
> 0.3 min on the other two: read the difference, not the level.
>
> | replayed pair (median of 80) | #3678 and `item/3663` | #3672 and #3673, older layout |
> |---|---|---|
> | runner-minutes behind the required checks, before | 335 / 310 | 315 / 329 |
> | the same, after | 317 / 293 | 300 / 313 |
> | last required check of the later PR, before | 28.5 | 29.0 |
> | after, `tier1-wasm` not delayed | 26.0 | 28.4 |
> | after | 25.0 | 28.1 |
>
> That is 1 to 3.5 min less, and **it does not bring two PRs that start
> together under 20 min**. In the replay of the first pair, 20 takes about 60
> more runner-minutes off each PR. The largest duplicate left is the corpus
> itself: `native-parity` and `tier1-mn-corpus` each build every fixture with
> the C backend at `-O2`. Compiling the parity oracle at `-O0` was not done,
> because the gate would stop comparing the optimised C.
>
> The `base 1` rows of `tools/tier1-light-costs.txt` still count the cache
> fixtures as serial, so the planner underfills shard 1 until the table is
> refreshed from a green run of this layout.

> **Addendum (2026-12-27).** The jobs that do not block a merge left the pull
> requests. Before, over the last 12 merged PRs that touch `stage2/` (#3715 to
> #3745, all their jobs added up): a median of 532 runner-minutes, and 24.0 min
> from run creation to the last required check. Median minutes of the jobs that
> left, over the PRs that ran them:
>
> | Job | PRs | Minutes |
> |---|---:|---:|
> | `tier1-wasm` | 10 | 67.8 |
> | `native-wasm` | 11 | 41.5 |
> | `linux-aarch64` | 8 | 33.7 |
> | `tarball` | 8 | 24.4 |
> | `tier1-web` | 10 | 6.9 |
> | `install` | 8 | 3.6 |
>
> *Overlap still on every PR.* `tier1` shards (116.5 min), the M:N corpus
> (29.9) and `native-parity` (29.8) walk much of the same corpus. What could go,
> measured on #3745; none of it is done:
>
> | Candidate | Minutes | What a PR would lose |
> |---|---|---|
> | The C arm of the M:N corpus, left to its nightly run | part of 25.6: 21.8 building both backends, 3.8 running; the log does not split them by backend | a race that shows only in the C build |
> | `test-effects-goldens`, if `native-parity` checked the goldens on the C output it already has | about 4.0 | nothing, once `native-parity` reads the status, sorted and driver sidecars |
> | `test-stdlib` and `test-dir-sugars`, the same way | about 2.5 and 1.6 | the checks on the emitted C, which would have to stay |
>
> The shard rows are CPU seconds of the target over the 3.9 that a runner gets
> through per second.

> **Addendum (2026-12-22).** What the shipped `kaic2` would cost and gain if
> the release built it from one translation unit per module (435 units) instead
> of one, with and without ThinLTO. The release has not changed. The source is
> that of v0.210.1. Every binary measured compiled the compiler to the same C
> and passed `tools/native-probe.sh`.
>
> *On GitHub runners.* These are the only numbers that tell the release's time.
> The first row is the last five releases, v0.207.0 to v0.210.1, from `building
> stage2` to the runtime bitcode, so it includes the link and the native probe.
> The second is the compile and link that `kaic-link` reports in the nine
> `tier1-native` runs of 20-21 December that compiled every unit.
>
> | Form | linux-x86_64 | linux-aarch64 | darwin-arm64 |
> |---|---|---|---|
> | one unit, `cc -O2`, median (range) | 560 s (482-724) | 626 s (460-646) | 640 s (588-792) |
> | per module, `cc -O2`, median (range) | 333 s (267-435), 4 jobs | not measured | not measured |
> | per module, ThinLTO | not measured | not measured | not measured |
>
> Releases compile with GCC 13.3.0 on Linux and the `macos-15` image's Apple
> clang (17.0.0 in its readme). The two x86_64 cells are not the same build:
> releases use the `ubuntu-24.04` image and a static libLLVM; those runs use
> `cc` on `ubuntu-26.04` (its readme lists GCC up to 15.2.0) and a dynamic one.
>
> *Build, on one Mac.* M3 Max, 16 cores, 64 GB, macOS 27.3, busy with other work
> (load 15-22). darwin-arm64 is Apple clang 21.0.0 with 3 jobs, the runner's
> count. linux-aarch64 is an `ubuntu:24.04` container on that Mac with 4 CPUs
> and 14 GB: GCC 13.3.0, the release's compiler, and clang 22.1.8 with lld,
> because GCC has no ThinLTO. All link the release's static libLLVM, from an
> empty object cache. Wall times moved with the load; CPU is user + sys. Peak is
> the largest single process. Each Mac form was built twice, each Linux form
> once, so the Linux wall times rank nothing by themselves.
>
> | Platform, compiler | Form | Wall | CPU | Peak memory |
> |---|---|---|---|---|
> | darwin-arm64, clang | one unit | 714 s, 677 s | 467 s, 465 s | 15.0-17.2 GiB |
> | | per module | 277 s, 288 s | 690 s, 658 s | 1.1 GiB |
> | | per module, ThinLTO | 378 s, 455 s | 971 s, 967 s | 2.4 GiB |
> | linux-aarch64, GCC (container) | one unit | 1058 s | 1058 s | 8.5 GiB |
> | | per module | 488 s | 1228 s | 1.0 GiB |
> | linux-aarch64, clang (container) | one unit | 1184 s, swapping | 1184 s | 14.0 GiB, the container's limit |
> | | per module | 639 s | 1510 s | 0.9 GiB |
> | | per module, ThinLTO | 440 s | 1700 s | 2.3 GiB |
>
> On the Mac the one-unit step also writes a debug bundle nobody ships
> (`dsymutil`, 10 s).
>
> *The binaries, same machines.* Instructions are in thousands of millions.
> On darwin they are retired instructions, the mean of 3 self-compiles and the
> median of 25 empty programs; in the container, which has no counters, they are
> user instructions counted by cachegrind, one run each. Compare within a
> platform only. "kai CLI" is `tools/kai/main.kai`.
>
> | Platform, compiler | Form | Self-compile | kai CLI | Empty program | Self-compile memory | Size | Stripped |
> |---|---|---|---|---|---|---|---|
> | darwin-arm64, clang | one unit | 334.3 | - | 1.139 | 1688 MiB | 83.9 MB | 64.3 MB |
> | | per module | 341.3 (+2.1 %) | - | 1.194 (+4.8 %) | 1780 MiB | 92.0 MB | 70.8 MB |
> | | per module, ThinLTO | 332.3 (-0.6 %) | - | 1.133 (-0.5 %) | 1786 MiB | 85.9 MB | 70.7 MB |
> | linux-aarch64, GCC | one unit | 434.3 | 28.88 | 1.187 | 1627 MiB | 220.0 MB | 51.8 MB |
> | | per module | 404.0 (-7.0 %) | 26.70 (-7.5 %) | 1.150 (-3.2 %) | 1642 MiB | 338.3 MB | 67.1 MB |
> | linux-aarch64, clang | one unit | 298.3 (-31.3 %) | 19.89 (-31.1 %) | 0.836 (-29.6 %) | 1641 MiB | 258.9 MB | 71.4 MB |
> | | per module | 307.3 (-29.2 %) | 20.44 (-29.2 %) | 0.880 (-25.9 %) | 1654 MiB | 281.4 MB | 80.4 MB |
> | | per module, ThinLTO | 292.8 (-32.6 %) | 19.48 (-32.5 %) | 0.817 (-31.2 %) | 1656 MiB | 278.6 MB | 78.2 MB |
>
> Percentages are against the form each platform ships. In CPU time the best of
> three darwin self-compiles is 43.2 s for one unit, 44.6 s per module and
> 42.3 s with ThinLTO. The container's self-compile times cannot rank the forms
> (one binary took 51 to 114 s), so there the kai CLI was timed instead, best of
> 12 interleaved runs: GCC 3.40 s as one unit and 3.30 s per module; clang
> 2.59 s, 2.56 s and 2.46 s with ThinLTO. An empty program takes 0.16-0.17 s on
> the Mac in every form, and its instruction ranges overlap.
>
> The size growth is partly debug information, which the release does not strip.
> Compressed with gzip, the GCC binary goes from 75.1 MB to 119.2 MB per module
> and the darwin one from 26.7 MB to 29.7 MB (27.6 MB with ThinLTO). The rebuilt
> GCC one-unit binary is within 96 bytes of the one v0.210.1 ships for
> linux-aarch64 (219,952,248 bytes). The shipped linux-x86_64 one is
> 219,290,832 bytes, 52.5 MB stripped; its other forms were not built.
>
> **The fixed-point check decides how much time is left to save.** #3663
> compares `stage2.c` with `kaic2b.c`. That is a proof because `kaic2` was linked
> from `stage2.c`. A per-module `stage2.c` is a stream of files, so the two never
> match, and the release would need both of:
>
> - **`kaic2 --emit=c-modular` over its own source, compared with `stage2.c`.**
>   One more self-compile by the finished compiler. The comparison holds today:
>   the unoptimised `kaic2-a`, the released `kaic2` and a `kaic2` linked per
>   module emit the same 47,202,239 bytes, and the stream's marker depends only
>   on the program's text.
> - **The new seed run once over the compiler's source, as the release does
>   today.** The seed stays one unit, because a rescue has only `cc`. The stream
>   comparison says nothing about a binary linked from the seed's C, so the run
>   that #3663 removes would come back. An unoptimised compiler took a median of
>   174 s for that work on linux-x86_64, 64 s on linux-aarch64 and 197 s on
>   darwin-arm64 in the same five releases (its `stage2.c` hop).
>
> On linux-x86_64 the medians put the per-module link 227 s ahead, and the seed
> run alone takes back 174 s of it.
>
> **Recommendation: keep one unit.**
>
> - **Linux, per module with GCC: no.** The compiler is not slower, but the
>   download grows by more than half and, with the check above, the release gets
>   little faster.
> - **darwin, per module without LTO: no.** A self-compile costs 2.1 % more
>   instructions in every round, over the 1 % that `cost-ab` allows a PR.
> - **darwin, per module with ThinLTO: the one worth a trial.** The binary does no
>   more work than today's, is 2 % larger, and no process needs 15 GiB to compile
>   it. First time it on a release runner, in a job that publishes nothing: it
>   has to beat 640 s by more than the 197 s the seed run costs there.
> - **Linux with clang is a change of compiler, not of form.** The kai CLI takes
>   24 % less CPU with clang's one unit already, and ThinLTO adds little to that.
>   It deserves its own decision, with times on both Linux runners and a check of
>   the glibc and libstdc++ versions the binary binds.
>
> To repeat it, from `stage2/` with a `kaic2` and the static libLLVM of `make
> llvm-prebuilt`: emit `main.kai` with and without `--emit=c-modular`, and pass
> each file to `tools/kaic-link.sh` with the flags `make -n KAI_LLVM=1 kaic2`
> prints and an empty `KAIC_OBJ_CACHE`. ThinLTO adds `-flto=thin` to the flags
> and, on Linux, `CC=clang-22` and `-fuse-ld=lld` in `LDLIBS`. The binaries were
> then run as `tools/cost-ab.sh` runs them.

> **Addendum (2026-12-27, M:N corpus).** A PR runs the M:N corpus on the
> native backend only; the nightly run keeps both. In four green PR runs of 27
> December, both backends on four shards took 29.7 to 35.5 runner-minutes:
> 1517 to 1758 s of building and measuring, and 64 to 92 s of setup per job.
>
> Two shards replace the four. The slowest `tier1` shard of the same four
> commits took 732 to 1254 s. One shard would stay under 732 s only if native
> were at most 36 to 44 % of the work. The logs do not split the backends, but
> the C-only run on `linux-aarch64` built 1015 fixtures at 0.23 s each, against
> 0.81 to 0.95 s for both backends of a fixture on x86_64, so native looks like
> most of it. At three quarters of the work, two even shards take 630 to 750 s,
> a **projection** that rests on two kinds of runner. The nightly run uses the
> same two shards; on four, its longest took 12.5 min against a deadline of 110.

All numbers below are **measured**, never dry-run. CI durations come from the
GitHub Actions REST API for real `main` runs on `ubuntu-latest`; local splits
come from `/usr/bin/time -p` on a 14-core / 24 GB macOS host with no
`llvm-config` in PATH (so the local build is **C-only**, matching the tier1
runner exactly). Every kaikai binary was wrapped in `KAI_MAX_HEAP` +
`timeout` per host-safety.

## 1. The honest baseline (CI, ubuntu-latest, GitHub API)

Per-PR every workflow fires at once and runs on its own runner, so the
**critical path is the slowest job, not the sum**. Measured over 6 recent
green `main` runs (no outliers; tier1 spread 25m40s–28m00s):

| Job | Workflow | Duration | Required? | On PR critical path |
|---|---|---|---|---|
| **tier1** | tier1.yml | **27m 26s** | **yes (the gate)** | **yes** |
| tier1-native | tier1-native.yml | 20m 29s | no | no |
| fast-gates | tier1.yml (a step of `selfhost-fixed-point`) | see §1a | no (aggregated by `tier1`) | no (parallel runner) |
| tier0 | tier1.yml | 12m 35s | no | no (parallel runner) |
| tier1-asan | tier1-asan.yml | 9m 21s¹ | no (path-gated) | no |

¹ tier1-asan drifted hard after this snapshot: by 2026-08-21 the single
serial job ran ~24.5m end-to-end (bootstrap ~7m + arena/demos ~4m +
fixture legs ~13m), at the edge of its 1500s bounded step. The recipe is
now split into two parallel matrix jobs (`tier1-asan-a` runs the
arena/demos block plus the first fixture legs, `tier1-asan-b` the rest).
Both shards now consume the shared tier1 build instead of bootstrapping.

The repo is **public**, so `ubuntu-latest` is the 4-vCPU / 16-GB standard
runner. No OOM/swap-kill in the logs, but 4 cores cap the in-job `-j`
parallelism.

`runs-on` migrated self-hosted m2 → github-hosted ubuntu in commit
`54afa108`; the older `docs/lane-experience-tier1-perf.md` describes the
**m2 world** (its 18m tier1 number is stale — the ubuntu number is 27m).

### 1a. Fail-fast split of tier0

`make tier0-gates` is two halves, run by different jobs of `tier1.yml`:

- **`fast-gates`** (`make fast-gates`, `FAST_GATES` in the Makefile) — the
  gates that read only sources and scripts: wiring, ledgers, audits, the
  symid census (`test-symid-names-static`), namespace matrix, hermetic
  script tests, `km` new-file grades. No compiler is built or run. CI runs
  them as a step of `selfhost-fixed-point`, which no other job waits for.
- **`tier0`** (`make kaic2-gates`, `KAIC2_GATES`) — the gates that need the
  built kaic2: the compiled half of the symid names gate, builtin tables,
  kaic1 rejections, then the slow cache/demos gates. CI runs them as
  two matrix groups (`kaic2-gates-rest` with `-demos`, and `-symid`); the
  group that measures the compiler itself (`kaic2-gates-subject`) rides
  `tier1-shard-1`.
  The fmt-corpus classification has no gate of its own: the fmt-property
  shards parse and classify the same corpus.

A gate lives in exactly one half; `tier0-gates` is their union and
`make tier0` still runs everything plus the selfhost. A gate belongs in
`FAST_GATES` only if it neither builds nor runs kaic1/kaic2 (a gate that
SKIPs without a compiler must not go there: it would pass vacuously). The
`tier1` aggregate requires `selfhost-fixed-point`, and with it
`fast-gates`, alongside `tier0` and the shards.

## 2. tier1 critical-path breakdown (from CI log timestamps)

Reconstructed from the `tier1` step's per-line timestamps in a real run
(job total 1641 s ≈ 27.4 min):

| Phase | CI time | Notes |
|---|---|---|
| Setup + checkout + apt clang | ~25 s | |
| stage0 + stage1 build (`-O0`) | ~20 s | kaic0 0.2 s, kaic1 ~seconds |
| regen `build/stage2.c` (`kaic1` over the 4 MB package) | **~45 s** | 16 s locally; ubuntu ~2.8× slower |
| **`cc` kaic2 at `-O2`** | **~197 s (3.3 m)** | 55 s locally; ubuntu ~3.6× slower |
| 5 "costly" self-compiles (`-j5`, ~4 GB each) | ~128 s (2.1 m) | `test-tokens/ast/types/env/check` over `main.kai` |
| **~1100 "light" fixtures + caches** | **~900 s (15 m)** | the dominant pool |
| demos-no-regression | ~78 s | |
| fmt fixtures + fmt-selfhost | ~60 s | |
| bench + check + negative + stdlib-modules + info + audits | ~150 s | |
| **Total** | **~1641 s** | |

**The grout (≈15 min) is the ~1100-fixture light pool.** `make test`
runs **1114 fixtures** (counted from OK/PASS log lines); the heaviest
families are `stdlib` (158), `sugars` (144), `effects` (114),
`protocols` (46).

### Per-fixture cost split (local, 50 effects fixtures)

| Step | 50 fixtures | per fixture |
|---|---|---|
| kaic2 (kai → C) | 3.33 s | ~67 ms |
| `cc` (C → bin) at `-O2` | 1.54 s | ~31 ms |
| `cc` at `-O0` | 1.51 s | identical — fixture `.c` is small, opt level irrelevant |

Each light fixture is **~100 ms of CPU-bound work** (⅔ kaic2, ⅓ cc), tiny
RSS. 1100 × 100 ms ≈ 110 s single-thread of pure compile work; CI spends
~15 min on it because of 4 cores + per-fixture shell/make overhead + a
slower ubuntu `cc`. **CPU-bound + independent ⇒ scales near-linearly across
separate runners** (the tier1-perf retro already measured 7–9× on these
loops under parallelism).

## 3. Question: must kaic2 build at `-O2`? — YES, measured

`stage2/Makefile` defaults `CFLAGS … -O2`; commit `668dd476`
(*"perf(build): compile kaic2 at -O2 (2.4x faster self-compile)"*) flipped
it from `-O0` deliberately. The trade is: pay a slower `cc` **once** so kaic2
**runs** much faster on every fixture.

| | `cc` kaic2 (build, local) | run over 405 real fixtures |
|---|---|---|
| `-O0` | 3.5 s | **178.7 s** |
| `-O1` | 45.0 s | — |
| **`-O2`** (default) | 55.6 s | **69.0 s** |

`-O2` is **2.59× faster at runtime**, output byte-identical (`diff`
confirmed). Net per job: `-O2` ≈ 55 s build + 69 s suite = ~124 s;
`-O0` ≈ 3.5 s + 179 s = ~182 s. **Dropping to `-O0` makes a job ~58 s
*slower*.** `-O2` stays — it is not a lever.

(The fixture-stage `cc -O0` vs `-O2` is a wash — fixture `.c` is small — so
the test-stage `cc` opt level is not a lever either.)

## 4. Question: redundant tests / fixtures / demos? — essentially NONE deletable

The brief's candidates do not hold in the current checkout:

- **`net_tcp_localhost` / `net_udp_localhost`**: present **only** in
  `examples/effects/`, **not** in `demos/`. The duplication was already
  resolved; nothing to remove.
- **The three `hello` fixtures** (`phase4/`, `minimal/`, `quickstart/01_`)
  are all **different** (md5 distinct: 246 / 42 / 39 bytes). Not duplicates.

Systematic body-hash sweep (strip comments + blanks, hash, find cross-file
collisions) found 20 same-body groups. Every one is **legitimate**
redundancy:

- `examples/fmt/*.input.kai ≡ *.expected.kai` — the **idempotence** test
  (already-formatted input must round-trip unchanged). Not redundant.
- `pub_enforced_*/lib.kai`, `unstable/pub_fn_*/`, `negative/.../priv_field_*`
  — shared lib, **opposite** contract in the caller / opt-in / `.err.expected`.
- `modules-qualified/basic/arith ≡ unknown_export/arith` — same module,
  positive vs negative case.
- `library_mode/type_at_basic ≡ lsp/hover_basic` — same source, different
  invocation **mode** (library-mode vs LSP hover).
- `unions/match_variant_basic ≡ simple_union`, `sugars/m7b_16 ≡ m7b_4`,
  `sequence/pipe_map_basic ≡ sugars/map_pipe_basic` — **identical code body,
  different issue/phase** documented in comments; each is the regression
  anchor for a distinct issue (#187 phase 2 vs 3; m7b #16 vs #4; #201 vs
  m7b #9). Deleting either drops an issue's anchor.

A fixture's `.kai` body can be byte-identical while what it **exercises**
differs (the caller, the flag, the expected diagnostic, the invocation mode).
This matches the #626 retro warning that "redundant-looking" fixtures were
live positives. **Verdict: no fixtures are safely deletable; the pool is
already clean. Fixture deletion is not a lever.**

## 5. Question: overlap between phases?

- **`demos-no-regression` runs in BOTH `tier0` and `tier1`** (~78 s each),
  and **each job re-bootstraps kaic2 from scratch** (~260 s: regen 45 s +
  `cc -O2` 197 s + stage0/1 20 s). That is the largest overlap.
- **But `tier0` is not on the PR critical path** — it runs in parallel on
  its own runner and finishes at 12.5 min, well under tier1's 27 min.
  Removing tier0's duplicate work saves **compute**, not PR wall-clock.
- The lever that *does* move wall-clock is **sharing one pre-built kaic2**
  across jobs so no job pays the ~260 s bootstrap twice, then **sharding the
  tier1 light pool** so the 15-min grout runs on N runners at once.
- tier1-asan re-runs demos under ASAN — that is **distinct** memory-shape
  coverage; keep it.

## 6. Question (the big one): C backend vs native default

Today's split:

- **tier1 (Required)** compiles the whole suite with the **C backend**. But
  `make test` is mostly **front-end** verification — `--ast`, `--types`,
  `--diags-json`, `--library-mode`, negative-space **rejections**, fmt
  idempotence — i.e. checks that are backend-agnostic or use C only as the
  emission path. Only a subset is compile→run→diff of program output.
- **tier1-native (not Required)** already builds **every** entry-point
  fixture with **both** backends (`KAI_BACKEND=native` target vs
  `KAI_BACKEND=c` oracle) and diffs stdout + exit code, over ~620 fixtures
  across `examples/{effects,actors,spawn,perceus,refinements,llvm,packages,
  minimal,quickstart,stdlib,attributes,unstable}` + `demos`.

So **the C backend is already run as the parity oracle inside tier1-native**,
and tier1's `make test` already exercises the C output path. The two are
**complementary, not redundant**: tier1 covers the front-end + reject space
that parity never touches; tier1-native covers backend output equivalence
that `make test` never touches.

**Coverage finding:** the **default backend (native) has LESS coverage than
the oracle**. native is exercised only by tier1-native, and only as a
*parity diff vs C* — never by the front-end battery (AST/typer/diags/reject)
that tier1 runs exclusively against the C path. This is the inverse of what
the default deserves.

**Decision (coverage-correct, time-minimal):**

1. **Keep C as the oracle + bootstrap path** — it validates native and is the
   only `cc`-portable backend; never weaken it.
2. **Do NOT add a second from-scratch native run of the front-end battery.**
   The front-end (parse/resolve/infer/reject) is **backend-independent by
   construction** — the same KIR feeds both lowerers — so running the typer
   battery twice would be pure redundancy, not coverage. The right native
   coverage is **output parity**, which tier1-native already provides.
3. **Remove the redundant double-bootstrap, not a backend run.** The genuine
   waste is that tier1, tier0, and tier1-native each build a kaic2 from
   scratch. C-only kaic2 is shared by tier0 + tier1; the native-capable
   (libLLVM) and ASAN kaic2 are genuinely distinct variants and must stay
   separate builds — but each should be built **once per variant** and
   reused across that variant's steps (tier1-native already does this
   internally; tier1+tier0 do not).

There is **no redundant double-running of the same fixtures across C and
native** to remove: tier1 = C front-end battery, tier1-native = native-vs-C
output parity. They do not overlap on the same check. The only redundancy is
the **build**, addressed by build-once-per-variant.

### tier1-native per-step breakdown (CI, 1229 s ≈ 20.5 min)

| Step | CI time |
|---|---|
| Install toolchain (clang + llvm-dev) | ~10 s |
| Assert P2 bitcode (**includes the libLLVM kaic2 build**) | ~237 s |
| Smoke: every `examples/native` fixture (emit→link→run→diff) | ~242 s |
| **Ratchet: full corpus native-vs-C** | **~733 s** |
| #860 cons-RC ledger gate | ~1 s |

The ratchet (~620 fixtures × 2 backends) is the dominant cost and the shard
target. The libLLVM kaic2 build (~237 s, inside the Assert step) is paid once
per shard today; build-once shares it. Sharding the ratchet across two
disjoint DIR subsets (~289 vs ~257 entry points) plus moving the smoke onto
the lighter shard brings each native shard under ~14 min.

## 7. Levers, in ROI order

1. **Shard the tier1 light pool across separate runners** (CPU-bound,
   independent ⇒ near-linear; `-j` in one runner is bandwidth-bound at 1.24×
   per the tier1-perf retro — separate runners each get their own memory
   bus). This is THE 27m→15m lever. Aggregator job keeps the Required check
   named `tier1` so branch protection is untouched.
2. **build-once kaic2 per variant** — a build job emits the C-only kaic2 (+
   stage0/1 + `build/` artifacts) once; tier0 and every tier1 shard consume
   it via `needs:` + artifact download + an mtime touch (binaries touched
   **newer than all sources**, in dependency order, so `make` treats the
   chain as up-to-date and rebuilds nothing — validated: `make: 'kaic2' is
   up to date.`).
3. **Apply the same build-once + shard to tier1-native** so the default
   backend's gate also closes < 15 min.
4. Fixture deletion: **not available** (§4). `-O0`: **counterproductive**
   (§3). In-job `-j`: **bandwidth-capped** (retro).

## 8. The mtime trap (for the artifact handoff)

`build/stage2.c` depends on `main.kai` + the `compiler/*.kai` sources
(+ `kaic1` under the kaic1 boot; CI boots from the release and freshness
also requires the shipped `stage2.c.id`, see `docs/build-system.md`
§KAIC_BOOT). After downloading the artifact, a naïve `touch kaic2` is **not
enough** — if any source is newer than `build/stage2.c`, make regenerates
the whole chain (the 45 s regen + 197 s `cc`). The fix that works
(validated locally with a real `make` run, not dry-run): touch the build
chain `kaic0 → kaic1 → stage2.c → kaic2` with the **current time**,
which is newer than every checked-out source, in dependency order. `make`
then reports every target up-to-date and the test job pays **0 s** of
rebuild instead of ~260 s.

Note: the root `kaic2` target is `.PHONY`, so it always recurses into
`make -C stage2 kaic2`; that recursion is cheap (a no-op) **iff** the stage2
mtimes are correct — the touch above makes it so.

## 9. Local shard validation (proof the partition is green + balanced)

All three shards run on a pre-built kaic2 (build-once simulated via the
touch), C-only, `KAI_MAX_HEAP=12g`:

| Shard | Contents |
|---|---|
| tier1-shard-1 | 5 costly self-compiles + heap-limit + user/core caches + demos + the non-light tail (fmt/bench/check/negative/stdlib-modules/packages/audits/info/doc) |
| tier1-shard-2 | light slice 1/2 |
| tier1-shard-3 | light slice 2/2 |

Union == the original `tier1` (every phase ran, none twice); the light pool
stays split two ways (1/2 ∪ 2/2 == TEST_LIGHT_TARGETS) and everything
non-light rides shard-1.

Measured rebalance (CI, four green `main` runs): the two light slices were
already even (~600 s each); the imbalance was the **non-light tail piled on
shard-3** (light/2 ~600 s + tail ~160 s = ~760 s) while shard-1 finished its
costly compiles in ~200 s and sat idle. Moving demos + the tail onto shard-1
(CPU-light, run after the costly compiles free their RSS) lifts shard-1 to
~440 s and drops the slowest shard to ~600 s — critical path build (~295 s) +
~600 s ≈ 15 min, down from ~17.6 min.

A **finer light split was tried and reverted**: `SHARDS=3` round-robin
measured *worse* (critical path ~21 min) because round-robin partitions by
target COUNT, and the families differ in cost ~50× (`stdlib` 158 fixtures vs
1-fixture targets), so it dumped `stdlib`+`sugars`+`effects` into a single
slice (982 s). A correct sub-15-min split must weight targets by measured
cost (LPT/greedy), not raise `SHARDS`. The `cc` opt level is a wash for
fixtures; no shard rebuilds kaic2 (`make[2]: 'kaic2' is up to date.`).
